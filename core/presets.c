#include "presets.h"
#include "presets_pack.h"
#include "wavetables.h"

typedef struct { int id; float value; } pset_t;   /* physical units, enums as their index */
typedef struct { const char *name; const pset_t *sets; int count; int cat; } factory_t;

#define PRESET(var, ...) static const pset_t var[] = {__VA_ARGS__};

PRESET(pInit, {O2_LEVEL, 0.0f})

/* ------------------------------------------------------------------ SUB / RAGGA BASS */
PRESET(p808,      {O1_WAVE, W_SIN}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 18000.0f}, {PD_AMT, 24.0f}, {PD_DECAY, 0.06f},
    {AE_D, 1.6f}, {AE_S, 0.0f}, {AE_R, 0.4f}, {BF_AMT, 0.5f}, {BF_SAT, 0.45f}, {GLIDE, 0.04f}, {M_VOICE, VM_MONO})
PRESET(pRagga,    {O1_WAVE, W_SIN}, {O2_WAVE, W_TRI}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.25f}, {F_CUTOFF, 2500.0f},
    {PD_AMT, 7.0f}, {PD_DECAY, 0.03f}, {AE_S, 1.0f}, {AE_R, 0.15f}, {GLIDE, 0.05f}, {BF_AMT, 0.3f}, {BF_SAT, 0.3f},
    {M_VOICE, VM_MONO})
PRESET(pSub,      {O1_WAVE, W_SIN}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 18000.0f}, {PD_AMT, 12.0f}, {PD_DECAY, 0.05f},
    {AE_D, 1.2f}, {AE_S, 0.0f}, {AE_R, 0.3f}, {BF_AMT, 0.4f}, {BF_SAT, 0.5f}, {GLIDE, 0.03f}, {M_VOICE, VM_MONO})
PRESET(pDeepSub,  {O1_WAVE, W_SIN}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 18000.0f}, {AE_A, 0.003f}, {AE_S, 1.0f},
    {AE_R, 0.12f}, {BF_AMT, 0.3f}, {BF_SAT, 0.15f}, {M_VOICE, VM_MONO})
PRESET(pDread,    {O1_WAVE, W_TRI}, {O2_WAVE, W_SIN}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.6f}, {F_CUTOFF, 900.0f},
    {PD_AMT, 5.0f}, {PD_DECAY, 0.04f}, {AE_S, 1.0f}, {AE_R, 0.1f}, {M_DIST, 0.2f}, {BF_AMT, 0.4f},
    {GLIDE, 0.03f}, {M_VOICE, VM_MONO})
PRESET(pSteppa,   {O1_WAVE, W_SIN}, {O1_SAT, 0.3f}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 18000.0f}, {PD_AMT, 12.0f},
    {PD_DECAY, 0.02f}, {AE_D, 0.8f}, {AE_S, 0.5f}, {AE_R, 0.15f}, {BF_AMT, 0.5f}, {BF_SAT, 0.3f}, {M_VOICE, VM_MONO})
PRESET(pDubPlate, {O1_WAVE, W_SIN}, {O1_SAT, 0.6f}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 6000.0f}, {PU_AMT, 2.0f},
    {PU_DECAY, 0.1f}, {AE_S, 1.0f}, {AE_R, 0.2f}, {M_DIST, 0.25f}, {BF_AMT, 0.6f}, {M_VOICE, VM_MONO})
PRESET(pGlideSub, {O1_WAVE, W_SIN}, {O2_WAVE, W_SIN}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.15f}, {F_CUTOFF, 18000.0f},
    {AE_S, 1.0f}, {AE_R, 0.1f}, {GLIDE, 0.15f}, {BF_AMT, 0.4f}, {M_VOICE, VM_MONO})
PRESET(pBoombox,  {O1_WAVE, W_SQR}, {O2_WAVE, W_SIN}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.7f}, {F_CUTOFF, 280.0f},
    {F_RESO, 0.3f}, {F_ENVAMT, 0.3f}, {FE_D, 0.15f}, {FE_S, 0.0f}, {AE_S, 1.0f}, {AE_R, 0.12f},
    {BF_AMT, 0.6f}, {BF_SAT, 0.5f}, {M_VOICE, VM_MONO})
PRESET(pWobble,   {O1_WAVE, W_SAW}, {O2_WAVE, W_SIN}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.8f}, {F_CUTOFF, 220.0f},
    {F_RESO, 0.45f}, {LFO_DEST, D_FILT}, {LFO_RATE, 3.0f}, {LFO_AMT, 0.45f}, {AE_S, 1.0f}, {AE_R, 0.1f},
    {BF_AMT, 0.4f}, {M_VOICE, VM_MONO})
PRESET(pHalfSine, {O1_WAVE, W_HALFSN}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 1200.0f}, {AE_S, 1.0f}, {AE_R, 0.12f},
    {GLIDE, 0.06f}, {BF_AMT, 0.3f}, {M_VOICE, VM_MONO}, {M_LEVEL, 6.0f})
PRESET(pDubPluck, {O1_WAVE, W_TRI}, {O2_WAVE, W_SIN}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.5f}, {F_CUTOFF, 500.0f},
    {F_ENVAMT, 0.5f}, {FE_D, 0.3f}, {FE_S, 0.0f}, {AE_D, 0.5f}, {AE_S, 0.2f}, {AE_R, 0.2f}, {M_VOICE, VM_MONO}, {M_LEVEL, 6.0f})

/* ------------------------------------------------------------------ REESE */
PRESET(pReese,    {O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_FINE, 18.0f}, {O2_LEVEL, 1.0f}, {F_CUTOFF, 600.0f},
    {F_RESO, 0.2f}, {LFO_DEST, D_FILT}, {LFO_RATE, 0.3f}, {LFO_AMT, 0.15f}, {AE_S, 1.0f}, {AE_R, 0.12f},
    {GLIDE, 0.04f}, {CH_AMT, 0.2f}, {CH_LOW, 300.0f}, {BF_AMT, 0.5f}, {BF_SAT, 0.3f}, {BF_FREQ, 100.0f},
    {M_DIST, 0.15f}, {M_LEVEL, -4.0f}, {M_VOICE, VM_MONO})
PRESET(pTechReese,{O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_FINE, 12.0f}, {O2_LEVEL, 1.0f}, {F_CUTOFF, 900.0f},
    {F_RESO, 0.35f}, {LFO_DEST, D_FILT}, {LFO_RATE, 0.2f}, {LFO_AMT, 0.2f}, {AE_S, 1.0f}, {AE_R, 0.1f},
    {BF_AMT, 0.5f}, {BF_SAT, 0.4f}, {M_DIST, 0.35f}, {M_LEVEL, -5.0f}, {M_VOICE, VM_MONO})
PRESET(pDarkReese,{O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_FINE, 25.0f}, {O2_LEVEL, 1.0f}, {F_CUTOFF, 350.0f},
    {F_RESO, 0.15f}, {AE_S, 1.0f}, {AE_R, 0.15f}, {CH_AMT, 0.3f}, {CH_LOW, 200.0f}, {BF_AMT, 0.6f},
    {BF_SAT, 0.3f}, {GLIDE, 0.05f}, {M_LEVEL, -3.0f}, {M_VOICE, VM_MONO})
