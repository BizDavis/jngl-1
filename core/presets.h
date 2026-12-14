/* Factory presets, authored in physical units (Hz, seconds, semitones). */
#ifndef JNGL_PRESETS_H
#define JNGL_PRESETS_H
#include "params.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char name[13];
    float values[P_COUNT];   /* normalized */
} preset_t;

int preset_factory_count(void);
const char *preset_factory_category(int index);   /* "BASS" .. ; "USER" past the factory list */
void preset_factory(int index, preset_t *out);   /* defaults + the preset's settings */
void preset_init(preset_t *out);

#ifdef __cplusplus
}
#endif
#endif
