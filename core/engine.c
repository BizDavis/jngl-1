#include "engine.h"

/* The queue's slots and indices are volatile, so the compiler keeps a slot's
 * write before the index write that publishes it (and the read after). That is
 * enough on one core with an audio interrupt (the FM-1) and on the
 * host, where the platform's audio callback runs on the same thread or under
 * its own lock. No fences: the FM-1's compiler turns those into library calls. */

/* ===================================================================== voice */
static void voice_init(voice_t *v, float sr, uint32_t seed)
{
    v->sr = sr;
    v->note = -1;
    v->age = 0;
    osc_init(&v->osc1, sr, seed);
    osc_init(&v->osc2, sr, seed * 7u + 3u);
    adsr_kill(&v->amp);
    adsr_kill(&v->flt);
    v->svf_l.ic1 = v->svf_l.ic2 = v->svf_r.ic1 = v->svf_r.ic2 = 0.0f;
    v->fresh = 1;
    v->gate = 0;
    v->cut_init = 0;
    v->cur_note = v->target_note = 60.0f;
    v->vel = 1.0f;
    v->velo = 0.8f;
    v->sub_phase = 0.0f;
    v->o2_env = 1.0f;
}

static void voice_note_on(voice_t *v, int n, float velocity, int legato, const cooked_t *c)
{
    v->note = n;
    v->target_note = (float)n;
    if (v->fresh || c->glide_coef <= 0.0f) v->cur_note = v->target_note;
    v->fresh = 0;
    if (legato && v->gate) return;           /* mono legato: glide only, no retrigger */
    v->vel = 0.5f + 0.5f * velocity;
    v->velo = velocity;
    if (!adsr_active(&v->amp)) {             /* reset phases only from silence: no clicks */
        v->osc1.phase = v->osc2.phase = v->sub_phase = 0.0f;
        v->svf_l.ic1 = v->svf_l.ic2 = v->svf_r.ic1 = v->svf_r.ic2 = 0.0f;
        v->svf2_l.ic1 = v->svf2_l.ic2 = v->svf2_r.ic1 = v->svf2_r.ic2 = 0.0f;
    }
    v->gate = 1;
    v->t = 0.0f;
    v->pd_level = v->pu_level = 1.0f;
    v->rel_dive = 0.0f;
    v->o2_env = 1.0f;
    v->lfo_fade = 0.0f;
    adsr_gate(&v->amp, 1);
    adsr_gate(&v->flt, 1);
}

static void voice_note_off(voice_t *v)
{
    v->gate = 0;
    adsr_gate(&v->amp, 0);
    adsr_gate(&v->flt, 0);
}

static void voice_kill(voice_t *v)
{
    v->gate = 0;
    adsr_kill(&v->amp);
    adsr_kill(&v->flt);
    v->note = -1;
    v->fresh = 1;
}