PRESET(pGrowl,    {O1_WAVE, W_SAWSQR}, {O2_WAVE, W_FOLD}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.8f}, {O1_MODE, MM_FM},
    {O1_MOD, 0.3f}, {F_CUTOFF, 700.0f}, {F_RESO, 0.4f}, {LFO_DEST, D_FILT}, {LFO_RATE, 2.0f}, {LFO_AMT, 0.5f},
    {AE_S, 1.0f}, {AE_R, 0.1f}, {M_DIST, 0.4f}, {M_LEVEL, -5.0f}, {GLIDE, 0.04f}, {M_VOICE, VM_MONO})
PRESET(pReeseStab,{O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_FINE, 20.0f}, {O2_LEVEL, 1.0f}, {F_CUTOFF, 400.0f},
    {F_RESO, 0.3f}, {F_ENVAMT, 0.4f}, {FE_D, 0.25f}, {FE_S, 0.0f}, {AE_D, 0.4f}, {AE_PERC, 1.0f},
    {BF_AMT, 0.5f}, {M_DIST, 0.2f}, {M_VOICE, VM_MONO})
PRESET(pPwmReese, {O1_WAVE, W_PWM}, {O2_WAVE, W_SAW}, {O2_FINE, 14.0f}, {O2_LEVEL, 0.9f}, {F_CUTOFF, 800.0f},
    {F_RESO, 0.25f}, {F_SEP, 0.4f}, {AE_S, 1.0f}, {AE_R, 0.1f}, {BF_AMT, 0.4f}, {BF_SPREAD, 1.4f},
    {M_DIST, 0.2f}, {M_LEVEL, -4.0f}, {M_VOICE, VM_MONO})
PRESET(pNeuro,    {O1_WAVE, W_GRIT}, {O2_WAVE, W_SAW}, {O2_FINE, 10.0f}, {O2_LEVEL, 0.8f}, {F_CUTOFF, 1200.0f},
    {F_TYPE, FT_BP}, {F_RESO, 0.5f}, {LFO_DEST, D_FILT}, {LFO_WAVE, L_TRI}, {LFO_RATE, 1.0f}, {LFO_AMT, 0.35f},
    {AE_S, 1.0f}, {AE_R, 0.1f}, {M_DIST, 0.45f}, {BF_AMT, 0.7f}, {M_LEVEL, -5.0f}, {M_VOICE, VM_MONO})

/* ------------------------------------------------------------------ HOOVER */
PRESET(pHoover,   {O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.8f}, {PU_AMT, 5.0f},
    {PU_DECAY, 0.15f}, {PD_REL, 12.0f}, {F_CUTOFF, 5000.0f}, {F_RESO, 0.1f}, {AE_A, 0.01f}, {AE_S, 1.0f},
    {AE_R, 0.35f}, {GLIDE, 0.08f}, {CH_AMT, 0.6f}, {CH_MOD, 0.7f}, {CH_RATE, 0.8f}, {M_VOICE, VM_UNI},
    {M_UNIDET, 0.6f},
    {RV_TYPE, RT_HALL}, {RV_DECAY, 0.4f}, {RV_MIX, 0.15f})
PRESET(pMentasm,  {O1_WAVE, W_SSAW}, {O2_WAVE, W_PWM}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.7f}, {PU_AMT, 12.0f},
    {PU_DECAY, 0.25f}, {PD_REL, 24.0f}, {F_CUTOFF, 4000.0f}, {AE_A, 0.02f}, {AE_S, 1.0f}, {AE_R, 0.5f},
    {GLIDE, 0.1f}, {CH_AMT, 0.8f}, {CH_MOD, 0.8f}, {CH_RATE, 0.6f}, {M_DIST, 0.2f}, {M_VOICE, VM_UNI},
    {M_UNIDET, 0.8f}, {M_LEVEL, -4.0f},
    {RV_TYPE, RT_HALL}, {RV_DECAY, 0.4f}, {RV_MIX, 0.15f})
PRESET(pDominator,{O1_WAVE, W_PWM}, {O2_WAVE, W_SAW}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.9f}, {PU_AMT, 7.0f},
    {PU_DECAY, 0.2f}, {PD_REL, 12.0f}, {F_CUTOFF, 6000.0f}, {AE_A, 0.01f}, {AE_S, 1.0f}, {AE_R, 0.4f},
    {GLIDE, 0.12f}, {CH_AMT, 0.7f}, {CH_MOD, 0.9f}, {CH_RATE, 1.0f}, {CH_FDBK, 0.3f}, {M_VOICE, VM_UNI},
    {M_UNIDET, 0.7f}, {M_LEVEL, -4.0f})
PRESET(pHooverMono,{O1_WAVE, W_SAW}, {O2_WAVE, W_PWM}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.8f}, {PU_AMT, 4.0f},
    {PU_DECAY, 0.12f}, {F_CUTOFF, 4500.0f}, {AE_S, 1.0f}, {AE_R, 0.3f}, {GLIDE, 0.15f}, {CH_AMT, 0.7f},
    {CH_MOD, 0.7f}, {M_VOICE, VM_MONO})
PRESET(pBladeHoov,{O1_WAVE, W_SSAW}, {O2_WAVE, W_SAW}, {O2_FINE, 15.0f}, {O2_LEVEL, 0.8f}, {PU_AMT, 3.0f},
    {PU_DECAY, 0.1f}, {F_CUTOFF, 7000.0f}, {AE_A, 0.005f}, {AE_S, 1.0f}, {AE_R, 0.3f}, {CH_AMT, 0.6f},
    {M_DIST, 0.2f}, {M_VOICE, VM_POLY})
PRESET(pScreamer, {O1_WAVE, W_SAW}, {O2_WAVE, W_SQR}, {O2_COARSE, 7.0f}, {O2_LEVEL, 0.6f}, {PU_AMT, 24.0f},
    {PU_DECAY, 0.4f}, {PD_REL, 24.0f}, {F_CUTOFF, 3000.0f}, {F_RESO, 0.4f}, {AE_S, 1.0f}, {AE_R, 0.6f},
    {CH_AMT, 0.6f}, {M_DIST, 0.35f}, {M_VOICE, VM_UNI}, {M_UNIDET, 0.5f}, {M_LEVEL, -5.0f})

/* ------------------------------------------------------------------ STAB */
PRESET(pStab,     {O1_WAVE, W_SQR}, {O2_WAVE, W_SAW}, {O2_COARSE, 7.0f}, {O2_LEVEL, 0.7f}, {F_CUTOFF, 400.0f},
    {F_RESO, 0.55f}, {F_ENVAMT, 0.6f}, {FE_D, 0.18f}, {FE_S, 0.0f}, {AE_D, 0.25f}, {AE_PERC, 1.0f},
    {CH_AMT, 0.3f}, {M_VOICE, VM_POLY})
PRESET(pOrganStab,{O1_WAVE, W_ORGAN}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 6000.0f}, {AE_D, 0.35f}, {AE_PERC, 1.0f},
    {CH_AMT, 0.5f}, {CH_MOD, 0.6f}, {M_VOICE, VM_POLY}, {M_LEVEL, 6.0f})
