/* JNGL-1 synth engine, platform-independent C.
 *
 * Threading (the same everywhere):
 *   - ONE producer (the UI / main loop) calls eng_post() with note and param events
 *   - the audio callback calls eng_process(), which drains the events first
 *   - meters flow back the other way as plain floats, written by the audio side */
#ifndef JNGL_ENGINE_H
#define JNGL_ENGINE_H
#include <stdint.h>
#include "dsp.h"
#include "params.h"
#include "fx.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { EV_NOTE_ON, EV_NOTE_OFF, EV_PARAM, EV_BEND, EV_MOD_WHEEL, EV_ALL_OFF, EV_SUSTAIN,
       EV_CLOCK, EV_START, EV_CONTINUE, EV_STOP };   /* EV_CLOCK: f = the interval since the last tick (s), 0 = measure it */
typedef struct {
    uint8_t type;
    uint8_t a;      /* note / param id */
    uint8_t b;      /* velocity */
    float f;        /* param value / bend -1..1 / mod wheel 0..1 / sustain 0 or 1 */
} eng_event_t;

#define ENG_QUEUE 256       /* power of two */
#define ENG_VOICES 4
#define ENG_MAX_BLOCK 64    /* processed in chunks of this */
#define CHORUS_LEN 1280     /* 29 ms at 44.1 kHz: the 20 ms delay + 5 ms sweep, 16-bit */

/* parameters in the units the DSP needs; recomputed when one changes, never per sample */
typedef struct {
    float o1_coarse, o1_fine, o1_sat, o1_mod;
    int o1_wave, o1_mode;
    float o2_coarse, o2_fine, o2_sat, o2_decay_coef, o2_level;
    int o2_wave;
    float lfo_rate, lfo_amt_base, lfo_amt, lfo_delay, glide_coef;
    int lfo_wave, lfo_dest;
    float lfo_cycle;            /* LFO SYNC: clock ticks a cycle, 0 = FREE (Hz) */
    int lfo_retrig;
    float sub_level, drive, vel_filt;
    int sub_type;
    int chord_on, chord_n;      /* chord memory: intervals above the played note */
    int8_t chord[3];
    float cutoff_oct, reso, env_amt, sep_oct, kb_track;
    int f_type;
    float a_a, a_d, a_s, a_r;
    int perc;
    float f_a, f_d, f_s, f_r;
    float pd_amt, pd_delay, pd_coef, pd_rel;
    float pu_amt, pu_delay, pu_coef, pu_rel;
    float rel_coef;
    float ch_amt, ch_delay, ch_mod, ch_rate, ch_spread, ch_low, ch_high, ch_fdbk;
    float bf_amt, bf_sat, bf_freq, bf_width;
    float m_dist, m_low_gain, m_high_gain, m_level, m_ceil;
    int voice_mode;
    float bend_range, uni_detune;
    int arp_on, arp_mode, arp_rate, arp_oct, arp_latch;
    float arp_gate, arp_tempo, arp_swing;
} cooked_t;

typedef struct {
    float sr;
    int note;
    uint32_t age;
    adsr_t amp, flt;
    osc_t osc1, osc2;
    svf_t svf_l, svf_r, svf2_l, svf2_r;   /* svf2: LP24's second stage, VOWEL's third formant */
    float cur_note, target_note, vel, velo;   /* velo: the raw velocity 0..1 */
    float sub_phase;
    int gate, fresh, cut_init;
    float o2_env, t, pd_level, pu_level, rel_dive, lfo_fade, cut_smooth;
} voice_t;

typedef struct {
    int16_t buf_l[CHORUS_LEN], buf_r[CHORUS_LEN];
    int w;
    float phase, fb_l, fb_r, mod_l, mod_r;
    onepole_t hp_l, hp_r, lp_l, lp_r;
} chorus_t;

#define ARP_MAX 16
typedef struct {
    int8_t held[ARP_MAX];       /* in the order played */
    uint8_t vel[ARP_MAX];
    int n, keys_down;
    int step, running;
    int32_t to_off;             /* samples until the gate closes */
    int8_t sounding[ARP_MAX];
    int n_sounding;
    uint32_t rng;
    int32_t next_k;             /* the grid step (of the clock, in this rate's steps) it plays next */
    int last_rate;
} arp_t;

/* the clock: 24 ticks a beat, the internal tempo or MIDI clock's */
typedef struct {
    float pos;                  /* ticks */
    float tps;                  /* ticks per sample */
    int32_t ext_count;
    int wait_first;
    uint32_t since;             /* samples since the last MIDI clock tick */
    uint32_t ctr, last_tick;
    float ext_iv;               /* seconds per tick, smoothed; 0 unknown */
} clock_t_;

typedef struct {
    float sr;
    /* event queue: written by the producer, read by the audio side */
    volatile eng_event_t q[ENG_QUEUE];   /* volatile: slot writes stay before the index write */
    volatile uint32_t q_w, q_r;
    float norm[P_COUNT];
    int dirty;
    cooked_t c;
    voice_t voices[ENG_VOICES];
    uint32_t age_counter;
    int8_t stack[16];
    int stack_size;
    float bend, mod_wheel;
    int sustain;
    uint32_t sustained[4];          /* notes released while the pedal is down (bitmask of 128) */
    float lfo_phase, sh_value;
    rng_t rng;
    chorus_t chorus;
    onepole_t bf_lp1, bf_lp2;
    onepole_t eq_low_l, eq_low_r, eq_high_l, eq_high_r;
    float dc_l, dc_r, dcx_l, dcx_r;
    float level_smooth;
    float lim_gain, lim_atk, lim_rel;
    int last_voice_mode;
    int32_t last_chord;             /* the chord the held notes were played with */
    int clk_wraps;                  /* CLK_WRAPs so far, mod 9: synced LFO cycles that do not divide it */
    arp_t arp;
    int arp_was_on;
    clock_t_ clk;
    fx_t fx;
    /* meters for the UI, written by the audio side */
    volatile float meter_l, meter_r, meter_amp, meter_flt, meter_gr;
    volatile uint32_t blocks;
    volatile uint32_t arp_ticks;    /* counts arp steps (the UI blinks on it) */
    volatile int arp_note;          /* the last arp note, -1 none */
    volatile float tempo_now;       /* the tempo in use */
    volatile int clock_ext;         /* 1: following MIDI clock */
} engine_t;

void eng_init(engine_t *e, float sample_rate);
int eng_post(engine_t *e, const eng_event_t *ev);        /* producer side; 0 if the queue is full */
void eng_process(engine_t *e, float *out_l, float *out_r, int n);   /* audio side */

/* producer helpers */
void eng_note_on(engine_t *e, int note, int vel);
void eng_note_off(engine_t *e, int note);
void eng_param(engine_t *e, int id, float norm);

#ifdef __cplusplus
}
#endif
#endif