/* adds into out_l / out_r; lfo: the block's LFO, -1..1 */
static void voice_process(voice_t *v, const cooked_t *c, const float *lfo, float bend, float detune, float pan,
                          float gain, float *out_l, float *out_r, int n)
{
    const float inv_sr = 1.0f / v->sr;
    /* LFO routing (LFO/GLIDE > ALT > DEST): FILT, PITCH, AMP, F+P, ALL */
    const int lfo_pitch = c->lfo_dest == D_PITCH || c->lfo_dest == D_BOTH || c->lfo_dest == D_ALL;
    const int lfo_filt = c->lfo_dest == D_FILT || c->lfo_dest == D_BOTH || c->lfo_dest == D_ALL;
    const int lfo_amp = c->lfo_dest == D_AMP || c->lfo_dest == D_ALL;
    const float pitch_depth = c->lfo_amt * c->lfo_amt * 12.0f;   /* up to +/-12 st */
    const float filt_depth = c->lfo_amt * 4.0f;                  /* up to +/-4 oct */
    const float gl = (pan > 0.0f ? 1.0f - pan : 1.0f) * gain;
    const float gr = (pan < 0.0f ? 1.0f + pan : 1.0f) * gain;
    const int stereo_filter = c->sep_oct > 0.001f;
    const float fade_step = c->lfo_delay > 0.0f ? inv_sr / c->lfo_delay : 1.0f;
    float dt1 = 0.0f, dt2 = 0.0f;
    int i;
    if (!adsr_active(&v->amp)) return;
    for (i = 0; i < n; ++i) {
        float pd = 0.0f, pu = 0.0f, l, pitch, s1, s2, mix, fe, yl, yr, a;
        const int ctl = (i & 7) == 0;
        /* ---- pitch ---- */
        v->cur_note = v->target_note + (v->cur_note - v->target_note) * c->glide_coef;
        v->t += inv_sr;
        if (c->pd_amt > 0.0f) {
            if (v->t >= c->pd_delay) v->pd_level *= c->pd_coef;
            pd = c->pd_amt * v->pd_level;
        }
        if (c->pu_amt > 0.0f) {
            if (v->t >= c->pu_delay) v->pu_level *= c->pu_coef;
            pu = c->pu_amt * v->pu_level;
        }
        if (!v->gate) v->rel_dive = 1.0f - (1.0f - v->rel_dive) * c->rel_coef;
        v->lfo_fade = v->lfo_fade + fade_step > 1.0f ? 1.0f : v->lfo_fade + fade_step;
        l = lfo[i] * v->lfo_fade;
        pitch = v->cur_note + bend + detune + pd - pu + v->rel_dive * (c->pu_rel - c->pd_rel);
        if (lfo_pitch) pitch += l * pitch_depth;

        /* ---- control rate (every 8 samples): pitch -> frequency, filter coefficients ---- */
        if (ctl) {
            dt1 = dsp_mtof(pitch + c->o1_coarse + c->o1_fine) * inv_sr;
            dt2 = dsp_mtof(pitch + c->o2_coarse + c->o2_fine + detune * 0.5f) * inv_sr;
        }

        /* ---- oscillators ---- */
        s2 = dsp_saturate(osc_process(&v->osc2, c->o2_wave, dt2, 0.0f), c->o2_sat);
        v->o2_env *= c->o2_decay_coef;
        if (c->o1_mode == MM_FM) s1 = osc_process(&v->osc1, c->o1_wave, dt1, s2 * v->o2_env * c->o1_mod * 1.5f);
        else s1 = osc_process(&v->osc1, c->o1_wave, dt1, 0.0f);
        s1 = dsp_saturate(s1, c->o1_sat);
        if (c->o1_mode == MM_RING) s1 = j_lerpf(s1, s1 * s2, c->o1_mod);
        mix = 0.4f * s1 + 0.4f * s2 * c->o2_level * v->o2_env;
        if (c->sub_level > 0.0005f) {   /* SUB: one or two octaves under OSC 1 */
            float sub;
            v->sub_phase += c->sub_type >= ST_SQR2 ? dt1 * 0.25f : dt1 * 0.5f;
            if (v->sub_phase >= 1.0f) v->sub_phase -= 1.0f;
            if (c->sub_type == ST_SQR1 || c->sub_type == ST_SQR2) {
                /* a square with its edges rounded: 1-sample linear ramps */
                const float d = c->sub_type == ST_SQR2 ? dt1 * 0.25f : dt1 * 0.5f;
                const float ph = v->sub_phase;
                sub = ph < 0.5f ? 1.0f : -1.0f;
                if (ph < d) sub = ph / d * 2.0f - 1.0f;
                else if (ph >= 0.5f && ph < 0.5f + d) sub = 1.0f - (ph - 0.5f) / d * 2.0f;
                sub *= 0.8f;
            } else {
                sub = j_sin_turn(v->sub_phase);
            }
            mix += 0.4f * c->sub_level * sub;
        }
        if (c->drive > 0.0005f) mix = dsp_saturate(mix * (1.0f + 2.0f * c->drive), c->drive) * (1.0f - 0.35f * c->drive);

        /* ---- filter ---- */
        fe = adsr_process(&v->flt);
        if (ctl) {
            float cut = c->cutoff_oct + fe * c->env_amt * 7.0f + c->kb_track * (v->cur_note - 60.0f) * (1.0f / 12.0f);
            if (lfo_filt) cut += l * filt_depth;
            cut += c->vel_filt * (v->velo - 0.6f) * 5.0f;   /* VELO: up to +/-2.5 oct around a medium hit */
            if (!v->cut_init) { v->cut_smooth = cut; v->cut_init = 1; }
            v->cut_smooth += (cut - v->cut_smooth) * 0.6f;
            if (c->f_type == FT_VOWEL) {
                /* the cutoff walks A E I O U: 64 Hz .. 16 kHz across the five */
                static const float FORM[5][3] = {{730.0f, 1090.0f, 2440.0f}, {530.0f, 1840.0f, 2480.0f},
                                                 {270.0f, 2290.0f, 3010.0f}, {570.0f, 840.0f, 2410.0f},
                                                 {300.0f, 870.0f, 2240.0f}};
                const float pos = j_clampf((v->cut_smooth - 6.0f) * 0.5f, 0.0f, 3.999f);
                const int i0 = (int)pos;
                const float fr = pos - (float)i0, q = 0.85f + 0.12f * c->reso;
                svf_set(&v->svf_l, j_lerpf(FORM[i0][0], FORM[i0 + 1][0], fr), q, v->sr);
                svf_set(&v->svf_r, j_lerpf(FORM[i0][1], FORM[i0 + 1][1], fr), q, v->sr);
                svf_set(&v->svf2_l, j_lerpf(FORM[i0][2], FORM[i0 + 1][2], fr), q, v->sr);
            } else if (stereo_filter) {
                svf_set(&v->svf_l, j_exp2f(v->cut_smooth - c->sep_oct), c->reso, v->sr);
                svf_set(&v->svf_r, j_exp2f(v->cut_smooth + c->sep_oct), c->reso, v->sr);
                if (c->f_type == FT_LP24) {
                    svf_set(&v->svf2_l, j_exp2f(v->cut_smooth - c->sep_oct), 0.29f, v->sr);
                    svf_set(&v->svf2_r, j_exp2f(v->cut_smooth + c->sep_oct), 0.29f, v->sr);
                }
            } else {
                svf_set(&v->svf_l, j_exp2f(v->cut_smooth), c->reso, v->sr);
                if (c->f_type == FT_LP24) svf_set(&v->svf2_l, j_exp2f(v->cut_smooth), 0.29f, v->sr);
            }
        }
        if (c->f_type == FT_VOWEL) {
            yl = yr = 0.8f * (svf_process(&v->svf_l, mix, FT_BP) + 0.7f * svf_process(&v->svf_r, mix, FT_BP) +
                              0.35f * svf_process(&v->svf2_l, mix, FT_BP)) * (1.6f - 0.6f * c->reso);
        } else if (c->f_type == FT_LP24) {
            yl = svf_process(&v->svf2_l, svf_process(&v->svf_l, mix, FT_LP), FT_LP);
            if (stereo_filter) yr = svf_process(&v->svf2_r, svf_process(&v->svf_r, mix, FT_LP), FT_LP);
            else { yr = yl; v->svf_r = v->svf_l; v->svf2_r = v->svf2_l; }
        } else if (stereo_filter) {
            yl = svf_process(&v->svf_l, mix, c->f_type);
            yr = svf_process(&v->svf_r, mix, c->f_type);
        } else {
            yl = yr = svf_process(&v->svf_l, mix, c->f_type);
            v->svf_r = v->svf_l;
        }

        /* ---- amp ---- */
        a = adsr_process(&v->amp) * v->vel;
        if (lfo_amp) a *= 1.0f - c->lfo_amt * 0.5f * (1.0f - l);   /* tremolo */
        out_l[i] += yl * a * gl;
        out_r[i] += yr * a * gr;
        if (!adsr_active(&v->amp)) break;
    }
}