PRESET(pMinorStab,{O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_COARSE, 3.0f}, {O2_LEVEL, 0.8f}, {F_CUTOFF, 600.0f},
    {F_RESO, 0.3f}, {F_ENVAMT, 0.55f}, {FE_D, 0.2f}, {FE_S, 0.0f}, {AE_D, 0.3f}, {AE_PERC, 1.0f},
    {CH_AMT, 0.5f}, {M_VOICE, VM_POLY})
PRESET(pHardcore, {O1_WAVE, W_SQR}, {O2_WAVE, W_SQR}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.6f}, {F_CUTOFF, 900.0f},
    {F_RESO, 0.5f}, {F_ENVAMT, 0.5f}, {FE_D, 0.12f}, {FE_S, 0.0f}, {AE_D, 0.2f}, {AE_PERC, 1.0f},
    {M_DIST, 0.3f}, {M_VOICE, VM_POLY})
PRESET(pDubChord, {O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_COARSE, 7.0f}, {O2_LEVEL, 0.8f}, {F_CUTOFF, 900.0f},
    {F_TYPE, FT_BP}, {F_RESO, 0.3f}, {F_ENVAMT, 0.3f}, {FE_D, 0.25f}, {FE_S, 0.0f}, {AE_D, 0.4f},
    {AE_PERC, 1.0f}, {CH_AMT, 0.5f}, {CH_FDBK, 0.5f}, {CH_DELAY, 0.015f}, {M_VOICE, VM_POLY},
    {DLY_TYPE, DT_DUB}, {DLY_TIME, DD_8D}, {DLY_FDBK, 0.55f}, {DLY_MIX, 0.35f})
PRESET(pCzStab,   {O1_WAVE, W_CZRES}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 5000.0f}, {AE_D, 0.3f}, {AE_PERC, 1.0f},
    {CH_AMT, 0.3f}, {M_VOICE, VM_POLY}, {M_LEVEL, 6.0f})
PRESET(pTechHit,  {O1_WAVE, W_BITS}, {O2_WAVE, W_SQR}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.6f}, {F_CUTOFF, 2000.0f},
    {F_RESO, 0.4f}, {F_ENVAMT, 0.4f}, {FE_D, 0.1f}, {FE_S, 0.0f}, {AE_D, 0.25f}, {AE_PERC, 1.0f},
    {M_DIST, 0.4f}, {M_VOICE, VM_POLY})
PRESET(pPianoStab,{O1_WAVE, W_SAWSQR}, {O2_WAVE, W_TRI}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.5f}, {F_CUTOFF, 1800.0f},
    {F_ENVAMT, 0.4f}, {FE_D, 0.3f}, {FE_S, 0.1f}, {AE_D, 0.8f}, {AE_PERC, 1.0f}, {CH_AMT, 0.3f}, {M_VOICE, VM_POLY})

/* ------------------------------------------------------------------ LEAD */
PRESET(pPluck,    {O1_WAVE, W_SAW}, {O2_WAVE, W_SQR}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.4f}, {O2_DECAY, 0.3f},
    {F_CUTOFF, 1200.0f}, {F_RESO, 0.35f}, {F_ENVAMT, 0.5f}, {FE_A, 0.001f}, {FE_D, 0.25f}, {FE_S, 0.0f},
    {FE_R, 0.2f}, {AE_D, 0.6f}, {AE_S, 0.3f}, {AE_R, 0.3f}, {LFO_DEST, D_PITCH}, {LFO_RATE, 5.0f},
    {LFO_AMT, 0.15f}, {LFO_DELAY, 0.4f}, {CH_AMT, 0.35f}, {M_VOICE, VM_POLY}, {M_LEVEL, 4.0f})
PRESET(pAcid,     {O1_WAVE, W_SAW}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 300.0f}, {F_RESO, 0.8f}, {F_ENVAMT, 0.7f},
    {FE_D, 0.2f}, {FE_S, 0.0f}, {AE_S, 1.0f}, {AE_R, 0.05f}, {GLIDE, 0.06f}, {M_DIST, 0.3f}, {M_LEVEL, -4.0f},
    {M_VOICE, VM_MONO})
PRESET(pSquelch,  {O1_WAVE, W_SQR}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 250.0f}, {F_RESO, 0.9f}, {F_ENVAMT, 0.8f},
    {FE_D, 0.15f}, {FE_S, 0.0f}, {AE_S, 1.0f}, {AE_R, 0.05f}, {GLIDE, 0.08f}, {M_DIST, 0.35f},
    {M_LEVEL, -5.0f}, {M_VOICE, VM_MONO})
PRESET(pVoxLead,  {O1_WAVE, W_VOXA}, {O2_WAVE, W_VOXO}, {O2_FINE, 8.0f}, {O2_LEVEL, 0.8f}, {F_CUTOFF, 5000.0f},
    {LFO_DEST, D_PITCH}, {LFO_RATE, 5.5f}, {LFO_AMT, 0.12f}, {LFO_DELAY, 0.5f}, {AE_A, 0.02f}, {AE_S, 1.0f},
    {AE_R, 0.4f}, {CH_AMT, 0.4f}, {M_VOICE, VM_POLY},
    {RV_TYPE, RT_PLATE}, {RV_DECAY, 0.4f}, {RV_MIX, 0.2f})
PRESET(pSyncLead, {O1_WAVE, W_SYNC}, {O2_WAVE, W_SAW}, {O2_FINE, 6.0f}, {O2_LEVEL, 0.5f}, {F_CUTOFF, 6000.0f},
    {PD_AMT, 3.0f}, {PD_DECAY, 0.05f}, {AE_S, 1.0f}, {AE_R, 0.2f}, {GLIDE, 0.05f}, {CH_AMT, 0.3f},
    {M_VOICE, VM_MONO})
PRESET(pSineLead, {O1_WAVE, W_SIN}, {O2_WAVE, W_SIN}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.3f}, {F_CUTOFF, 18000.0f},
    {LFO_DEST, D_PITCH}, {LFO_RATE, 5.0f}, {LFO_AMT, 0.15f}, {LFO_DELAY, 0.3f}, {AE_A, 0.01f}, {AE_S, 1.0f},
    {AE_R, 0.3f}, {GLIDE, 0.06f}, {CH_AMT, 0.3f}, {M_VOICE, VM_MONO})
PRESET(pSuper,    {O1_WAVE, W_SSAW}, {O2_WAVE, W_SSAW}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.6f}, {F_CUTOFF, 3000.0f},
    {F_RESO, 0.2f}, {AE_A, 0.01f}, {AE_S, 1.0f}, {AE_R, 0.3f}, {CH_AMT, 0.4f}, {M_VOICE, VM_POLY})
PRESET(pSawLead,  {O1_WAVE, W_SSAW}, {O2_WAVE, W_SAW}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.3f}, {F_CUTOFF, 4000.0f},
    {F_RESO, 0.2f}, {AE_S, 1.0f}, {AE_R, 0.2f}, {GLIDE, 0.07f}, {CH_AMT, 0.4f}, {M_DIST, 0.15f}, {M_VOICE, VM_MONO})

