/* DSP primitives: header-only, float-only, no allocation. */
#ifndef JNGL_DSP_H
#define JNGL_DSP_H
#include <stdint.h>
#include "jmath.h"
#include "wavetables.h"

static inline float dsp_mtof(float note) { return 440.0f * j_exp2f((note - 69.0f) * (1.0f / 12.0f)); }
static inline float dsp_db_to_gain(float db) { return j_exp2f(db * 0.16609640f); }   /* 10^(db/20) */

/* drive-normalized saturation: 0 = clean, 1 = heavy */
static inline float dsp_saturate(float x, float amount)
{
    float drive;
    if (amount <= 0.0001f) return x;
    drive = 1.0f + amount * 9.0f;
    return j_tanh_fast(x * drive) / j_tanh_fast(drive);
}

/* linear up to 80 % of ceil, then a tanh knee that never exceeds ceil */
static inline float dsp_soft_clip(float x, float ceil)
{
    const float knee = 0.8f * ceil, room = ceil - knee;
    const float a = j_fabsf(x);
    float y;
    if (a <= knee) return x;
    y = knee + room * j_tanh_fast((a - knee) / room);
    return x < 0.0f ? -y : y;
}

/* one-pole coefficient reaching ~99 % in `seconds` */
static inline float dsp_time_coef(float seconds, float sr)
{
    if (seconds <= 0.0f) return 0.0f;
    return j_expf(-4.6f / (seconds * sr));
}

typedef struct { uint32_t s; } rng_t;
static inline float rng_bipolar(rng_t *r)
{
    r->s = r->s * 1664525u + 1013904223u;
    return (float)(int32_t)r->s * (1.0f / 2147483648.0f);
}

static inline float dsp_poly_blep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
static inline float dsp_blep_saw(float t, float dt) { return 2.0f * t - 1.0f - dsp_poly_blep(t, dt); }
static inline float dsp_blep_pulse(float t, float dt, float pw)
{
    float y = t < pw ? 1.0f : -1.0f, t2;
    y += dsp_poly_blep(t, dt);
    t2 = t + (1.0f - pw);
    t2 -= j_floorf(t2);
    y -= dsp_poly_blep(t2, dt);
    return y - (2.0f * pw - 1.0f);   /* no DC */
}

/* naive waves for the LFO and the screen (phase t in [0, 1)) */
static inline float dsp_naive_wave(int wave, float t)
{
    switch (wave) {
    case 0: return 2.0f * t - 1.0f;
    case 1: return t < 0.5f ? 1.0f : -1.0f;
    case 2: return 1.0f - 4.0f * j_fabsf(t - 0.5f);
    case 3: return j_sin_turn(t);
    case 4: return t < 0.25f ? 1.0f : -1.0f;
    default: return 0.0f;
    }
}

/* the LFO's shapes, in LFO WAVE's order: SIN TRI SAW SQR (S+H is the engine's) */
static inline float dsp_lfo_wave(int lfo_wave, float t)
{
    static const int8_t MAP[4] = {3, 2, 0, 1};
    return lfo_wave >= 0 && lfo_wave < 4 ? dsp_naive_wave(MAP[lfo_wave], t) : 0.0f;
}

/* ---- oscillator: live waves + band-limited wavetables ---- */
typedef struct {
    float phase;
    rng_t rng;
    float ss[6];                 /* supersaw side phases */
    float pwm_phase, pwm_inc;
    float hold, noise_lp;
    int hold_seg;
    float last_dt;
    int mip;
} osc_t;

static inline void osc_init(osc_t *o, float sr, uint32_t seed)
{
    static const float ss0[6] = {0.13f, 0.37f, 0.61f, 0.29f, 0.83f, 0.51f};
    int i;
    o->phase = 0.0f;
    o->rng.s = seed;
    for (i = 0; i < 6; ++i) o->ss[i] = ss0[i];
    o->pwm_phase = 0.0f;
    o->pwm_inc = 0.7f / sr;
    o->hold = o->noise_lp = 0.0f;
    o->hold_seg = -1;
    o->last_dt = -1.0f;
    o->mip = 0;
}

