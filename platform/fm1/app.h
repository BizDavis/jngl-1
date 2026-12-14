/* JNGL-1 on the M-VAVE FM-1: the app's half of the contract with fm1-base
 * (device/unity.c on the FM-1, host/plat_host.c in the simulator and the browser). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "JNGL-1"
#define APP_SPLASH_RGB RGB(248, 160, 30)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_TOUCH                        /* velocity from the keys (lib/touch.h) */
#define APP_CANVAS_PX (240u * 80u)       /* a third of the screen: drawn in three bands, the changed rows sent */

/* the store: settings, the panel calibration (the platform's), Bluetooth's address, and the user presets
 * (32 slots in two objects of 16) */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_BANK0, OBJ_BANK1, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u, 0xD8000u, 0xDA000u}

/* the companion services (fm1.toml companion = true): the sounds as files, every parameter live */
#ifndef APP_VERSION                      /* (a release build sets it: tools/build.py --release) */
#define APP_VERSION "0.9.2"
#endif
#define APP_COMPANION_EXTRAS "editor=jngl1/1;site=https://bizdavis.github.io/jngl-1"
#define APP_FILES                        /* edit.jngp (the sound being played), U01.jngp .. U32.jngp (the user slots) */
int app_file(uint32_t i, plat_file_info_t *f);
int app_file_read(uint32_t i, uint32_t off, uint8_t *dst, uint32_t n);
int app_file_begin(uint32_t i, uint32_t size);
int app_file_write(uint32_t i, uint32_t off, const uint8_t *src, uint32_t n);
int app_file_commit(uint32_t i, uint32_t size, uint32_t crc);
int app_file_delete(uint32_t i);
int app_file_busy(void);
#define APP_PARAMS                       /* every parameter, grouped by page, in real units where they are whole */
#define APP_PARAM_MAX 112
int app_param(uint32_t i, plat_param_t *p);
const char *app_param_group(uint32_t g);
int32_t app_param_get(uint32_t i);
int32_t app_param_set(uint32_t i, int32_t v);

void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

/* the host simulator's checks (expect WHAT VALUE): page, alt, preset, octave, hold, edited, users, mode, notes */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
