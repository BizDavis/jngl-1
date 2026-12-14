/* JNGL-1 on the M-VAVE FM-1. Everything musical is in core/; this file wires the FM-1's panel, keys, screen, MIDI and flash to it.
 * Part of fm1-base's unity build (device/unity.c, host/plat_host.c): plat.h, gfx.c
 * and the panel are in scope. core/ is compiled apart at -O2 (fm1.toml o2).
 *
 * The panel
 *   K1..K4        the 4 parameters of the page (the cells under the screen)
 *   SELECT        page
 *   PRESET        preset; in SAVE / NAME, the slot / character
 *   ALGO          the oscillator's wave (OSC 2's on the OSC 2 page), shown big
 *   SEL           OSC 1 / OSC 2        ENV   AMP ENV / FILT ENV
 *   LFO           LFO / PITCH DN / UP  FX    CHORUS / DELAY / REVERB / LO-FI / BASS FX / OUT FILTER
 *   HOME          FILTER (and cancel)  GLO   MASTER / ABOUT
 *   EDIT          the page's ALT layer (three quick taps on ABOUT: the tutorial)
 *   SAVE          save: slot -> name -> write
 *   PLAY          HOLD (a sustain latch)    REC   screen theme (three quick taps on ABOUT: ...; any key ends it)
 *   ARP           arpeggiator on / off (and its page)   SEQ   CHORD: with keys held, learn them; else on / off
 *   OCT- / OCT+   the keys' octave          MASTER   volume
 *   HOME held 2 s the tutorial (also: EDIT on the boot screen, EDIT x3 on ABOUT) */
#include "fastmath.h"
#include "engine.h"
#include "ui.h"
#include "preset_file.h"

/* ------------------------------------------------------------- settings */
#define SET_MAGIC 0x4A4E4732u            /* "JNG2" */
typedef struct {
    uint32_t magic;
    int8_t octave;                       /* -2 .. +2 */
    uint8_t color;                       /* the screen's theme */
    uint8_t rsv0;                        /* (reserved) */
    uint8_t rsv;
} settings_t;
static settings_t set;
static uint32_t set_changed_at;          /* saved a few seconds after the last change */
static uint8_t set_dirty;

#define N_COLORS 5                       /* view.inc.h's THEMES: 2097, SYNAPSE, TRACKER, LOREZ, JNGL-ST */

static void settings_load(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC ||
        set.octave < -2 || set.octave > 2) {
        set.magic = SET_MAGIC;
        set.octave = 0;
        set.color = 0;
    }
    if (set.color >= N_COLORS) set.color = 0;
}

static void settings_touch(void)
{
    set_dirty = 1;
    set_changed_at = plat_ms();
}

/* ------------------------------------------------------------- engine */
static engine_t eng PLAT_POOL;           /* ~20 KB with the chorus lines */
static ui_t ui;

static void on_param(void *ctx, int id, float v)
{
    (void)ctx;
    eng_param(&eng, id, v);
}
static void on_note(void *ctx, int note, int vel)
{
    (void)ctx;
    if (vel > 0) eng_note_on(&eng, note, vel);
    else eng_note_off(&eng, note);
}

/* user presets: two store objects */
static int bank_read(void *ctx, int part, void *dst, uint32_t size)
{
    (void)ctx;
    return plat_store_load(OBJ_BANK0 + (uint32_t)part, dst, size);   /* the bytes there (an older bank's are fewer) */
}
static int bank_write(void *ctx, int part, const void *src, uint32_t size)
{
    (void)ctx;
    return plat_store_save(OBJ_BANK0 + (uint32_t)part, src, size) == 0;
}
static const ub_io_t bank_io = {bank_read, bank_write, 0};

static void param_pages(void);

void app_init(void)
{
    param_pages();
    settings_load();
    eng_init(&eng, 44100.0f);            /* builds the wavetables: ~150 KB of the pool */
    ui_init(&ui, on_param, on_note, 0, &bank_io);
    ui.octave = set.octave;
}

#include "view.inc.h"                     /* the screen */

