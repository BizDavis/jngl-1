#include "wavetables.h"
#include "jmath.h"
#include "jngl_config.h"

/* +1 guard sample per table so interpolation never wraps */
static int16_t wt_tab[WT_TABLES][WT_MIPS][WT_SIZE + 1] JNGL_BIG;
static float wt_re[WT_SIZE] JNGL_BIG, wt_im[WT_SIZE] JNGL_BIG;
static float wt_sre[WT_SIZE] JNGL_BIG, wt_sim[WT_SIZE] JNGL_BIG;
static int wt_is_ready;

int wt_ready(void) { return wt_is_ready; }

/* in-place radix-2 FFT, boot only */
static void wt_fft(float *re, float *im, int inverse)
{
    const int n = WT_SIZE;
    int i, j, len, k, bit;
    for (i = 1, j = 0; i < n; ++i) {
        for (bit = n >> 1; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) {
            float t = re[i]; re[i] = re[j]; re[j] = t;
            t = im[i]; im[i] = im[j]; im[j] = t;
        }
    }
    for (len = 2; len <= n; len <<= 1) {
        const float turn = (inverse ? 1.0f : -1.0f) / (float)len;
        const float wr = j_sin_turn(turn + 0.25f), wi = j_sin_turn(turn);
        for (i = 0; i < n; i += len) {
            float cr = 1.0f, ci = 0.0f;
            for (k = 0; k < len / 2; ++k) {
                const int a = i + k, b = i + k + len / 2;
                const float tr = re[b] * cr - im[b] * ci;
                const float ti = re[b] * ci + im[b] * cr;
                const float ncr = cr * wr - ci * wi;
                re[b] = re[a] - tr; im[b] = im[a] - ti;
                re[a] += tr; im[a] += ti;
                ci = cr * wi + ci * wr;
                cr = ncr;
            }
        }
    }
    if (inverse)
        for (i = 0; i < n; ++i) { re[i] /= (float)n; im[i] /= (float)n; }
}

static float s1(float cycles) { return j_sin_turn(cycles); }
static float wsaw(float t) { t -= j_floorf(t); return 2.0f * t - 1.0f; }
static float wsqr(float t) { t -= j_floorf(t); return t < 0.5f ? 1.0f : -1.0f; }
static float gauss(float x, float mu, float w) { float d = (x - mu) / w; return j_expf(-0.5f * d * d); }

/* harmonic amplitude for the additive waves */
static float harm(int w, int h)
{
    float fh = (float)h;
    switch (w) {
    case 1: return (h & 1) ? (h == 3 ? 0.9f : 1.0f / fh) : 0.0f;                       /* HOLLOW */
    case 3:                                                                              /* BELL */
        switch (h) { case 1: return 1.0f; case 2: return 0.6f; case 5: return 0.5f; case 8: return 0.4f;
                     case 11: return 0.3f; case 13: return 0.25f; default: return 0.0f; }
    case 4: return (gauss(fh, 6.4f, 1.5f) + 0.7f * gauss(fh, 11.0f, 2.0f) + 0.3f * gauss(fh, 23.0f, 3.0f) + 0.05f) /
                   j_sqrtf(fh);                                                          /* VOX-A */
    case 5: return (gauss(fh, 4.1f, 1.2f) + 0.8f * gauss(fh, 7.3f, 1.5f) + 0.04f) / j_sqrtf(fh);   /* VOX-O */
    case 18: {                                                                           /* DIABLO */
        static const int pr[] = {1, 2, 3, 5, 7, 11, 13, 17, 19, 23};
        int i;
        for (i = 0; i < 10; ++i)
            if (pr[i] == h) return ((i & 1) ? -1.0f : 1.0f) / j_sqrtf(fh);
        return 0.0f;
    }
    default: return 0.0f;
    }
}
static int harm_max(int w)
{
    switch (w) { case 1: return 40; case 3: return 16; case 4: case 5: return 60; case 18: return 23; default: return 0; }
}

