#include "ui.h"
#include "dsp.h"
#include "jngl_config.h"


static void copy_str(char *d, const char *s, int max)
{
    int i = 0;
    for (; s && s[i] && i < max - 1; ++i) d[i] = s[i];
    d[i] = 0;
}

/* ================================================================ state */
void ui_preset_label(int index, char *o)
{
    const int f = preset_factory_count();
    const int user = index >= f;
    const int n = (user ? index - f : index) + 1;
    o[0] = user ? 'U' : 'P';
    o[1] = (char)('0' + n / 10);
    o[2] = (char)('0' + n % 10);
    o[3] = 0;
}
int ui_preset_slots(void) { return preset_factory_count() + UB_SLOTS; }

int ui_preset_find(const char *name)
{
    int i, k;
    preset_t p;
    for (i = 0; i < preset_factory_count(); ++i) {
        preset_factory(i, &p);
        for (k = 0; name[k] && p.name[k] == name[k]; ++k) {}
        if (!name[k] && !p.name[k]) return i;
    }
    return 0;
}

const char *ui_preset_category(const ui_t *u, int index)
{
    (void)u;
    return preset_factory_category(index);
}

const char *ui_preset_name_at(const ui_t *u, int index)
{
    static preset_t tmp;
    const int f = preset_factory_count();
    if (index < f) { preset_factory(index, &tmp); return tmp.name; }
    if (index - f < UB_SLOTS && ub_used(&u->bank, index - f)) return ub_name(&u->bank, index - f);
    return 0;
}

static int preset_exists(const ui_t *u, int index);
int ui_preset_exists(const ui_t *u, int index) { return preset_exists(u, index); }
static int preset_exists(const ui_t *u, int index)
{
    const int f = preset_factory_count();
    if (index < 0 || index >= ui_preset_slots()) return 0;
    return index < f || ub_used(&u->bank, index - f);
}

int ui_slot_param(const ui_t *u, int i)
{
    if (u->page >= JP_NUM_PAGES) return JP_NONE;
    return u->alt ? JP_PAGES[u->page].alt[i] : JP_PAGES[u->page].main[i];
}

int ui_alt_any(const ui_t *u)
{
    int i, any = 0;
    if (u->page >= JP_NUM_PAGES) return 0;
    for (i = 0; i < 4; ++i) any |= JP_PAGES[u->page].alt[i] != JP_NONE;
    return any;
}

static void set_value(ui_t *u, int id, float n)
{
    n = jp_quantize(id, n);
    if (u->vals[id] == n) return;
    u->vals[id] = n;
    u->edited = 1;
    if (u->on_param) u->on_param(u->ctx, id, n);
}

static void send_all(ui_t *u)
{
    int i;
    if (!u->on_param) return;
    for (i = 0; i < P_COUNT; ++i) u->on_param(u->ctx, i, u->vals[i]);
}

void ui_say(ui_t *u, const char *a, const char *b, uint32_t ms)
{
    copy_str(u->toast[0], a, 24);
    copy_str(u->toast[1], b, 24);
    u->toast_until = u->now + (ms ? ms : 900u);
}

void ui_init(ui_t *u, ui_param_fn on_param, ui_note_fn on_note, void *ctx, const ub_io_t *storage)
{
    int i;
    uint8_t *p = (uint8_t *)u;
    for (i = 0; i < (int)sizeof(*u); ++i) p[i] = 0;
    u->on_param = on_param;
    u->on_note = on_note;
    u->ctx = ctx;
    u->touched = -1;
    u->meters.cpu = -1;
    ub_init(&u->bank, storage);
    ui_preset_load(u, ui_preset_find("REESE"));   /* boot into the sound that started it all */
    u->toast_until = 0;
}

void ui_set_meters(ui_t *u, const ui_meters_t *m) { u->meters = *m; }
void ui_note_activity(ui_t *u) { u->note_flash_until = u->now + 80u; }