/* ------------------------------------------------------------- audio */
static float buf_l[APP_BLOCK], buf_r[APP_BLOCK];
static float gain_now;

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    const float target = (float)master_q12 * (1.0f / 4096.0f) * 8388607.0f;
    uint32_t i, done = 0;
    while (done < n) {
        const uint32_t m = n - done > APP_BLOCK ? APP_BLOCK : n - done;
        eng_process(&eng, buf_l, buf_r, (int)m);
        for (i = 0; i < m; i++) {
            gain_now += (target - gain_now) * 0.004f;   /* MASTER never clicks */
            lr[2 * (done + i)] = (int32_t)(buf_l[i] * gain_now);
            lr[2 * (done + i) + 1] = (int32_t)(buf_r[i] * gain_now);
        }
        done += m;
    }
}

void app_panic(void)
{
    eng_event_t ev = {EV_ALL_OFF, 0, 0, 0.0f};
    eng_post(&eng, &ev);
}

void app_say(const char *a, const char *b) { ui_say(&ui, a, b, 1300u); }

/* ------------------------------------------------------------- companion: files and parameters */
/* Files: 0 edit.jngp, the sound as it plays now (a write: heard at once, not saved); 1..32 U01.jngp .. U32.jngp, the
 * user slots (a write: saved in the slot; a delete: the slot emptied). The bytes: core/preset_file.h */
static char file_name[UB_SLOTS + 1][12];   /* each file's own: a listing keeps them all */
static uint8_t file_rx[PF_MAX];

static int file_slot(uint32_t i) { return (int)i - 1; }   /* -1: edit.jngp */

int app_file(uint32_t i, plat_file_info_t *f)
{
    if (i > (uint32_t)UB_SLOTS) return -1;
    if (i == 0) {
        f->name = "edit.jngp";
        f->flags = PLAT_FF_READ | PLAT_FF_WRITE | PLAT_FF_PLAYING;
        f->size = PF_SIZE;
    } else {
        char *nm = file_name[i];
        nm[0] = 'U';
        nm[1] = (char)('0' + i / 10u);
        nm[2] = (char)('0' + i % 10u);
        memcpy(nm + 3, ".jngp", 6);
        f->name = nm;
        f->flags = PLAT_FF_READ | PLAT_FF_WRITE | PLAT_FF_DELETE | PLAT_FF_PLAYING;
        f->size = ub_used(&ui.bank, file_slot(i)) ? PF_SIZE : 0u;
    }
    f->kind = PLAT_FK_PRESET;
    f->room = PF_MAX;
    return 0;
}

int app_file_read(uint32_t i, uint32_t off, uint8_t *dst, uint32_t n)
{
    static uint8_t tx[PF_SIZE];
    if (i > (uint32_t)UB_SLOTS || off > PF_SIZE || n > PF_SIZE - off) return -1;
    if (i == 0) {
        const char *cat = ui.preset_idx < preset_factory_count() ? preset_factory_category(ui.preset_idx) : "USER";
        pf_encode(tx, ui.preset.name, cat, ui.vals);
    } else {
        preset_t p;
        if (!ub_used(&ui.bank, file_slot(i))) return -1;
        ub_get(&ui.bank, file_slot(i), &p);
        pf_encode(tx, p.name, "USER", p.values);
    }
    memcpy(dst, tx + off, n);
    return 0;
}

int app_file_begin(uint32_t i, uint32_t size) { return i <= (uint32_t)UB_SLOTS && size <= PF_MAX ? 0 : -1; }

int app_file_write(uint32_t i, uint32_t off, const uint8_t *src, uint32_t n)
{
    if (i > (uint32_t)UB_SLOTS || off > PF_MAX || n > PF_MAX - off) return -1;
    memcpy(file_rx + off, src, n);
    return 0;
}

int app_file_commit(uint32_t i, uint32_t size, uint32_t crc)
{
    char name[13];
    float v[P_COUNT];
    (void)crc;                           /* (checked by the platform) */
    if (i > (uint32_t)UB_SLOTS || pf_decode(file_rx, size, name, 0, v)) return -1;
    if (i == 0) {
        ui_load_sound(&ui, name, v);
        return 0;
    }
    if (!ub_store(&ui.bank, file_slot(i), name, v)) return -1;
    ui_say(&ui, "SAVED FROM THE COMPUTER", name, 1200u);
    return 0;
}

int app_file_delete(uint32_t i) { return i >= 1u && i <= (uint32_t)UB_SLOTS && ub_clear(&ui.bank, file_slot(i)) ? 0 : -1; }
int app_file_busy(void) { return 0; }   /* (every file has PLAT_FF_PLAYING: a sound changes as it plays) */