/* ===================================================================== chorus */
#define CH_S 8192.0f   /* 16-bit lines, +/-4 of headroom */
static inline int16_t ch16(float x)
{
    x *= CH_S;
    return (int16_t)(x > 32767.0f ? 32767.0f : (x < -32768.0f ? -32768.0f : x));
}
static float chorus_read(const chorus_t *ch, const int16_t *b, float d)
{
    float pos = (float)ch->w - d, frac;
    int i0, i1;
    while (pos < 0.0f) pos += (float)CHORUS_LEN;
    i0 = (int)pos;
    frac = pos - (float)i0;
    i1 = i0 + 1;
    if (i0 >= CHORUS_LEN) i0 -= CHORUS_LEN;
    if (i1 >= CHORUS_LEN) i1 -= CHORUS_LEN;
    return ((float)b[i0] + (float)(b[i1] - b[i0]) * frac) * (1.0f / CH_S);
}

static void chorus_process(chorus_t *ch, const cooked_t *c, float sr, float *L, float *R, int n)
{
    const int on = c->ch_amt > 0.0005f;
    const float inc = c->ch_rate / sr;
    const float max_d = (float)(CHORUS_LEN - 4);
    int i;
    onepole_hz(&ch->hp_l, c->ch_low, sr);
    ch->hp_r.a = ch->hp_l.a;
    onepole_hz(&ch->lp_l, c->ch_high, sr);
    ch->lp_r.a = ch->lp_l.a;
    for (i = 0; i < n; ++i) {
        ch->buf_l[ch->w] = ch16(L[i] + ch->fb_l * c->ch_fdbk);
        ch->buf_r[ch->w] = ch16(R[i] + ch->fb_r * c->ch_fdbk);
        if (on) {
            float pr = ch->phase + c->ch_spread * 0.5f, depth, dl, dr, wl, wr;
            if (pr >= 1.0f) pr -= 1.0f;
            if ((i & 15) == 0) {   /* slow LFO: every 16 samples */
                ch->mod_l = 0.5f + 0.5f * j_sin_turn(ch->phase);
                ch->mod_r = 0.5f + 0.5f * j_sin_turn(pr);
            }
            depth = c->ch_mod * 0.005f;   /* up to 5 ms sweep */
            dl = j_clampf((c->ch_delay + depth * ch->mod_l) * sr, 1.0f, max_d);
            dr = j_clampf((c->ch_delay + depth * ch->mod_r) * sr, 1.0f, max_d);
            wl = onepole_lp(&ch->lp_l, onepole_hp(&ch->hp_l, chorus_read(ch, ch->buf_l, dl)));
            wr = onepole_lp(&ch->lp_r, onepole_hp(&ch->hp_r, chorus_read(ch, ch->buf_r, dr)));
            ch->fb_l = wl;
            ch->fb_r = wr;
            L[i] = L[i] * (1.0f - 0.3f * c->ch_amt) + (wl * 0.8f + wr * 0.2f) * c->ch_amt;
            R[i] = R[i] * (1.0f - 0.3f * c->ch_amt) + (wr * 0.8f + wl * 0.2f) * c->ch_amt;
        } else {
            ch->fb_l = ch->fb_r = 0.0f;
        }
        if (++ch->w >= CHORUS_LEN) ch->w = 0;
        ch->phase += inc;
        if (ch->phase >= 1.0f) ch->phase -= 1.0f;
    }
}

/* ===================================================================== engine */
static float pv(const engine_t *e, int id) { return jp_map(id, e->norm[id]); }
static int pe(const engine_t *e, int id) { return jp_enum(id, e->norm[id]); }

