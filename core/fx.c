#include "fx.h"
#include "jmath.h"
#include "jngl_config.h"
#include "params.h"

/* ---- the lines: 16-bit, scaled for +/-4 of headroom ---- */
#define S16 8192.0f
static int16_t dl_l[FX_DLEN] JNGL_BIG, dl_r[FX_DLEN] JNGL_BIG;
static int16_t pre_buf[FX_PRE] JNGL_BIG;
static const int LINE_BASE[4] = {1031, 1327, 1523, 1801};
#define LINE_MAX0 1056
#define LINE_MAX1 1344
#define LINE_MAX2 1552
#define LINE_MAX3 1832
static int16_t ln0[LINE_MAX0] JNGL_BIG, ln1[LINE_MAX1] JNGL_BIG, ln2[LINE_MAX2] JNGL_BIG, ln3[LINE_MAX3] JNGL_BIG;
static int16_t *const LN[4] = {ln0, ln1, ln2, ln3};
static const int LN_SIZE[4] = {LINE_MAX0, LINE_MAX1, LINE_MAX2, LINE_MAX3};
static const int AP_BASE[4] = {113, 162, 241, 339};
#define AP_MAX 344
static int16_t ap_buf[4][AP_MAX] JNGL_BIG;

/* per type: line scale, diffusion (RT60 ranges: the engine's cook) */
static const float RV_SCALE[RT_COUNT] = {0.40f, 0.62f, 1.0f, 0.98f};
static const float RV_DIFF[RT_COUNT] = {0.60f, 0.72f, 0.65f, 0.70f};

/* the cooked reverb geometry */
static int len[4], aplen[4];
static float gain[4], damp_a, diff;
static int dly_on, rv_on;

static inline int16_t to16(float x)
{
    x *= S16;
    if (x > 32767.0f) x = 32767.0f;
    if (x < -32768.0f) x = -32768.0f;
    return (int16_t)x;
}
static inline float from16(int16_t v) { return (float)v * (1.0f / S16); }

static void zero16(int16_t *p, int n)
{
    int i;
    for (i = 0; i < n; ++i) p[i] = 0;
}

void fx_init(fx_t *f, float sr)
{
    uint8_t *p = (uint8_t *)f;
    uint32_t k;
    for (k = 0; k < (uint32_t)sizeof(*f); ++k) p[k] = 0;
    f->sr = sr;
    f->bc_bits = 16.0f;
    f->bc_rate = sr;
    f->rv_rt = 2.0f;
    f->dly_beats = 0.75f;
    dly_on = rv_on = 0;
    fx_cook(f);
}

void fx_cook(fx_t *f)
{
    const float fs2 = f->sr * 0.5f;
    const int t = f->rv_type < 0 ? 0 : (f->rv_type >= RT_COUNT ? RT_COUNT - 1 : f->rv_type);
    const float sc = RV_SCALE[t];
    float fc;
    int i;
    for (i = 0; i < 4; ++i) {
        len[i] = (int)((float)LINE_BASE[i] * sc);
        if (len[i] > LN_SIZE[i] - 12) len[i] = LN_SIZE[i] - 12;
        aplen[i] = (int)((float)AP_BASE[i] * (sc < 0.5f ? 0.5f : sc));
        if (aplen[i] > AP_MAX - 1) aplen[i] = AP_MAX - 1;
        /* RT60: each pass of the line loses len / (rt * fs2) of 60 dB */
        gain[i] = j_exp2f(-3.0f * 3.3219281f * (float)len[i] / (f->rv_rt * fs2));
    }
    fc = 9500.0f - 8500.0f * f->rv_damp * (t == RT_PLATE ? 0.7f : 1.0f);
    damp_a = j_expf(-J_TWO_PI * fc / fs2);
    diff = RV_DIFF[t];
    {
        const float lo = f->dly_type == DT_DUB ? 500.0f : 1500.0f, hi = f->dly_type == DT_DUB ? 5000.0f : 16000.0f;
        float tone = lo * j_exp2f(f->dly_tone * j_log2f(hi / lo));
        if (tone > fs2 * 0.45f) tone = fs2 * 0.45f;
        onepole_hz(&f->d_lp_l, tone, fs2);
        f->d_lp_r.a = f->d_lp_l.a;
        onepole_hz(&f->d_hp_l, f->dly_type == DT_DUB ? 220.0f : 50.0f, fs2);
        f->d_hp_r.a = f->d_hp_l.a;
    }
}

float fx_delay_seconds(const fx_t *f, float tempo)
{
    return 60.0f / (tempo < 30.0f ? 30.0f : tempo) * f->dly_beats;
}