/* Parameters: id = the parameter's number (params.h, append-only); the group its page; values in the unit the screen
 * shows where they are whole (%, st, Hz, ms, BPM ...), tenths of a dB, hundredths of a slow Hz; choices by index */
static int8_t param_page[P_COUNT];   /* the page each is on (param_pages, at start) */

static void param_pages(void)
{
    int pg, k;
    for (k = 0; k < P_COUNT; ++k) param_page[k] = -1;
    for (pg = 0; pg < JP_NUM_PAGES; ++pg)
        for (k = 0; k < 4; ++k) {
            if (JP_PAGES[pg].main[k] >= 0 && param_page[JP_PAGES[pg].main[k]] < 0) param_page[JP_PAGES[pg].main[k]] = (int8_t)pg;
            if (JP_PAGES[pg].alt[k] >= 0 && param_page[JP_PAGES[pg].alt[k]] < 0) param_page[JP_PAGES[pg].alt[k]] = (int8_t)pg;
        }
}

static float param_scale(int id, const char **unit)
{
    const jp_info_t *p = &JP[id];
    switch (p->unit) {
    case U_PCT: case U_BIPCT: *unit = "%"; return 100.0f;
    case U_SEMI: *unit = "st"; return 1.0f;
    case U_CENT: *unit = "ct"; return 1.0f;
    case U_HZ: if (p->lo >= 20.0f) { *unit = "Hz"; return 1.0f; } *unit = "1/100 Hz"; return 100.0f;
    case U_TIME: *unit = "ms"; return 1000.0f;
    case U_DB: *unit = "1/10 dB"; return 10.0f;
    case U_OCT: *unit = "oct"; return 1.0f;
    case U_BPM: *unit = "BPM"; return 1.0f;
    case U_BITS: *unit = "bit"; return 1.0f;
    default: *unit = 0; return 1.0f;
    }
}
static int32_t rnd(float v) { return (int32_t)(v < 0.0f ? v - 0.5f : v + 0.5f); }

int app_param(uint32_t i, plat_param_t *p)
{
    const jp_info_t *j;
    if (i >= (uint32_t)P_COUNT) return -1;
    j = &JP[i];
    p->id = (uint16_t)i;
    p->group = (uint8_t)(param_page[i] < 0 ? JP_NUM_PAGES : param_page[i]);
    p->flags = 0;
    p->name = j->label;
    if (jp_is_enum((int)i)) {
        p->type = PLAT_PT_ENUM;
        p->min = 0;
        p->max = j->steps - 1;
        p->def = jp_enum((int)i, j->def);
        p->unit = 0;
        p->labels = j->names;
    } else {
        const char *unit;
        const float sc = param_scale((int)i, &unit);
        p->type = PLAT_PT_NUMBER;
        p->min = rnd(j->lo * sc);
        p->max = rnd(j->hi * sc);
        p->def = rnd(jp_map((int)i, j->def) * sc);
        p->unit = unit;
        p->labels = 0;
    }
    return 0;
}

const char *app_param_group(uint32_t g)
{
    if (g < (uint32_t)JP_NUM_PAGES) return JP_PAGES[g].name;
    return g == (uint32_t)JP_NUM_PAGES ? "OTHER" : 0;
}

int32_t app_param_get(uint32_t i)
{
    const char *unit;
    if (i >= (uint32_t)P_COUNT) return 0;
    if (jp_is_enum((int)i)) return jp_enum((int)i, ui.vals[i]);
    return rnd(jp_map((int)i, ui.vals[i]) * param_scale((int)i, &unit));
}

int32_t app_param_set(uint32_t i, int32_t v)
{
    const char *unit;
    if (i >= (uint32_t)P_COUNT) return 0;
    if (jp_is_enum((int)i)) ui_param_external(&ui, (int)i, jp_unmap((int)i, (float)v));
    else ui_param_external(&ui, (int)i, jp_unmap((int)i, (float)v / param_scale((int)i, &unit)));
    return app_param_get(i);
}

/* ------------------------------------------------------------- MIDI */
static uint32_t clk_t24[NPORTS];         /* the last clock tick's arrival, per port */
static int clk_port = -1;                /* the port the clock comes from (the first one heard) */
static uint32_t clk_heard;