static void eng_cook(engine_t *e)
{
    cooked_t *c = &e->c;
    float g;
    int i;
    c->o1_coarse = pv(e, O1_COARSE);
    c->o1_fine = pv(e, O1_FINE) * 0.01f;
    c->o1_sat = pv(e, O1_SAT);
    c->o1_mod = pv(e, O1_MOD);
    c->o1_wave = pe(e, O1_WAVE);
    c->o1_mode = pe(e, O1_MODE);
    c->o2_coarse = pv(e, O2_COARSE);
    c->o2_fine = pv(e, O2_FINE) * 0.01f;
    c->o2_sat = pv(e, O2_SAT);
    c->o2_decay_coef = e->norm[O2_DECAY] >= 0.995f ? 1.0f : dsp_time_coef(pv(e, O2_DECAY), e->sr);
    c->o2_wave = pe(e, O2_WAVE);
    c->o2_level = pv(e, O2_LEVEL);

    c->lfo_rate = pv(e, LFO_RATE);
    c->lfo_amt_base = pv(e, LFO_AMT);
    c->lfo_delay = pv(e, LFO_DELAY);
    g = pv(e, GLIDE);
    c->glide_coef = g < 0.0005f ? 0.0f : dsp_time_coef(g, e->sr);
    c->lfo_wave = pe(e, LFO_WAVE);
    c->lfo_dest = pe(e, LFO_DEST);
    c->lfo_cycle = 24.0f * LFO_SYNC_BEATS[pe(e, LFO_SYNC)];
    c->lfo_retrig = pe(e, LFO_RETRIG);
    c->sub_level = pv(e, SUB_LEVEL);
    c->sub_type = pe(e, SUB_TYPE);
    c->drive = pv(e, F_DRIVE);
    c->vel_filt = pv(e, VEL_FILT);
    {
        const int ids[3] = {CHD_2, CHD_3, CHD_4};
        int32_t sig;
        c->chord_on = pe(e, CHD_ON);
        c->chord_n = 0;
        for (i = 0; i < 3; ++i) {
            const int iv = pe(e, ids[i]);
            if (iv > 0) c->chord[c->chord_n++] = (int8_t)iv;
        }
        sig = c->chord_on ? 1 + c->chord[0] * 32 + c->chord[1] * 1024 + c->chord[2] * 32768 : 0;
        if (c->chord_n < 3) sig += c->chord_n;
        if (sig != e->last_chord) {   /* a new chord: let go of the old one's notes */
            for (i = 0; i < ENG_VOICES; ++i) voice_note_off(&e->voices[i]);
            e->stack_size = 0;
            e->last_chord = sig;
        }
    }

    c->cutoff_oct = j_log2f(pv(e, F_CUTOFF));
    c->reso = pv(e, F_RESO);
    c->env_amt = pv(e, F_ENVAMT) * (pe(e, F_INV) ? -1.0f : 1.0f);
    c->sep_oct = pv(e, F_SEP);
    c->f_type = pe(e, F_TYPE);
    c->kb_track = pv(e, F_KBTRK);

    c->a_a = pv(e, AE_A); c->a_d = pv(e, AE_D); c->a_s = pv(e, AE_S); c->a_r = pv(e, AE_R);
    c->perc = pe(e, AE_PERC) != 0;
    c->f_a = pv(e, FE_A); c->f_d = pv(e, FE_D); c->f_s = pv(e, FE_S); c->f_r = pv(e, FE_R);
    for (i = 0; i < ENG_VOICES; ++i) {
        adsr_set(&e->voices[i].amp, c->a_a, c->a_d, c->a_s, c->a_r, c->perc, e->sr);
        adsr_set(&e->voices[i].flt, c->f_a, c->f_d, c->f_s, c->f_r, 0, e->sr);
    }

    c->pd_amt = pv(e, PD_AMT); c->pd_delay = pv(e, PD_DELAY);
    c->pd_coef = dsp_time_coef(pv(e, PD_DECAY), e->sr); c->pd_rel = pv(e, PD_REL);
    c->pu_amt = pv(e, PU_AMT); c->pu_delay = pv(e, PU_DELAY);
    c->pu_coef = dsp_time_coef(pv(e, PU_DECAY), e->sr); c->pu_rel = pv(e, PU_REL);
    c->rel_coef = dsp_time_coef(c->perc ? c->a_d : c->a_r, e->sr);

    c->ch_amt = pv(e, CH_AMT); c->ch_delay = pv(e, CH_DELAY); c->ch_mod = pv(e, CH_MOD); c->ch_rate = pv(e, CH_RATE);
    c->ch_spread = pv(e, CH_SPREAD); c->ch_low = pv(e, CH_LOW); c->ch_high = pv(e, CH_HIGH);
    c->ch_fdbk = pv(e, CH_FDBK);

    c->bf_amt = pv(e, BF_AMT); c->bf_sat = pv(e, BF_SAT); c->bf_freq = pv(e, BF_FREQ);
    c->bf_width = pv(e, BF_SPREAD);
    onepole_hz(&e->bf_lp1, c->bf_freq, e->sr);
    e->bf_lp2.a = e->bf_lp1.a;

    c->m_dist = pv(e, M_DIST);
    c->m_low_gain = dsp_db_to_gain(pv(e, M_LOW));
    c->m_high_gain = dsp_db_to_gain(pv(e, M_HIGH));
    c->m_level = e->norm[M_LEVEL] < 0.005f ? 0.0f : dsp_db_to_gain(pv(e, M_LEVEL));
    c->m_ceil = dsp_db_to_gain(pv(e, M_CEIL));
    c->voice_mode = c->chord_on ? VM_POLY : pe(e, M_VOICE);   /* a chord needs the voices */
    c->bend_range = pv(e, M_BEND);
    c->uni_detune = pv(e, M_UNIDET);
    c->arp_on = pe(e, ARP_ON);
    c->arp_mode = pe(e, ARP_MODE);
    c->arp_rate = pe(e, ARP_RATE);
    c->arp_oct = (int)(pv(e, ARP_OCT) + 0.5f);
    c->arp_latch = pe(e, ARP_LATCH);
    c->arp_gate = pv(e, ARP_GATE);
    c->arp_tempo = pv(e, ARP_TEMPO);
    c->arp_swing = pv(e, ARP_SWING) - 0.5f;   /* 0 .. 0.25 */
    {
        static const float BEATS[DD_COUNT] = {0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 2.0f / 3.0f, 1.0f, 1.5f, 2.0f};
        static const float RT_LO[RT_COUNT] = {0.2f, 0.6f, 1.2f, 2.5f}, RT_HI[RT_COUNT] = {2.0f, 5.0f, 9.0f, 20.0f};
        fx_t *f = &e->fx;
        f->dly_type = pe(e, DLY_TYPE);
        f->dly_beats = BEATS[pe(e, DLY_TIME)];
        f->dly_fb = pv(e, DLY_FDBK);
        f->dly_mix = pv(e, DLY_MIX);
        f->dly_tone = pv(e, DLY_TONE);
        f->dly_wow = pv(e, DLY_WOW);
        f->rv_type = pe(e, RV_TYPE);
        f->rv_rt = RT_LO[f->rv_type] * j_exp2f(pv(e, RV_DECAY) * j_log2f(RT_HI[f->rv_type] / RT_LO[f->rv_type]));
        f->rv_damp = pv(e, RV_DAMP);
        f->rv_mix = pv(e, RV_MIX);
        f->rv_pre = pv(e, RV_PRE);
        f->rv_locut = pv(e, RV_LOCUT);
        f->bc_bits = pv(e, BC_BITS);
        f->bc_rate = pv(e, BC_RATE);
        f->bc_drive = pv(e, BC_DRIVE);
        f->bc_mix = pv(e, BC_MIX);
        f->gf_type = pe(e, GF_TYPE);
        f->gf_cut = pv(e, GF_CUTOFF);
        f->gf_reso = pv(e, GF_RESO);
        f->gf_mod = pv(e, GF_MOD);
        fx_cook(f);
    }

    if (c->voice_mode != e->last_voice_mode) {
        for (i = 0; i < ENG_VOICES; ++i) voice_kill(&e->voices[i]);
        e->stack_size = 0;
        e->last_voice_mode = c->voice_mode;
    }
    e->dirty = 0;
}