/* ------------------------------------------------------------------ PAD */
PRESET(pLushPad,  {O1_WAVE, W_SSAW}, {O2_WAVE, W_SAW}, {O2_FINE, 9.0f}, {O2_LEVEL, 0.7f}, {F_CUTOFF, 2500.0f},
    {F_RESO, 0.1f}, {F_ENVAMT, 0.2f}, {FE_A, 1.5f}, {FE_D, 2.0f}, {FE_S, 0.4f}, {AE_A, 1.2f}, {AE_S, 1.0f},
    {AE_R, 2.5f}, {CH_AMT, 0.7f}, {CH_MOD, 0.6f}, {M_VOICE, VM_POLY},
    {RV_TYPE, RT_HALL}, {RV_DECAY, 0.55f}, {RV_MIX, 0.35f})
PRESET(pAtmos,    {O1_WAVE, W_HOLLOW}, {O2_WAVE, W_SIN}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.4f}, {F_CUTOFF, 1800.0f},
    {LFO_DEST, D_FILT}, {LFO_RATE, 0.15f}, {LFO_AMT, 0.2f}, {AE_A, 2.5f}, {AE_S, 1.0f}, {AE_R, 4.0f},
    {CH_AMT, 0.8f}, {CH_FDBK, 0.3f}, {M_VOICE, VM_POLY}, {M_LEVEL, 4.0f},
    {RV_TYPE, RT_SPACE}, {RV_DECAY, 0.5f}, {RV_MIX, 0.45f})
PRESET(pStrings,  {O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_FINE, 8.0f}, {O2_LEVEL, 0.9f}, {F_CUTOFF, 4000.0f},
    {AE_A, 0.8f}, {AE_S, 1.0f}, {AE_R, 1.5f}, {CH_AMT, 0.9f}, {CH_MOD, 0.8f}, {CH_RATE, 0.5f}, {M_VOICE, VM_POLY},
    {RV_TYPE, RT_PLATE}, {RV_DECAY, 0.5f}, {RV_MIX, 0.25f})
PRESET(pIntell,   {O1_WAVE, W_TRI}, {O2_WAVE, W_SAW}, {O2_FINE, 7.0f}, {O2_LEVEL, 0.5f}, {F_CUTOFF, 1500.0f},
    {AE_A, 1.0f}, {AE_S, 1.0f}, {AE_R, 3.0f}, {LFO_DEST, D_PITCH}, {LFO_RATE, 4.0f}, {LFO_AMT, 0.07f},
    {CH_AMT, 0.6f}, {CH_FDBK, 0.2f}, {M_VOICE, VM_POLY},
    {RV_TYPE, RT_HALL}, {RV_DECAY, 0.5f}, {RV_MIX, 0.3f}, {DLY_TYPE, DT_STEREO}, {DLY_TIME, DD_4D}, {DLY_FDBK, 0.35f}, {DLY_MIX, 0.2f})
PRESET(pSpacePad, {O1_WAVE, W_BELL}, {O2_WAVE, W_HOLLOW}, {O2_FINE, 5.0f}, {O2_LEVEL, 0.7f}, {F_CUTOFF, 3000.0f},
    {AE_A, 1.5f}, {AE_S, 1.0f}, {AE_R, 3.0f}, {CH_AMT, 0.8f}, {CH_FDBK, 0.5f}, {CH_DELAY, 0.018f}, {M_VOICE, VM_POLY},
    {RV_TYPE, RT_SPACE}, {RV_DECAY, 0.6f}, {RV_MIX, 0.4f})
PRESET(pDarkPad,  {O1_WAVE, W_SAW}, {O2_WAVE, W_SQR}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.5f}, {F_CUTOFF, 600.0f},
    {F_RESO, 0.3f}, {LFO_DEST, D_FILT}, {LFO_RATE, 0.12f}, {LFO_AMT, 0.15f}, {AE_A, 1.5f}, {AE_S, 1.0f},
    {AE_R, 3.0f}, {CH_AMT, 0.6f}, {M_VOICE, VM_POLY}, {M_LEVEL, 4.0f})
PRESET(pVoxPad,   {O1_WAVE, W_VOXA}, {O2_WAVE, W_VOXO}, {O2_FINE, 10.0f}, {O2_LEVEL, 0.9f}, {F_CUTOFF, 4000.0f},
    {AE_A, 1.0f}, {AE_S, 1.0f}, {AE_R, 2.5f}, {CH_AMT, 0.8f}, {CH_MOD, 0.5f}, {M_VOICE, VM_POLY}, {M_LEVEL, 4.0f},
    {RV_TYPE, RT_HALL}, {RV_DECAY, 0.5f}, {RV_MIX, 0.3f})
PRESET(pGlassPad, {O1_WAVE, W_SIN}, {O1_MODE, MM_FM}, {O1_MOD, 0.25f}, {O2_WAVE, W_SIN}, {O2_COARSE, 19.0f},
    {O2_LEVEL, 0.0f}, {F_CUTOFF, 18000.0f}, {AE_A, 0.6f}, {AE_S, 1.0f}, {AE_R, 2.5f}, {CH_AMT, 0.7f},
    {CH_FDBK, 0.3f}, {M_VOICE, VM_POLY},
    {RV_TYPE, RT_PLATE}, {RV_DECAY, 0.6f}, {RV_MIX, 0.3f})

/* ------------------------------------------------------------------ KEYS */
PRESET(pBell,     {O1_WAVE, W_SIN}, {O1_MODE, MM_FM}, {O1_MOD, 0.6f}, {O2_WAVE, W_SIN}, {O2_COARSE, 19.0f},
    {O2_DECAY, 0.8f}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 18000.0f}, {AE_D, 2.0f}, {AE_S, 0.0f}, {AE_R, 1.0f},
    {CH_AMT, 0.3f}, {M_VOICE, VM_POLY},
    {RV_TYPE, RT_PLATE}, {RV_DECAY, 0.45f}, {RV_MIX, 0.25f})
PRESET(pEPiano,   {O1_WAVE, W_SIN}, {O1_MODE, MM_FM}, {O1_MOD, 0.3f}, {O2_WAVE, W_SIN}, {O2_COARSE, 12.0f},
    {O2_DECAY, 0.4f}, {O2_LEVEL, 0.2f}, {F_CUTOFF, 8000.0f}, {AE_D, 1.5f}, {AE_S, 0.3f}, {AE_R, 0.6f},
    {CH_AMT, 0.5f}, {CH_MOD, 0.5f}, {M_VOICE, VM_POLY},
    {RV_TYPE, RT_ROOM}, {RV_DECAY, 0.5f}, {RV_MIX, 0.2f})
PRESET(pMarimba,  {O1_WAVE, W_SIN}, {O2_WAVE, W_SIN}, {O2_COARSE, 24.0f}, {O2_LEVEL, 0.3f}, {O2_DECAY, 0.05f},
    {F_CUTOFF, 18000.0f}, {PD_AMT, 12.0f}, {PD_DECAY, 0.01f}, {AE_D, 0.3f}, {AE_S, 0.0f}, {AE_R, 0.3f},
    {M_VOICE, VM_POLY}, {M_LEVEL, 5.0f})