static void midi_in(void)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        const uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = (pkt >> 24) & 0x7Fu;
        const uint32_t type = st & 0xF0u;
        eng_event_t ev;
        if (st >= 0xF8u) {               /* real time: MIDI clock and transport (USB, TRS from the SP-404, BLE) */
            const int p = port >= 0 && port < NPORTS ? port : 0;
            if (clk_port >= 0 && p != clk_port && plat_ms() - clk_heard < 1000u) continue;   /* one master */
            ev.a = 0; ev.b = 0; ev.f = 0.0f;
            if (st == 0xF8u) {
                const uint32_t t = plat_midi_in_t24(), dt = t - clk_t24[p];
                ev.type = EV_CLOCK;
#ifdef PLAT_HOST
                ev.f = 0.0f;             /* (the simulator's ticks24 is wall time: the engine measures instead) */
                (void)dt;
#else
                ev.f = clk_port == p && dt > 0u && dt < 3000000u ? (float)dt * (1.0f / 24000000.0f) : 0.0f;
#endif
                clk_t24[p] = t;
                clk_port = p;
                clk_heard = plat_ms();
                eng_post(&eng, &ev);
            } else if (st == 0xFAu) { ev.type = EV_START; eng_post(&eng, &ev); }
            else if (st == 0xFBu) { ev.type = EV_CONTINUE; eng_post(&eng, &ev); }
            else if (st == 0xFCu) { ev.type = EV_STOP; eng_post(&eng, &ev); }
            continue;
        }
        if (type == 0x90u && d2) {
            eng_note_on(&eng, (int)d1, (int)d2);
            ui_note_activity(&ui);
        } else if (type == 0x80u || type == 0x90u) {
            eng_note_off(&eng, (int)d1);
        } else if (type == 0xB0u) {
            if (d1 == 1u) {
                ev.type = EV_MOD_WHEEL; ev.a = 0; ev.b = 0; ev.f = (float)d2 / 127.0f;
                eng_post(&eng, &ev);
            } else if (d1 == 64u) {
                ev.type = EV_SUSTAIN; ev.a = 0; ev.b = 0; ev.f = d2 >= 64u ? 1.0f : 0.0f;
                eng_post(&eng, &ev);
            } else if (d1 == 120u || d1 == 123u) {
                app_panic();
            } else {
                const int id = jp_param_for_cc((int)d1);
                if (id >= 0) ui_param_external(&ui, id, (float)d2 / 127.0f);
            }
        } else if (type == 0xE0u) {
            ev.type = EV_BEND; ev.a = 0; ev.b = 0;
            ev.f = ((float)(d1 | d2 << 7) - 8192.0f) / 8192.0f;
            eng_post(&eng, &ev);
        } else if (type == 0xC0u) {
            ui_preset_load(&ui, (int)d1 % ui_preset_slots());
        }
    }
}

/* ------------------------------------------------------------- panel */
static uint32_t keys_held, btn_held;
static int8_t key_note[NKEYS];           /* the note each held key started (an octave change keeps it) */
static int hold_on;

static void hold_set(int on)
{
    eng_event_t ev = {EV_SUSTAIN, 0, 0, on ? 1.0f : 0.0f};
    hold_on = on;
    ui.hold = on;
    eng_post(&eng, &ev);
}

static int is_fx_page(int p)
{
    return p == PG_CHORUS || p == PG_DELAY || p == PG_REVERB || p == PG_LOFI || p == PG_BASSFX || p == PG_OUTFLT;
}

static void arp_set(int id, int on)
{
    ui_param_external(&ui, id, on ? 1.0f : 0.0f);
}