/* ================================================================ inputs */
static const char NAME_CHARS[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-+.#!/*_";
#define NUM_NAME_CHARS ((int)sizeof(NAME_CHARS) - 1)
static int char_index(char c)
{
    int i;
    for (i = 0; i < NUM_NAME_CHARS; ++i)
        if (NAME_CHARS[i] == c) return i;
    return 0;
}

void ui_tick(ui_t *u, uint32_t ms)
{
    u->now = ms;
    if (!u->booted) { u->booted = 1; u->boot_at = ms; }
}

static void touch(ui_t *u, int i)
{
    u->touched = i;
    u->touched_at = u->now;
}

void ui_knob_turn(ui_t *u, int i, int d)
{
    int id;
    float step;
    if (i < 0 || i > 3 || d == 0) return;
    if (u->mode == UI_SAVE_SLOT) { if (i == 0) ui_save_encoder(u, d); return; }
    if (u->mode == UI_SAVE_NAME) {
        if (i == 0) ui_name_cursor(u, d);
        else ui_save_encoder(u, d);
        return;
    }
    id = ui_slot_param(u, i);
    if (id == JP_NONE) return;
    if (id == LFO_RATE && jp_enum(LFO_SYNC, u->vals[LFO_SYNC]) != LS_FREE) {   /* synced: RATE steps the note value */
        const float st = 1.0f / (float)(JP[LFO_SYNC].steps - 1);
        float nv = u->vals[LFO_SYNC] + st * (float)(d > 0 ? 1 : -1);
        if (nv < st * 0.5f) nv = st;   /* stays synced: ALT > SYNC goes back to FREE */
        set_value(u, LFO_SYNC, nv);
        touch(u, i);
        return;
    }
    if (JP[id].steps > 1) step = 1.0f / (float)(JP[id].steps - 1);   /* one choice a detent */
    else step = (d > 2 || d < -2) ? 0.025f : 0.005f;                 /* fast turns go 5x further */
    set_value(u, id, u->vals[id] + step * (float)d);
    touch(u, i);
    if (id == O1_WAVE || id == O2_WAVE) { u->wave_view_id = id; u->wave_view_until = u->now + 1400u; }
}

void ui_page_step(ui_t *u, int d)
{
    int p;
    if (d == 0) return;
    if (u->mode != UI_NORMAL) { ui_save_encoder(u, d); return; }
    p = u->page + d;
    while (p < 0) p += UI_TOTAL_PAGES;
    u->page = p % UI_TOTAL_PAGES;
    u->alt = 0;
    u->touched = -1;
    u->egg_taps = 0;
}

void ui_page_set(ui_t *u, int page)
{
    /* a page button pressed on its own page goes to its partner */
    /* FX: CHORUS -> DELAY -> REVERB -> LO-FI -> BASS FX -> OUT FILTER -> CHORUS */
    static const int8_t partner[UI_TOTAL_PAGES] = {PG_OSC2, PG_OSC1, PG_PITCHDN, PG_FILTER, PG_FLTENV, PG_AMPENV,
                                                   PG_PITCHUP, PG_LFO, PG_DELAY, PG_OUTFLT, UI_ABOUT_PAGE, PG_CHORD,
                                                   PG_REVERB, PG_LOFI, PG_BASSFX, PG_CHORUS, PG_ARP, PG_MASTER};
    if (u->mode != UI_NORMAL) return;
    if (page < 0 || page >= UI_TOTAL_PAGES) return;
    if (u->page == page) page = partner[page];
    u->page = page;
    u->alt = 0;
    u->touched = -1;
    u->egg_taps = 0;
}

void ui_alt_toggle(ui_t *u)
{
    if (u->mode != UI_NORMAL) return;
    if (u->page == UI_ABOUT_PAGE) { ui_egg_tap(u); return; }
    if (!ui_alt_any(u)) { ui_say(u, "NO ALT", JP_PAGES[u->page].name, 0); return; }
    u->alt = !u->alt;
    u->touched = -1;
}

void ui_egg_tap(ui_t *u)
{
    if (u->page != UI_ABOUT_PAGE) return;
    u->egg_taps = (u->now - u->egg_tap_at < 600u) ? u->egg_taps + 1 : 1;
    u->egg_tap_at = u->now;
    if (u->egg_taps >= 3) { u->egg_taps = 0; u->tour_request = 1; }   /* three quick taps: the tour */
}

void ui_preset_step(ui_t *u, int d)
{
    const int n = ui_preset_slots();
    int i = u->preset_idx, tries;
    if (u->mode != UI_NORMAL || d == 0) return;
    for (tries = 0; tries < n; ++tries) {   /* skip empty user slots */
        i = ((i + d) % n + n) % n;
        if (preset_exists(u, i)) break;
    }
    ui_preset_load(u, i);
}

void ui_preset_load(ui_t *u, int index)
{
    const int f = preset_factory_count();
    char num[4];
    int i;
    if (!preset_exists(u, index)) return;
    u->preset_idx = index;
    if (index < f) preset_factory(index, &u->preset);
    else ub_get(&u->bank, index - f, &u->preset);
    {
        /* the player's, not the preset's: the tempo and the OUT FILTER stay as they are */
        static const int8_t KEEP[] = {ARP_TEMPO, GF_TYPE, GF_CUTOFF, GF_RESO, GF_MOD};
        float kept[sizeof(KEEP)];
        int k;
        for (k = 0; k < (int)sizeof(KEEP); ++k) kept[k] = u->vals[KEEP[k]];
        for (i = 0; i < P_COUNT; ++i) u->vals[i] = u->preset.values[i];
        if (u->keep_tempo)
            for (k = 0; k < (int)sizeof(KEEP); ++k) u->vals[KEEP[k]] = kept[k];
        u->keep_tempo = 1;
    }
    u->browse_until = u->now + 1500u;
    send_all(u);
    u->edited = 0;
    ui_preset_label(index, num);
    ui_say(u, num, u->preset.name, 0);
}

void ui_load_sound(ui_t *u, const char *name, const float *values)
{
    int i;
    copy_str(u->preset.name, name, 13);
    for (i = 0; i < P_COUNT; ++i) u->preset.values[i] = u->vals[i] = jp_quantize(i, values[i]);
    send_all(u);
    u->edited = 1;
    ui_say(u, "FROM THE COMPUTER", u->preset.name, 1200u);
}

void ui_param_external(ui_t *u, int id, float n)
{
    int i;
    if (id < 0 || id >= P_COUNT) return;
    set_value(u, id, n);
    for (i = 0; i < 4; ++i)
        if (ui_slot_param(u, i) == id) touch(u, i);
}

void ui_wave_step(ui_t *u, int d)
{
    const int id = u->page == PG_OSC2 ? O2_WAVE : O1_WAVE;
    char name[12];
    if (u->mode != UI_NORMAL || d == 0) return;
    set_value(u, id, u->vals[id] + (float)d / (float)(W_TOTAL - 1));
    jp_format(id, u->vals[id], name);
    ui_say(u, id == O2_WAVE ? "OSC 2 WAVE" : "OSC 1 WAVE", name, 700u);
    u->wave_view_id = id;
    u->wave_view_until = u->now + 1400u;
}

/* ---- save / name ---- */
static void begin_naming(ui_t *u)
{
    int i = 0;
    u->mode = UI_SAVE_NAME;
    for (; u->preset.name[i] && i < 12; ++i) u->name_buf[i] = u->preset.name[i];
    for (; i < 12; ++i) u->name_buf[i] = ' ';
    u->name_buf[12] = 0;
    u->name_cur = 0;
    u->name_fresh = 1;
}

static void commit_save(ui_t *u)
{
    char name[13], lbl[4];
    int len = 12, i, ok;
    while (len > 0 && u->name_buf[len - 1] == ' ') --len;
    for (i = 0; i < len; ++i) name[i] = u->name_buf[i];
    name[len] = 0;
    ui_preset_label(preset_factory_count() + u->save_slot, lbl);
    if (len == 0) {   /* no name: "USER 05" */
        copy_str(name, "USER ", 13);
        name[5] = lbl[1];
        name[6] = lbl[2];
        name[7] = 0;
    }
    ok = ub_store(&u->bank, u->save_slot, name, u->vals);
    u->mode = UI_NORMAL;
    if (ok) {
        u->preset_idx = preset_factory_count() + u->save_slot;
        copy_str(u->preset.name, name, 13);
        u->edited = 0;
        ui_say(u, "SAVED", lbl, 0);
    } else {
        ui_say(u, "SAVE FAILED", lbl, 1500u);
    }
}

void ui_save_press(ui_t *u)
{
    const int f = preset_factory_count();
    if (u->mode == UI_NORMAL) {
        u->mode = UI_SAVE_SLOT;
        u->save_slot = u->preset_idx >= f ? u->preset_idx - f : ub_first_free(&u->bank);
    } else if (u->mode == UI_SAVE_SLOT) {
        begin_naming(u);
    } else {
        commit_save(u);
    }
}

void ui_save_cancel(ui_t *u)
{
    if (u->mode == UI_NORMAL) return;
    u->mode = UI_NORMAL;
    ui_say(u, "SAVE CANCELLED", "", 0);
}

void ui_save_encoder(ui_t *u, int d)
{
    if (u->mode == UI_SAVE_SLOT) {
        u->save_slot = ((u->save_slot + d) % UB_SLOTS + UB_SLOTS) % UB_SLOTS;
    } else if (u->mode == UI_SAVE_NAME && u->name_cur < 12) {
        const int c = char_index(u->name_buf[u->name_cur]) + d;
        u->name_fresh = 0;
        u->name_buf[u->name_cur] = NAME_CHARS[((c % NUM_NAME_CHARS) + NUM_NAME_CHARS) % NUM_NAME_CHARS];
    }
}

void ui_name_cursor(ui_t *u, int d)
{
    if (u->mode != UI_SAVE_NAME) return;
    u->name_cur = u->name_cur + d < 0 ? 0 : (u->name_cur + d > 12 ? 12 : u->name_cur + d);
}

void ui_name_key(ui_t *u, char c)
{
    int i;
    if (u->mode != UI_SAVE_NAME) return;
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    if (u->name_fresh) {   /* the first typed key replaces the old name */
        for (i = 0; i < 12; ++i) u->name_buf[i] = ' ';
        u->name_cur = 0;
    }
    u->name_fresh = 0;
    if (u->name_cur < 12) {
        u->name_buf[u->name_cur] = NAME_CHARS[char_index(c)];
        if (u->name_cur < 11) ++u->name_cur;
    }
}

void ui_name_backspace(ui_t *u)
{
    if (u->mode != UI_SAVE_NAME) return;
    if (u->name_cur > 0 && (u->name_cur == 12 || u->name_buf[u->name_cur] == ' ')) --u->name_cur;
    if (u->name_cur < 12) u->name_buf[u->name_cur] = ' ';
}