PRESET(pCrystal,  {O1_WAVE, W_BELL}, {O2_WAVE, W_SIN}, {O2_COARSE, 24.0f}, {O2_LEVEL, 0.3f}, {F_CUTOFF, 12000.0f},
    {AE_D, 1.2f}, {AE_PERC, 1.0f}, {CH_AMT, 0.6f}, {CH_FDBK, 0.4f}, {M_VOICE, VM_POLY},
    {RV_TYPE, RT_HALL}, {RV_DECAY, 0.5f}, {RV_MIX, 0.3f})
PRESET(pOrgan,    {O1_WAVE, W_ORGAN}, {O2_WAVE, W_SIN}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.3f}, {F_CUTOFF, 8000.0f},
    {AE_S, 1.0f}, {AE_R, 0.08f}, {CH_AMT, 0.6f}, {CH_RATE, 4.0f}, {CH_MOD, 0.4f}, {M_VOICE, VM_POLY})

/* ------------------------------------------------------------------ MINIMAL (halftime / dark) */
PRESET(pPing,     {O1_WAVE, W_SIN}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 18000.0f}, {PD_AMT, 24.0f}, {PD_DECAY, 0.015f},
    {AE_D, 0.18f}, {AE_S, 0.0f}, {AE_R, 0.15f}, {CH_AMT, 0.5f}, {CH_FDBK, 0.6f}, {CH_DELAY, 0.02f},
    {M_VOICE, VM_POLY}, {M_LEVEL, 5.0f},
    {DLY_TYPE, DT_DUB}, {DLY_TIME, DD_8D}, {DLY_FDBK, 0.55f}, {DLY_MIX, 0.35f}, {RV_TYPE, RT_HALL}, {RV_DECAY, 0.4f}, {RV_MIX, 0.15f})
PRESET(pRimTick,  {O1_WAVE, W_NOISE}, {O2_WAVE, W_SIN}, {O2_COARSE, 24.0f}, {O2_LEVEL, 0.8f}, {O2_DECAY, 0.02f},
    {F_CUTOFF, 2500.0f}, {F_TYPE, FT_HP}, {F_RESO, 0.4f}, {AE_D, 0.05f}, {AE_PERC, 1.0f}, {M_VOICE, VM_POLY},
    {DLY_TYPE, DT_PINGPONG}, {DLY_TIME, DD_16}, {DLY_FDBK, 0.45f}, {DLY_MIX, 0.3f})
PRESET(pSonar,    {O1_WAVE, W_SIN}, {O2_WAVE, W_TRI}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.2f}, {F_CUTOFF, 4000.0f},
    {AE_D, 1.2f}, {AE_S, 0.0f}, {AE_R, 1.0f}, {LFO_DEST, D_PITCH}, {LFO_RATE, 0.4f}, {LFO_AMT, 0.08f},
    {CH_AMT, 0.7f}, {CH_FDBK, 0.75f}, {CH_DELAY, 0.02f}, {M_VOICE, VM_POLY},
    {DLY_TYPE, DT_DUB}, {DLY_TIME, DD_4}, {DLY_FDBK, 0.7f}, {DLY_MIX, 0.4f}, {RV_TYPE, RT_HALL}, {RV_DECAY, 0.5f}, {RV_MIX, 0.2f})
PRESET(pHollow,   {O1_WAVE, W_HOLLOW}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 700.0f}, {F_RESO, 0.6f}, {LFO_DEST, D_FILT},
    {LFO_RATE, 0.1f}, {LFO_AMT, 0.3f}, {AE_A, 0.3f}, {AE_S, 1.0f}, {AE_R, 1.5f}, {M_VOICE, VM_MONO}, {M_LEVEL, 6.0f})
PRESET(pTension,  {O1_WAVE, W_TRI}, {O2_WAVE, W_TRI}, {O2_COARSE, 6.0f}, {O2_LEVEL, 0.6f}, {F_CUTOFF, 800.0f},
    {AE_A, 1.0f}, {AE_S, 1.0f}, {AE_R, 2.0f}, {LFO_DEST, D_AMP}, {LFO_RATE, 0.3f}, {LFO_AMT, 0.3f},
    {CH_AMT, 0.4f}, {M_VOICE, VM_POLY},
    {RV_TYPE, RT_HALL}, {RV_DECAY, 0.5f}, {RV_MIX, 0.3f})
PRESET(pGhost,    {O1_WAVE, W_SIN}, {O2_WAVE, W_NOISE}, {O2_LEVEL, 0.12f}, {F_CUTOFF, 3000.0f}, {AE_A, 0.4f},
    {AE_S, 1.0f}, {AE_R, 2.0f}, {LFO_DEST, D_PITCH}, {LFO_RATE, 6.0f}, {LFO_AMT, 0.06f}, {CH_AMT, 0.6f},
    {CH_FDBK, 0.5f}, {M_VOICE, VM_POLY},
    {RV_TYPE, RT_SPACE}, {RV_DECAY, 0.5f}, {RV_MIX, 0.4f})
PRESET(pMinSub,   {O1_WAVE, W_SIN}, {O2_WAVE, W_TRI}, {O2_LEVEL, 0.3f}, {F_CUTOFF, 300.0f}, {F_ENVAMT, 0.3f},
    {FE_D, 0.08f}, {FE_S, 0.0f}, {AE_D, 0.6f}, {AE_S, 0.6f}, {AE_R, 0.1f}, {BF_AMT, 0.5f}, {BF_SAT, 0.25f},
    {M_VOICE, VM_MONO}, {M_LEVEL, 6.0f})
PRESET(pSamurai,  {O1_WAVE, W_SIN}, {O1_MODE, MM_RING}, {O1_MOD, 0.5f}, {O2_WAVE, W_SIN}, {O2_COARSE, 17.0f},
    {O2_LEVEL, 0.0f}, {F_CUTOFF, 6000.0f}, {PD_AMT, 7.0f}, {PD_DECAY, 0.02f}, {AE_D, 0.4f}, {AE_PERC, 1.0f},
    {CH_AMT, 0.5f}, {CH_FDBK, 0.6f}, {M_VOICE, VM_POLY}, {M_LEVEL, 6.0f},
    {DLY_TYPE, DT_PINGPONG}, {DLY_TIME, DD_8D}, {DLY_FDBK, 0.4f}, {DLY_MIX, 0.3f})

/* ------------------------------------------------------------------ ARP */
PRESET(pRaveArp,  {O1_WAVE, W_SAW}, {O2_WAVE, W_SQR}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.5f}, {F_CUTOFF, 1500.0f},
    {F_RESO, 0.4f}, {F_ENVAMT, 0.4f}, {FE_D, 0.12f}, {FE_S, 0.0f}, {AE_D, 0.2f}, {AE_S, 0.0f}, {AE_R, 0.1f},
    {CH_AMT, 0.4f}, {M_VOICE, VM_POLY}, {ARP_ON, 1.0f}, {ARP_MODE, AM_UP}, {ARP_RATE, AR_16}, {ARP_OCT, 2.0f},
    {ARP_GATE, 0.5f}, {M_LEVEL, 6.0f})