/* SEQ: chord memory. Keys held: the lowest is the root, up to 3 above it become the chord. None: on / off */
static void chord_button(void)
{
    int notes[NKEYS], n = 0, i, j;
    uint32_t k;
    for (k = 0; k < NKEYS; k++)
        if (keys_held >> k & 1u) {
            const int note = key_note[k];
            for (i = n; i > 0 && notes[i - 1] > note; i--) notes[i] = notes[i - 1];
            notes[i] = note;
            n++;
        }
    for (i = 1, j = 1; i < n; i++)   /* drop repeats */
        if (notes[i] != notes[j - 1]) notes[j++] = notes[i];
    if (n > 1) n = j;
    if (n > 1) {
        char t[24];
        int m = 0;
        for (i = 0; i < 3; i++) {
            const int iv = i + 1 < n ? clamp(notes[i + 1] - notes[0], 0, CHD_STEPS - 1) : 0;
            ui_param_external(&ui, CHD_2 + i, (float)iv / (float)(CHD_STEPS - 1));
            if (iv) {
                if (m) t[m++] = ' ';
                t[m++] = '+';
                if (iv >= 10) t[m++] = (char)('0' + iv / 10);
                t[m++] = (char)('0' + iv % 10);
            }
        }
        t[m] = 0;
        arp_set(CHD_ON, 1);
        ui_say(&ui, "CHORD LEARNED", t, 900u);
    } else {
        const int on = !jp_enum(CHD_ON, ui.vals[CHD_ON]);
        arp_set(CHD_ON, on);
        ui_say(&ui, "CHORD", on ? "ON" : "OFF", 600u);
    }
    if (ui.page != PG_CHORD) ui_page_set(&ui, PG_CHORD);
}

static uint32_t home_at;                 /* HOME went down: held 2 s = the tour */
static uint32_t rec_at;                  /* REC taps on ABOUT */
static int rec_taps;
static int home_long;

static void button(uint32_t k)
{
    if (intro_on) {                      /* the boot screen asks: EDIT = the tutorial, HOME = play. Nothing else */
        if (k == B_EDIT || k == B_HOME) {
            intro_go = 1;
            intro_tour = k == B_EDIT;
        }
        return;
    }
    if (egg_on) { egg_on = 0; return; }  /* any button: back to ABOUT */
    if (ui.page == UI_ABOUT_PAGE && k == B_REC) {   /* REC three times on ABOUT: the egg */
        rec_taps = plat_ms() - rec_at < 700u ? rec_taps + 1 : 1;
        rec_at = plat_ms();
        if (rec_taps >= 3) { rec_taps = 0; egg_on = 1; egg_t0 = plat_ms(); }
        return;
    }
    if (tour != TOUR_OFF && k == B_HOME) {
        tour_go(tour == TOUR_SAVE ? TOUR_BYE : TOUR_OFF);
        return;
    }
    if (k == B_SAVE) tour_event(TE_SAVE);
    if (k == B_SEL || k == B_ENV || k == B_LFO || k == B_FX || k == B_GLO || k == B_HOME) tour_event(TE_PAGE);
    switch (k) {
    case B_SEL: ui_page_set(&ui, ui.page == PG_OSC1 || ui.page == PG_OSC2 ? ui.page : PG_OSC1); break;
    case B_ENV: ui_page_set(&ui, ui.page == PG_AMPENV || ui.page == PG_FLTENV ? ui.page : PG_AMPENV); break;
    case B_LFO:
        if (ui.page == PG_LFO) ui_page_set(&ui, PG_LFO);            /* -> PITCH DN */
        else if (ui.page == PG_PITCHDN) ui_page_set(&ui, PG_PITCHDN);   /* -> PITCH UP */
        else if (ui.page == PG_PITCHUP) ui_page_set(&ui, PG_PITCHUP);   /* -> LFO */
        else ui_page_set(&ui, PG_LFO);
        break;
    case B_FX: ui_page_set(&ui, is_fx_page(ui.page) ? ui.page : PG_CHORUS); break;
    case B_GLO: ui_page_set(&ui, ui.page == PG_MASTER || ui.page == UI_ABOUT_PAGE ? ui.page : PG_MASTER); break;
    case B_HOME:
        if (ui.mode != UI_NORMAL) ui_save_cancel(&ui);
        else if (ui.page != PG_FILTER) ui_page_set(&ui, PG_FILTER);
        break;
    case B_EDIT: ui_alt_toggle(&ui); break;
    case B_SAVE: ui_save_press(&ui); break;
    case B_PLAY: hold_set(!hold_on); ui_say(&ui, "HOLD", hold_on ? "ON" : "OFF", 600u); break;
    case B_REC:
        set.color = (uint8_t)((set.color + 1u) % N_COLORS);
        settings_touch();
        ui_say(&ui, "THEME", THEMES[set.color].name, 700u);
        break;
    case B_OCTDN:
    case B_OCTUP: {
        if (ui.mode == UI_SAVE_NAME && k == B_OCTDN) { ui_name_backspace(&ui); break; }
        const int o = clamp(set.octave + (k == B_OCTUP ? 1 : -1), -2, 2);
        char t[4] = {'O', o < 0 ? '-' : '+', (char)('0' + (o < 0 ? -o : o)), 0};
        if (o != set.octave) {
            set.octave = (int8_t)o;
            ui.octave = o;
            settings_touch();
        }
        ui_say(&ui, "OCTAVE", t + 1, 500u);
    } break;
    case B_ARP: {
        const int on = !jp_enum(ARP_ON, ui.vals[ARP_ON]);
        arp_set(ARP_ON, on);
        if (on && ui.page != PG_ARP) ui_page_set(&ui, PG_ARP);
        ui_say(&ui, "ARPEGGIATOR", on ? "ON" : "OFF", 600u);
    } break;
    case B_SEQ: chord_button(); break;
    default: break;
    }
}

