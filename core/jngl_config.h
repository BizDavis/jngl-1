/* JNGL-1 build configuration shared by every platform. */
#ifndef JNGL_CONFIG_H
#define JNGL_CONFIG_H

/* JNGL_BIG: where big zero-initialised buffers go (wavetables, the chorus lines).
 *   FM-1:  the platform's pool (fm1-base's .pool section, 336 KB)
 *   host simulator / browser: ordinary .bss */
#if defined(JNGL_FM1) && !defined(PLAT_HOST) && !defined(__EMSCRIPTEN__)
#define JNGL_BIG __attribute__((section(".pool")))
#else
#define JNGL_BIG
#endif

#define JNGL_VERSION "V0.9.2"

#endif
