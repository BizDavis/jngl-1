/* Oscillator waveforms: 32 per oscillator, no sample files.
 *
 * Two kinds:
 *   live waves, computed every sample: PolyBLEP saw / square / pulse, tri, sine,
 *     noise, supersaw, PWM, S&H noise, FM noise
 *   table waves: a single-cycle shape drawn once in code at boot, then turned by an
 *     FFT into 7 band-limited copies (one per octave), so even the nastiest shapes
 *     don't alias into mush up top.
 * Tables are 512 samples of int16: 22 x 7 x 513 x 2 B = 158 KB (the FM-1's pool).
 *
 * To add a wave: append its name in params.c and its shape in gen_table() in
 * wavetables.c. Never reorder: presets store the index. */
#ifndef JNGL_WAVETABLES_H
#define JNGL_WAVETABLES_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    W_SAW, W_SQR, W_TRI, W_SIN, W_PLS, W_NOISE,
    W_SSAW, W_PWM, W_SHNSE, W_FMNSE,
    W_FIRST_TABLE,          /* everything from here on is a wavetable */
    W_OCTSAW = W_FIRST_TABLE, W_HOLLOW, W_ORGAN, W_BELL, W_VOXA, W_VOXO,
    W_HALFSN, W_SAWSQR, W_STEP, W_SPIKE, W_TOOTH, W_SYNC,
    W_CZRES, W_FOLD, W_CHEBY, W_BITS, W_XOR, W_GLITCH,
    W_DIABLO, W_666, W_GRIT, W_MANGLE,
    W_TOTAL
};
#define WT_TABLES (W_TOTAL - W_FIRST_TABLE)
#define WT_BITS 9
#define WT_SIZE (1 << WT_BITS)     /* 512 */
#define WT_MIPS 7                  /* 256 harmonics ... 4 harmonics */

void wt_init(void);                /* idempotent; call before audio starts */
int wt_ready(void);
int wt_mip_for_dt(float dt);       /* dt = freq / sample rate */
float wt_read(int table, int mip, float phase);   /* phase in [0, 1) */

#ifdef __cplusplus
}
#endif
#endif