void eng_init(engine_t *e, float sr)
{
    int i;
    /* zero everything (the struct may live in uninitialised RAM) */
    {
        uint8_t *p = (uint8_t *)e;
        uint32_t k;
        for (k = 0; k < (uint32_t)sizeof(*e); ++k) p[k] = 0;
    }
    e->sr = sr;
    wt_init();
    for (i = 0; i < P_COUNT; ++i) e->norm[i] = JP[i].def;
    for (i = 0; i < ENG_VOICES; ++i) voice_init(&e->voices[i], sr, 0x1234567u + (uint32_t)i * 977u);
    e->rng.s = 0xBEEFu;
    onepole_hz(&e->eq_low_l, 150.0f, sr);
    e->eq_low_r.a = e->eq_low_l.a;
    onepole_hz(&e->eq_high_l, 5000.0f, sr);
    e->eq_high_r.a = e->eq_high_l.a;
    e->chorus.mod_l = e->chorus.mod_r = 0.5f;
    e->last_voice_mode = -1;
    e->arp_note = -1;
    e->arp.rng = 0x2097u;
    e->arp.last_rate = -1;
    fx_init(&e->fx, sr);
    e->dirty = 1;
    eng_cook(e);
    e->dirty = 1;
    eng_cook(e);
    e->level_smooth = e->c.m_level;
    e->lim_gain = 1.0f;
    e->lim_atk = 1.0f - j_expf(-1.0f / (0.0008f * sr));   /* 0.8 ms */
    e->lim_rel = 1.0f - j_expf(-1.0f / (0.150f * sr));    /* 150 ms */
}

int eng_post(engine_t *e, const eng_event_t *ev)
{
    const uint32_t w = e->q_w;
    volatile eng_event_t *slot;
    if (w - e->q_r >= ENG_QUEUE) return 0;
    slot = &e->q[w & (ENG_QUEUE - 1)];
    slot->type = ev->type;
    slot->a = ev->a;
    slot->b = ev->b;
    slot->f = ev->f;
    e->q_w = w + 1;
    return 1;
}

void eng_note_on(engine_t *e, int note, int vel)
{
    eng_event_t ev = {EV_NOTE_ON, (uint8_t)note, (uint8_t)vel, 0.0f};
    eng_post(e, &ev);
}
void eng_note_off(engine_t *e, int note)
{
    eng_event_t ev = {EV_NOTE_OFF, (uint8_t)note, 0, 0.0f};
    eng_post(e, &ev);
}
void eng_param(engine_t *e, int id, float norm)
{
    eng_event_t ev = {EV_PARAM, (uint8_t)id, 0, norm};
    eng_post(e, &ev);
}

static void voice_start(engine_t *e, int note, int vel)
{
    const float v = (float)vel / 127.0f;
    int i, j, count, legato;
    if (e->dirty) eng_cook(e);
    e->sustained[(note >> 5) & 3] &= ~(1u << (note & 31));
    if (e->c.voice_mode == VM_POLY) {
        voice_t *best = 0;
        for (i = 0; i < ENG_VOICES; ++i)
            if (e->voices[i].note == note && adsr_active(&e->voices[i].amp)) best = &e->voices[i];
        if (!best)
            for (i = 0; i < ENG_VOICES; ++i)
                if (!adsr_active(&e->voices[i].amp)) { best = &e->voices[i]; break; }
        if (!best) {   /* steal: the oldest released, then the oldest */
            for (i = 0; i < ENG_VOICES; ++i)
                if (!e->voices[i].gate && (!best || e->voices[i].age < best->age)) best = &e->voices[i];
            if (!best)
                for (i = 0; i < ENG_VOICES; ++i)
                    if (!best || e->voices[i].age < best->age) best = &e->voices[i];
        }
        best->age = ++e->age_counter;
        voice_note_on(best, note, v, 0, &e->c);
        return;
    }
    /* MONO / UNI: last-note priority */
    for (i = 0, j = 0; i < e->stack_size; ++i)
        if (e->stack[i] != note) e->stack[j++] = e->stack[i];
    e->stack_size = j;
    if (e->stack_size >= (int)sizeof(e->stack)) {
        for (i = 1; i < e->stack_size; ++i) e->stack[i - 1] = e->stack[i];
        --e->stack_size;
    }
    e->stack[e->stack_size++] = (int8_t)note;
    legato = e->stack_size > 1;
    count = e->c.voice_mode == VM_UNI ? ENG_VOICES : 1;
    for (i = 0; i < count; ++i) {
        e->voices[i].age = ++e->age_counter;
        voice_note_on(&e->voices[i], note, v, legato, &e->c);
    }
}

static void play_off(engine_t *e, int note);
static void voice_release(engine_t *e, int note);
static void do_note_off(engine_t *e, int note)
{
    if (e->sustain) {   /* held by the pedal until it lifts */
        e->sustained[(note >> 5) & 3] |= 1u << (note & 31);
        return;
    }
    play_off(e, note);
}

static void voice_release(engine_t *e, int note)
{
    int i, j, count, was_top;
    if (e->c.voice_mode == VM_POLY) {
        for (i = 0; i < ENG_VOICES; ++i)
            if (e->voices[i].note == note && e->voices[i].gate) voice_note_off(&e->voices[i]);
        return;
    }
    was_top = e->stack_size > 0 && e->stack[e->stack_size - 1] == note;
    for (i = 0, j = 0; i < e->stack_size; ++i)
        if (e->stack[i] != note) e->stack[j++] = e->stack[i];
    e->stack_size = j;
    count = e->c.voice_mode == VM_UNI ? ENG_VOICES : 1;
    if (e->stack_size == 0) {
        for (i = 0; i < count; ++i) voice_note_off(&e->voices[i]);
    } else if (was_top) {
        const int back = e->stack[e->stack_size - 1];
        for (i = 0; i < count; ++i) voice_note_on(&e->voices[i], back, 0.8f, 1, &e->c);
    }
}

/* note on / off as played: CHORD adds its notes above, RETRIG restarts the LFO */
static void do_note_on(engine_t *e, int note, int vel)
{
    int i;
    if (e->dirty) eng_cook(e);
    if (e->c.lfo_retrig) e->lfo_phase = 0.0f;
    voice_start(e, note, vel);
    if (e->c.chord_on)
        for (i = 0; i < e->c.chord_n; ++i)
            if (note + e->c.chord[i] < 128) voice_start(e, note + e->c.chord[i], vel);
}

static void play_off(engine_t *e, int note)
{
    int i;
    voice_release(e, note);
    if (e->c.chord_on)
        for (i = 0; i < e->c.chord_n; ++i)
            if (note + e->c.chord[i] < 128) voice_release(e, note + e->c.chord[i]);
}