/* dt = freq / sample rate; pm = phase modulation in turns (FM) */
static inline float osc_process(osc_t *o, int wave, float dt, float pm)
{
    float t, y;
    dt = j_clampf(dt, 0.0f, 0.45f);
    t = o->phase + pm;
    t -= j_floorf(t);
    switch (wave) {
    case W_SAW: y = dsp_blep_saw(t, dt); break;
    case W_SQR: y = dsp_blep_pulse(t, dt, 0.5f); break;
    case W_PLS: y = dsp_blep_pulse(t, dt, 0.25f); break;
    case W_TRI: y = 1.0f - 4.0f * j_fabsf(t - 0.5f); break;
    case W_SIN: y = j_sin_turn(t); break;
    case W_NOISE: y = rng_bipolar(&o->rng); break;
    case W_SSAW: {   /* 7 detuned saws (+/-10, 20, 35 cents), JP-8000 style */
        static const float ratio[6] = {0.9800f, 0.9885f, 0.9942f, 1.0058f, 1.0116f, 1.0204f};
        int i;
        y = 0.5f * dsp_blep_saw(t, dt);
        for (i = 0; i < 6; ++i) {
            const float d = dt * ratio[i];
            y += 0.28f * dsp_blep_saw(o->ss[i], d);
            o->ss[i] += d;
            if (o->ss[i] >= 1.0f) o->ss[i] -= 1.0f;
        }
        y *= 0.85f;
    } break;
    case W_PWM:   /* pulse width swept by its own slow LFO */
        o->pwm_phase += o->pwm_inc;
        if (o->pwm_phase >= 1.0f) o->pwm_phase -= 1.0f;
        y = dsp_blep_pulse(t, dt, 0.5f + 0.4f * j_sin_turn(o->pwm_phase));
        break;
    case W_SHNSE: {   /* sample & hold noise, 8 steps a cycle */
        const int seg = (int)(t * 8.0f);
        if (seg != o->hold_seg) { o->hold = rng_bipolar(&o->rng); o->hold_seg = seg; }
        y = o->hold;
    } break;
    case W_FMNSE:   /* sine phase-modulated by filtered noise */
        o->noise_lp += (rng_bipolar(&o->rng) - o->noise_lp) * 0.05f;
        y = j_sin_turn(t + o->noise_lp * 1.5f);
        break;
    default:
        if (dt != o->last_dt) { o->mip = wt_mip_for_dt(dt); o->last_dt = dt; }
        y = wt_read(wave - W_FIRST_TABLE, o->mip, t);
        break;
    }
    o->phase += dt;
    if (o->phase >= 1.0f) o->phase -= 1.0f;
    return y;
}

/* cheap, aliasing preview of any wave for the screen */
static inline float dsp_preview_wave(int wave, float t, rng_t *r)
{
    t -= j_floorf(t);
    switch (wave) {
    case W_NOISE: return rng_bipolar(r);
    case W_SSAW: {
        float a = t * 1.02f + 0.3f, b = t * 0.98f + 0.6f;
        return 0.5f * (2.0f * t - 1.0f) + 0.25f * (2.0f * (a - j_floorf(a)) - 1.0f) +
               0.25f * (2.0f * (b - j_floorf(b)) - 1.0f);
    }
    case W_PWM: return t < 0.3f ? 1.0f : -1.0f;
    case W_SHNSE: {
        uint32_t h = (uint32_t)(t * 8.0f) * 2654435761u;
        h ^= h >> 13;
        return (float)(h & 1023u) / 511.5f - 1.0f;
    }
    case W_FMNSE: return j_sin_turn(t + rng_bipolar(r) * 0.1f);
    default:
        if (wave < W_FIRST_TABLE) return dsp_naive_wave(wave, t);
        return wt_ready() ? wt_read(wave - W_FIRST_TABLE, 0, t) : 0.0f;
    }
}

