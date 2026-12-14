/* JNGL-1: single-precision maths with no libm.
 *
 * The FM-1 has a float-only FPU and links no libm, and the same code also builds
 * for the host simulator and the browser. So every transcendental the
 * synth needs lives here, float only. Never write a double literal in core/:
 * always the f suffix (the FM-1 build refuses soft-double routines).
 *
 * Accuracy is set by what the ear and the screen need: exp2/log2 ~1e-7 relative
 * (pitch error well under 0.01 cent), sin ~2e-7 absolute. */
#ifndef JNGL_JMATH_H
#define JNGL_JMATH_H
#include <stdint.h>

#define J_PI 3.14159265f
#define J_TWO_PI 6.28318531f
#define J_LN2 0.693147181f
#define J_LOG2E 1.44269504f

typedef union { float f; uint32_t u; int32_t i; } j_bits;

static inline float j_fabsf(float x) { j_bits b; b.f = x; b.u &= 0x7FFFFFFFu; return b.f; }
static inline float j_minf(float a, float b) { return a < b ? a : b; }
static inline float j_maxf(float a, float b) { return a > b ? a : b; }
static inline float j_clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
static inline float j_lerpf(float a, float b, float t) { return a + (b - a) * t; }

/* floor for |x| < 2^31 */
static inline float j_floorf(float x)
{
    float f = (float)(int32_t)x;
    return f > x ? f - 1.0f : f;
}
static inline int32_t j_lrintf(float x) { return (int32_t)j_floorf(x + 0.5f); }
static inline float j_fracf(float x) { return x - j_floorf(x); }

/* 2^x */
static inline float j_exp2f(float x)
{
    j_bits b;
    float n, f, p;
    if (x < -126.0f) return 0.0f;
    if (x > 127.0f) x = 127.0f;
    n = j_floorf(x + 0.5f);
    f = x - n;                       /* [-0.5, 0.5] */
    p = 1.5353362e-4f;
    p = p * f + 1.3398874e-3f;
    p = p * f + 9.6181290e-3f;
    p = p * f + 5.5504109e-2f;
    p = p * f + 2.4022651e-1f;
    p = p * f + 6.9314718e-1f;
    p = p * f + 1.0f;
    b.f = p;
    b.i += (int32_t)n << 23;
    return b.f;
}
static inline float j_expf(float x) { return j_exp2f(x * J_LOG2E); }

/* log2(x), x > 0 */
static inline float j_log2f(float x)
{
    j_bits b;
    int32_t e;
    float m, t, t2, p;
    b.f = x;
    e = ((b.i >> 23) & 0xFF) - 127;
    b.i = (b.i & 0x007FFFFF) | 0x3F800000;  /* mantissa in [1, 2) */
    m = b.f;
    if (m > 1.41421356f) { m *= 0.5f; e += 1; }
    t = (m - 1.0f) / (m + 1.0f);            /* |t| < 0.172 */
    t2 = t * t;
    p = 0.3205540f;                          /* 2/ln2 * atanh series: t + t^3/3 + ... */
    p = p * t2 + 0.4121986f;
    p = p * t2 + 0.5770780f;
    p = p * t2 + 0.9617967f;
    p = p * t2 + 2.8853901f;
    return (float)e + t * p;
}
static inline float j_logf(float x) { return j_log2f(x) * J_LN2; }
static inline float j_log10f(float x) { return j_log2f(x) * 0.30103f; }
static inline float j_powf(float x, float y) { return x <= 0.0f ? 0.0f : j_exp2f(y * j_log2f(x)); }

/* sin(2 pi t): one turn = 1.0 (the oscillators' native unit) */
static inline float j_sin_turn(float t)
{
    float x, x2, p;
    t -= j_floorf(t);                        /* [0, 1) */
    /* fold to [-0.25, 0.25] turns, where sin is odd and smooth */
    if (t > 0.75f) t -= 1.0f;
    else if (t > 0.25f) t = 0.5f - t;
    x = t * J_TWO_PI;                        /* [-pi/2, pi/2] */
    x2 = x * x;
    p = -2.3889859e-8f;
    p = p * x2 + 2.7525562e-6f;
    p = p * x2 - 1.9840874e-4f;
    p = p * x2 + 8.3333310e-3f;
    p = p * x2 - 1.6666667e-1f;
    return x + x * x2 * p;
}
static inline float j_sinf(float x) { return j_sin_turn(x * (1.0f / J_TWO_PI)); }
static inline float j_cosf(float x) { return j_sin_turn(x * (1.0f / J_TWO_PI) + 0.25f); }
static inline float j_tanf(float x) { return j_sinf(x) / j_cosf(x); }

static inline float j_sqrtf(float x)
{
    j_bits b;
    float y;
    if (x <= 0.0f) return 0.0f;
    b.f = x;
    b.i = 0x5F3759DF - (b.i >> 1);           /* 1/sqrt estimate, then Newton twice */
    y = b.f;
    y = y * (1.5f - 0.5f * x * y * y);
    y = y * (1.5f - 0.5f * x * y * y);
    y = y * (1.5f - 0.5f * x * y * y);
    return x * y;
}

/* Pade tanh, exact +/-1 at |x| >= 3: the soft clipper */
static inline float j_tanh_fast(float x)
{
    float x2;
    x = j_clampf(x, -3.0f, 3.0f);
    x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

static inline float j_fmodf(float x, float y) { return x - j_floorf(x / y) * y; }

#endif
