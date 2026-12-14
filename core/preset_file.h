/* JNGL-1's preset file (.jngp): one sound, the way it travels between an FM-1 and a computer (the companion
 * service's files) and into a firmware's preset pack.
 *
 * Little-endian, 216 bytes for v0.9's 92 parameters:
 *   "JNGP"  u16 version (1)  u16 n (the parameters that follow)
 *   char name[16]      (NUL padded; 12 shown)
 *   char category[8]   (NUL padded; "BASS", "PAD", ... or "" for USER)
 *   u16 value[n]       each parameter normalized 0..65535, in params.h's order (append-only)
 * A file with fewer parameters (an older firmware's) leaves the rest at their defaults; a newer one's extra ones are
 * ignored. */
#ifndef JNGL_PRESET_FILE_H
#define JNGL_PRESET_FILE_H
#include <stdint.h>
#include "params.h"

#define PF_VERSION 1u
#define PF_HEAD (4 + 2 + 2 + 16 + 8)
#define PF_SIZE (PF_HEAD + 2 * P_COUNT)
#define PF_MAX (PF_HEAD + 2 * 128)   /* the largest a newer firmware's file may be */

/* -> the bytes written (PF_SIZE) */
uint32_t pf_encode(uint8_t *out, const char *name, const char *category, const float *values);
/* 0 = a preset: name (13 bytes), category (9 bytes, may be 0) and values (P_COUNT, defaults where the file has none) */
int pf_decode(const uint8_t *in, uint32_t n, char *name, char *category, float *values);

#endif
