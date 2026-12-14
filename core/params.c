#include "params.h"
#include "jmath.h"
#include "wavetables.h"

/* <= 6 chars each (one OLED cell). Order = the wave ids in wavetables.h. APPEND ONLY. */
static const char *const WAVE_NAMES[] = {
    "SAW", "SQR", "TRI", "SIN", "PLS", "NOISE",            /* classic */
    "SSAW", "PWM", "SHNSE", "FMNSE",                        /* live specials */
    "OCTSAW", "HOLLOW", "ORGAN", "BELL", "VOX-A", "VOX-O",  /* tables: musical */
    "HALFSN", "SAWSQR", "STEP", "SPIKE", "TOOTH", "SYNC",
    "CZRES", "FOLD", "CHEBY", "BITS", "XOR", "GLITCH",      /* tables: diabolical */
    "DIABLO", "666", "GRIT", "MANGLE"};
typedef char wave_names_check[(sizeof(WAVE_NAMES) / sizeof(WAVE_NAMES[0]) == W_TOTAL) ? 1 : -1];
static const char *const LFO_WAVES[] = {"SIN", "TRI", "SAW", "SQR", "S+H"};
static const char *const LFO_DESTS[] = {"FILT", "PITCH", "AMP", "F+P", "ALL"};
static const char *const FILT_TYPES[] = {"LP", "HP", "BP", "NOTCH", "LP24", "VOWEL"};
static const char *const MOD_MODES[] = {"RING", "FM"};
static const char *const OFF_ON[] = {"OFF", "ON"};
static const char *const VOICE_MODES[] = {"MONO", "POLY", "UNI"};
static const char *const ARP_MODES[] = {"UP", "DOWN", "UP/DN", "ORDER", "RANDOM", "CHORD"};
static const char *const ARP_RATES[] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
static const char *const DLY_TYPES[] = {"STEREO", "PING", "DUB"};
static const char *const DLY_TIMES[] = {"1/16", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2"};
static const char *const RV_TYPES[] = {"ROOM", "PLATE", "HALL", "SPACE"};
static const char *const GF_TYPES[] = {"OFF", "LPF", "HPF", "BPF", "VOWEL"};
static const char *const LFO_SYNCS[] = {"FREE", "4 BAR", "2 BAR", "1 BAR", "1/2", "1/4", "1/4D", "1/4T", "1/8",
                                        "1/8D", "1/8T", "1/16", "1/16T", "1/32"};
const float LFO_SYNC_BEATS[LS_COUNT] = {0.0f, 16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 1.5f, 2.0f / 3.0f, 0.5f,
                                        0.75f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f};
static const char *const SUB_TYPES[] = {"SQR -1", "SIN -1", "SQR -2", "SIN -2"};
/* chord notes above the root: semitones and their interval names */
static const char *const CHD_NOTES[] = {"-", "+1 b2", "+2 2", "+3 m3", "+4 M3", "+5 4", "+6 b5", "+7 5", "+8 m6",
                                        "+9 6", "+10 m7", "+11 M7", "+12 OCT", "+13 b9", "+14 9", "+15 m10",
                                        "+16 M10", "+17 11", "+18 #11", "+19 12", "+20 m13", "+21 13", "+22 m14",
                                        "+23 M14", "+24 2OCT"};

#define E(n, names) MAP_ENUM, U_ENUM, n, 0.0f, 0.0f
/* clang-format off */
const jp_info_t JP[P_COUNT] = {
    /* label     map      unit    steps lo       hi        def      names */
    {"COARSE", MAP_LIN, U_SEMI, 49, -24.0f, 24.0f, 0.5f, 0},          /* O1_COARSE */
    {"FINE",   MAP_LIN, U_CENT, 0, -50.0f, 50.0f, 0.5f, 0},           /* O1_FINE */
    {"SAT",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* O1_SAT */
    {"RM/FM",  MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* O1_MOD */
    {"WAVE",   E(W_TOTAL, WAVE_NAMES), 0.0f, WAVE_NAMES},             /* O1_WAVE */
    {"MODE",   E(2, MOD_MODES), 0.0f, MOD_MODES},                     /* O1_MODE */

    {"COARSE", MAP_LIN, U_SEMI, 49, -24.0f, 24.0f, 0.5f, 0},          /* O2_COARSE */
    {"FINE",   MAP_LIN, U_CENT, 0, -50.0f, 50.0f, 0.57f, 0},          /* O2_FINE */
    {"SAT",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* O2_SAT */
    {"DECAY",  MAP_EXP, U_TIME, 0, 0.02f, 10.0f, 1.0f, 0},            /* O2_DECAY (max = HOLD) */
    {"WAVE",   E(W_TOTAL, WAVE_NAMES), 0.0f, WAVE_NAMES},             /* O2_WAVE */
    {"LEVEL",  MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.5f, 0},               /* O2_LEVEL */

    {"RATE",   MAP_EXP, U_HZ, 0, 0.05f, 30.0f, 0.685f, 0},            /* LFO_RATE */
    {"AMT",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* LFO_AMT */
    {"DELAY",  MAP_SQR, U_TIME, 0, 0.0f, 3.0f, 0.0f, 0},              /* LFO_DELAY */
    {"GLIDE",  MAP_SQR, U_TIME, 0, 0.0f, 1.0f, 0.0f, 0},              /* GLIDE */
    {"WAVE",   E(L_COUNT, LFO_WAVES), 0.0f, LFO_WAVES},               /* LFO_WAVE */
    {"DEST",   E(D_COUNT, LFO_DESTS), 0.0f, LFO_DESTS},                 /* LFO_DEST */

    {"CUTOFF", MAP_EXP, U_HZ, 0, 20.0f, 18000.0f, 0.8f, 0},           /* F_CUTOFF */
    {"RESO",   MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* F_RESO */
    {"ENVAMT", MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* F_ENVAMT */
    {"SEP",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* F_SEP (L/R cutoff split) */
    {"TYPE",   E(FT_COUNT, FILT_TYPES), 0.0f, FILT_TYPES},            /* F_TYPE */
    {"KBTRK",  MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* F_KBTRK */
    {"INVERT", E(2, OFF_ON), 0.0f, OFF_ON},                           /* F_INV */

    {"ATK",    MAP_EXP, U_TIME, 0, 0.001f, 10.0f, 0.0f, 0},           /* AE_A */
    {"DECAY",  MAP_EXP, U_TIME, 0, 0.001f, 10.0f, 0.619f, 0},         /* AE_D */
    {"SUS",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 1.0f, 0},               /* AE_S */
    {"REL",    MAP_EXP, U_TIME, 0, 0.001f, 10.0f, 0.544f, 0},         /* AE_R */
    {"PERC",   E(2, OFF_ON), 0.0f, OFF_ON},                           /* AE_PERC */

    {"ATK",    MAP_EXP, U_TIME, 0, 0.001f, 10.0f, 0.0f, 0},           /* FE_A */
    {"DECAY",  MAP_EXP, U_TIME, 0, 0.001f, 10.0f, 0.619f, 0},         /* FE_D */
    {"SUS",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* FE_S */
    {"REL",    MAP_EXP, U_TIME, 0, 0.001f, 10.0f, 0.544f, 0},         /* FE_R */

    {"AMT",    MAP_LIN, U_SEMI, 0, 0.0f, 48.0f, 0.0f, 0},             /* PD_AMT */
    {"DELAY",  MAP_SQR, U_TIME, 0, 0.0f, 1.0f, 0.0f, 0},              /* PD_DELAY */
    {"DECAY",  MAP_EXP, U_TIME, 0, 0.005f, 5.0f, 0.434f, 0},          /* PD_DECAY */
    {"REL",    MAP_LIN, U_SEMI, 0, 0.0f, 24.0f, 0.0f, 0},             /* PD_REL */

    {"AMT",    MAP_LIN, U_SEMI, 0, 0.0f, 48.0f, 0.0f, 0},             /* PU_AMT */
    {"DELAY",  MAP_SQR, U_TIME, 0, 0.0f, 1.0f, 0.0f, 0},              /* PU_DELAY */
    {"DECAY",  MAP_EXP, U_TIME, 0, 0.005f, 5.0f, 0.434f, 0},          /* PU_DECAY */
    {"REL",    MAP_LIN, U_SEMI, 0, 0.0f, 24.0f, 0.0f, 0},             /* PU_REL */

    {"AMT",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* CH_AMT */
    {"DELAY",  MAP_LIN, U_TIME, 0, 0.001f, 0.02f, 0.316f, 0},         /* CH_DELAY */
    {"MOD",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.4f, 0},               /* CH_MOD */
    {"RATE",   MAP_EXP, U_HZ, 0, 0.05f, 5.0f, 0.54f, 0},              /* CH_RATE */
    {"SPREAD", MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.5f, 0},               /* CH_SPREAD */
    {"LOW",    MAP_EXP, U_HZ, 0, 20.0f, 1000.0f, 0.515f, 0},          /* CH_LOW */
    {"HIGH",   MAP_EXP, U_HZ, 0, 1000.0f, 20000.0f, 0.694f, 0},       /* CH_HIGH */
    {"FEEDBK", MAP_LIN, U_PCT, 0, 0.0f, 0.9f, 0.0f, 0},               /* CH_FDBK */

    {"AMT",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* BF_AMT */
    {"SAT",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* BF_SAT */
    {"FREQ",   MAP_EXP, U_HZ, 0, 40.0f, 400.0f, 0.477f, 0},           /* BF_FREQ */
    {"SPREAD", MAP_LIN, U_PCT, 0, 0.0f, 2.0f, 0.5f, 0},               /* BF_SPREAD (stereo width) */

    {"DIST",   MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* M_DIST */
    {"LOW",    MAP_LIN, U_DB, 0, -12.0f, 12.0f, 0.5f, 0},             /* M_LOW */
    {"HIGH",   MAP_LIN, U_DB, 0, -12.0f, 12.0f, 0.5f, 0},             /* M_HIGH */
    {"LEVEL",  MAP_LIN, U_DB, 0, -40.0f, 6.0f, 0.8696f, 0},           /* M_LEVEL */
    {"VOICE",  E(VM_COUNT, VOICE_MODES), 0.0f, VOICE_MODES},          /* M_VOICE */
    {"BEND",   MAP_LIN, U_SEMI, 13, 0.0f, 12.0f, 0.1667f, 0},         /* M_BEND */
    {"UNIDET", MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.3f, 0},               /* M_UNIDET */
    {"CEIL",   MAP_LIN, U_DB, 0, -12.0f, 0.0f, 0.9167f, 0},           /* M_CEIL (-1 dBFS) */

    {"MODE",   E(AM_COUNT, ARP_MODES), 0.0f, ARP_MODES},              /* ARP_MODE */
    {"SPEED",  E(AR_COUNT, ARP_RATES), 0.6f, ARP_RATES},              /* ARP_RATE (default 1/16) */
    {"GATE",   MAP_LIN, U_PCT, 0, 0.05f, 1.0f, 0.4737f, 0},           /* ARP_GATE (50%) */
    {"OCTAVE", MAP_LIN, U_OCT, 4, 1.0f, 4.0f, 0.0f, 0},               /* ARP_OCT */
    {"TEMPO",  MAP_LIN, U_BPM, 141, 60.0f, 200.0f, 0.7857f, 0},       /* ARP_TEMPO (170) */
    {"SWING",  MAP_LIN, U_PCT, 0, 0.5f, 0.75f, 0.0f, 0},              /* ARP_SWING */
    {"LATCH",  E(2, OFF_ON), 0.0f, OFF_ON},                           /* ARP_LATCH */
    {"ARP",    E(2, OFF_ON), 0.0f, OFF_ON},                           /* ARP_ON */

    {"TYPE",   E(DT_COUNT, DLY_TYPES), 0.0f, DLY_TYPES},              /* DLY_TYPE */
    {"TIME",   E(DD_COUNT, DLY_TIMES), 0.4286f, DLY_TIMES},           /* DLY_TIME (1/8D) */
    {"FEEDBK", MAP_LIN, U_PCT, 0, 0.0f, 1.1f, 0.4f, 0},               /* DLY_FDBK (over 100%: it runs away) */
    {"MIX",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* DLY_MIX */
    {"TONE",   MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.6f, 0},               /* DLY_TONE */
    {"WOW",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* DLY_WOW (tape wobble) */

    {"TYPE",   E(RT_COUNT, RV_TYPES), 0.6667f, RV_TYPES},             /* RV_TYPE (HALL) */
    {"DECAY",  MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.5f, 0},               /* RV_DECAY */
    {"DAMP",   MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.4f, 0},               /* RV_DAMP */
    {"MIX",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* RV_MIX */
    {"PREDLY", MAP_LIN, U_TIME, 0, 0.0f, 0.1f, 0.1f, 0},              /* RV_PRE */
    {"LOCUT",  MAP_EXP, U_HZ, 0, 20.0f, 1000.0f, 0.5f, 0},            /* RV_LOCUT */

    {"BITS",   MAP_LIN, U_BITS, 15, 2.0f, 16.0f, 1.0f, 0},            /* BC_BITS */
    {"RATE",   MAP_EXP, U_HZ, 0, 1000.0f, 44100.0f, 1.0f, 0},         /* BC_RATE (the held sample rate) */
    {"DRIVE",  MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* BC_DRIVE */
    {"MIX",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* BC_MIX */

    {"TYPE",   E(GT_COUNT, GF_TYPES), 0.0f, GF_TYPES},                /* GF_TYPE (OFF) */
    {"CUTOFF", MAP_EXP, U_HZ, 0, 30.0f, 18000.0f, 0.75f, 0},          /* GF_CUTOFF */
    {"RESO",   MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.2f, 0},               /* GF_RESO */
    {"MOD",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* GF_MOD: LOW END / AIR / WIDTH / SHAPE */

    {"SYNC",   E(LS_COUNT, LFO_SYNCS), 0.0f, LFO_SYNCS},              /* LFO_SYNC (FREE: RATE in Hz) */
    {"RETRIG", E(2, OFF_ON), 0.0f, OFF_ON},                           /* LFO_RETRIG */
    {"SUB",    MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* SUB_LEVEL */
    {"SUBWAV", E(ST_COUNT, SUB_TYPES), 0.0f, SUB_TYPES},              /* SUB_TYPE */
    {"DRIVE",  MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* F_DRIVE (before the filter) */
    {"VELO",   MAP_LIN, U_PCT, 0, 0.0f, 1.0f, 0.0f, 0},               /* VEL_FILT (velocity opens the filter) */
    {"CHORD",  E(2, OFF_ON), 0.0f, OFF_ON},                           /* CHD_ON */
    {"NOTE 2", E(CHD_STEPS, CHD_NOTES), 0.0f, CHD_NOTES},             /* CHD_2 */
    {"NOTE 3", E(CHD_STEPS, CHD_NOTES), 0.0f, CHD_NOTES},             /* CHD_3 */
    {"NOTE 4", E(CHD_STEPS, CHD_NOTES), 0.0f, CHD_NOTES},             /* CHD_4 */
};
/* clang-format on */
#undef E

const jp_page_t JP_PAGES[JP_NUM_PAGES] = {
    {"OSC 1",     {O1_COARSE, O1_FINE, O1_SAT, O1_MOD},   {O1_WAVE, O1_MODE, SUB_LEVEL, SUB_TYPE}},
    {"OSC 2",     {O2_COARSE, O2_FINE, O2_SAT, O2_DECAY}, {O2_WAVE, O2_LEVEL, JP_NONE, JP_NONE}},
    {"LFO/GLIDE", {LFO_RATE, LFO_AMT, LFO_DELAY, GLIDE},  {LFO_WAVE, LFO_DEST, LFO_SYNC, LFO_RETRIG}},
    {"FILTER",    {F_CUTOFF, F_RESO, F_ENVAMT, F_SEP},    {F_TYPE, F_KBTRK, F_INV, F_DRIVE}},
    {"AMP ENV",   {AE_A, AE_D, AE_S, AE_R},               {AE_PERC, JP_NONE, JP_NONE, JP_NONE}},
    {"FILT ENV",  {FE_A, FE_D, FE_S, FE_R},               {VEL_FILT, JP_NONE, JP_NONE, JP_NONE}},
    {"PITCH DN",  {PD_AMT, PD_DELAY, PD_DECAY, PD_REL},   {JP_NONE, JP_NONE, JP_NONE, JP_NONE}},
    {"PITCH UP",  {PU_AMT, PU_DELAY, PU_DECAY, PU_REL},   {JP_NONE, JP_NONE, JP_NONE, JP_NONE}},
    {"CHORUS",    {CH_AMT, CH_DELAY, CH_MOD, CH_RATE},    {CH_SPREAD, CH_LOW, CH_HIGH, CH_FDBK}},
    {"BASS FX",   {BF_AMT, BF_SAT, BF_FREQ, BF_SPREAD},   {JP_NONE, JP_NONE, JP_NONE, JP_NONE}},
    {"MASTER",    {M_DIST, M_LOW, M_HIGH, M_LEVEL},       {M_VOICE, M_BEND, M_UNIDET, M_CEIL}},
    {"ARP",       {ARP_MODE, ARP_RATE, ARP_GATE, ARP_OCT}, {ARP_TEMPO, ARP_SWING, ARP_LATCH, ARP_ON}},
    {"DELAY",     {DLY_TYPE, DLY_TIME, DLY_FDBK, DLY_MIX}, {DLY_TONE, DLY_WOW, JP_NONE, JP_NONE}},
    {"REVERB",    {RV_TYPE, RV_DECAY, RV_DAMP, RV_MIX},   {RV_PRE, RV_LOCUT, JP_NONE, JP_NONE}},
    {"LO-FI",     {BC_BITS, BC_RATE, BC_DRIVE, BC_MIX},   {JP_NONE, JP_NONE, JP_NONE, JP_NONE}},
    {"OUT FILTER", {GF_TYPE, GF_CUTOFF, GF_RESO, GF_MOD}, {JP_NONE, JP_NONE, JP_NONE, JP_NONE}},
    {"CHORD",     {CHD_ON, CHD_2, CHD_3, CHD_4},          {JP_NONE, JP_NONE, JP_NONE, JP_NONE}},
};

static float clamp01(float x) { return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x); }

int jp_is_enum(int id) { return JP[id].map == MAP_ENUM; }

float jp_quantize(int id, float n)
{
    const jp_info_t *p = &JP[id];
    n = clamp01(n);
    if (p->steps > 1) {
        float s = (float)(p->steps - 1);
        n = j_floorf(n * s + 0.5f) / s;
    }
    return n;
}

int jp_enum(int id, float n)
{
    int c = JP[id].steps > 1 ? JP[id].steps : 2;
    int i = (int)j_floorf(clamp01(n) * (float)(c - 1) + 0.5f);
    return i < 0 ? 0 : (i >= c ? c - 1 : i);
}

float jp_map(int id, float n)
{
    const jp_info_t *p = &JP[id];
    n = jp_quantize(id, n);
    switch (p->map) {
    case MAP_LIN: return p->lo + (p->hi - p->lo) * n;
    case MAP_EXP: return p->lo * j_exp2f(n * j_log2f(p->hi / p->lo));
    case MAP_SQR: return p->lo + (p->hi - p->lo) * n * n;
    default: return (float)jp_enum(id, n);
    }
}

float jp_unmap(int id, float v)
{
    const jp_info_t *p = &JP[id];
    switch (p->map) {
    case MAP_LIN: return clamp01((v - p->lo) / (p->hi - p->lo));
    case MAP_EXP: return clamp01(j_log2f(v / p->lo) / j_log2f(p->hi / p->lo));
    case MAP_SQR: return clamp01(j_sqrtf((v - p->lo) / (p->hi - p->lo)));
    default: {
        int c = p->steps > 1 ? p->steps : 2;
        return clamp01(v / (float)(c - 1));
    }
    }
}

/* ---- tiny formatter (no printf) ---- */
static char *put_str(char *o, const char *s) { while (*s) *o++ = *s++; return o; }
static char *put_int(char *o, int v)
{
    char t[12];
    int n = 0;
    if (v < 0) { *o++ = '-'; v = -v; }
    do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) *o++ = t[--n];
    return o;
}
static char *put_fixed(char *o, float v, int dec, int plus)
{
    int scale = 1, i, iv, d;
    if (v < 0.0f) { *o++ = '-'; v = -v; }
    else if (plus) *o++ = '+';
    for (i = 0; i < dec; ++i) scale *= 10;
    iv = (int)(v * (float)scale + 0.5f);
    o = put_int(o, iv / scale);
    if (dec > 0) {
        *o++ = '.';
        for (d = scale / 10; d > 0; d /= 10) *o++ = (char)('0' + ((iv % scale) / d) % 10);
    }
    return o;
}

void jp_format(int id, float n, char *out)
{
    const jp_info_t *p = &JP[id];
    char *o = out;
    float v = jp_map(id, n);
    switch (p->unit) {
    case U_ENUM: o = put_str(o, p->names[jp_enum(id, n)]); break;
    case U_PCT: o = put_int(o, (int)j_floorf(v * 100.0f + 0.5f)); *o++ = '%'; break;
    case U_BIPCT: o = put_fixed(o, v * 100.0f, 0, 1); *o++ = '%'; break;
    case U_SEMI: {
        int s = (int)j_floorf(v + 0.5f);
        if (p->lo < 0.0f && s > 0) *o++ = '+';
        o = put_int(o, s);
        o = put_str(o, "ST");
    } break;
    case U_CENT: {
        int c = (int)j_floorf(v + 0.5f);
        if (c > 0) *o++ = '+';
        o = put_int(o, c);
        *o++ = 'C';
    } break;
    case U_HZ:
        if (v < 10.0f) { o = put_fixed(o, v, 2, 0); o = put_str(o, "HZ"); }
        else if (v < 1000.0f) { o = put_int(o, (int)(v + 0.5f)); o = put_str(o, "HZ"); }
        else { o = put_fixed(o, v / 1000.0f, v < 10000.0f ? 2 : 1, 0); *o++ = 'K'; }
        break;
    case U_TIME:
        if (id == O2_DECAY && n >= 0.995f) { o = put_str(o, "HOLD"); break; }
        if (v < 0.0005f) { o = put_str(o, "OFF"); break; }
        if (v < 1.0f) {
            if (v < 0.01f) o = put_fixed(o, v * 1000.0f, 1, 0);
            else o = put_int(o, (int)(v * 1000.0f + 0.5f));
            o = put_str(o, "MS");
        } else {
            o = put_fixed(o, v, v < 10.0f ? 2 : 1, 0);
            *o++ = 'S';
        }
        break;
    case U_DB:
        if (id == M_LEVEL && n < 0.005f) { o = put_str(o, "MUTE"); break; }
        o = put_fixed(o, v, 1, v > 0.04f);
        o = put_str(o, "DB");
        break;
    case U_OCT:
        if (id == ARP_OCT) { o = put_int(o, (int)(v + 0.5f)); o = put_str(o, " OCT"); break; }
        o = put_fixed(o, v, 2, 0); o = put_str(o, "OC"); break;
    case U_BPM: o = put_int(o, (int)(v + 0.5f)); o = put_str(o, " BPM"); break;
    case U_BITS: o = put_int(o, (int)(v + 0.5f)); o = put_str(o, " BIT"); break;
    }
    *o = 0;
}

/* CC map: undefined / general-purpose CCs first. Avoids 0/32 (bank), 1 (mod wheel, handled apart),
 * 7/10/11, 64-69 (pedals), 120-127 (mode messages). */
static const uint8_t CC_LIST[] = {
    3, 9, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
    70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90,
    102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119,
    52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
    35, 36, 37, 38, 39, 40, 41, 42,
    43, 44, 45, 46, 47, 48, 49, 50, 51, 91, 92,
    93, 94, 95, 12, 13, 2, 4, 5, 8, 33,   /* 255 = no CC */
};
typedef char cc_list_check[(sizeof(CC_LIST) == P_COUNT) ? 1 : -1];

int jp_cc_for(int id) { return (id >= 0 && id < P_COUNT && CC_LIST[id] != 255) ? CC_LIST[id] : -1; }
int jp_param_for_cc(int cc)
{
    int i;
    if (cc < 0 || cc > 127) return -1;
    for (i = 0; i < P_COUNT; ++i)
        if (CC_LIST[i] == cc) return i;
    return -1;
}
