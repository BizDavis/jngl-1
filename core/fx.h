/* JNGL-1 send-style effects after the chorus: tempo-synced delay (stereo, ping-pong, dub), reverb (room, plate,
 * hall, space) and a lo-fi crusher (before the chorus). Delay and reverb run at half the sample rate, in 16-bit
 * lines: dark, grainy, and small enough for the FM-1 (about 84 KB, JNGL_BIG). One instance. */
#ifndef JNGL_FX_H
#define JNGL_FX_H
#include <stdint.h>
#include "dsp.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FX_DLEN 16384       /* delay frames at sr/2: 743 ms at 44.1 kHz */
#define FX_PRE 2400         /* reverb predelay at sr/2: 109 ms */

typedef struct {
    /* settings, set by the engine's cook */
    int dly_type, rv_type;
    float dly_beats, dly_fb, dly_mix, dly_tone, dly_wow;
    float rv_rt, rv_damp, rv_mix, rv_pre, rv_locut;
    float bc_bits, bc_rate, bc_drive, bc_mix;
    /* delay state */
    int dw;
    float dt_cur, dt_target, wow_ph;
    onepole_t d_lp_l, d_lp_r, d_hp_l, d_hp_r;
    /* reverb state */
    int pw, lw[4], aw[4];
    float lp[4];
    float r_hp_z;
    float mod_ph;
    /* half-rate in / out */
    int ph;
    float in_l, in_r, ya_l, ya_r, yb_l, yb_r;
    /* the out filter */
    int gf_type, gf_last;
    float gf_cut, gf_reso, gf_mod;
    float gf_cs, gf_ms;      /* smoothed: log2 cutoff, modifier */
    svf_t gf_a[2], gf_b[2], gf_c[2];
    onepole_t gf_sh[2];
    int gf_tick;
    /* crusher */
    float bc_phase, bc_hold_l, bc_hold_r;
    float sr;
} fx_t;

void fx_init(fx_t *f, float sr);
void fx_cook(fx_t *f);                                   /* after the settings changed */
void fx_crush(fx_t *f, float *L, float *R, int n);       /* the lo-fi stage */
void fx_outfilter(fx_t *f, float *L, float *R, int n);   /* the OUT FILTER: LPF + low end, HPF + air, BPF + width,
                                                          * VOWEL + shape, on the whole output */
void fx_process(fx_t *f, float *L, float *R, int n, float tempo);   /* delay + reverb, in place */
float fx_delay_seconds(const fx_t *f, float tempo);

#ifdef __cplusplus
}
#endif
#endif