/* ===================================================================== arpeggiator */
static void arp_release_all(engine_t *e)
{
    arp_t *a = &e->arp;
    int i;
    for (i = 0; i < a->n_sounding; ++i) play_off(e, a->sounding[i]);
    a->n_sounding = 0;
}

static void arp_remove(arp_t *a, int note)
{
    int i, j;
    for (i = 0, j = 0; i < a->n; ++i)
        if (a->held[i] != note) { a->held[j] = a->held[i]; a->vel[j] = a->vel[i]; ++j; }
    a->n = j;
}

/* ---- the clock ---- */
static const int ARP_TICKS[AR_COUNT] = {24, 12, 8, 6, 4, 3};
#define CLK_WRAP 6144   /* 64 bars of ticks: every step length divides it */

static int clock_ext(const engine_t *e) { return e->clk.ext_iv > 0.0f && e->clk.since < (uint32_t)(0.5f * e->sr); }
static float clock_tempo(const engine_t *e)
{
    return clock_ext(e) ? 60.0f / (24.0f * e->clk.ext_iv) : e->c.arp_tempo;
}

/* the grid position (ticks) of arp step k at the current rate, swing on the odd steps */
static float arp_b(const engine_t *e, int32_t k)
{
    const int r = e->c.arp_rate, st = ARP_TICKS[r];
    float b = (float)(k * st);
    if ((k & 1) && r != AR_8T && r != AR_16T) b += e->c.arp_swing * (float)st;
    return b;
}
static int32_t arp_first_k(const engine_t *e, float pos)   /* the first step at or after pos */
{
    const int st = ARP_TICKS[e->c.arp_rate];
    int32_t k = (int32_t)(pos / (float)st);
    if (k > 0) k--;
    while (arp_b(e, k) < pos - 0.25f) k++;
    return k;
}

static void arp_key_on(engine_t *e, int note, int vel)
{
    arp_t *a = &e->arp;
    if (a->keys_down == 0 && (e->c.arp_latch || e->sustain)) a->n = 0;   /* a new chord replaces the latched one */
    arp_remove(a, note);
    if (a->n >= ARP_MAX) { int i; for (i = 1; i < a->n; ++i) { a->held[i - 1] = a->held[i]; a->vel[i - 1] = a->vel[i]; } --a->n; }
    a->held[a->n] = (int8_t)note;
    a->vel[a->n] = (uint8_t)vel;
    a->n++;
    a->keys_down++;
    if (!a->running) {
        a->running = 1;
        a->step = 0;
        if (clock_ext(e)) a->next_k = arp_first_k(e, e->clk.pos);   /* on the beat grid */
        else { e->clk.pos = 0.0f; a->next_k = 0; }                     /* now */
        a->last_rate = e->c.arp_rate;
    }
}

static void arp_key_off(engine_t *e, int note)
{
    arp_t *a = &e->arp;
    if (a->keys_down > 0) a->keys_down--;
    if (e->c.arp_latch || e->sustain) return;
    arp_remove(a, note);
}

/* the step: picks the note(s), plays them */
static void arp_fire(engine_t *e)
{
    arp_t *a = &e->arp;
    int8_t sorted[ARP_MAX];
    int i, j, n = a->n, oct = e->c.arp_oct < 1 ? 1 : e->c.arp_oct, total, idx, vel = 100;
    arp_release_all(e);
    if (n == 0) { a->running = 0; return; }
    for (i = 0; i < n; ++i) sorted[i] = a->held[i];
    if (e->c.arp_mode != AM_ORDER)
        for (i = 1; i < n; ++i)
            for (j = i; j > 0 && sorted[j - 1] > sorted[j]; --j) { int8_t t = sorted[j]; sorted[j] = sorted[j - 1]; sorted[j - 1] = t; }
    total = n * oct;
    if (e->c.arp_mode == AM_CHORD) {
        const int shift = (a->step % oct) * 12;
        for (i = 0; i < n && a->n_sounding < ARP_MAX; ++i) {
            const int note = sorted[i] + shift;
            if (note > 127) continue;
            do_note_on(e, note, a->vel[i]);
            a->sounding[a->n_sounding++] = (int8_t)note;
        }
        e->arp_note = sorted[0] + shift;
    } else {
        switch (e->c.arp_mode) {
        case AM_DOWN: idx = total - 1 - a->step % total; break;
        case AM_UPDN: {
            const int period = total > 1 ? 2 * total - 2 : 1, p = a->step % period;
            idx = p < total ? p : period - p;
        } break;
        case AM_RANDOM:
            a->rng = a->rng * 1664525u + 1013904223u;
            idx = (int)((a->rng >> 16) % (uint32_t)total);
            break;
        default: idx = a->step % total; break;
        }
        {
            const int note = sorted[idx % n] + 12 * (idx / n);
            for (i = 0; i < n; ++i) if (a->held[i] == sorted[idx % n]) vel = a->vel[i];
            if (note <= 127) {
                do_note_on(e, note, vel);
                a->sounding[a->n_sounding++] = (int8_t)note;
                e->arp_note = note;
            }
        }
    }
    {
        const float len_ticks = arp_b(e, a->next_k + 1) - arp_b(e, a->next_k);
        a->to_off = (int32_t)(len_ticks / e->clk.tps * e->c.arp_gate);
        if (a->to_off < 8) a->to_off = 8;
    }
    a->next_k++;
    a->step++;
    e->arp_ticks++;
}

static void arp_switch(engine_t *e, int on)
{
    int i;
    arp_release_all(e);
    for (i = 0; i < ENG_VOICES; ++i) voice_note_off(&e->voices[i]);
    e->stack_size = 0;
    e->arp.n = e->arp.keys_down = 0;
    e->arp.running = 0;
    e->arp_note = -1;
    e->arp_was_on = on;
}