static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;
    midi_in();
    touch_poll();
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {        /* key 0 is F3 (MIDI 53) */
        const uint32_t bit = 1u << k;
        if ((keys & bit) && !(keys_held & bit)) {
            const int note = 53 + (int)k + 12 * set.octave;
            const uint32_t v = touch_vel(k) ? touch_vel(k) : 100u;
            key_note[k] = (int8_t)note;
            egg_on = 0;                  /* any key ends the easter egg */
            tour_event(TE_KEY);
            eng_note_on(&eng, note, (int)v);
            ui_note_activity(&ui);
            plat_midi_send(0x09u | 0x90u << 8 | (uint32_t)note << 16 | v << 24, TO_USB | TO_BLE);
        } else if (!(keys & bit) && (keys_held & bit)) {
            const int note = key_note[k];
            eng_note_off(&eng, note);
            plat_midi_send(0x08u | 0x80u << 8 | (uint32_t)note << 16, TO_USB | TO_BLE);
        }
    }
    keys_held = keys;
    for (k = 0; k < NB; k++)
        if ((btn >> k & 1u) && !(btn_held >> k & 1u)) button(k);
    if ((btn >> B_HOME & 1u) && !(btn_held >> B_HOME & 1u)) { home_at = plat_ms(); home_long = 0; }
    if ((btn >> B_HOME & 1u) && !home_long && plat_ms() - home_at > 2000u && !intro_on) {
        home_long = 1;
        if (ui.mode != UI_NORMAL) ui_save_cancel(&ui);
        tour_go(TOUR_KEYS);
    }
    btn_held = btn;
    if (intro_on) {                      /* the boot screen waits for EDIT or HOME: the encoders' turns are dropped */
        for (k = 0; k < NE; k++) (void)plat_enc((int)k);
        return;
    }
    if (egg_on) {                        /* a knob turned ends the easter egg too */
        for (k = 0; k < NE; k++)
            if (plat_enc((int)k)) egg_on = 0;
        return;
    }
    for (k = 0; k < 4; k++)
        if ((e = plat_enc((int)(EN_K1 + k))) != 0) {
            ui_knob_turn(&ui, (int)k, (int)e);
            tour_event(TE_KNOB);
        }
    if ((e = plat_enc(EN_SELECT)) != 0) { ui_page_step(&ui, (int)e); tour_event(TE_PAGE); }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        if (ui.mode != UI_NORMAL) ui_save_encoder(&ui, (int)e);
        else { ui_preset_step(&ui, (int)e); tour_event(TE_PRESET); }
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        if (ui.mode == UI_SAVE_NAME) ui_save_encoder(&ui, (int)e);
        else ui_wave_step(&ui, (int)e);
    }
}

void app_input_only(void) { input(); }

