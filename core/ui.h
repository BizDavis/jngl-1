/* JNGL-1 user interface state: pages, presets, saving, the user bank. No hardware access and no drawing:
 * platform/fm1 feeds it the panel (4 endless encoders: ui_knob_turn; SELECT / PRESET / ALGO; the page buttons:
 * ui_page_set; EDIT = ALT; SAVE; HOME = back) and draws the screen from it (view.inc.h). */
#ifndef JNGL_UI_H
#define JNGL_UI_H
#include <stdint.h>
#include "params.h"
#include "presets.h"
#include "user_bank.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float l, r, amp, flt, gr;   /* engine meters */
    int cpu;                    /* % of the audio budget, -1 unknown */
} ui_meters_t;

typedef void (*ui_param_fn)(void *ctx, int id, float norm);
typedef void (*ui_note_fn)(void *ctx, int note, int vel);   /* vel 0 = off */

#define UI_ABOUT_PAGE JP_NUM_PAGES
#define UI_TOTAL_PAGES (JP_NUM_PAGES + 1)
enum { UI_NORMAL, UI_SAVE_SLOT, UI_SAVE_NAME };

typedef struct {
    ui_param_fn on_param;
    ui_note_fn on_note;
    void *ctx;
    float vals[P_COUNT];
    preset_t preset;
    user_bank_t bank;
    int preset_idx, edited;
    int page, alt;
    int touched;
    uint32_t touched_at, now;
    char toast[2][24];
    uint32_t toast_until;
    uint32_t boot_at;
    int booted;
    uint32_t note_flash_until;
    ui_meters_t meters;
    int octave, hold;           /* shown in the status line (the app owns them) */
    /* save / name */
    int mode, save_slot, name_cur, name_fresh;
    char name_buf[13];
    /* ABOUT: three quick taps of EDIT ask for the tour */
    int egg_taps, tour_request;
    uint32_t egg_tap_at;
    int keep_tempo;
    uint32_t browse_until;      /* the preset list stays up until then (FM-1 view) */
    uint32_t wave_view_until;   /* a wave just chosen: its picture stays up until then (FM-1 view) */
    int wave_view_id;           /* O1_WAVE or O2_WAVE */
} ui_t;

void ui_init(ui_t *u, ui_param_fn on_param, ui_note_fn on_note, void *ctx, const ub_io_t *storage);
void ui_tick(ui_t *u, uint32_t now_ms);

/* ---- inputs ---- */
void ui_knob_turn(ui_t *u, int i, int detents);   /* encoder K1..K4 (relative) */
void ui_page_step(ui_t *u, int delta);
void ui_page_set(ui_t *u, int page);              /* jump (a page button); the same page again toggles a pair */
void ui_alt_toggle(ui_t *u);
void ui_egg_tap(ui_t *u);                         /* on the ABOUT page: three quick taps = tour_request */
void ui_preset_step(ui_t *u, int delta);
void ui_preset_load(ui_t *u, int index);          /* 0..F-1 factory, F..F+31 user */
void ui_load_sound(ui_t *u, const char *name, const float *values);   /* a sound from outside (a computer): edited, unsaved */
void ui_param_external(ui_t *u, int id, float norm);   /* MIDI CC etc */
void ui_wave_step(ui_t *u, int delta);            /* the current oscillator's wave (FM-1's ALGO) */
void ui_set_meters(ui_t *u, const ui_meters_t *m);
void ui_note_activity(ui_t *u);
void ui_say(ui_t *u, const char *a, const char *b, uint32_t ms);   /* a toast */

/* save flow */
void ui_save_press(ui_t *u);       /* NORMAL -> pick slot -> name -> write */
void ui_save_cancel(ui_t *u);
void ui_save_encoder(ui_t *u, int delta);   /* slot, or the character under the cursor */
void ui_name_cursor(ui_t *u, int delta);
void ui_name_key(ui_t *u, char c);          /* typed keys (simulator) */
void ui_name_backspace(ui_t *u);

/* ---- state ---- */
int ui_slot_param(const ui_t *u, int i);
int ui_preset_slots(void);
int ui_preset_find(const char *name);                         /* factory index by name, 0 if none */
const char *ui_preset_category(const ui_t *u, int index);     /* "BASS" .. "USER" */
const char *ui_preset_name_at(const ui_t *u, int index);      /* 0: an empty user slot */
int ui_preset_exists(const ui_t *u, int index);
void ui_preset_label(int index, char *out4);   /* "P01" / "U05" */
int ui_alt_any(const ui_t *u);                 /* the page has an ALT layer */

#ifdef __cplusplus
}
#endif
#endif