/* ---- lo-fi: drive, sample-rate hold, bit depth ---- */
void fx_crush(fx_t *f, float *L, float *R, int n)
{
    const float mix = f->bc_mix, q = j_exp2f(f->bc_bits - 1.0f), inc = f->bc_rate / f->sr;
    const float drive = 1.0f + 4.0f * f->bc_drive, makeup = 1.0f - 0.35f * f->bc_drive;
    int i;
    if (mix < 0.0005f) return;
    for (i = 0; i < n; ++i) {
        float l = L[i], r = R[i];
        if (f->bc_drive > 0.0005f) {
            l = j_tanh_fast(l * drive) * makeup;
            r = j_tanh_fast(r * drive) * makeup;
        }
        f->bc_phase += inc;
        if (f->bc_phase >= 1.0f) {
            f->bc_phase -= j_floorf(f->bc_phase);
            f->bc_hold_l = l;
            f->bc_hold_r = r;
        }
        l = j_floorf(f->bc_hold_l * q + 0.5f) / q;
        r = j_floorf(f->bc_hold_r * q + 0.5f) / q;
        L[i] = L[i] * (1.0f - mix) + l * mix;
        R[i] = R[i] * (1.0f - mix) + r * mix;
    }
}

/* ---- one half-rate step: in (l, r) -> the wet (l, r) ---- */
static inline float dread(const int16_t *b, int w, float d)
{
    float pos = (float)w - d, fr;
    int i0, i1;
    while (pos < 0.0f) pos += (float)FX_DLEN;
    i0 = (int)pos;
    fr = pos - (float)i0;
    i0 &= FX_DLEN - 1;
    i1 = (i0 + 1) & (FX_DLEN - 1);
    return from16(b[i0]) + (from16(b[i1]) - from16(b[i0])) * fr;
}

static void step(fx_t *f, float il, float ir, float *ol, float *orr)
{
    const float fs2 = f->sr * 0.5f;
    float wl = 0.0f, wr = 0.0f, dwl = 0.0f, dwr = 0.0f;
    const float mono = 0.5f * (il + ir);
    if (dly_on) {
        float d;
        const float fb = f->dly_type == DT_DUB ? f->dly_fb : (f->dly_fb > 0.95f ? 0.95f : f->dly_fb);
        f->dt_cur += (f->dt_target - f->dt_cur) * 0.0004f;   /* tape-like glide when the time changes */
        d = f->dt_cur;
        if (f->dly_wow > 0.0005f) {
            f->wow_ph += 0.7f / fs2;
            if (f->wow_ph >= 1.0f) f->wow_ph -= 1.0f;
            d += f->dly_wow * 0.004f * fs2 * (0.7f * j_sin_turn(f->wow_ph) + 0.3f * j_sin_turn(f->wow_ph * 4.4f));
        }
        if (d < 2.0f) d = 2.0f;
        if (d > (float)(FX_DLEN - 64)) d = (float)(FX_DLEN - 64);
        switch (f->dly_type) {
        case DT_PINGPONG: {
            const float a = dread(dl_l, f->dw, d), b = dread(dl_r, f->dw, d);
            const float fa = onepole_lp(&f->d_lp_l, onepole_hp(&f->d_hp_l, a));
            const float fbb = onepole_lp(&f->d_lp_r, onepole_hp(&f->d_hp_r, b));
            dl_l[f->dw] = to16(mono + j_tanh_fast(fbb * fb));
            dl_r[f->dw] = to16(j_tanh_fast(fa * fb));
            dwl = a;
            dwr = b;
        } break;
        case DT_DUB: {
            const float a = dread(dl_l, f->dw, d), b = dread(dl_l, f->dw, d + 0.012f * fs2);
            const float fa = onepole_lp(&f->d_lp_l, onepole_hp(&f->d_hp_l, a));
            dl_l[f->dw] = to16(mono + j_tanh_fast(fa * fb * 1.15f) * 0.87f);
            dwl = a;
            dwr = onepole_lp(&f->d_lp_r, b);
        } break;
        default: {
            const float a = dread(dl_l, f->dw, d), b = dread(dl_r, f->dw, d * 1.003f);
            const float fa = onepole_lp(&f->d_lp_l, onepole_hp(&f->d_hp_l, a));
            const float fbb = onepole_lp(&f->d_lp_r, onepole_hp(&f->d_hp_r, b));
            dl_l[f->dw] = to16(il + j_tanh_fast(fa * fb));
            dl_r[f->dw] = to16(ir + j_tanh_fast(fbb * fb));
            dwl = a;
            dwr = b;
        } break;
        }
        f->dw = (f->dw + 1) & (FX_DLEN - 1);
        wl += dwl * f->dly_mix;
        wr += dwr * f->dly_mix;
    }
    if (rv_on) {
        float x, y[4], m[4];
        int i, pd;
        /* the delay's echoes go into the reverb too: dub style */
        x = mono + 0.5f * (dwl + dwr) * f->dly_mix;
        pre_buf[f->pw] = to16(x);
        pd = f->pw - (int)(f->rv_pre * fs2);
        if (pd < 0) pd += FX_PRE;
        x = from16(pre_buf[pd]);
        f->pw = f->pw + 1 >= FX_PRE ? 0 : f->pw + 1;
        f->r_hp_z += (x - f->r_hp_z) * (1.0f - j_expf(-J_TWO_PI * f->rv_locut / fs2));
        x -= f->r_hp_z;
        for (i = 0; i < 4; ++i) {   /* diffusers: Schroeder allpasses */
            int r = f->aw[i] - aplen[i];
            float v, o;
            if (r < 0) r += AP_MAX;
            v = from16(ap_buf[i][r]);
            o = v - diff * x;
            ap_buf[i][f->aw[i]] = to16(x + diff * o);
            f->aw[i] = f->aw[i] + 1 >= AP_MAX ? 0 : f->aw[i] + 1;
            x = o;
        }
        {
            float mod = 0.0f;
            if (f->rv_type == RT_SPACE) {
                f->mod_ph += 0.31f / fs2;
                if (f->mod_ph >= 1.0f) f->mod_ph -= 1.0f;
                mod = 5.0f * j_sin_turn(f->mod_ph);
            }
            for (i = 0; i < 4; ++i) {
                int r = f->lw[i] - len[i] - (i == 1 ? (int)mod : (i == 3 ? -(int)mod : 0));
                while (r < 0) r += LN_SIZE[i];
                if (r >= LN_SIZE[i]) r -= LN_SIZE[i];
                y[i] = from16(LN[i][r]);
                f->lp[i] = y[i] + (f->lp[i] - y[i]) * damp_a;   /* damping */
                y[i] = f->lp[i] * gain[i];
            }
        }
        m[0] = 0.5f * (y[0] + y[1] + y[2] + y[3]);   /* Hadamard: every line feeds every line */
        m[1] = 0.5f * (y[0] - y[1] + y[2] - y[3]);
        m[2] = 0.5f * (y[0] + y[1] - y[2] - y[3]);
        m[3] = 0.5f * (y[0] - y[1] - y[2] + y[3]);
        for (i = 0; i < 4; ++i) {
            LN[i][f->lw[i]] = to16(m[i] + (i & 1 ? -x : x) * 0.5f);
            f->lw[i] = f->lw[i] + 1 >= LN_SIZE[i] ? 0 : f->lw[i] + 1;
        }
        wl += (y[0] + 0.6f * y[2]) * f->rv_mix * 0.9f;
        wr += (y[1] + 0.6f * y[3]) * f->rv_mix * 0.9f;
    }
    *ol = wl;
    *orr = wr;
}