/* a MIDI clock tick, Start: the clock follows */
static void clock_tick(engine_t *e, float iv_given)
{
    clock_t_ *k = &e->clk;
    const int was = clock_ext(e);
    const float iv = iv_given > 0.0f ? iv_given : (float)(k->ctr - k->last_tick) / e->sr;
    k->last_tick = k->ctr;
    if (iv > 0.004f && iv < 0.125f) {   /* 20 .. 625 BPM */
        if (!was || k->ext_iv <= 0.0f) k->ext_iv = iv;
        else k->ext_iv += (iv - k->ext_iv) * (iv_given > 0.0f ? 0.2f : 0.06f);
    }
    k->since = 0;
    if (k->wait_first) {   /* the first tick after Start is the downbeat */
        k->wait_first = 0;
        k->ext_count = 0;
        k->pos = 0.0f;
        if (e->arp.running) { e->arp.step = 0; e->arp.next_k = 0; }
    } else if (!was) {
        k->ext_count = (int32_t)(k->pos + 0.5f);
    } else {
        float err;
        k->ext_count++;
        err = (float)k->ext_count - k->pos;
        if (err > 3.0f || err < -3.0f) {
            k->pos = (float)k->ext_count;
            if (e->arp.running) e->arp.next_k = arp_first_k(e, k->pos);
        } else {
            k->pos += err * 0.15f;   /* the tempo comes from the intervals; this keeps the phase */
        }
    }
}

static void handle(engine_t *e, const eng_event_t *ev)
{
    int i, k;
    switch (ev->type) {
    case EV_NOTE_ON:
        if (e->c.arp_on) arp_key_on(e, ev->a & 127, ev->b);
        else do_note_on(e, ev->a & 127, ev->b);
        break;
    case EV_NOTE_OFF:
        if (e->c.arp_on) arp_key_off(e, ev->a & 127);
        else do_note_off(e, ev->a & 127);
        break;
    case EV_PARAM:
        if (ev->a < P_COUNT) { e->norm[ev->a] = j_clampf(ev->f, 0.0f, 1.0f); e->dirty = 1; }
        break;
    case EV_BEND: e->bend = ev->f; break;
    case EV_MOD_WHEEL: e->mod_wheel = ev->f; break;
    case EV_SUSTAIN:
        e->sustain = ev->f > 0.5f;
        if (e->c.arp_on) {   /* the arp: HOLD latches; lifting it drops the notes no key holds */
            if (!e->sustain && !e->c.arp_latch && e->arp.keys_down == 0) e->arp.n = 0;
            break;
        }
        if (!e->sustain)   /* the pedal lifted: release what it held */
            for (k = 0; k < 4; ++k)
                for (i = 0; i < 32; ++i)
                    if (e->sustained[k] & (1u << i)) {
                        e->sustained[k] &= ~(1u << i);
                        do_note_off(e, k * 32 + i);
                    }
        break;
    case EV_CLOCK: clock_tick(e, ev->f); break;
    case EV_START: e->clk.wait_first = 1; break;
    case EV_CONTINUE: case EV_STOP: break;
    case EV_ALL_OFF:
        e->arp.n = e->arp.keys_down = e->arp.n_sounding = e->arp.running = 0;
        for (i = 0; i < ENG_VOICES; ++i) voice_kill(&e->voices[i]);
        e->stack_size = 0;
        e->sustained[0] = e->sustained[1] = e->sustained[2] = e->sustained[3] = 0;
        break;
    default: break;
    }
}

