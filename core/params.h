/* JNGL-1 parameter table: the single source of truth for the engine's mapping,
 * the UI pages, the presets and the MIDI CC map.
 *
 * Every parameter is stored normalized 0..1. jp_map() turns that into physical
 * units (Hz, seconds, semitones). The engine and the UI both call it, so what the
 * screen shows is exactly what the DSP uses.
 *
 * APPEND ONLY: user presets store parameters by index and enum choices by index.
 * Add new parameters at the end of the enum and new choices at the end of a list. */
#ifndef JNGL_PARAMS_H
#define JNGL_PARAMS_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    /* OSC 1 */
    O1_COARSE, O1_FINE, O1_SAT, O1_MOD, O1_WAVE, O1_MODE,
    /* OSC 2 */
    O2_COARSE, O2_FINE, O2_SAT, O2_DECAY, O2_WAVE, O2_LEVEL,
    /* LFO / GLIDE */
    LFO_RATE, LFO_AMT, LFO_DELAY, GLIDE, LFO_WAVE, LFO_DEST,
    /* FILTER */
    F_CUTOFF, F_RESO, F_ENVAMT, F_SEP, F_TYPE, F_KBTRK, F_INV,
    /* AMP ENV */
    AE_A, AE_D, AE_S, AE_R, AE_PERC,
    /* FILTER ENV */
    FE_A, FE_D, FE_S, FE_R,
    /* PITCH DOWN / PITCH UP envelopes */
    PD_AMT, PD_DELAY, PD_DECAY, PD_REL,
    PU_AMT, PU_DELAY, PU_DECAY, PU_REL,
    /* CHORUS */
    CH_AMT, CH_DELAY, CH_MOD, CH_RATE, CH_SPREAD, CH_LOW, CH_HIGH, CH_FDBK,
    /* BASS FX */
    BF_AMT, BF_SAT, BF_FREQ, BF_SPREAD,
    /* MASTER */
    M_DIST, M_LOW, M_HIGH, M_LEVEL, M_VOICE, M_BEND, M_UNIDET,
    /* ---- APPEND ONLY below this line ---- */
    M_CEIL,
    /* ARP */
    ARP_MODE, ARP_RATE, ARP_GATE, ARP_OCT, ARP_TEMPO, ARP_SWING, ARP_LATCH, ARP_ON,
    /* DELAY / REVERB / LO-FI */
    DLY_TYPE, DLY_TIME, DLY_FDBK, DLY_MIX, DLY_TONE, DLY_WOW,
    RV_TYPE, RV_DECAY, RV_DAMP, RV_MIX, RV_PRE, RV_LOCUT,
    BC_BITS, BC_RATE, BC_DRIVE, BC_MIX,
    /* OUT FILTER: a filter on the whole output */
    GF_TYPE, GF_CUTOFF, GF_RESO, GF_MOD,
    /* LFO sync + retrigger, the sub oscillator, filter drive, velocity to the filter, chord memory */
    LFO_SYNC, LFO_RETRIG, SUB_LEVEL, SUB_TYPE, F_DRIVE, VEL_FILT, CHD_ON, CHD_2, CHD_3, CHD_4,
    P_COUNT
};

typedef enum { MAP_LIN, MAP_EXP, MAP_SQR, MAP_ENUM } jp_map_t;
typedef enum { U_PCT, U_BIPCT, U_SEMI, U_CENT, U_HZ, U_TIME, U_DB, U_ENUM, U_OCT, U_BPM, U_BITS } jp_unit_t;

typedef struct {
    const char *label;        /* <= 6 chars, uppercase (3x5 font) */
    uint8_t map;              /* jp_map_t */
    uint8_t unit;             /* jp_unit_t */
    uint8_t steps;            /* > 1: quantized to this many steps (ENUM: the choice count) */
    float lo, hi;             /* physical range (ENUM: unused) */
    float def;                /* default, normalized */
    const char *const *names; /* ENUM choice names */
} jp_info_t;

extern const jp_info_t JP[P_COUNT];

float jp_map(int id, float norm);        /* normalized -> physical (ENUM: the index as a float) */
float jp_unmap(int id, float phys);      /* physical -> normalized (presets are authored in real units) */
float jp_quantize(int id, float norm);
int jp_enum(int id, float norm);         /* the choice index for a normalized value */
int jp_is_enum(int id);
/* the value as the screen shows it, at most 8 chars + NUL; no printf (keeps firmware small) */
void jp_format(int id, float norm, char *out);

/* ---- pages: every Junglist panel had exactly 4 knobs ---- */
#define JP_NUM_PAGES 17
#define JP_NONE (-1)
typedef struct {
    const char *name;         /* 5x7 title */
    int8_t main[4];
    int8_t alt[4];
} jp_page_t;
extern const jp_page_t JP_PAGES[JP_NUM_PAGES];
enum { PG_OSC1, PG_OSC2, PG_LFO, PG_FILTER, PG_AMPENV, PG_FLTENV, PG_PITCHDN, PG_PITCHUP, PG_CHORUS, PG_BASSFX,
       PG_MASTER, PG_ARP, PG_DELAY, PG_REVERB, PG_LOFI, PG_OUTFLT, PG_CHORD };

/* ---- fixed MIDI CC map: the SP-404 or a DAW can automate anything ---- */
int jp_cc_for(int id);                   /* -1 if none */
int jp_param_for_cc(int cc);             /* -1 if none */

/* enum choice values (keep in sync with the name tables in params.c) */
enum { L_SIN, L_TRI, L_SAW, L_SQR, L_SH, L_COUNT };
enum { D_FILT, D_PITCH, D_AMP, D_BOTH, D_ALL, D_COUNT };   /* D_BOTH = filter + pitch */
enum { FT_LP, FT_HP, FT_BP, FT_NOTCH, FT_LP24, FT_VOWEL, FT_COUNT };
enum { MM_RING, MM_FM, MM_COUNT };
enum { VM_MONO, VM_POLY, VM_UNI, VM_COUNT };
enum { AM_UP, AM_DOWN, AM_UPDN, AM_ORDER, AM_RANDOM, AM_CHORD, AM_COUNT };
enum { AR_4, AR_8, AR_8T, AR_16, AR_16T, AR_32, AR_COUNT };
enum { DT_STEREO, DT_PINGPONG, DT_DUB, DT_COUNT };
enum { DD_16, DD_8T, DD_8, DD_8D, DD_4T, DD_4, DD_4D, DD_2, DD_COUNT };
enum { RT_ROOM, RT_PLATE, RT_HALL, RT_SPACE, RT_COUNT };
enum { GT_OFF, GT_LP, GT_HP, GT_BP, GT_VOWEL, GT_COUNT };
enum { LS_FREE, LS_4BAR, LS_2BAR, LS_1BAR, LS_2, LS_4, LS_4D, LS_4T, LS_8, LS_8D, LS_8T, LS_16, LS_16T, LS_32, LS_COUNT };
enum { ST_SQR1, ST_SIN1, ST_SQR2, ST_SIN2, ST_COUNT };   /* the sub: square or sine, one or two octaves down */
#define CHD_STEPS 25                                       /* a chord note: none, or 1 .. 24 semitones above */
extern const float LFO_SYNC_BEATS[LS_COUNT];               /* quarter notes a cycle (0: FREE) */

#ifdef __cplusplus
}
#endif
#endif