void fx_process(fx_t *f, float *L, float *R, int n, float tempo)
{
    const int want_d = f->dly_mix > 0.0005f, want_r = f->rv_mix > 0.0005f;
    const float duck = 1.0f - 0.2f * (f->dly_mix + f->rv_mix) * 0.5f;
    int i;
    if (want_d && !dly_on) {   /* back on: start from silence, not old echoes */
        zero16(dl_l, FX_DLEN);
        zero16(dl_r, FX_DLEN);
        f->dt_cur = 0.0f;
    }
    if (want_r && !rv_on) {
        int k;
        zero16(pre_buf, FX_PRE);
        zero16(ln0, LINE_MAX0); zero16(ln1, LINE_MAX1); zero16(ln2, LINE_MAX2); zero16(ln3, LINE_MAX3);
        for (k = 0; k < 4; ++k) { zero16(ap_buf[k], AP_MAX); f->lp[k] = 0.0f; }
    }
    dly_on = want_d;
    rv_on = want_r;
    if (!dly_on && !rv_on) return;
    f->dt_target = fx_delay_seconds(f, tempo) * f->sr * 0.5f;
    if (f->dt_cur <= 0.0f) f->dt_cur = f->dt_target;
    for (i = 0; i < n; ++i) {
        float ol, orr;
        if (!f->ph) {
            f->in_l = L[i];
            f->in_r = R[i];
            ol = 0.5f * (f->ya_l + f->yb_l);
            orr = 0.5f * (f->ya_r + f->yb_r);
            f->ph = 1;
        } else {
            float yl, yr;
            step(f, 0.5f * (f->in_l + L[i]), 0.5f * (f->in_r + R[i]), &yl, &yr);
            f->ya_l = f->yb_l; f->ya_r = f->yb_r;
            f->yb_l = yl; f->yb_r = yr;
            ol = yl;
            orr = yr;
            f->ph = 0;
        }
        L[i] = L[i] * duck + ol;
        R[i] = R[i] * duck + orr;
    }
}