/* ------------------------------------------------------------- lights */
static void lights(void)
{
    uint32_t b = 0;
    switch (ui.page) {
    case PG_OSC1: case PG_OSC2: b |= 1u << B_SEL; break;
    case PG_AMPENV: case PG_FLTENV: b |= 1u << B_ENV; break;
    case PG_LFO: case PG_PITCHDN: case PG_PITCHUP: b |= 1u << B_LFO; break;
    case PG_CHORUS: case PG_BASSFX: case PG_DELAY: case PG_REVERB: case PG_LOFI: case PG_OUTFLT: b |= 1u << B_FX; break;
    case PG_MASTER: case UI_ABOUT_PAGE: b |= 1u << B_GLO; break;
    case PG_FILTER: b |= 1u << B_HOME; break;
    default: break;
    }
    if (jp_enum(ARP_ON, ui.vals[ARP_ON])) b |= 1u << B_ARP;
    if (jp_enum(CHD_ON, ui.vals[CHD_ON])) b |= 1u << B_SEQ;
    if (ui.alt) b |= 1u << B_EDIT;
    if (ui.edited || ui.mode != UI_NORMAL) b |= 1u << B_SAVE;
    if (hold_on) b |= 1u << B_PLAY;
    if (set.octave < 0) b |= 1u << B_OCTDN;
    if (set.octave > 0) b |= 1u << B_OCTUP;
    plat_lights(b | btn_held, keys_held, 0, 0, 1);
}

void app_ui_init(void)
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    rows_valid = 0;
    intro_t0 = plat_ms();
    intro_on = 1;
    intro_go = intro_tour = intro_wiping = 0;
    egg_on = 0;
    tour_go(TOUR_OFF);
}

static uint32_t arp_seen;

void app_frame(void)
{
    ui_meters_t m;
    input();
    m.l = eng.meter_l;
    m.r = eng.meter_r;
    m.amp = eng.meter_amp;
    m.flt = eng.meter_flt;
    m.gr = eng.meter_gr;
    m.cpu = (int)plat_cpu_pct();
    ui_set_meters(&ui, &m);
    ui_tick(&ui, plat_ms());
    if (eng.arp_ticks != arp_seen) { arp_seen = eng.arp_ticks; tour_event(TE_ARP); }
    if (ui.tour_request) {               /* EDIT x3 on ABOUT */
        ui.tour_request = 0;
        ui_page_set(&ui, PG_OSC1);
        tour_go(TOUR_KEYS);
    }
    if (tour == TOUR_BYE && plat_ms() - tour_at > 3500u) tour_go(TOUR_OFF);
    view_frame(plat_ms(), set.color);
    lights();
    if (set_dirty && plat_ms() - set_changed_at > 3000u) {   /* the octave and colour, kept */
        set_dirty = 0;
        plat_store_save(OBJ_SETTINGS, &set, sizeof set);
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "page")) *got = ui.page;
    else if (!strcmp(what, "alt")) *got = ui.alt;
    else if (!strcmp(what, "preset")) *got = ui.preset_idx;
    else if (!strcmp(what, "octave")) *got = set.octave;
    else if (!strcmp(what, "hold")) *got = hold_on;
    else if (!strcmp(what, "edited")) *got = ui.edited;
    else if (!strcmp(what, "users")) *got = ub_count(&ui.bank);
    else if (!strcmp(what, "mode")) *got = ui.mode;
    else if (!strcmp(what, "arp")) *got = jp_enum(ARP_ON, ui.vals[ARP_ON]);
    else if (!strcmp(what, "arpticks")) *got = eng.arp_ticks > 0;
    else if (!strcmp(what, "tour")) *got = tour;
    else if (!strcmp(what, "intro")) *got = intro_on;
    else if (!strcmp(what, "theme")) *got = set.color;
    else if (!strcmp(what, "egg")) *got = egg_on;
    else if (!strcmp(what, "tempo")) *got = (int)(eng.tempo_now + 0.5f);
    else if (!strcmp(what, "ext")) *got = eng.clock_ext;
    else if (!strcmp(what, "chord")) *got = jp_enum(CHD_ON, ui.vals[CHD_ON]);
    else if (!strcmp(what, "chord2")) *got = jp_enum(CHD_2, ui.vals[CHD_2]);
    else if (!strcmp(what, "chord3")) *got = jp_enum(CHD_3, ui.vals[CHD_3]);
    else if (!strcmp(what, "lfosync")) *got = jp_enum(LFO_SYNC, ui.vals[LFO_SYNC]);
    else if (!strcmp(what, "sub")) *got = (int)(ui.vals[SUB_LEVEL] * 100.0f + 0.5f);
    else if (!strcmp(what, "notes")) {
        int i, n = 0;
        for (i = 0; i < ENG_VOICES; i++) n += eng.voices[i].gate;
        *got = n;
    } else return 0;
    return 1;
}
#endif