/* one sample of table wave w (0 = W_FIRST_TABLE) at phase t in [0, 1) */
static float gen_table(int w, float t, const float *rnd)
{
    if (harm_max(w)) {
        float y = 0.0f;
        int h;
        for (h = 1; h <= harm_max(w); ++h) {
            float a = harm(w, h);
            if (a != 0.0f) y += a * s1(t * (float)h);
        }
        return y;
    }
    switch (w) {
    case 0: return wsaw(t) + 0.5f * wsaw(2.0f * t);                                        /* OCTSAW */
    case 2: return s1(t) + 0.5f * s1(2 * t) + 0.33f * s1(3 * t) + 0.25f * s1(4 * t) + 0.2f * s1(8 * t);   /* ORGAN */
    case 6: return j_maxf(0.0f, s1(t)) * 2.0f - 0.6366f;                                   /* HALFSN */
    case 7: return 0.5f * wsaw(t) + 0.5f * wsqr(t + 0.25f);                                /* SAWSQR */
    case 8: return j_floorf(t * 4.0f) / 1.5f - 1.0f;                                       /* STEP */
    case 9: { float d = (t - 0.5f) * 20.0f; return j_expf(-d * d) * 2.0f; }                /* SPIKE */
    case 10: return t < 0.5f ? 4.0f * t - 1.0f : 0.5f * (4.0f * (t - 0.5f) - 1.0f);        /* TOOTH */
    case 11: return wsaw(t * 2.7f);                                                        /* SYNC */
    case 12: return (1.0f - t) * s1(t * 5.3f);                                             /* CZRES */
    case 13: return j_sinf(4.0f * s1(t));                                                  /* FOLD */
    case 14: {                                                                             /* CHEBY */
        float x = 0.8f * s1(t) + 0.2f * s1(2 * t), x2 = x * x, x3 = x2 * x, x5 = x3 * x2, x7 = x5 * x2;
        return (4 * x3 - 3 * x) + (64 * x7 - 112 * x5 + 56 * x3 - 7 * x) * 0.5f;
    }
    case 15: return j_floorf(s1(t) * 3.5f + 0.5f) / 3.5f;                                 /* BITS */
    case 16: { int a = (int)(t * 256.0f) & 255, b = (int)(t * 768.0f) & 255;               /* XOR */
               return (float)(a ^ b) / 127.5f - 1.0f; }
    case 17: { int seg = (int)(t * 16.0f); float u = t * 16.0f - (float)seg;              /* GLITCH */
               return j_lerpf(rnd[seg], rnd[(seg + 5) & 63], u * u); }
    case 19: return s1(t) + 0.6f * s1(6 * t) + 0.35f * s1(66 * t);                        /* 666 */
    case 20: return 0.7f * s1(t) + 0.3f * rnd[(int)(t * 64.0f) & 63];                     /* GRIT */
    case 21: return j_tanh_fast(3.0f * wsaw(t) * s1(7.0f * t));                           /* MANGLE */
    default: return 0.0f;
    }
}

void wt_init(void)
{
    uint32_t seed = 0x666u;
    float rnd[64];
    int i, w, m, k;
    if (wt_is_ready) return;
    for (i = 0; i < 64; ++i) {
        seed = seed * 1664525u + 1013904223u;
        rnd[i] = (float)(int32_t)seed * (1.0f / 2147483648.0f);
    }
    for (w = 0; w < WT_TABLES; ++w) {
        float norm = 1.0f;
        for (i = 0; i < WT_SIZE; ++i) {
            wt_sre[i] = gen_table(w, (float)i / (float)WT_SIZE, rnd);
            wt_sim[i] = 0.0f;
        }
        wt_fft(wt_sre, wt_sim, 0);
        wt_sre[0] = wt_sim[0] = 0.0f;   /* no DC */
        for (m = 0; m < WT_MIPS; ++m) {
            const int max_h = (WT_SIZE / 2) >> m;   /* 256, 128, ... 4 */
            int16_t *tab = wt_tab[w][m];
            for (k = 0; k < WT_SIZE; ++k) {
                const int h = k <= WT_SIZE / 2 ? k : WT_SIZE - k;
                const int keep = h > 0 && h <= max_h && h < WT_SIZE / 2;
                wt_re[k] = keep ? wt_sre[k] : 0.0f;
                wt_im[k] = keep ? wt_sim[k] : 0.0f;
            }
            wt_fft(wt_re, wt_im, 1);
            if (m == 0) {   /* every level normalised by the full-band peak */
                float pk = 0.0f;
                for (i = 0; i < WT_SIZE; ++i) pk = j_maxf(pk, j_fabsf(wt_re[i]));
                norm = pk > 1e-6f ? 0.95f / pk : 1.0f;
            }
            for (i = 0; i < WT_SIZE; ++i) {
                float v = j_clampf(wt_re[i] * norm, -1.0f, 1.0f);
                tab[i] = (int16_t)j_lrintf(v * 32767.0f);
            }
            tab[WT_SIZE] = tab[0];
        }
    }
    wt_is_ready = 1;
}

int wt_mip_for_dt(float dt)
{
    /* highest harmonic we may play = Nyquist / f = 0.5 / dt */
    const float max_h = 0.5f / (dt > 1e-7f ? dt : 1e-7f);
    int m = 0;
    while (m < WT_MIPS - 1 && (float)((WT_SIZE / 2) >> m) > max_h) ++m;
    return m;
}

float wt_read(int table, int mip, float phase)
{
    const int16_t *tab = wt_tab[table][mip];
    const float x = phase * (float)WT_SIZE;
    int i = (int)x;
    float f;
    if (i >= WT_SIZE) i = WT_SIZE - 1;
    if (i < 0) i = 0;
    f = x - (float)i;
    return ((float)tab[i] + (float)(tab[i + 1] - tab[i]) * f) * (1.0f / 32767.0f);
}