/* ---- topology-preserving state variable filter (Zavalishin) ---- */
typedef struct { float ic1, ic2, k, a1, a2, a3; } svf_t;
static inline void svf_set(svf_t *f, float cutoff, float res, float sr)
{
    float g;
    cutoff = j_clampf(cutoff, 16.0f, sr * 0.45f);
    g = j_tanf(J_PI * cutoff / sr);
    f->k = 2.0f - 1.96f * j_clampf(res, 0.0f, 1.0f);
    f->a1 = 1.0f / (1.0f + g * (g + f->k));
    f->a2 = g * f->a1;
    f->a3 = g * f->a2;
}
/* type: 0 LP, 1 HP, 2 BP (unity peak), 3 notch */
static inline float svf_process(svf_t *f, float x, int type)
{
    const float v3 = x - f->ic2;
    const float v1 = f->a1 * f->ic1 + f->a2 * v3;
    const float v2 = f->ic2 + f->a2 * f->ic1 + f->a3 * v3;
    f->ic1 = 2.0f * v1 - f->ic1;
    f->ic2 = 2.0f * v2 - f->ic2;
    switch (type) {
    case 0: return v2;
    case 1: return x - f->k * v1 - v2;
    case 2: return f->k * v1;
    default: return x - f->k * v1;
    }
}

typedef struct { float z, a; } onepole_t;
static inline void onepole_hz(onepole_t *p, float hz, float sr) { p->a = j_expf(-J_TWO_PI * hz / sr); }
static inline float onepole_lp(onepole_t *p, float x) { p->z = x + (p->z - x) * p->a; return p->z; }
static inline float onepole_hp(onepole_t *p, float x) { return x - onepole_lp(p, x); }

/* ---- analog-style ADSR, exponential segments ---- */
enum { ADSR_IDLE, ADSR_ATTACK, ADSR_DECAY, ADSR_SUSTAIN, ADSR_RELEASE };
typedef struct {
    uint8_t stage, perc;
    float level, a_coef, d_coef, r_coef, sus;
} adsr_t;

static inline void adsr_set(adsr_t *e, float a, float d, float s, float r, int perc, float sr)
{
    e->a_coef = a <= 0.0005f ? 0.0f : j_expf(-1.466f / (a * sr));   /* aims at 1.3: reaches 1.0 in a */
    e->d_coef = dsp_time_coef(d, sr);
    e->r_coef = dsp_time_coef(perc ? d : r, sr);
    e->sus = perc ? 0.0f : s;
    e->perc = (uint8_t)(perc != 0);
}
static inline void adsr_gate(adsr_t *e, int on)
{
    if (on) e->stage = ADSR_ATTACK;
    else if (e->stage != ADSR_IDLE && !e->perc) e->stage = ADSR_RELEASE;
}
static inline void adsr_kill(adsr_t *e) { e->stage = ADSR_IDLE; e->level = 0.0f; }
static inline int adsr_active(const adsr_t *e) { return e->stage != ADSR_IDLE; }
static inline float adsr_process(adsr_t *e)
{
    switch (e->stage) {
    case ADSR_ATTACK:
        e->level = 1.3f + (e->level - 1.3f) * e->a_coef;
        if (e->level >= 1.0f) { e->level = 1.0f; e->stage = ADSR_DECAY; }
        break;
    case ADSR_DECAY:
        e->level = e->sus + (e->level - e->sus) * e->d_coef;
        if (e->perc && e->level < 0.0005f) { e->level = 0.0f; e->stage = ADSR_IDLE; }
        else if (!e->perc && j_fabsf(e->level - e->sus) < 0.0005f) { e->level = e->sus; e->stage = ADSR_SUSTAIN; }
        break;
    case ADSR_SUSTAIN: e->level = e->sus; break;
    case ADSR_RELEASE:
        e->level *= e->r_coef;
        if (e->level < 0.0002f) { e->level = 0.0f; e->stage = ADSR_IDLE; }
        break;
    default: break;
    }
    return e->level;
}

#endif