PRESET(pDreamArp, {O1_WAVE, W_SIN}, {O1_MODE, MM_FM}, {O1_MOD, 0.4f}, {O2_WAVE, W_SIN}, {O2_COARSE, 19.0f},
    {O2_DECAY, 0.3f}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 18000.0f}, {AE_D, 0.6f}, {AE_S, 0.0f}, {AE_R, 0.5f},
    {CH_AMT, 0.6f}, {CH_FDBK, 0.5f}, {M_VOICE, VM_POLY}, {ARP_ON, 1.0f}, {ARP_MODE, AM_UPDN}, {ARP_RATE, AR_16T},
    {ARP_OCT, 3.0f}, {ARP_GATE, 0.6f},
    {DLY_TYPE, DT_STEREO}, {DLY_TIME, DD_8D}, {DLY_FDBK, 0.35f}, {DLY_MIX, 0.25f}, {RV_TYPE, RT_HALL}, {RV_DECAY, 0.45f}, {RV_MIX, 0.25f})
PRESET(pAcidArp,  {O1_WAVE, W_SAW}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 350.0f}, {F_RESO, 0.75f}, {F_ENVAMT, 0.6f},
    {FE_D, 0.12f}, {FE_S, 0.0f}, {AE_S, 1.0f}, {AE_R, 0.04f}, {M_DIST, 0.3f}, {M_LEVEL, -4.0f},
    {M_VOICE, VM_MONO}, {ARP_ON, 1.0f}, {ARP_MODE, AM_ORDER}, {ARP_RATE, AR_16}, {ARP_OCT, 1.0f}, {ARP_GATE, 0.3f})
PRESET(pChordArp, {O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_COARSE, 7.0f}, {O2_LEVEL, 0.7f}, {F_CUTOFF, 700.0f},
    {F_RESO, 0.35f}, {F_ENVAMT, 0.5f}, {FE_D, 0.15f}, {FE_S, 0.0f}, {AE_D, 0.2f}, {AE_PERC, 1.0f},
    {CH_AMT, 0.5f}, {M_VOICE, VM_POLY}, {ARP_ON, 1.0f}, {ARP_MODE, AM_CHORD}, {ARP_RATE, AR_8}, {ARP_OCT, 1.0f},
    {ARP_GATE, 0.25f}, {ARP_SWING, 0.58f})
PRESET(pBlips,    {O1_WAVE, W_SIN}, {O2_WAVE, W_SQR}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.2f}, {O2_DECAY, 0.05f},
    {F_CUTOFF, 18000.0f}, {PD_AMT, 12.0f}, {PD_DECAY, 0.01f}, {AE_D, 0.12f}, {AE_S, 0.0f}, {AE_R, 0.1f},
    {CH_AMT, 0.5f}, {CH_FDBK, 0.5f}, {M_VOICE, VM_POLY}, {ARP_ON, 1.0f}, {ARP_MODE, AM_RANDOM},
    {ARP_RATE, AR_16}, {ARP_OCT, 3.0f}, {ARP_GATE, 0.4f}, {M_LEVEL, 6.0f})
PRESET(pTrance,   {O1_WAVE, W_SSAW}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 2200.0f}, {F_RESO, 0.3f}, {AE_D, 0.25f},
    {AE_S, 0.2f}, {AE_R, 0.2f}, {CH_AMT, 0.6f}, {M_VOICE, VM_POLY}, {ARP_ON, 1.0f}, {ARP_MODE, AM_UP},
    {ARP_RATE, AR_8T}, {ARP_OCT, 2.0f}, {ARP_GATE, 0.7f}, {M_LEVEL, 6.0f})

/* ------------------------------------------------------------------ FX */
PRESET(pSiren,    {O1_WAVE, W_SIN}, {O2_WAVE, W_SQR}, {O2_LEVEL, 0.2f}, {F_CUTOFF, 5000.0f}, {LFO_DEST, D_PITCH},
    {LFO_WAVE, L_SAW}, {LFO_RATE, 3.0f}, {LFO_AMT, 0.65f}, {AE_S, 1.0f}, {AE_R, 0.5f}, {CH_AMT, 0.5f},
    {CH_FDBK, 0.6f}, {M_VOICE, VM_MONO},
    {DLY_TYPE, DT_DUB}, {DLY_TIME, DD_8D}, {DLY_FDBK, 0.85f}, {DLY_MIX, 0.5f})
PRESET(pAirRaid,  {O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_FINE, 20.0f}, {O2_LEVEL, 0.8f}, {F_CUTOFF, 3000.0f},
    {LFO_DEST, D_PITCH}, {LFO_WAVE, L_TRI}, {LFO_RATE, 0.25f}, {LFO_AMT, 0.8f}, {AE_A, 0.3f}, {AE_S, 1.0f},
    {AE_R, 1.0f}, {M_VOICE, VM_MONO})
PRESET(pLaser,    {O1_WAVE, W_SIN}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 18000.0f}, {PD_AMT, 48.0f}, {PD_DECAY, 0.2f},
    {AE_D, 0.4f}, {AE_S, 0.0f}, {AE_R, 0.3f}, {CH_AMT, 0.5f}, {CH_FDBK, 0.7f}, {M_VOICE, VM_POLY}, {M_LEVEL, 4.0f},
    {DLY_TYPE, DT_DUB}, {DLY_TIME, DD_8}, {DLY_FDBK, 0.5f}, {DLY_MIX, 0.4f})
PRESET(pRiser,    {O1_WAVE, W_NOISE}, {O2_WAVE, W_SSAW}, {O2_LEVEL, 0.4f}, {F_CUTOFF, 200.0f}, {F_TYPE, FT_BP},
    {F_RESO, 0.5f}, {F_ENVAMT, 0.8f}, {FE_A, 4.0f}, {FE_S, 1.0f}, {AE_A, 2.0f}, {AE_S, 1.0f}, {AE_R, 1.0f},
    {PU_AMT, 12.0f}, {PU_DECAY, 2.0f}, {CH_AMT, 0.6f}, {M_VOICE, VM_POLY}, {M_LEVEL, 6.0f},
    {RV_TYPE, RT_SPACE}, {RV_DECAY, 0.5f}, {RV_MIX, 0.4f})
PRESET(pDiablo,   {O1_WAVE, W_XOR}, {O2_WAVE, W_MANGLE}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.5f}, {O1_MODE, MM_FM},
    {O1_MOD, 0.3f}, {F_CUTOFF, 2500.0f}, {F_RESO, 0.5f}, {F_ENVAMT, 0.4f}, {FE_D, 0.3f}, {FE_S, 0.0f},
    {LFO_DEST, D_AMP}, {LFO_RATE, 8.0f}, {LFO_AMT, 0.5f}, {AE_S, 1.0f}, {AE_R, 0.08f}, {GLIDE, 0.05f},
    {M_DIST, 0.3f}, {M_LEVEL, -3.0f}, {M_VOICE, VM_MONO},
    {BC_BITS, 6.0f}, {BC_RATE, 11025.0f}, {BC_MIX, 0.4f})