/* ---- OUT FILTER ---- */
static void gf_coeffs(fx_t *f)
{
    static const float FORM[5][3] = {{730.0f, 1090.0f, 2440.0f}, {530.0f, 1840.0f, 2480.0f}, {270.0f, 2290.0f, 3010.0f},
                                     {570.0f, 840.0f, 2410.0f}, {300.0f, 870.0f, 2240.0f}};
    const float sr = f->sr, fc = j_exp2f(f->gf_cs), reso = f->gf_reso;
    int ch;
    for (ch = 0; ch < 2; ++ch) {
        switch (f->gf_type) {
        case GT_LP:
        case GT_HP: svf_set(&f->gf_a[ch], fc, reso, sr); break;
        case GT_BP: {
            const float r = j_exp2f(f->gf_ms * 2.0f);   /* WIDTH: up to two octaves either side */
            svf_set(&f->gf_a[ch], fc / r, reso * 0.9f, sr);
            svf_set(&f->gf_b[ch], fc * r, reso * 0.9f, sr);
        } break;
        case GT_VOWEL: {
            const float pos = j_clampf(f->gf_ms * 4.0f, 0.0f, 3.999f), q = 0.8f + 0.17f * reso;
            const int i0 = (int)pos;
            const float fr = pos - (float)i0;
            const float shift = j_exp2f(j_clampf((f->gf_cs - 10.23f) * 0.5f, -1.5f, 1.5f));   /* CUTOFF moves the mouth */
            svf_set(&f->gf_a[ch], j_lerpf(FORM[i0][0], FORM[i0 + 1][0], fr) * shift, q, sr);
            svf_set(&f->gf_b[ch], j_lerpf(FORM[i0][1], FORM[i0 + 1][1], fr) * shift, q, sr);
            svf_set(&f->gf_c[ch], j_lerpf(FORM[i0][2], FORM[i0 + 1][2], fr) * shift, q, sr);
        } break;
        default: break;
        }
    }
}

void fx_outfilter(fx_t *f, float *L, float *R, int n)
{
    const float target_c = j_log2f(f->gf_cut);
    int i, ch;
    if (f->gf_type == GT_OFF) { f->gf_last = GT_OFF; return; }
    if (f->gf_type != f->gf_last) {   /* a new type: from rest, at its settings */
        static const svf_t rest = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
        for (ch = 0; ch < 2; ++ch) f->gf_a[ch] = f->gf_b[ch] = f->gf_c[ch] = rest;
        f->gf_sh[0].z = f->gf_sh[1].z = 0.0f;
        onepole_hz(&f->gf_sh[0], f->gf_type == GT_HP ? 7000.0f : 110.0f, f->sr);
        f->gf_sh[1].a = f->gf_sh[0].a;
        f->gf_cs = target_c;
        f->gf_ms = f->gf_mod;
        f->gf_last = f->gf_type;
        f->gf_tick = 0;
    }
    for (i = 0; i < n; ++i) {
        float *io[2];
        if (f->gf_tick-- <= 0) {   /* every 16 samples: smoothed, then the coefficients */
            f->gf_tick = 15;
            f->gf_cs += (target_c - f->gf_cs) * 0.3f;
            f->gf_ms += (f->gf_mod - f->gf_ms) * 0.3f;
            gf_coeffs(f);
        }
        io[0] = &L[i];
        io[1] = &R[i];
        for (ch = 0; ch < 2; ++ch) {
            const float x = *io[ch];
            float y;
            switch (f->gf_type) {
            case GT_LP:
                y = svf_process(&f->gf_a[ch], x, 0);
                y += f->gf_ms * 2.2f * onepole_lp(&f->gf_sh[ch], y);   /* LOW END: up to about +10 dB at 110 Hz */
                break;
            case GT_HP:
                y = svf_process(&f->gf_a[ch], x, 1);
                y += f->gf_ms * 1.8f * onepole_hp(&f->gf_sh[ch], y);   /* AIR: a shelf from 7 kHz up */
                break;
            case GT_BP: y = 1.5f * svf_process(&f->gf_b[ch], svf_process(&f->gf_a[ch], x, 1), 0); break;
            default:
                y = 2.6f * (1.5f - 0.5f * f->gf_reso) *
                    (svf_process(&f->gf_a[ch], x, 2) + 0.7f * svf_process(&f->gf_b[ch], x, 2) +
                     0.35f * svf_process(&f->gf_c[ch], x, 2));
                break;
            }
            *io[ch] = y;
        }
    }
}