static void process_block(engine_t *e, float *L, float *R, int n)
{
    static const float spread[ENG_VOICES] = {-1.0f, -0.33f, 0.33f, 1.0f};
    cooked_t *c = &e->c;
    float lfo[ENG_MAX_BLOCK];
    float inc = c->lfo_rate / e->sr;
    float peak_l = e->meter_l * 0.97f, peak_r = e->meter_r * 0.97f, min_gain = 1.0f, gr, prev_gr, bend_st;
    const voice_t *last;
    int i;

    c->lfo_amt = j_clampf(c->lfo_amt_base + e->mod_wheel, 0.0f, 1.0f);
    if (c->lfo_cycle > 0.0f) {   /* SYNC: cycles of the clock; without RETRIG locked to its bars */
        inc = e->clk.tps / c->lfo_cycle;
        if (!c->lfo_retrig) {
            const float t = (e->clk.pos + (float)(e->clk_wraps * CLK_WRAP)) / c->lfo_cycle;
            const float ph = t - (float)(int32_t)t;
            if (ph < e->lfo_phase && e->lfo_phase - ph < 0.5f) e->lfo_phase = ph;   /* tiny backward step: hold */
            else if (ph < e->lfo_phase) { e->lfo_phase = ph; e->sh_value = rng_bipolar(&e->rng); }
            else e->lfo_phase = ph;
        }
    }
    for (i = 0; i < n; ++i) {
        e->lfo_phase += inc;
        if (e->lfo_phase >= 1.0f) {
            e->lfo_phase -= 1.0f;
            e->sh_value = rng_bipolar(&e->rng);
        }
        lfo[i] = c->lfo_wave == L_SH ? e->sh_value : dsp_lfo_wave(c->lfo_wave, e->lfo_phase);
        L[i] = R[i] = 0.0f;
    }

    bend_st = e->bend * c->bend_range;
    if (c->voice_mode == VM_UNI) {
        for (i = 0; i < ENG_VOICES; ++i)
            voice_process(&e->voices[i], c, lfo, bend_st, spread[i] * c->uni_detune * 0.35f, spread[i] * 0.8f, 0.45f,
                          L, R, n);
    } else if (c->voice_mode == VM_POLY) {
        for (i = 0; i < ENG_VOICES; ++i) voice_process(&e->voices[i], c, lfo, bend_st, 0.0f, 0.0f, 0.55f, L, R, n);
    } else {
        voice_process(&e->voices[0], c, lfo, bend_st, 0.0f, 0.0f, 0.9f, L, R, n);
    }

    fx_crush(&e->fx, L, R, n);
    chorus_process(&e->chorus, c, e->sr, L, R, n);
    fx_process(&e->fx, L, R, n, e->tempo_now);
    fx_outfilter(&e->fx, L, R, n);

    for (i = 0; i < n; ++i) {
        float l = L[i], r = R[i], low, hl, hr, low_out, m, s, yl, yr, pk, target;
        /* BASS FX: split the lows, boost + saturate them in mono, widen the highs */
        low = onepole_lp(&e->bf_lp2, onepole_lp(&e->bf_lp1, 0.5f * (l + r)));
        hl = l - low;
        hr = r - low;
        low_out = low;
        if (c->bf_amt > 0.0005f || c->bf_sat > 0.0005f)
            low_out = dsp_saturate(low * (1.0f + c->bf_amt * 1.5f), c->bf_sat) * (1.0f - 0.4f * c->bf_sat);
        m = 0.5f * (hl + hr);
        s = 0.5f * (hl - hr) * c->bf_width;
        l = low_out + m + s;
        r = low_out + m - s;

        /* MASTER: dist -> shelf EQ -> level -> DC block -> limiter -> soft clip */
        if (c->m_dist > 0.0005f) {
            const float makeup = 1.0f - 0.45f * c->m_dist;
            l = dsp_saturate(l * (1.0f + c->m_dist), c->m_dist) * makeup;
            r = dsp_saturate(r * (1.0f + c->m_dist), c->m_dist) * makeup;
        }
        l += (c->m_low_gain - 1.0f) * onepole_lp(&e->eq_low_l, l);
        r += (c->m_low_gain - 1.0f) * onepole_lp(&e->eq_low_r, r);
        l += (c->m_high_gain - 1.0f) * onepole_hp(&e->eq_high_l, l);
        r += (c->m_high_gain - 1.0f) * onepole_hp(&e->eq_high_r, r);
        e->level_smooth += (c->m_level - e->level_smooth) * 0.002f;
        l *= e->level_smooth;
        r *= e->level_smooth;
        yl = l - e->dcx_l + 0.995f * e->dc_l; e->dcx_l = l; e->dc_l = yl;
        yr = r - e->dcx_r + 0.995f * e->dc_r; e->dcx_r = r; e->dc_r = yr;
        /* stereo-linked peak limiter (0.8 ms / 150 ms), then a soft clipper at the same ceiling */
        pk = j_fabsf(yl) > j_fabsf(yr) ? j_fabsf(yl) : j_fabsf(yr);
        target = pk * e->lim_gain > c->m_ceil ? c->m_ceil / pk : 1.0f;
        e->lim_gain += (target - e->lim_gain) * (target < e->lim_gain ? e->lim_atk : e->lim_rel);
        if (e->lim_gain < min_gain) min_gain = e->lim_gain;
        L[i] = dsp_soft_clip(yl * e->lim_gain, c->m_ceil);
        R[i] = dsp_soft_clip(yr * e->lim_gain, c->m_ceil);
        if (j_fabsf(L[i]) > peak_l) peak_l = j_fabsf(L[i]);
        if (j_fabsf(R[i]) > peak_r) peak_r = j_fabsf(R[i]);
    }
    e->meter_l = peak_l;
    e->meter_r = peak_r;
    gr = -20.0f * j_log10f(min_gain);
    prev_gr = e->meter_gr;
    e->meter_gr = gr > prev_gr ? gr : prev_gr * 0.95f;
    last = &e->voices[0];
    for (i = 1; i < ENG_VOICES; ++i)
        if (e->voices[i].age > last->age) last = &e->voices[i];
    e->meter_amp = last->amp.level;
    e->meter_flt = last->flt.level;
}

void eng_process(engine_t *e, float *out_l, float *out_r, int n)
{
    int done = 0;
    while (e->q_r != e->q_w) {
        const uint32_t r = e->q_r;
        const volatile eng_event_t *slot = &e->q[r & (ENG_QUEUE - 1)];
        eng_event_t ev;
        ev.type = slot->type;
        ev.a = slot->a;
        ev.b = slot->b;
        ev.f = slot->f;
        e->q_r = r + 1;
        handle(e, &ev);
        if (e->dirty) eng_cook(e);
        if (e->c.arp_on != e->arp_was_on) arp_switch(e, e->c.arp_on);
        if (e->c.arp_on && !e->c.arp_latch && !e->sustain && ev.type == EV_PARAM && ev.a == ARP_LATCH)
            if (e->arp.keys_down == 0) e->arp.n = 0;   /* latch off: let go of the notes no key holds */
    }
    if (e->dirty) eng_cook(e);
    while (done < n) {
        arp_t *a = &e->arp;
        int32_t chunk = n - done;
        e->tempo_now = clock_tempo(e);
        e->clock_ext = clock_ext(e);
        e->clk.tps = e->tempo_now * (24.0f / 60.0f) / e->sr;
        if (chunk > ENG_MAX_BLOCK) chunk = ENG_MAX_BLOCK;
        if (e->c.arp_on) {
            if (a->running && e->c.arp_rate != a->last_rate) {   /* a new speed: back onto its grid */
                a->last_rate = e->c.arp_rate;
                a->next_k = arp_first_k(e, e->clk.pos);
            }
            if (a->n_sounding) {
                if (a->to_off <= 0) arp_release_all(e);
                else if (a->to_off < chunk) chunk = a->to_off;
            }
            if (a->running) {
                const float dt = (arp_b(e, a->next_k) - e->clk.pos) / e->clk.tps;
                if (dt <= 0.5f) { arp_fire(e); continue; }
                if (dt < (float)chunk) chunk = (int32_t)(dt + 0.999f);
            }
        }
        if (chunk < 1) chunk = 1;
        process_block(e, out_l + done, out_r + done, (int)chunk);
        e->clk.pos += (float)chunk * e->clk.tps;
        e->clk.ctr += (uint32_t)chunk;
        if (e->clk.since < 0x40000000u) e->clk.since += (uint32_t)chunk;
        a->to_off -= chunk;
        if (e->clk.pos >= (float)CLK_WRAP) {
            e->clk.pos -= (float)CLK_WRAP;
            e->clk.ext_count -= CLK_WRAP;
            e->clk_wraps = (e->clk_wraps + 1) % 9;
            a->next_k -= CLK_WRAP / ARP_TICKS[e->c.arp_rate];
        }
        done += (int)chunk;
    }
    e->blocks++;
}