PRESET(pGlitch,   {O1_WAVE, W_GLITCH}, {O2_WAVE, W_BITS}, {O2_LEVEL, 0.5f}, {F_CUTOFF, 2000.0f}, {F_RESO, 0.5f},
    {LFO_DEST, D_FILT}, {LFO_WAVE, L_SH}, {LFO_RATE, 12.0f}, {LFO_AMT, 0.5f}, {AE_S, 1.0f}, {AE_R, 0.1f},
    {M_DIST, 0.3f}, {M_VOICE, VM_MONO},
    {BC_BITS, 5.0f}, {BC_RATE, 8000.0f}, {BC_MIX, 0.5f})
PRESET(pWind,     {O1_WAVE, W_NOISE}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 900.0f}, {F_TYPE, FT_BP}, {F_RESO, 0.7f},
    {LFO_DEST, D_FILT}, {LFO_WAVE, L_TRI}, {LFO_RATE, 0.1f}, {LFO_AMT, 0.35f}, {AE_A, 1.5f}, {AE_S, 1.0f},
    {AE_R, 2.0f}, {CH_AMT, 0.6f}, {M_VOICE, VM_POLY}, {M_LEVEL, 6.0f})
PRESET(p666,      {O1_WAVE, W_666}, {O2_WAVE, W_DIABLO}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.6f}, {F_CUTOFF, 3000.0f},
    {F_RESO, 0.3f}, {AE_S, 1.0f}, {AE_R, 0.1f}, {M_DIST, 0.5f}, {M_LEVEL, -5.0f}, {M_VOICE, VM_MONO},
    {BC_BITS, 4.0f}, {BC_RATE, 16000.0f}, {BC_MIX, 0.35f})

/* ------------------------------------------------------------------ filters + FX */
PRESET(pVowelBass,{O1_WAVE, W_SAW}, {O2_WAVE, W_SQR}, {O2_COARSE, -12.0f}, {O2_LEVEL, 0.6f}, {F_TYPE, FT_VOWEL},
    {F_CUTOFF, 120.0f}, {F_RESO, 0.6f}, {F_ENVAMT, 0.55f}, {FE_D, 0.35f}, {FE_S, 0.1f}, {AE_S, 1.0f}, {AE_R, 0.1f},
    {M_DIST, 0.25f}, {BF_AMT, 0.4f}, {GLIDE, 0.04f}, {M_VOICE, VM_MONO}, {M_LEVEL, 2.0f})
PRESET(pCrushSub, {O1_WAVE, W_SIN}, {O1_SAT, 0.4f}, {O2_LEVEL, 0.0f}, {F_CUTOFF, 18000.0f}, {PD_AMT, 12.0f},
    {PD_DECAY, 0.03f}, {AE_S, 1.0f}, {AE_R, 0.15f}, {BF_AMT, 0.4f}, {M_VOICE, VM_MONO}, {BC_BITS, 6.0f},
    {BC_RATE, 12000.0f}, {BC_MIX, 0.6f}, {BC_DRIVE, 0.3f})
PRESET(pLp24Reese,{O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_FINE, 16.0f}, {O2_LEVEL, 1.0f}, {F_TYPE, FT_LP24},
    {F_CUTOFF, 900.0f}, {F_RESO, 0.45f}, {LFO_DEST, D_FILT}, {LFO_RATE, 0.25f}, {LFO_AMT, 0.2f}, {AE_S, 1.0f},
    {AE_R, 0.12f}, {BF_AMT, 0.5f}, {BF_SAT, 0.3f}, {M_DIST, 0.2f}, {GLIDE, 0.04f}, {M_VOICE, VM_MONO}, {M_LEVEL, -2.0f})
PRESET(pWahLead,  {O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_FINE, 9.0f}, {O2_LEVEL, 0.7f}, {F_TYPE, FT_VOWEL},
    {F_CUTOFF, 500.0f}, {F_RESO, 0.7f}, {LFO_DEST, D_FILT}, {LFO_WAVE, L_TRI}, {LFO_RATE, 1.5f}, {LFO_AMT, 0.35f},
    {AE_S, 1.0f}, {AE_R, 0.2f}, {GLIDE, 0.05f}, {M_VOICE, VM_MONO}, {RV_TYPE, RT_PLATE}, {RV_MIX, 0.15f},
    {M_LEVEL, 3.0f})
PRESET(pDubSkank, {O1_WAVE, W_SAW}, {O2_WAVE, W_SQR}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.4f}, {F_CUTOFF, 1400.0f},
    {F_TYPE, FT_BP}, {F_RESO, 0.3f}, {AE_D, 0.12f}, {AE_PERC, 1.0f}, {M_VOICE, VM_POLY}, {DLY_TYPE, DT_DUB},
    {DLY_TIME, DD_8D}, {DLY_FDBK, 0.65f}, {DLY_MIX, 0.45f}, {DLY_TONE, 0.4f}, {RV_TYPE, RT_PLATE}, {RV_MIX, 0.2f},
    {M_LEVEL, 6.0f}, {O1_SAT, 0.3f})
PRESET(pLofiStab, {O1_WAVE, W_SAW}, {O2_WAVE, W_SAW}, {O2_COARSE, 7.0f}, {O2_LEVEL, 0.8f}, {F_CUTOFF, 800.0f},
    {F_RESO, 0.4f}, {F_ENVAMT, 0.5f}, {FE_D, 0.2f}, {FE_S, 0.0f}, {AE_D, 0.3f}, {AE_PERC, 1.0f}, {M_VOICE, VM_POLY},
    {BC_BITS, 8.0f}, {BC_RATE, 11025.0f}, {BC_MIX, 0.8f}, {RV_TYPE, RT_ROOM}, {RV_MIX, 0.2f}, {M_LEVEL, 3.0f})
PRESET(pCathedral,{O1_WAVE, W_ORGAN}, {O2_WAVE, W_SIN}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.4f}, {F_CUTOFF, 4000.0f},
    {AE_A, 0.5f}, {AE_S, 1.0f}, {AE_R, 2.0f}, {CH_AMT, 0.4f}, {M_VOICE, VM_POLY}, {RV_TYPE, RT_SPACE},
    {RV_DECAY, 0.7f}, {RV_MIX, 0.55f}, {RV_PRE, 0.04f})
PRESET(pSpaceEcho,{O1_WAVE, W_TRI}, {O2_WAVE, W_SIN}, {O2_COARSE, 12.0f}, {O2_LEVEL, 0.3f}, {F_CUTOFF, 3000.0f},
    {AE_D, 0.25f}, {AE_S, 0.0f}, {AE_R, 0.2f}, {M_VOICE, VM_POLY}, {DLY_TYPE, DT_PINGPONG}, {DLY_TIME, DD_4T},
    {DLY_FDBK, 0.6f}, {DLY_MIX, 0.45f}, {DLY_WOW, 0.4f}, {RV_TYPE, RT_HALL}, {RV_MIX, 0.3f}, {M_LEVEL, 5.0f})

static const char *const CATS[] = {"BASS", "REESE", "HOOVER", "STAB", "LEAD", "PAD", "KEYS", "MINIMAL", "ARP", "FX",
                                   "INIT"};
enum { C_BASS, C_REESE, C_HOOVER, C_STAB, C_LEAD, C_PAD, C_KEYS, C_MIN, C_ARP, C_FX, C_INIT };

#define N(a) (int)(sizeof(a) / sizeof(a[0]))
#define F(name, arr, cat) {name, arr, N(arr), cat}
static const factory_t FACTORY[] = {
    F("JUNGLE SUB", pSub, C_BASS), F("808 BOOM", p808, C_BASS), F("RAGGA SUB", pRagga, C_BASS),
    F("DEEP SUB", pDeepSub, C_BASS), F("DREAD BASS", pDread, C_BASS), F("STEPPA", pSteppa, C_BASS),
    F("DUBPLATE", pDubPlate, C_BASS), F("GLIDE SUB", pGlideSub, C_BASS), F("BOOMBOX", pBoombox, C_BASS),
    F("WOBBLE", pWobble, C_BASS), F("VOWEL BASS", pVowelBass, C_BASS), F("CRUSHED SUB", pCrushSub, C_BASS), F("HALF SINE", pHalfSine, C_BASS), F("DUB PLUCK", pDubPluck, C_BASS),
    F("REESE", pReese, C_REESE), F("TECH REESE", pTechReese, C_REESE), F("DARK REESE", pDarkReese, C_REESE),
    F("GROWLER", pGrowl, C_REESE), F("REESE STAB", pReeseStab, C_REESE), F("PWM REESE", pPwmReese, C_REESE),
    F("NEUROFUNK", pNeuro, C_REESE), F("LP24 REESE", pLp24Reese, C_REESE),
    F("HOOVER", pHoover, C_HOOVER), F("MENTASM", pMentasm, C_HOOVER), F("DOMINATOR", pDominator, C_HOOVER),
    F("MONO HOOVER", pHooverMono, C_HOOVER), F("BLADE", pBladeHoov, C_HOOVER), F("SCREAMER", pScreamer, C_HOOVER),
    F("RAVE STAB", pStab, C_STAB), F("ORGAN STAB", pOrganStab, C_STAB), F("MINOR STAB", pMinorStab, C_STAB),
    F("HARDCORE", pHardcore, C_STAB), F("DUB CHORD", pDubChord, C_STAB), F("CZ STAB", pCzStab, C_STAB),
    F("TECHSTEP HIT", pTechHit, C_STAB), F("PIANO STAB", pPianoStab, C_STAB),
    F("DUB SKANK", pDubSkank, C_STAB), F("LOFI STAB", pLofiStab, C_STAB),
    F("PLUCKED LEAD", pPluck, C_LEAD), F("ACID LINE", pAcid, C_LEAD), F("SQUELCH", pSquelch, C_LEAD),
    F("VOX LEAD", pVoxLead, C_LEAD), F("SYNC LEAD", pSyncLead, C_LEAD), F("SINE LEAD", pSineLead, C_LEAD),
    F("SUPER RAVE", pSuper, C_LEAD), F("SAW LEAD", pSawLead, C_LEAD), F("WAH LEAD", pWahLead, C_LEAD),
    F("LUSH PAD", pLushPad, C_PAD), F("ATMOSPHERE", pAtmos, C_PAD), F("STRINGS 97", pStrings, C_PAD),
    F("INTELLIGENT", pIntell, C_PAD), F("SPACE PAD", pSpacePad, C_PAD), F("DARK PAD", pDarkPad, C_PAD),
    F("VOX PAD", pVoxPad, C_PAD), F("GLASS PAD", pGlassPad, C_PAD), F("CATHEDRAL", pCathedral, C_PAD),
    F("FM BELL", pBell, C_KEYS), F("E-PIANO", pEPiano, C_KEYS), F("MARIMBA", pMarimba, C_KEYS),
    F("CRYSTAL", pCrystal, C_KEYS), F("ORGAN", pOrgan, C_KEYS),
    F("PING", pPing, C_MIN), F("RIM TICK", pRimTick, C_MIN), F("SONAR", pSonar, C_MIN),
    F("HOLLOW DRONE", pHollow, C_MIN), F("TENSION", pTension, C_MIN), F("GHOST TONE", pGhost, C_MIN),
    F("MINIMAL SUB", pMinSub, C_MIN), F("SAMURAI", pSamurai, C_MIN), F("SPACE ECHO", pSpaceEcho, C_MIN),
    F("RAVE ARP", pRaveArp, C_ARP), F("DREAM ARP", pDreamArp, C_ARP), F("ACID ARP", pAcidArp, C_ARP),
    F("CHORD ARP", pChordArp, C_ARP), F("BLIPS", pBlips, C_ARP), F("TRIPLETS", pTrance, C_ARP),
    F("DUB SIREN", pSiren, C_FX), F("AIR RAID", pAirRaid, C_FX), F("LASER ZAP", pLaser, C_FX),
    F("RISER", pRiser, C_FX), F("DIABOLIK", pDiablo, C_FX), F("GLITCH BOX", pGlitch, C_FX),
    F("WIND", pWind, C_FX), F("666", p666, C_FX),
    F("INIT", pInit, C_INIT),
};


/* The list: the factory sounds, then the pack's (presets_pack.h), then INIT last */
#define N_BUILT (N(FACTORY) - 1)   /* (FACTORY's last is INIT) */
int preset_factory_count(void) { return N(FACTORY) + PACK_N; }
#if PACK_N > 0
static int is_pack(int index) { return index >= N_BUILT && index < N_BUILT + PACK_N; }
#endif
static int built_index(int index) { return index < N_BUILT ? index : N(FACTORY) - 1; }   /* past the pack: INIT */

const char *preset_factory_category(int index)
{
    if (index < 0 || index >= preset_factory_count()) return "USER";
#if PACK_N > 0
    if (is_pack(index)) return PACK[index - N_BUILT].cat;
#endif
    return CATS[FACTORY[built_index(index)].cat];
}

static void set_name(preset_t *out, const char *n)
{
    int i = 0;
    for (; n[i] && i < 12; ++i) out->name[i] = n[i];
    out->name[i] = 0;
}

void preset_init(preset_t *out)
{
    int p;
    set_name(out, "INIT");
    for (p = 0; p < P_COUNT; ++p) out->values[p] = JP[p].def;
}

static void apply(preset_t *out, const pset_t *s, int n)
{
    int i;
    for (i = 0; i < n; ++i) out->values[s[i].id] = jp_unmap(s[i].id, s[i].value);
}

void preset_factory(int index, preset_t *out)
{
    if (index < 0 || index >= preset_factory_count()) index = 0;
    preset_init(out);
#if PACK_N > 0
    if (is_pack(index)) {
        const pack_t *pk = &PACK[index - N_BUILT];
        int i;
        set_name(out, pk->name);
        for (i = 0; i < P_COUNT && i < PACK_PARAMS; ++i) out->values[i] = jp_quantize(i, (float)pk->v[i] / 65535.0f);
        return;
    }
#endif
    index = built_index(index);
    set_name(out, FACTORY[index].name);
    apply(out, FACTORY[index].sets, FACTORY[index].count);
}
