/* JNGL-1's FM-1 screen: native 240 x 240 colour. Included by app.c (fm1-base's unity build: gfx.c's canvas,
 * cv_text and the Barlow faces are in scope). A frame is drawn only when something on it changed, in three bands of
 * 80 rows (the canvas is one band: APP_CANVAS_PX), and only the rows that changed go to the panel.
 *
 * Look: the synth pages borrow the 2005 VST's panel (bevelled boxes, round knobs, an LCD); the boot, the tutorial and
 * ABOUT are a '97 record sleeve. Everything wears the theme REC picks. Floats only (no double, no libm: jmath.h). */
#include "art.h"
#include "fonts.h"

/* ================================================================== themes */
typedef struct {
    const char *name;
    uint16_t bg0, bg1;          /* the panel, top to bottom */
    uint16_t box, box_hi, box_lo, band;
    uint16_t title, label, value, accent, accent2;
    uint16_t lcd, lcd_text, lcd_dim, grid, trace, trace2;
    uint16_t led_on, led_off;
    uint16_t knob0, knob1, rim, ptr, track;
} theme_t;

/* name, bg0, bg1, box, box_hi, box_lo, band, title, label, value, accent, accent2, lcd, lcd_text, lcd_dim, grid,
 * trace, trace2, led_on, led_off, knob0, knob1, rim, ptr, track. The first is the default. */
static const theme_t THEMES[] = {
    {"2097", RGB(170, 128, 122), RGB(128, 88, 84), RGB(150, 108, 103), RGB(206, 168, 160), RGB(78, 46, 46),
     RGB(108, 66, 66), RGB(255, 255, 255), RGB(255, 236, 226), RGB(255, 255, 255), RGB(248, 160, 30),
     RGB(255, 236, 130), RGB(54, 28, 32), RGB(255, 236, 220), RGB(170, 120, 112), RGB(84, 50, 54),
     RGB(255, 255, 255), RGB(236, 52, 138), RGB(248, 160, 30), RGB(90, 50, 30), RGB(76, 50, 50), RGB(30, 16, 18),
     RGB(214, 170, 160), RGB(255, 200, 80), RGB(70, 40, 42)},
    {"SYNAPSE", RGB(78, 110, 145), RGB(44, 69, 97), RGB(58, 86, 117), RGB(120, 152, 186), RGB(22, 34, 48),
     RGB(36, 56, 80), RGB(236, 242, 250), RGB(214, 226, 240), RGB(255, 255, 255), RGB(255, 140, 26),
     RGB(255, 196, 64), RGB(10, 22, 38), RGB(198, 232, 255), RGB(84, 124, 160), RGB(24, 44, 68),
     RGB(96, 214, 255), RGB(70, 110, 150), RGB(255, 64, 48), RGB(84, 26, 24), RGB(64, 70, 80), RGB(16, 19, 24),
     RGB(140, 150, 162), RGB(255, 255, 255), RGB(22, 32, 46)},
    {"TRACKER", RGB(64, 128, 144), RGB(38, 86, 100), RGB(52, 108, 124), RGB(120, 190, 206), RGB(14, 40, 50),
     RGB(28, 70, 84), RGB(250, 240, 120), RGB(210, 236, 240), RGB(250, 240, 120), RGB(250, 230, 80),
     RGB(120, 230, 255), RGB(0, 8, 16), RGB(250, 240, 120), RGB(70, 130, 140), RGB(10, 36, 46),
     RGB(250, 236, 90), RGB(90, 180, 200), RGB(250, 230, 80), RGB(70, 66, 20), RGB(40, 70, 80), RGB(8, 20, 26),
     RGB(120, 190, 206), RGB(250, 240, 120), RGB(10, 30, 38)},
    {"LOREZ", RGB(0, 0, 0), RGB(0, 0, 0), RGB(0, 0, 0), RGB(190, 190, 190), RGB(70, 70, 70),
     RGB(36, 36, 36), RGB(255, 255, 255), RGB(200, 200, 200), RGB(255, 255, 255), RGB(255, 255, 255),
     RGB(255, 255, 255), RGB(0, 0, 0), RGB(255, 255, 255), RGB(130, 130, 130), RGB(36, 36, 36),
     RGB(255, 255, 255), RGB(110, 110, 110), RGB(255, 255, 255), RGB(50, 50, 50), RGB(34, 34, 34), RGB(0, 0, 0),
     RGB(170, 170, 170), RGB(255, 255, 255), RGB(44, 44, 44)},
    {"JNGL-ST", RGB(255, 255, 255), RGB(255, 255, 255), RGB(255, 255, 255), RGB(110, 110, 110), RGB(190, 190, 190),
     RGB(224, 224, 224), RGB(0, 0, 0), RGB(60, 60, 60), RGB(0, 0, 0), RGB(0, 0, 0),
     RGB(0, 0, 0), RGB(255, 255, 255), RGB(0, 0, 0), RGB(130, 130, 130), RGB(222, 222, 222),
     RGB(0, 0, 0), RGB(150, 150, 150), RGB(0, 0, 0), RGB(210, 210, 210), RGB(230, 230, 230), RGB(255, 255, 255),
     RGB(90, 90, 90), RGB(0, 0, 0), RGB(214, 214, 214)},
};
#define N_THEMES (int)(sizeof(THEMES) / sizeof(THEMES[0]))
#define THEME_LOREZ 3   /* black on white: JNGL-ST, the same inverted */
#define THEME_ST 4
static const theme_t *T = &THEMES[0];

/* the scenery (boot, tutorial, ABOUT) in the theme's colours */
#define S_TOP (T->bg0)
#define S_BOT (T->bg1)
#define S_BAND (T->band)
#define S_LCD (T->lcd)
#define S_TEXT (T->lcd_text)
#define S_DIM (T->lcd_dim)
#define S_CYAN (T->trace)
#define S_ORANGE (T->accent)
#define S_WHITE (T->title)
#define S_INK (T->box_lo)

/* ================================================================== primitives */
static inline uint16_t mix565(uint16_t a, uint16_t b, uint32_t t)   /* t 0..256: a -> b */
{
    const uint32_t ar = a >> 11, ag = (a >> 5) & 63u, ab = a & 31u;
    const uint32_t br = b >> 11, bg = (b >> 5) & 63u, bb = b & 31u;
    return (uint16_t)((((ar * (256u - t) + br * t) >> 8) << 11) | (((ag * (256u - t) + bg * t) >> 8) << 5) |
                      ((ab * (256u - t) + bb * t) >> 8));
}

/* The canvas holds one band of the screen at a time (rows band_y0 .. band_y0 + BAND_H - 1): gfx.c's cv_oy is
 * -band_y0, so everything draws in screen coordinates and lands in the band or nowhere. */
#define BAND_H 80     /* three bands: a 38 KB canvas */
static int32_t band_y0;
static inline int32_t band_lo(int32_t y) { return y < band_y0 ? band_y0 : y; }
static inline int32_t band_hi(int32_t y) { return y > band_y0 + BAND_H - 1 ? band_y0 + BAND_H - 1 : y; }

static inline void v_blend(int32_t x, int32_t y, uint16_t c, uint32_t a)   /* a 0..256 */
{
    uint16_t *p;
    y -= band_y0;
    if ((uint32_t)x >= 240u || (uint32_t)y >= (uint32_t)BAND_H || !a) return;
    p = &cv_px[(uint32_t)y * 240u + (uint32_t)x];
    *p = a >= 256u ? swap16(c) : swap16(mix565(swap16(*p), c, a));
}

static void v_vgrad(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c0, uint16_t c1)
{
    int32_t j;
    for (j = 0; j < h; j++) cv_rect(x, y + j, w, 1, mix565(c0, c1, h > 1 ? (uint32_t)(j * 256 / (h - 1)) : 0u));
}

static void v_bevel(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t hi, uint16_t lo)
{
    cv_rect(x, y, w, 1, hi);
    cv_rect(x, y, 1, h, hi);
    cv_rect(x, y + h - 1, w, 1, lo);
    cv_rect(x + w - 1, y, 1, h, lo);
}

/* anti-aliased disc, an optional vertical gradient */
static void v_disc2(float cx, float cy, float r, uint16_t c0, uint16_t c1)
{
    int32_t x, y;
    const int32_t x0 = (int32_t)(cx - r - 1.0f), x1 = (int32_t)(cx + r + 2.0f);
    const int32_t y0 = band_lo((int32_t)(cy - r - 1.0f)), y1 = band_hi((int32_t)(cy + r + 2.0f));
    for (y = y0; y <= y1; y++) {
        const float dy = (float)y + 0.5f - cy;
        const uint16_t c = c0 == c1 ? c0 : mix565(c0, c1, (uint32_t)j_clampf((dy + r) / (2.0f * r) * 256.0f, 0.0f, 256.0f));
        for (x = x0; x <= x1; x++) {
            const float dx = (float)x + 0.5f - cx, d = j_sqrtf(dx * dx + dy * dy);
            const float cov = r + 0.5f - d;
            if (cov > 0.0f) v_blend(x, y, c, cov >= 1.0f ? 256u : (uint32_t)(cov * 256.0f));
        }
    }
}
#define v_disc(cx, cy, r, c) v_disc2((cx), (cy), (r), (c), (c))

/* anti-aliased thick segment */
static void v_seg(float ax, float ay, float bx, float by, float w, uint16_t c)
{
    const float half = w * 0.5f, dx = bx - ax, dy = by - ay, len2 = dx * dx + dy * dy;
    int32_t x, y;
    const int32_t x0 = (int32_t)(j_minf(ax, bx) - half - 1.0f), x1 = (int32_t)(j_maxf(ax, bx) + half + 2.0f);
    const int32_t y0 = band_lo((int32_t)(j_minf(ay, by) - half - 1.0f));
    const int32_t y1 = band_hi((int32_t)(j_maxf(ay, by) + half + 2.0f));
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            const float px = (float)x + 0.5f - ax, py = (float)y + 0.5f - ay;
            float t = len2 > 0.0f ? (px * dx + py * dy) / len2 : 0.0f, ex, ey, cov;
            t = j_clampf(t, 0.0f, 1.0f);
            ex = px - t * dx;
            ey = py - t * dy;
            cov = half + 0.5f - j_sqrtf(ex * ex + ey * ey);
            if (cov > 0.0f) v_blend(x, y, c, cov >= 1.0f ? 256u : (uint32_t)(cov * 256.0f));
        }
}

/* a polyline over the graph's width: ys[i] at x = x0 + i * step */
static void v_trace(const float *ys, int n, float x0, float step, float w, uint16_t c, uint16_t glow)
{
    int i;
    if (glow != c)
        for (i = 1; i < n; i++) v_seg(x0 + (float)(i - 1) * step, ys[i - 1], x0 + (float)i * step, ys[i], w + 3.0f, glow);
    for (i = 1; i < n; i++) v_seg(x0 + (float)(i - 1) * step, ys[i - 1], x0 + (float)i * step, ys[i], w, c);
}

/* fill under a curve down to y = base */
static void v_fill_under(const float *ys, int n, int32_t x0, int32_t step, int32_t base, uint16_t c, uint32_t a)
{
    int i;
    int32_t y, x;
    for (i = 0; i < n; i++)
        for (x = 0; x < step; x++) {
            const int32_t yy = (int32_t)ys[i];
            for (y = yy < base ? yy : base; y <= (yy < base ? base : yy); y++) v_blend(x0 + i * step + x, y, c, a);
        }
}

/* a 4-bit alpha bitmap (art.h) */
static void v_art(int32_t x, int32_t y, int32_t w, int32_t h, const uint8_t *d, uint16_t c)
{
    int32_t i, j;
    const int32_t bpr = (w + 1) / 2;
    for (j = band_lo(y) - y; j < h && y + j < band_y0 + BAND_H; j++)
        for (i = 0; i < w; i++) {
            const uint32_t b = d[j * bpr + i / 2], a = (i & 1) ? (b & 15u) : (b >> 4);
            if (a) v_blend(x + i, y + j, c, a * 256u / 15u);
        }
}

/* the 5x7 pixel face from the 120 px screen, scaled: the hacker look */
static int32_t v_pix(int32_t x, int32_t y, const char *s, int32_t sc, uint16_t c)
{
    for (; *s; s++) {
        int ch = (unsigned char)*s, col, row;
        if (ch >= 'a' && ch <= 'z') ch -= 32;
        if (ch < 32 || ch > 126) ch = '?';
        for (col = 0; col < 5; col++)
            for (row = 0; row < 7; row++)
                if (JFONT_LARGE[ch - 32][col] & (1u << row)) cv_rect(x + col * sc, y + row * sc, sc, sc, c);
        x += 6 * sc;
    }
    return x;
}
static int32_t v_pix_w(const char *s, int32_t sc)
{
    int32_t n = 0;
    while (s[n]) n++;
    return n ? n * 6 * sc - sc : 0;
}

static void v_text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}
static void v_text_r(int32_t rx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(rx - text_w(f, s), y, f, s, c);
}

/* a sunken LCD window */
static void v_lcd(int32_t x, int32_t y, int32_t w, int32_t h)
{
    cv_rect(x, y, w, h, T->lcd);
    v_bevel(x - 1, y - 1, w + 2, h + 2, T->box_lo, T->box_hi);
}

/* a raised panel box with its title in a band, VST style */
static void v_box(int32_t x, int32_t y, int32_t w, int32_t h, const char *title, uint16_t title_c)
{
    v_vgrad(x, y, w, h, mix565(T->box, T->box_hi, 40), T->box);
    if (title) {   /* (a box without a title has no band: the footer) */
        const int32_t tw = text_w(&FONT_XS, title);
        cv_rect(x + 1, y + 1, w - 2, 14, T->band);
        cv_rect(x + 8, y + 8, (w - tw) / 2 - 14, 1, mix565(T->band, title_c, 90));
        cv_rect(x + (w + tw) / 2 + 6, y + 8, (w - tw) / 2 - 14, 1, mix565(T->band, title_c, 90));
        v_text_c(x + w / 2, y + 1, &FONT_XS, title, title_c);
    }
    v_bevel(x, y, w, h, T->box_hi, T->box_lo);
}

static void v_led(int32_t x, int32_t y, int on)
{
    v_disc(x + 0.5f, y + 0.5f, 4.6f, T->box_lo);
    v_disc2(x + 0.5f, y + 0.5f, 3.6f, on ? T->led_on : T->led_off, on ? mix565(T->led_on, 0, 80) : T->led_off);
    if (on) v_disc(x - 0.6f, y - 0.8f, 1.2f, mix565(T->led_on, 0xFFFFu, 170));
}

/* ================================================================== knobs */
static float kn_cos(float t) { return j_sin_turn(t + 0.25f); }

static void v_knob(int32_t cx, int32_t cy, int id, float v, int hot)
{
    const float r = 16.0f, ra = 21.0f;
    const int bip = id >= 0 && JP[id].lo < 0.0f && JP[id].hi > 0.0f && !jp_is_enum(id);
    int i;
    float a, x0, y0;
    /* the track: 270 degrees, the value lit along it */
    for (i = 0; i < 27; i++) {
        const float t0 = -0.375f + 0.75f * (float)i / 27.0f, t1 = -0.375f + 0.75f * (float)(i + 1) / 27.0f;
        v_seg(cx + ra * j_sin_turn(t0), cy - ra * kn_cos(t0), cx + ra * j_sin_turn(t1), cy - ra * kn_cos(t1), 3.0f,
              T->track);
    }
    if (id >= 0) {
        const float from = bip ? 0.5f : 0.0f, lo = v < from ? v : from, hi = v < from ? from : v;
        const int n = (int)((hi - lo) * 27.0f) + 1;
        const uint16_t c = hot ? T->accent2 : T->accent;
        for (i = 0; i < n; i++) {
            const float t0 = -0.375f + 0.75f * (lo + (hi - lo) * (float)i / (float)n);
            const float t1 = -0.375f + 0.75f * (lo + (hi - lo) * (float)(i + 1) / (float)n);
            v_seg(cx + ra * j_sin_turn(t0), cy - ra * kn_cos(t0), cx + ra * j_sin_turn(t1), cy - ra * kn_cos(t1),
                  3.0f, c);
        }
    }
    /* the knob: shadow, rim, body, pointer */
    v_disc(cx + 1.5f, cy + 2.0f, r, mix565(T->box_lo, T->box, 60));
    v_disc2((float)cx, (float)cy, r, T->rim, T->knob1);
    v_disc2((float)cx, (float)cy - 0.5f, r - 2.5f, T->knob0, T->knob1);
    if (id < 0) return;
    a = -0.375f + 0.75f * v;
    x0 = cx + 4.0f * j_sin_turn(a);
    y0 = cy - 4.0f * kn_cos(a);
    v_seg(x0, y0, cx + (r - 4.0f) * j_sin_turn(a), cy - (r - 4.0f) * kn_cos(a), 2.6f, hot ? T->accent2 : T->ptr);
}

/* ================================================================== the main screen */
#define GX 8      /* graph area inside the scope */
#define GY 139
#define GW 224
#define GH 64

static float VV(int id) { return jp_map(id, ui.vals[id]); }
static int VE(int id) { return jp_enum(id, ui.vals[id]); }

static const char *gf_mod_label(void);
static void gf_mod_value(char *out);
static void v_tempo_caption(void);

static int knob_hot(int slot) { return ui.touched == slot && ui.now - ui.touched_at < 1200u; }

static void v_header(void)
{
    char num[8];
    const char *cat = ui.preset_idx < preset_factory_count() ? preset_factory_category(ui.preset_idx) : "USER";
    int32_t x;
    /* the badge */
    v_disc(16.5f, 16.0f, 12.0f, T->box_lo);
    v_disc2(16.0f, 15.5f, 11.0f, mix565(T->accent, 0xFFFFu, 60), mix565(T->accent, 0, 60));
    v_text_c(16, 7, &FONT_B, "J", 0xFFFFu);
    /* the preset LCD */
    v_lcd(33, 5, 202, 22);
    x = 38;
    cv_rect(x, 10, text_w(&FONT_T, cat) + 6, 12, T->accent);
    cv_text(x + 3, 10, &FONT_T, cat, T->lcd);
    x += text_w(&FONT_T, cat) + 11;
    x = cv_text(x, 8, &FONT_B, ui.preset.name, T->lcd_text);
    if (ui.edited) cv_text(x + 2, 8, &FONT_B, "*", T->accent);
    ui_preset_label(ui.preset_idx, num);
    v_text_r(230, 9, &FONT_XS, num, T->lcd_dim);
}

static void v_section(void)
{
    char title[24], val[12];
    int i, n = 0;
    const char *pn = JP_PAGES[ui.page].name;
    for (; pn[n] && n < 12; n++) title[n] = pn[n];
    if (ui.alt) { const char *a = "  / ALT"; int k = 0; while (a[k]) title[n++] = a[k++]; }
    title[n] = 0;
    v_box(4, 33, 232, 98, title, ui.alt ? T->accent2 : T->title);
    for (i = 0; i < 4; i++) {
        const int id = ui_slot_param(&ui, i), cx = 33 + i * 58, hot = knob_hot(i);
        const int synced = id == LFO_RATE && VE(LFO_SYNC) != LS_FREE;   /* RATE in note values */
        v_knob(cx, 70, synced ? LFO_SYNC : id, id >= 0 ? ui.vals[synced ? LFO_SYNC : id] : 0.0f, hot);
        if (id < 0) { v_text_c(cx, 100, &FONT_XS, "-", T->label); continue; }
        v_text_c(cx, 93, &FONT_XS, id == GF_MOD ? gf_mod_label() : JP[id].label, T->label);
        if (id == GF_MOD) gf_mod_value(val);
        else if (synced) jp_format(LFO_SYNC, ui.vals[LFO_SYNC], val);
        else jp_format(id, ui.vals[id], val);
        v_text_c(cx, 108, text_w(&FONT_S, val) > 56 ? &FONT_XS : &FONT_S, val, hot ? T->accent2 : T->value);
    }
}

/* ---- graphs ---- */
static float g_y(float v01) { return (float)(GY + GH - 2) - j_clampf(v01, 0.0f, 1.0f) * (float)(GH - 4); }

static void g_grid(void)
{
    int i;
    for (i = 1; i < 4; i++) cv_rect(GX - 4, GY - 4 + i * 18, GW + 8, 1, T->grid);
    for (i = 1; i < 8; i++) cv_rect(GX - 4 + i * 29, GY - 4, 1, GH + 8, T->grid);
}

static void g_caption(const char *s) { cv_text(GX, GY - 3, &FONT_T, s, T->lcd_dim); }

static void g_wave(int wave, uint16_t c, uint16_t glow, float amp)
{
    float ys[113];
    rng_t r = {0x1234u};
    int i;
    for (i = 0; i <= 112; i++) {
        const float t = j_fracf((float)i / 56.0f);
        ys[i] = (float)(GY + GH / 2) - dsp_preview_wave(wave, t, &r) * amp * (float)(GH / 2 - 6);
    }
    v_trace(ys, 113, (float)GX, 2.0f, 2.0f, c, glow);
}

static void g_osc(void)
{
    const int me = ui.page == PG_OSC2 ? O2_WAVE : O1_WAVE, other = me == O1_WAVE ? O2_WAVE : O1_WAVE;
    char cap[40], w1[12];
    int n = 0, k;
    const char *pre = me == O1_WAVE ? "OSC 1  " : "OSC 2  ";
    g_wave(VE(other), T->trace2, T->trace2, 0.55f);
    g_wave(VE(me), T->trace, mix565(T->lcd, T->trace, 70), 1.0f);
    jp_format(me, ui.vals[me], w1);
    for (k = 0; pre[k]; k++) cap[n++] = pre[k];
    for (k = 0; w1[k]; k++) cap[n++] = w1[k];
    pre = "   ALGO: WAVE";
    for (k = 0; pre[k]; k++) cap[n++] = pre[k];
    cap[n] = 0;
    g_caption(cap);
}

static void g_lfo(void)
{
    float ys[113];
    rng_t r = {0x777u};
    const int wave = VE(LFO_WAVE);
    const float amt = 0.15f + 0.85f * ui.vals[LFO_AMT], del = ui.vals[LFO_DELAY];
    char cap[40], a[12], b[12];
    int i, n = 0, k;
    float sh = 0.0f;
    for (i = 0; i <= 112; i++) {
        const float t = (float)i / 56.0f, fade = del > 0.001f ? j_clampf(t / (del * 1.6f + 0.001f), 0.0f, 1.0f) : 1.0f;
        float v;
        if (wave == L_SH) { if ((i % 14) == 0) sh = rng_bipolar(&r); v = sh; }
        else v = dsp_lfo_wave(wave, j_fracf(t));
        ys[i] = (float)(GY + GH / 2) - v * amt * fade * (float)(GH / 2 - 6);
    }
    v_trace(ys, 113, (float)GX, 2.0f, 2.0f, T->trace, mix565(T->lcd, T->trace, 70));
    {   /* where the LFO is now */
        const float ph = eng.lfo_phase, x = (float)GX + ph * 112.0f;
        const float v = wave == L_SH ? eng.sh_value : dsp_lfo_wave(wave, ph);
        v_disc(x, (float)(GY + GH / 2) - v * amt * (float)(GH / 2 - 6), 3.5f, T->accent);
    }
    jp_format(LFO_WAVE, ui.vals[LFO_WAVE], a);
    jp_format(LFO_DEST, ui.vals[LFO_DEST], b);
    for (k = 0; a[k]; k++) cap[n++] = a[k];
    cap[n++] = ' '; cap[n++] = '>'; cap[n++] = ' ';
    for (k = 0; b[k]; k++) cap[n++] = b[k];
    if (VE(LFO_SYNC) != LS_FREE) { const char *s = "  SYNC"; for (k = 0; s[k]; k++) cap[n++] = s[k]; }
    if (VE(LFO_RETRIG)) { const char *s = "  RETRIG"; for (k = 0; s[k]; k++) cap[n++] = s[k]; }
    cap[n] = 0;
    g_caption(cap);
    if (VE(LFO_SYNC) != LS_FREE) v_tempo_caption();
}

/* CHORD: two octaves of keys from the played note, the chord's notes lit */
static void g_chord(void)
{
    static const uint8_t BLACK[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
    const int on = VE(CHD_ON);
    int lit[25] = {0}, i, n = 0, k;
    char cap[48], v[12];
    lit[0] = 1;
    for (i = 0; i < 3; i++) { const int iv = VE(CHD_2 + i); if (iv > 0 && iv < 25) lit[iv] = 1; }
    {   /* a keyboard: 15 white keys, the black ones over them */
        static const int8_t WI[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};   /* the white key at or under */
        const int32_t kw = 14, top = GY + 10, wh = 48, bh = 29, x0 = GX + 7;
        const uint16_t lit_c = on ? T->accent : T->trace2, wc = mix565(T->lcd, T->value, 120), bc = mix565(T->lcd, 0, 80);
        int pass;
        for (pass = 0; pass < 2; pass++)
            for (i = 0; i < 25; i++) {
                const int blk = BLACK[i % 12], wi = WI[i % 12] + 7 * (i / 12);
                if (blk != pass) continue;
                if (!blk) {
                    cv_rect(x0 + wi * kw, top, kw - 2, wh, lit[i] ? lit_c : wc);
                } else {
                    const int32_t x = x0 + wi * kw + kw - 5;
                    cv_rect(x - 1, top, 10, bh + 1, T->lcd);
                    cv_rect(x, top, 8, bh, lit[i] ? lit_c : bc);
                }
            }
    }
    if (on) {
        const char *s = "CHORD";
        for (k = 0; s[k]; k++) cap[n++] = s[k];
        for (i = 0; i < 3; i++) {
            const int iv = VE(CHD_2 + i);
            if (iv <= 0) continue;
            jp_format(CHD_2 + i, ui.vals[CHD_2 + i], v);
            cap[n++] = ' '; cap[n++] = ' ';
            for (k = 0; v[k] && v[k] != ' '; k++) cap[n++] = v[k];
        }
    } else {
        const char *s = "OFF: HOLD KEYS, PRESS SEQ";
        for (k = 0; s[k]; k++) cap[n++] = s[k];
    }
    cap[n] = 0;
    g_caption(cap);
}

static float svf_db(int type, float f, float fc, float k)
{
    const float w = f / fc, w2 = w * w;
    const float den = j_sqrtf((1.0f - w2) * (1.0f - w2) + (k * w) * (k * w));
    float m;
    switch (type) {
    case FT_LP: m = 1.0f / den; break;
    case FT_HP: m = w2 / den; break;
    case FT_BP: m = k * w / den; break;
    default: m = j_fabsf(1.0f - w2) / den; break;
    }
    return 20.0f * j_log10f(m + 1e-6f);
}

static void g_filter(void)
{
    float ys[57];
    const float fc = VV(F_CUTOFF), k = 2.0f - 1.95f * VV(F_RESO);
    const int type = VE(F_TYPE);
    char cap[32], a[12];
    int i, n = 0;
    for (i = 0; i <= 56; i++) {
        const float f = 20.0f * j_exp2f((float)i / 56.0f * 9.97f);
        float db;
        if (type == FT_LP24) db = svf_db(FT_LP, f, fc, k) + svf_db(FT_LP, f, fc, 1.41f);
        else if (type == FT_VOWEL) {
            static const float FORM[5][3] = {{730.0f, 1090.0f, 2440.0f}, {530.0f, 1840.0f, 2480.0f},
                                             {270.0f, 2290.0f, 3010.0f}, {570.0f, 840.0f, 2410.0f},
                                             {300.0f, 870.0f, 2240.0f}};
            const float pos = j_clampf((j_log2f(fc) - 6.0f) * 0.5f, 0.0f, 3.999f);
            const int i0 = (int)pos;
            const float fr = pos - (float)i0, kv = 2.0f - 1.96f * (0.85f + 0.12f * VV(F_RESO));
            float m = 0.0f, g = 1.0f;
            int q;
            for (q = 0; q < 3; q++, g *= q == 1 ? 0.7f : 0.5f) {
                const float ff = j_lerpf(FORM[i0][q], FORM[i0 + 1][q], fr), w = f / ff;
                m += g * kv * w / j_sqrtf((1.0f - w * w) * (1.0f - w * w) + kv * kv * w * w);
            }
            db = 20.0f * j_log10f(m + 1e-6f);
        } else db = svf_db(type, f, fc, k);
        ys[i] = g_y((db + 30.0f) / 48.0f);
    }
    v_fill_under(ys, 56, GX, 4, GY + GH - 1, T->trace, 60u);
    v_trace(ys, 57, (float)GX, 4.0f, 2.0f, T->trace, mix565(T->lcd, T->trace, 70));
    {   /* the cutoff */
        const float x = (float)GX + j_log2f(fc / 20.0f) / 9.97f * 224.0f;
        int32_t y;
        for (y = GY; y < GY + GH; y += 4) cv_rect((int32_t)x, y, 1, 2, T->accent);
    }
    jp_format(F_TYPE, ui.vals[F_TYPE], a);
    for (i = 0; a[i]; i++) cap[n++] = a[i];
    if (type == FT_VOWEL) {   /* which vowel the cutoff sits on */
        static const char V[] = "AEIOU";
        const float pos = j_clampf((j_log2f(fc) - 6.0f) * 0.5f, 0.0f, 4.0f);
        cap[n++] = ' '; cap[n++] = ' '; cap[n++] = '"'; cap[n++] = V[(int)(pos + 0.5f)]; cap[n++] = '"';
    }
    if (VE(F_INV)) { const char *s = "  INV ENV"; for (i = 0; s[i]; i++) cap[n++] = s[i]; }
    cap[n] = 0;
    g_caption(cap);
}

/* an ADSR: segment widths by a log of their times */
static void g_env(int a_id, int perc, float live, int gate_live)
{
    const float ta = VV(a_id), td = VV(a_id + 1), s = VV(a_id + 2), tr = VV(a_id + 3);
    float wa = 6.0f + 22.0f * j_log2f(1.0f + ta * 20.0f) / 7.65f;
    float wd = 6.0f + 22.0f * j_log2f(1.0f + td * 20.0f) / 7.65f;
    float wr = 6.0f + 22.0f * j_log2f(1.0f + tr * 20.0f) / 7.65f;
    const float scale = 224.0f / (wa + wd + wr + 40.0f) * 1.0f;
    float x0 = (float)GX, x1, x2, x3, x4;
    const float ytop = g_y(1.0f), ybot = g_y(0.0f), ys = g_y(perc ? 0.0f : s);
    wa *= scale; wd *= scale; wr *= scale;
    x1 = x0 + wa; x2 = x1 + wd; x3 = x2 + (perc ? 0.0f : 40.0f * scale); x4 = x3 + (perc ? 0.0f : wr);
    {   /* fill */
        int32_t x;
        for (x = (int32_t)x0; x < (int32_t)x4; x++) {
            float y;
            const float fx = (float)x;
            if (fx < x1) y = ybot + (ytop - ybot) * (fx - x0) / (wa > 0.5f ? wa : 0.5f);
            else if (fx < x2) y = ytop + (ys - ytop) * (fx - x1) / (wd > 0.5f ? wd : 0.5f);
            else if (fx < x3) y = ys;
            else y = ys + (ybot - ys) * (fx - x3) / (wr > 0.5f ? wr : 0.5f);
            {
                int32_t yy;
                for (yy = (int32_t)y; yy <= (int32_t)ybot; yy++) v_blend(x, yy, T->trace, 50u);
            }
        }
    }
    v_seg(x0, ybot, x1, ytop, 2.0f, T->trace);
    v_seg(x1, ytop, x2, ys, 2.0f, T->trace);
    if (!perc) { v_seg(x2, ys, x3, ys, 2.0f, T->trace); v_seg(x3, ys, x4, ybot, 2.0f, T->trace); }
    if (gate_live && live > 0.002f) v_disc(GX + 222.0f - 6.0f, g_y(live), 4.0f, T->accent);
    if (gate_live) { int32_t y; for (y = (int32_t)g_y(live); y < GY + GH; y++) cv_rect(GX + 214, y, 4, 1, mix565(T->lcd, T->accent, 120)); }
    g_caption(perc ? "PERC: NO SUSTAIN" : "A   D   S   R");
}

static void g_pitch(int up)
{
    float ys[113];
    const int base = up ? PU_AMT : PD_AMT;
    const float amt = VV(base), del = VV(base + 1), dec = VV(base + 2), rel = VV(base + 3);
    int i;
    for (i = 0; i <= 112; i++) {
        const float t = (float)i / 112.0f * 1.2f;   /* 1.2 s */
        float v = 0.0f;
        if (t < del) v = 1.0f;
        else v = j_expf(-(t - del) / (dec * 0.25f + 0.001f));
        v *= amt / 48.0f;
        if (i > 92) v += (up ? 1.0f : -1.0f) * rel / 48.0f * (float)(i - 92) / 20.0f;   /* the release dive */
        ys[i] = (float)(GY + GH / 2) - (up ? -v : v) * (float)(GH / 2 - 6) * 1.6f;
    }
    cv_rect(GX, GY + GH / 2, GW, 1, T->lcd_dim);
    v_trace(ys, 113, (float)GX, 2.0f, 2.0f, T->trace, mix565(T->lcd, T->trace, 70));
    if (amt < 0.05f) g_caption("AMOUNT IS 0: TURN K1 TO BEND THE NOTE");
    else g_caption(up ? "PITCH RISES INTO THE NOTE" : "PITCH DROPS INTO THE NOTE");
}

static void g_chorus(void)
{
    float yl[113], yr[113];
    const float depth = 0.15f + 0.85f * ui.vals[CH_MOD], spread = ui.vals[CH_SPREAD], amt = ui.vals[CH_AMT];
    const float ph = eng.chorus.phase;
    int i;
    for (i = 0; i <= 112; i++) {
        const float t = (float)i / 56.0f + ph;
        yl[i] = (float)(GY + GH / 2) - j_sin_turn(t) * depth * (0.3f + 0.7f * amt) * (float)(GH / 2 - 6);
        yr[i] = (float)(GY + GH / 2) - j_sin_turn(t + 0.5f * spread) * depth * (0.3f + 0.7f * amt) * (float)(GH / 2 - 6);
    }
    v_trace(yr, 113, (float)GX, 2.0f, 2.0f, T->trace2, T->trace2);
    v_trace(yl, 113, (float)GX, 2.0f, 2.0f, T->trace, mix565(T->lcd, T->trace, 70));
    g_caption("L / R DELAY SWING");
}

static void g_bassfx(void)
{
    const float split = j_log2f(VV(BF_FREQ) / 20.0f) / 9.97f, amt = ui.vals[BF_AMT], sat = ui.vals[BF_SAT];
    const float width = VV(BF_SPREAD);
    int32_t x;
    for (x = 0; x < GW; x += 4) {
        const float f = (float)x / (float)GW;
        float h = 0.55f + 0.25f * j_sin_turn(f * 3.1f) * (1.0f - f);
        if (f < split) {
            h *= 1.0f + amt * 0.7f;
            if (h > 0.95f - 0.4f * sat) h = 0.95f - 0.4f * sat + (h - 0.95f + 0.4f * sat) * 0.2f;
            v_vgrad(GX + x, (int32_t)g_y(h), 3, (int32_t)(g_y(0.0f) - g_y(h)), T->accent, mix565(T->accent, T->lcd, 160));
        } else {
            h *= 0.8f;
            v_vgrad(GX + x, (int32_t)g_y(h), 3, (int32_t)(g_y(0.0f) - g_y(h)), T->trace, mix565(T->trace, T->lcd, 180));
            if (width > 1.02f) cv_rect(GX + x, (int32_t)g_y(h * (0.5f + width * 0.25f)), 3, 1, T->trace2);
        }
    }
    g_caption("BOOST + SATURATE THE LOWS, WIDEN THE HIGHS");
}

static void g_master(void)
{
    float ys[57];
    const float lo = VV(M_LOW), hi = VV(M_HIGH);
    int i;
    for (i = 0; i <= 56; i++) {
        const float f = (float)i / 56.0f;
        const float db = lo / (1.0f + j_exp2f((f - 0.3f) * 18.0f)) + hi / (1.0f + j_exp2f((0.75f - f) * 18.0f));
        ys[i] = (float)(GY + GH / 2) - db * 2.2f;
    }
    cv_rect(GX, GY + GH / 2, 180, 1, T->lcd_dim);
    v_trace(ys, 57, (float)GX, 3.2f, 2.0f, T->trace, mix565(T->lcd, T->trace, 70));
    {   /* meters: L, R, and the limiter's gain reduction */
        const float ml = j_clampf(1.0f + j_log10f(eng.meter_l + 1e-4f) * 0.4f, 0.0f, 1.0f);
        const float mr = j_clampf(1.0f + j_log10f(eng.meter_r + 1e-4f) * 0.4f, 0.0f, 1.0f);
        const float gr = j_clampf(eng.meter_gr / 12.0f, 0.0f, 1.0f);
        int32_t y;
        for (y = 0; y < GH - 4; y += 3) {
            const float lv = 1.0f - (float)y / (float)(GH - 4);
            const uint16_t on = lv > 0.85f ? T->led_on : T->trace;
            cv_rect(GX + 196, GY + 2 + y, 8, 2, lv <= ml ? on : T->grid);
            cv_rect(GX + 206, GY + 2 + y, 8, 2, lv <= mr ? on : T->grid);
            cv_rect(GX + 218, GY + 2 + y, 4, 2, (float)y / (float)(GH - 4) < gr ? T->accent : T->grid);
        }
    }
    g_caption(eng.meter_gr > 0.5f ? "EQ        LIMITER WORKING" : "EQ");
}

static void v_tempo_caption(void);

/* the arp's next 16 steps for the held notes (or a C minor chord as a demo) */
static void g_arp(void)
{
    int8_t held[ARP_MAX], sorted[ARP_MAX];
    int n = eng.arp.n, i, j, oct = (int)(VV(ARP_OCT) + 0.5f), mode = VE(ARP_MODE), cur;
    char cap[40], a[12], b[12];
    int k, m = 0;
    const int on = VE(ARP_ON);
    if (n <= 0 || n > ARP_MAX) { held[0] = 60; held[1] = 63; held[2] = 67; n = 3; }
    else for (i = 0; i < n; i++) held[i] = eng.arp.held[i];
    for (i = 0; i < n; i++) sorted[i] = held[i];
    if (mode != AM_ORDER)
        for (i = 1; i < n; i++)
            for (j = i; j > 0 && sorted[j - 1] > sorted[j]; j--) { int8_t t = sorted[j]; sorted[j] = sorted[j - 1]; sorted[j - 1] = t; }
    if (oct < 1) oct = 1;
    cur = eng.arp.running ? (eng.arp.step + 15) % 16 : -1;
    for (i = 0; i < 16; i++) {
        const int total = n * oct;
        int idx, note;
        float h;
        switch (mode) {
        case AM_DOWN: idx = total - 1 - i % total; break;
        case AM_UPDN: { const int per = total > 1 ? 2 * total - 2 : 1, p = i % per; idx = p < total ? p : per - p; } break;
        case AM_RANDOM: idx = (int)((uint32_t)(i * 2654435761u) >> 28) % total; break;
        default: idx = i % total; break;
        }
        note = sorted[idx % n] + 12 * (idx / n);
        h = mode == AM_CHORD ? 0.25f + 0.2f * (float)(i % oct) : 0.12f + (float)(note - sorted[0]) / (float)(12 * oct + 12) * 0.85f;
        {
            const int32_t x = GX + i * 14, w = (int32_t)(12.0f * (0.25f + 0.75f * ui.vals[ARP_GATE]));
            const int32_t y = (int32_t)g_y(h);
            uint16_t c = i == cur ? T->accent : (on ? T->trace : T->trace2);
            cv_rect(x, y, w < 3 ? 3 : w, (int32_t)g_y(0.0f) - y, mix565(c, T->lcd, 150));
            cv_rect(x, y, w < 3 ? 3 : w, 3, c);
        }
    }
    jp_format(ARP_MODE, ui.vals[ARP_MODE], a);
    jp_format(ARP_RATE, ui.vals[ARP_RATE], b);
    for (k = 0; a[k]; k++) cap[m++] = a[k];
    cap[m++] = ' '; cap[m++] = ' ';
    for (k = 0; b[k]; k++) cap[m++] = b[k];
    if (VE(ARP_LATCH)) { const char *s = "  LATCH"; for (k = 0; s[k]; k++) cap[m++] = s[k]; }
    if (!on) { const char *s = "  (OFF: PRESS ARP)"; for (k = 0; s[k]; k++) cap[m++] = s[k]; }
    cap[m] = 0;
    g_caption(cap);
    v_tempo_caption();
}

/* the tempo in use, top right of the graph: "MIDI 172 BPM" when following a clock */
static void v_tempo_caption(void)
{
    char t[20];
    int n = 0, v = (int)(eng.tempo_now + 0.5f), k;
    char d[8];
    int nd = 0;
    if (eng.clock_ext) { const char *m = "MIDI "; for (k = 0; m[k]; k++) t[n++] = m[k]; }
    do { d[nd++] = (char)('0' + v % 10); v /= 10; } while (v && nd < 4);
    while (nd) t[n++] = d[--nd];
    { const char *m = " BPM"; for (k = 0; m[k]; k++) t[n++] = m[k]; }
    t[n] = 0;
    v_text_r(GX + GW, GY - 3, &FONT_T, t, eng.clock_ext ? T->accent : T->lcd_text);
}

/* echoes: one bar per repeat at its time, its height the feedback's, the ping-pong's side by colour */
static void g_delay(void)
{
    static const float BEATS[DD_COUNT] = {0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 2.0f / 3.0f, 1.0f, 1.5f, 2.0f};
    const int type = VE(DLY_TYPE);
    const float fb = VV(DLY_FDBK), beats = BEATS[VE(DLY_TIME)], mix = ui.vals[DLY_MIX];
    const float px_per_beat = (float)(GW - 8) / 4.0f;
    float lvl = 1.0f;
    int k;
    char cap[32], a[12];
    int n = 0, i;
    for (k = 0; k < 4; k++) cv_rect(GX + (int32_t)((float)k * px_per_beat), GY + GH - 6, 1, 4, T->lcd_dim);
    v_vgrad(GX, (int32_t)g_y(1.0f), 4, (int32_t)(g_y(0.0f) - g_y(1.0f)), T->lcd_text, T->trace);   /* the dry hit */
    for (k = 1; k < 40; k++) {
        const float x = (float)GX + (float)k * beats * px_per_beat;
        uint16_t c = type == DT_PINGPONG ? ((k & 1) ? T->trace : T->trace2) : (type == DT_DUB ? T->accent : T->trace);
        if (k > 1) lvl *= fb > 1.0f ? 1.0f : fb;   /* the first repeat comes back whole */
        else lvl = 0.8f;
        if (x > (float)(GX + GW - 4) || lvl < 0.02f) break;
        if (mix < 0.0005f) c = T->grid;
        v_vgrad((int32_t)x, (int32_t)g_y(lvl * 0.95f), 4, (int32_t)(g_y(0.0f) - g_y(lvl * 0.95f)), c, mix565(c, T->lcd, 170));
        if (type == DT_DUB) lvl *= 0.92f + 0.08f * ui.vals[DLY_TONE];
    }
    jp_format(DLY_TYPE, ui.vals[DLY_TYPE], a);
    for (i = 0; a[i]; i++) cap[n++] = a[i];
    if (fb > 1.0f) { const char *m = "  RUNAWAY!"; for (i = 0; m[i]; i++) cap[n++] = m[i]; }
    if (mix < 0.0005f) { const char *m = "  MIX 0: OFF"; for (i = 0; m[i]; i++) cap[n++] = m[i]; }
    cap[n] = 0;
    g_caption(cap);
    v_tempo_caption();
}

/* the tail: a predelay gap, then a decay drawn as a cloud of reflections */
static void g_reverb(void)
{
    static const float RT_LO[RT_COUNT] = {0.2f, 0.6f, 1.2f, 2.5f}, RT_HI[RT_COUNT] = {2.0f, 5.0f, 9.0f, 20.0f};
    const int type = VE(RV_TYPE);
    const float rt = RT_LO[type] * j_exp2f(ui.vals[RV_DECAY] * j_log2f(RT_HI[type] / RT_LO[type]));
    const float pre = VV(RV_PRE), damp = ui.vals[RV_DAMP], mix = ui.vals[RV_MIX];
    const float secs = 4.0f;   /* the graph's width */
    rng_t r = {0x5151u};
    int32_t x;
    char cap[32], a[12];
    int n = 0, i;
    v_vgrad(GX, (int32_t)g_y(1.0f), 3, (int32_t)(g_y(0.0f) - g_y(1.0f)), T->lcd_text, T->trace);
    for (x = 0; x < GW; x += 2) {
        const float t = (float)x / (float)GW * secs - pre;
        float env, h;
        if (t < 0.0f) continue;
        env = j_exp2f(-t / rt * 9.97f) * j_clampf(t / (0.02f + 0.1f * (type == RT_HALL || type == RT_SPACE)), 0.0f, 1.0f);
        h = env * (0.55f + 0.45f * (rng_bipolar(&r) * 0.5f + 0.5f)) * 0.9f;
        if (h < 0.01f) continue;
        cv_rect(GX + x, (int32_t)g_y(h), 2, (int32_t)(g_y(0.0f) - g_y(h)),
                mix < 0.0005f ? T->grid : mix565(T->trace, T->lcd, (uint32_t)(60.0f + damp * 120.0f * (float)x / (float)GW)));
    }
    jp_format(RV_TYPE, ui.vals[RV_TYPE], a);
    for (i = 0; a[i]; i++) cap[n++] = a[i];
    cap[n++] = ' '; cap[n++] = ' ';
    {   /* the RT60, one decimal */
        const int d = (int)(rt * 10.0f + 0.5f);
        if (d >= 100) cap[n++] = (char)('0' + d / 100);
        cap[n++] = (char)('0' + (d / 10) % 10); cap[n++] = '.'; cap[n++] = (char)('0' + d % 10); cap[n++] = 'S';
    }
    if (mix < 0.0005f) { const char *m = "  MIX 0: OFF"; for (i = 0; m[i]; i++) cap[n++] = m[i]; }
    cap[n] = 0;
    g_caption(cap);
}

/* a sine through the crusher: held steps, quantised levels */
static void g_lofi(void)
{
    const float bits = VV(BC_BITS), rate = VV(BC_RATE), mix = ui.vals[BC_MIX], drive = ui.vals[BC_DRIVE];
    const float q = j_exp2f(bits - 1.0f), hold = 44100.0f / rate;   /* samples held */
    float ys[113], yc[113];
    int i;
    for (i = 0; i <= 112; i++) {
        const float t = (float)i / 112.0f;   /* one cycle of a 400 Hz sine: 110 samples */
        const float smp = j_floorf(t * 110.0f / hold) * hold / 110.0f;
        float v = j_sin_turn(smp), d = j_sin_turn(t);
        if (drive > 0.0005f) { v = j_tanh_fast(v * (1.0f + 4.0f * drive)); d = j_tanh_fast(d * (1.0f + 4.0f * drive)); }
        v = j_floorf(v * q + 0.5f) / q;
        ys[i] = (float)(GY + GH / 2) - d * (float)(GH / 2 - 6);
        yc[i] = (float)(GY + GH / 2) - j_lerpf(d, v, mix < 0.0005f ? 0.0f : 1.0f) * (float)(GH / 2 - 6);
    }
    v_trace(ys, 113, (float)GX, 2.0f, 1.0f, T->trace2, T->trace2);
    v_trace(yc, 113, (float)GX, 2.0f, 2.0f, mix < 0.0005f ? T->grid : T->accent, mix565(T->lcd, T->accent, 60));
    g_caption(mix < 0.0005f ? "MIX 0: OFF" : "BITS + SAMPLE RATE: '97 SAMPLER GRIT");
}

/* the OUT FILTER's curve, its modifier drawn in: LOW END and AIR as shelves, WIDTH as the band, SHAPE as the vowel */
static const char *gf_mod_label(void)
{
    static const char *const L[GT_COUNT] = {"MOD", "LOW END", "AIR", "WIDTH", "SHAPE"};
    return L[VE(GF_TYPE)];
}
static void gf_mod_value(char *out)
{
    static const char V[] = "AEIOU";
    if (VE(GF_TYPE) == GT_VOWEL) {   /* the vowel, or the two it is between */
        const float pos = ui.vals[GF_MOD] * 4.0f;
        const int i0 = (int)pos;
        const float fr = pos - (float)i0;
        if (fr < 0.2f || i0 >= 4) { out[0] = V[i0 > 4 ? 4 : i0]; out[1] = 0; }
        else if (fr > 0.8f) { out[0] = V[i0 + 1]; out[1] = 0; }
        else { out[0] = V[i0]; out[1] = '>'; out[2] = V[i0 + 1]; out[3] = 0; }
        return;
    }
    jp_format(GF_MOD, ui.vals[GF_MOD], out);
}

static void g_outflt(void)
{
    static const float FORM[5][3] = {{730.0f, 1090.0f, 2440.0f}, {530.0f, 1840.0f, 2480.0f}, {270.0f, 2290.0f, 3010.0f},
                                     {570.0f, 840.0f, 2410.0f}, {300.0f, 870.0f, 2240.0f}};
    const int type = VE(GF_TYPE);
    const float fc = VV(GF_CUTOFF), reso = VV(GF_RESO), mod = ui.vals[GF_MOD], k = 2.0f - 1.96f * reso;
    float ys[57];
    char cap[40], v[12];
    int i, n = 0, m;
    if (type == GT_OFF) {
        cv_rect(GX, GY + GH / 2, GW, 1, T->grid);
        g_caption("OFF: TURN K1 FOR LPF, HPF, BPF OR VOWEL");
        return;
    }
    for (i = 0; i <= 56; i++) {
        const float f = 20.0f * j_exp2f((float)i / 56.0f * 9.97f);
        float db = 0.0f;
        switch (type) {
        case GT_LP: {
            const float sh = 1.0f + mod * 2.2f / j_sqrtf(1.0f + (f / 110.0f) * (f / 110.0f));
            db = svf_db(FT_LP, f, fc, k) + 20.0f * j_log10f(sh);
        } break;
        case GT_HP: {
            const float w = f / 7000.0f, sh = 1.0f + mod * 1.8f * w / j_sqrtf(1.0f + w * w);
            db = svf_db(FT_HP, f, fc, k) + 20.0f * j_log10f(sh);
        } break;
        case GT_BP: {
            const float r = j_exp2f(mod * 2.0f), k2 = 2.0f - 1.96f * reso * 0.9f;
            db = svf_db(FT_HP, f, fc / r, k2) + svf_db(FT_LP, f, fc * r, k2) + 3.5f;
        } break;
        default: {
            const float pos = j_clampf(mod * 4.0f, 0.0f, 3.999f), shift = j_exp2f(j_clampf((j_log2f(fc) - 10.23f) * 0.5f, -1.5f, 1.5f));
            const int i0 = (int)pos;
            const float fr = pos - (float)i0, kv = 2.0f - 1.96f * (0.8f + 0.17f * reso);
            float mag = 0.0f, g = 1.0f;
            int q;
            for (q = 0; q < 3; q++) {
                const float ff = j_lerpf(FORM[i0][q], FORM[i0 + 1][q], fr) * shift, w = f / ff;
                mag += g * kv * w / j_sqrtf((1.0f - w * w) * (1.0f - w * w) + kv * kv * w * w);
                g *= q == 0 ? 0.7f : 0.5f;
            }
            db = 20.0f * j_log10f(mag * 2.6f + 1e-6f);
        } break;
        }
        ys[i] = g_y((db + 30.0f) / 48.0f);
    }
    v_fill_under(ys, 56, GX, 4, GY + GH - 1, T->trace, 60u);
    v_trace(ys, 57, (float)GX, 4.0f, 2.0f, T->trace, mix565(T->lcd, T->trace, 70));
    jp_format(GF_TYPE, ui.vals[GF_TYPE], v);
    for (m = 0; v[m]; m++) cap[n++] = v[m];
    cap[n++] = ' '; cap[n++] = ' ';
    { const char *l = gf_mod_label(); for (m = 0; l[m]; m++) cap[n++] = l[m]; }
    cap[n++] = ' ';
    gf_mod_value(v);
    for (m = 0; v[m]; m++) cap[n++] = v[m];
    cap[n] = 0;
    g_caption(cap);
}

/* a wave just picked: its shape, big, with its neighbours' names (as the 2005 VST's wave window, or Serum's) */
static void v_wave_view(void)
{
    const int id = ui.wave_view_id == O2_WAVE ? O2_WAVE : O1_WAVE, w = VE(id);
    static const char *const CAT[] = {"CLASSIC", "LIVE", "MUSICAL", "SHAPES", "DIABOLICAL"};
    const int cat = w < W_SSAW ? 0 : (w < W_FIRST_TABLE ? 1 : (w < W_HALFSN ? 2 : (w < W_CZRES ? 3 : 4)));
    float ys[109];
    rng_t r = {0x2097u};
    char name[12], prev[12], next[12], num[8];
    int i;
    v_lcd(5, 34, 230, 173);
    cv_text(12, 36, &FONT_XS, id == O1_WAVE ? "OSC 1 WAVE" : "OSC 2 WAVE", T->lcd_dim);
    v_text_r(228, 38, &FONT_T, CAT[cat], T->accent);
    for (i = 0; i < 4; i++) cv_rect(14, 74 + i * 22, 212, 1, T->grid);
    cv_rect(14, 107, 212, 1, mix565(T->grid, T->lcd_dim, 128));
    for (i = 0; i <= 108; i++) {   /* two cycles */
        const float t = j_fracf((float)i / 54.0f);
        ys[i] = 107.0f - dsp_preview_wave(w, t, &r) * 40.0f;
    }
    for (i = 0; i < 108; i++) {   /* filled to the axis */
        const int32_t x = 14 + i * 2, y = (int32_t)ys[i];
        int32_t yy;
        for (yy = y < 107 ? y : 107; yy <= (y < 107 ? 107 : y); yy++) { v_blend(x, yy, T->trace, 46u); v_blend(x + 1, yy, T->trace, 46u); }
    }
    v_trace(ys, 109, 14.0f, 2.0f, 2.2f, T->accent, mix565(T->lcd, T->accent, 80));
    jp_format(id, ui.vals[id], name);
    jp_format(id, jp_quantize(id, ui.vals[id] - 1.0f / (float)(W_TOTAL - 1)), prev);
    jp_format(id, jp_quantize(id, ui.vals[id] + 1.0f / (float)(W_TOTAL - 1)), next);
    v_text_c(120, 160, &FONT_M, name, T->lcd_text);
    if (w > 0) { cv_text(12, 166, &FONT_XS, "<", T->lcd_dim); cv_text(22, 166, &FONT_XS, prev, T->lcd_dim); }
    if (w < W_TOTAL - 1) { v_text_r(216, 166, &FONT_XS, next, T->lcd_dim); cv_text(220, 166, &FONT_XS, ">", T->lcd_dim); }
    num[0] = (char)('0' + (w + 1) / 10); num[1] = (char)('0' + (w + 1) % 10);
    num[2] = ' '; num[3] = '/'; num[4] = ' '; num[5] = '3'; num[6] = '2'; num[7] = 0;
    v_text_c(120, 189, &FONT_XS, num, T->lcd_dim);
}

static void v_scope(void)
{
    v_lcd(5, 135, 230, 72);
    g_grid();
    switch (ui.page) {
    case PG_OSC1: case PG_OSC2: g_osc(); break;
    case PG_LFO: g_lfo(); break;
    case PG_FILTER: g_filter(); break;
    case PG_AMPENV: g_env(AE_A, VE(AE_PERC), eng.meter_amp, 1); break;
    case PG_FLTENV: g_env(FE_A, 0, eng.meter_flt, 1); break;
    case PG_PITCHDN: g_pitch(0); break;
    case PG_PITCHUP: g_pitch(1); break;
    case PG_CHORUS: g_chorus(); break;
    case PG_BASSFX: g_bassfx(); break;
    case PG_MASTER: g_master(); break;
    case PG_ARP: g_arp(); break;
    case PG_DELAY: g_delay(); break;
    case PG_REVERB: g_reverb(); break;
    case PG_LOFI: g_lofi(); break;
    case PG_OUTFLT: g_outflt(); break;
    case PG_CHORD: g_chord(); break;
    default: break;
    }
    /* a knob just turned: its value, big, in the corner */
    if (ui.touched >= 0 && ui.now - ui.touched_at < 900u) {
        const int id = ui_slot_param(&ui, ui.touched);
        if (id >= 0) {
            char v[12];
            int32_t w;
            if (id == LFO_RATE && VE(LFO_SYNC) != LS_FREE) jp_format(LFO_SYNC, ui.vals[LFO_SYNC], v);
            else if (id == GF_MOD) gf_mod_value(v);
            else jp_format(id, ui.vals[id], v);
            w = text_w(&FONT_M, v);
            cv_rect(232 - w - 10, 182, w + 8, 23, mix565(T->lcd, 0, 90));
            v_text_r(228, 181, &FONT_M, v, T->accent2);
        }
    }
}

static void v_footer(void)
{
    char t[12];
    const int voice = VE(M_VOICE);
    static const char *const VN[] = {"MONO", "POLY", "UNI"};
    v_box(4, 211, 232, 27, 0, 0);
    v_led(14, 224, VE(ARP_ON) && (!eng.arp.running || eng.arp.n_sounding));   /* it flickers with the steps */
    cv_text(22, 217, &FONT_XS, "ARP", T->label);
    v_led(56, 224, ui.hold);
    cv_text(64, 217, &FONT_XS, "HOLD", T->label);
    v_led(104, 224, ui.alt);
    cv_text(112, 217, &FONT_XS, "ALT", T->label);
    t[0] = 'O'; t[1] = 'C'; t[2] = 'T'; t[3] = ' ';
    t[4] = ui.octave < 0 ? '-' : '+'; t[5] = (char)('0' + (ui.octave < 0 ? -ui.octave : ui.octave)); t[6] = 0;
    cv_text(146, 217, &FONT_XS, t, ui.octave ? T->accent : T->label);
    if (eng.clock_ext) cv_text(190, 217, &FONT_XS, "SYNC", T->accent);   /* following MIDI clock */
    else if (VE(CHD_ON)) cv_text(190, 217, &FONT_XS, "CHORD", T->accent);
    else cv_text(190, 217, &FONT_XS, VN[voice < 3 ? voice : 0], T->label);
}

/* ================================================================== overlays */
static void v_toast(void)
{
    const felucca_font_t *f = text_w(&FONT_M, ui.toast[1]) <= 196 ? &FONT_M : &FONT_B;
    cv_rect(16, 146, 208, 52, mix565(T->lcd, 0, 60));
    v_bevel(16, 146, 208, 52, T->accent, T->accent);
    v_text_c(120, 149, &FONT_XS, ui.toast[0], T->lcd_dim);
    v_text_c(120, f == &FONT_M ? 167 : 172, f, ui.toast[1], T->lcd_text);
}

/* the preset list: the current one in the middle, three either side */
static void v_browser(void)
{
    const int total = ui_preset_slots();
    int idx[7], i, k;
    idx[3] = ui.preset_idx;
    for (i = 2; i >= 0; i--) {
        int p = idx[i + 1];
        for (k = 0; k < total; k++) { p = (p - 1 + total) % total; if (ui_preset_exists(&ui, p)) break; }
        idx[i] = p;
    }
    for (i = 4; i < 7; i++) {
        int p = idx[i - 1];
        for (k = 0; k < total; k++) { p = (p + 1) % total; if (ui_preset_exists(&ui, p)) break; }
        idx[i] = p;
    }
    v_lcd(5, 34, 230, 173);
    for (i = 0; i < 7; i++) {
        const int32_t y = 37 + i * 24, sel = i == 3;
        const char *cat = idx[i] < preset_factory_count() ? preset_factory_category(idx[i]) : "USER";
        const char *name = ui_preset_name_at(&ui, idx[i]);
        char num[8];
        ui_preset_label(idx[i], num);
        if (sel) {
            v_vgrad(7, y, 226, 23, mix565(T->accent, 0xFFFFu, 50), T->accent);
            cv_text(12, y + 4, &FONT_XS, num, T->lcd);
            cv_text(48, y + 3, &FONT_B, name ? name : "", T->lcd);
            v_text_r(228, y + 5, &FONT_T, cat, T->lcd);
        } else {
            const uint16_t c = mix565(T->lcd_text, T->lcd, (uint32_t)((i < 3 ? 3 - i : i - 3) * 50));
            cv_text(12, y + 4, &FONT_XS, num, T->lcd_dim);
            cv_text(48, y + 3, &FONT_B, name ? name : "", c);
            v_text_r(228, y + 5, &FONT_T, cat, T->lcd_dim);
        }
    }
}

static void v_save(void)
{
    char lab[8];
    const int f = preset_factory_count();
    v_lcd(5, 34, 230, 173);
    v_text_c(120, 40, &FONT_B, "SAVE TO SLOT", T->accent);
    ui_preset_label(f + ui.save_slot, lab);
    v_text_c(120, 70, &FONT_L, lab, T->lcd_text);
    v_text_c(120, 112, &FONT_B, ub_used(&ui.bank, ui.save_slot) ? ub_name(&ui.bank, ui.save_slot) : "- EMPTY -",
             ub_used(&ui.bank, ui.save_slot) ? T->accent2 : T->lcd_dim);
    if (ub_used(&ui.bank, ui.save_slot)) v_text_c(120, 132, &FONT_XS, "(WILL BE REPLACED)", T->lcd_dim);
    v_text_c(120, 160, &FONT_XS, "PRESET / K1: PICK A SLOT", T->lcd_dim);
    v_text_c(120, 176, &FONT_XS, "SAVE: NEXT     HOME: CANCEL", T->lcd_dim);
}

static void v_name(void)
{
    int i;
    v_lcd(5, 34, 230, 173);
    v_text_c(120, 40, &FONT_B, "NAME YOUR SOUND", T->accent);
    for (i = 0; i < 12; i++) {
        const int32_t x = 13 + i * 18, y = 76;
        char c[2] = {ui.name_buf[i] ? ui.name_buf[i] : ' ', 0};
        if (i == ui.name_cur) {
            cv_rect(x - 1, y - 4, 17, 30, T->accent);
            v_text_c(x + 8, y, &FONT_B, c, T->lcd);
        } else {
            cv_rect(x, y + 22, 15, 2, T->lcd_dim);
            v_text_c(x + 8, y, &FONT_B, c, T->lcd_text);
        }
    }
    v_text_c(120, 128, &FONT_XS, "ALGO OR K2: LETTER     K1: MOVE", T->lcd_dim);
    v_text_c(120, 144, &FONT_XS, "OCT-: DELETE", T->lcd_dim);
    v_text_c(120, 172, &FONT_XS, "SAVE: STORE     HOME: CANCEL", T->accent2);
}

/* ================================================================== scenery (boot, ABOUT, tour): SYNAPSE steel */
/* the sleeve's circle grid: rings round a point, spokes out of it, drifting with t */
static void r_grid(float cx, float cy, float t, uint16_t c, uint32_t a)
{
    int i, k;
    for (i = 0; i < 9; i++) {
        const float r = 14.0f + (float)i * 22.0f + j_fracf(t * 0.35f) * 22.0f;
        const int steps = 24 + i * 10;
        for (k = 0; k < steps; k++) {
            const float a0 = (float)k / (float)steps, a1 = (float)(k + 1) / (float)steps;
            const int32_t x0 = (int32_t)(cx + r * j_sin_turn(a0)), y0 = (int32_t)(cy - r * kn_cos(a0) * 0.62f);
            const int32_t x1 = (int32_t)(cx + r * j_sin_turn(a1)), y1 = (int32_t)(cy - r * kn_cos(a1) * 0.62f);
            int32_t n, m, st;
            if ((x0 < 0 && x1 < 0) || (x0 > 239 && x1 > 239)) continue;
            if ((y0 < band_y0 && y1 < band_y0) || (y0 >= band_y0 + BAND_H && y1 >= band_y0 + BAND_H)) continue;
            n = (x1 - x0) > 0 ? x1 - x0 : x0 - x1;
            m = (y1 - y0) > 0 ? y1 - y0 : y0 - y1;
            if (m > n) n = m;
            for (st = 0; st <= n; st++) {
                const int32_t yy = y0 + (y1 - y0) * st / (n ? n : 1);
                v_blend(x0 + (x1 - x0) * st / (n ? n : 1), yy, c, a);
            }
        }
    }
    for (k = 0; k < 28; k++) {
        const float ang = (float)k / 28.0f + t * 0.01f;
        const float ex = cx + 260.0f * j_sin_turn(ang), ey = cy - 260.0f * kn_cos(ang) * 0.62f;
        int32_t st;
        for (st = 4; st < 64; st++) {
            const float f = (float)st / 64.0f;
            const int32_t yy = (int32_t)(cy + (ey - cy) * f);
            v_blend((int32_t)(cx + (ex - cx) * f), yy, c, a);
        }
    }
}

/* the sleeve's barcode-ish small print */
static void r_smallprint(int32_t y, uint16_t c) { v_pix(6, y, "0DW.JNGL1.V092.160BPM.STUDIO505", 1, c); }

/* a sunken LCD window in the steel, whatever the theme */
static void s_lcd(int32_t x, int32_t y, int32_t w, int32_t h)
{
    cv_rect(x, y, w, h, S_LCD);
    v_bevel(x - 1, y - 1, w + 2, h + 2, S_INK, T->box_hi);
}

/* the logo with a dark drop shadow */
static void r_logo(int32_t x, int32_t y)
{
    int i;
    for (i = 0; i < 3; i++) cv_rect(x - 18, y + 8 + i * 12, 14 - i * 4, 1, T->trace2);   /* speed lines */
    v_art(x + 5, y + 5, ART_LOGO_W, ART_LOGO_H, ART_LOGO, mix565(T->trace2, T->bg1, 110));   /* a ghost behind */
    v_art(x, y, ART_LOGO_W, ART_LOGO_H, ART_LOGO, S_ORANGE);
}

/* ---- ABOUT: the credits, still ---- */
#include "about_text.h"
#include "jngl_config.h"

/* text that may hold an e-acute (\xE9): the faces stop at '~', so it is an e with its accent drawn on */
static int32_t v_text_fr(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    char chunk[64];
    int n = 0;
    for (;; s++) {
        if (!*s || (unsigned char)*s == 0xE9u || n == 63) {
            chunk[n] = 0;
            x = cv_text(x, y, f, chunk, c);
            n = 0;
            if (!*s) break;
            if ((unsigned char)*s == 0xE9u) {
                const int32_t w = text_w(f, "e"), top = y + (int32_t)f->h / 2 - 5;
                v_seg((float)x + (float)w * 0.40f, (float)top, (float)x + (float)w * 0.75f, (float)top - 3.0f, 1.4f, c);
                x = cv_text(x, y, f, "e", c);
            } else {
                chunk[n++] = *s;
            }
        } else {
            chunk[n++] = *s;
        }
    }
    return x;
}
static int32_t v_text_fr_w(const felucca_font_t *f, const char *s)
{
    int32_t w = 0;
    char one[2] = {0, 0};
    for (; *s; s++) {
        one[0] = (unsigned char)*s == 0xE9u ? 'e' : *s;
        w += text_w(f, one);
    }
    return w;
}

/* a line broken at spaces to fit w; returns the y under it */
static int32_t v_wrap(int32_t x, int32_t y, int32_t w, const felucca_font_t *f, const char *s, uint16_t c, int32_t lh)
{
    char line[64];
    while (*s) {
        int n = 0, cut = 0, k;
        while (s[n] && n < 63) {
            line[n] = s[n];
            line[n + 1] = 0;
            if (v_text_fr_w(f, line) > w) break;
            if (s[n] == ' ') cut = n;
            n++;
        }
        if (s[n] && n < 63 && cut > 0) n = cut;   /* back to the last space */
        for (k = 0; k < n; k++) line[k] = s[k];
        line[n] = 0;
        v_text_fr(x, y, f, line, c);
        y += lh;
        s += n;
        while (*s == ' ') s++;
    }
    return y;
}

static void v_about(void)
{
    int32_t y;
    v_vgrad(0, 0, 240, 240, S_TOP, S_BOT);
    cv_rect(0, 0, 240, 14, S_BAND);
    v_pix(6, 4, ABOUT_TAGLINE, 1, S_WHITE);
    v_pix(240 - 6 - v_pix_w(JNGL_VERSION, 1), 4, JNGL_VERSION, 1, S_ORANGE);
    r_logo((240 - ART_LOGO_W) / 2 + 6, 24);
    s_lcd(8, 80, 224, 140);
    cv_text(16, 84, &FONT_XS, ABOUT_DESIGNED, S_ORANGE);
    y = v_wrap(16, 100, 208, &FONT_B, ABOUT_WHO, S_TEXT, 18);
    y = v_wrap(16, y + 8, 208, &FONT_S, ABOUT_POWERED, S_TEXT, 17);
    y = v_wrap(16, y + 4, 208, &FONT_S, ABOUT_INSPIRED, S_TEXT, 17);
    cv_text(16, y + 6, &FONT_B, ABOUT_URL, S_ORANGE);
    cv_rect(0, 226, 240, 14, S_BAND);
    v_pix(6, 230, "EDIT X3: SHOW TUTORIAL", 1, S_CYAN);
    v_pix(240 - 6 - v_pix_w("GLO: BACK", 1), 230, "GLO: BACK", 1, S_DIM);
}

/* ---- the easter egg: REC three times on ABOUT. Black, stars and hearts rising, a message, then back ---- */
#define EGG_MS 7000u
static int egg_on;
static uint32_t egg_t0;

static void v_heart(float cx, float cy, float r, uint16_t c)
{
    int32_t y;
    v_disc(cx - r * 0.5f, cy, r * 0.56f, c);
    v_disc(cx + r * 0.5f, cy, r * 0.56f, c);
    for (y = 0; y < (int32_t)(r * 1.15f); y++) {   /* the point */
        const float half = r * 1.04f * (1.0f - (float)y / (r * 1.15f));
        int32_t x;
        for (x = (int32_t)(cx - half); x <= (int32_t)(cx + half); x++) v_blend(x, (int32_t)cy + y + 1, c, 256u);
    }
}

static uint32_t egg_hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}

static void v_egg(uint32_t ms)
{
    const uint32_t t = ms - egg_t0;
    const int mono = T == &THEMES[THEME_LOREZ] || T == &THEMES[THEME_ST];
    const uint16_t pink = mono ? RGB(255, 255, 255) : RGB(255, 70, 120), red = mono ? RGB(150, 150, 150) : RGB(220, 20, 60);
    uint32_t i;
    cv_rect(0, 0, 240, 240, 0);
    for (i = 0; i < 70; i++) {   /* the stars, three speeds */
        const uint32_t h = egg_hash(i * 2654435761u + 7u);
        const uint32_t layer = h % 3u, speed = 12u + layer * 14u;
        const int32_t x = (int32_t)((h >> 8) % 240u), y = 240 - (int32_t)(((h >> 16) % 260u + t * speed / 1000u) % 260u);
        const uint16_t c = mix565(0, RGB(255, 255, 255), 90u + layer * 80u);
        cv_rect(x, y, layer == 2 ? 2 : 1, layer == 2 ? 2 : 1, c);
    }
    for (i = 0; i < 14; i++) {   /* the hearts */
        const uint32_t h = egg_hash(i * 40503u + 99u);
        const float r = 5.0f + (float)(h % 9u), sp = 28.0f + (float)((h >> 4) % 40u);
        const float x = (float)((h >> 8) % 220u) + 10.0f + 8.0f * j_sin_turn((float)t / 1700.0f + (float)i * 0.37f);
        const float y = 260.0f + (float)((h >> 12) % 200u) - (float)t * sp / 1000.0f;
        if (y > -20.0f && y < 260.0f) v_heart(x, y, r, (i & 1) ? pink : red);
    }
    {   /* the message rises through the middle */
        const float y = 250.0f - (float)t * (300.0f / (float)EGG_MS);
        const int32_t w = text_w(&FONT_L, ABOUT_EGG);
        cv_text(120 - w / 2 + 2, (int32_t)y + 2, &FONT_L, ABOUT_EGG, red);
        cv_text(120 - w / 2, (int32_t)y, &FONT_L, ABOUT_EGG, RGB(255, 255, 255));
    }
}

/* ================================================================== boot */
#define INTRO_TERM 1700u    /* the terminal; then the sleeve, which waits for HOME or EDIT */
#define INTRO_WIPE 450u
static int intro_on = 1, intro_go, intro_tour, intro_wiping;
static uint32_t intro_t0, wipe_t0;

static const char *const BOOT_LINES[] = {
    "JNGL-1 // HARDWARE JUNGLIST",
    "STUDIO 505 BIOS V0.9.2",
    "",
    "> WAVETABLES ........ 22 OK",
    "> PATCHES ........... 85 OK",
    "> ARP + MIDI SYNC ... OK",
    "> DUB DELAY + VERB .. OK",
    "> REESE CORE ........ HOT",
    "",
    "READY",
};
#define N_BOOT_LINES (int)(sizeof(BOOT_LINES) / sizeof(BOOT_LINES[0]))

static void v_boot_term(uint32_t t)
{
    uint32_t chars = t / 9u;
    int i;
    int32_t y;
    v_vgrad(0, 0, 240, 240, S_LCD, mix565(S_LCD, S_BOT, 70));
    for (i = 0; i < 26; i++) {   /* the data rain */
        const int32_t x = 200 + (i % 6) * 6, yy = (int32_t)((t / 3u + (uint32_t)i * 37u) % 260u) - 10;
        char h[2] = {"0123456789ABCDEF"[(t / 70u + (uint32_t)i * 7u) & 15u], 0};
        v_pix(x, yy, h, 1, T->grid);
    }
    for (i = 0, y = 14; i < N_BOOT_LINES; i++, y += 13) {
        char buf[40];
        int n = 0;
        const char *s = BOOT_LINES[i];
        while (s[n] && (uint32_t)n < chars && n < 39) { buf[n] = s[n]; n++; }
        buf[n] = 0;
        {
            const int32_t xe = v_pix(8, y, buf, 1, i == 0 ? S_ORANGE : S_TEXT);
            if ((uint32_t)n < chars && !s[n] && i == N_BOOT_LINES - 1 && (t / 250u) & 1u) cv_rect(xe + 2, y, 5, 7, S_CYAN);
        }
        chars = chars > (uint32_t)n + 6u ? chars - (uint32_t)n - 6u : 0u;
    }
    v_art(8, 200, ART_KATA_BOOT_W, ART_KATA_BOOT_H, ART_KATA_BOOT, S_ORANGE);
    v_pix(40, 206, "SYSTEM START", 1, S_DIM);
    for (y = 0; y < BAND_H; y += 2) {   /* scanlines (canvas rows: this band) */
        int32_t x;
        for (x = 0; x < 240; x++) {
            uint16_t *p = &cv_px[(uint32_t)y * 240u + (uint32_t)x];
            *p = swap16(mix565(swap16(*p), 0, 70));
        }
    }
}

static float ease(float x) { x = j_clampf(x, 0.0f, 1.0f); return 1.0f - (1.0f - x) * (1.0f - x) * (1.0f - x); }

/* the sleeve: the logo slides in over the circle grid, then it waits */
static void v_boot_sleeve(uint32_t t)
{
    const float s = (float)t / 1000.0f;
    const int32_t lx = 240 - (int32_t)(ease(s / 0.55f) * (float)(240 - (240 - ART_LOGO_W) / 2 - 6));
    v_vgrad(0, 0, 240, 240, S_TOP, S_BOT);
    r_grid(150.0f, 110.0f, s * 3.0f, S_WHITE, 70u);
    cv_rect(0, 0, 240, 16, S_BAND);
    v_pix(6, 5, "ELECTRONICA // JUNGLE", 1, S_WHITE);
    v_pix(186, 5, "FM-1", 1, S_ORANGE);
    if (t < 260u) v_art(lx + 6, 40, ART_LOGO_W, ART_LOGO_H, ART_LOGO, S_CYAN);   /* split for a moment */
    r_logo(lx, 40);
    if (t > 500u) {
        const int32_t kx = 240 - (int32_t)(ease((s - 0.5f) / 0.5f) * (float)(ART_KATA_W + 14));
        v_art(kx, 116, ART_KATA_W, ART_KATA_H, ART_KATA, S_WHITE);
        v_art(27, 88, ART_KATA_SUB_W, ART_KATA_SUB_H, ART_KATA_SUB, S_TEXT);
    }
    s_lcd(1, 150, 238, 62);
    if (t > 800u) {   /* the question: it waits for EDIT or HOME */
        const int on = (t / 450u) & 1u;
        v_pix(12, 158, "TUTORIAL?", 2, S_TEXT);
        if (t > 1100u) {
            cv_text(12, 180, &FONT_B, "EDIT", on ? S_ORANGE : S_WHITE);
            cv_text(56, 180, &FONT_S, "yes, show me how it works", S_TEXT);
            cv_text(12, 196, &FONT_B, "HOME", on ? S_WHITE : S_ORANGE);
            cv_text(56, 196, &FONT_S, "no thanks, let me play", S_TEXT);
        }
    }
    cv_rect(0, 216, 240, 24, S_BAND);
    r_smallprint(220, S_DIM);
    v_pix(6, 230, "160 BPM OR NOTHING", 1, S_CYAN);
}

/* the wipe from the sleeve into the panel: bands that slide off */
static void v_boot_wipe(uint32_t t)
{
    const float f = ease((float)t / (float)INTRO_WIPE);
    int i;
    for (i = 0; i < 8; i++) {
        const int32_t w = (int32_t)((1.0f - f) * 260.0f) - i * 12;
        if (w > 0) cv_rect(0, i * 30, w, 30, i & 1 ? S_BAND : S_ORANGE);
    }
}

/* ================================================================== tour */
enum { TOUR_OFF, TOUR_KEYS, TOUR_PRESET, TOUR_KNOBS, TOUR_PAGES, TOUR_ARP, TOUR_SAVE, TOUR_BYE };
static int tour = TOUR_OFF, tour_n;
static uint32_t tour_at;

typedef struct { const char *title, *l1, *l2, *l3; } tour_text_t;
static const tour_text_t TOUR[] = {
    {0, 0, 0, 0},
    {"1  PLAY SOMETHING", "TOUCH THE KEYS.", "OCT- / OCT+ MOVE UP AND DOWN.", "PLAY A FEW NOTES TO GO ON"},
    {"2  FIND A SOUND", "TURN THE PRESET KNOB.", "85 SOUNDS: SUBS, REESES, HOOVERS,", "PADS, STABS, DUB FX ... TRY A FEW"},
    {"3  SHAPE IT", "TURN K1 - K4 UNDER THE SCREEN.", "THE PICTURE SHOWS WHAT CHANGES.", "TURN ANY KNOB TO GO ON"},
    {"4  MORE KNOBS", "SEL ENV LFO FX HOME GLO: PAGES.", "EDIT: FOUR MORE ON EACH PAGE.", "PRESS ANY PAGE BUTTON"},
    {"5  ARPEGGIATOR", "PRESS ARP, THEN HOLD A CHORD.", "K1-K4: MODE  SPEED  GATE  OCTAVE", "PLAY HOLDS IT. TRY IT NOW"},
    {"6  FX + SAVE", "FX: CHORUS DELAY VERB LO-FI BASS FILTER", "SAVE STORES YOUR SOUND.", "PRESS SAVE OR HOME TO FINISH"},
    {"BIG UP!", "YOU'RE READY.", "GLO TWICE: ABOUT. EDIT X3 THERE:", "THIS TUTORIAL AGAIN"},
};

static void tour_go(int step)
{
    tour = step;
    tour_n = 0;
    tour_at = plat_ms();
}

/* an action happened: does it finish the step? */
enum { TE_KEY, TE_PRESET, TE_KNOB, TE_PAGE, TE_ARP, TE_SAVE };
static void tour_event(int ev)
{
    if (tour == TOUR_OFF || tour == TOUR_BYE) return;
    if (plat_ms() - tour_at < 600u) return;   /* read it first */
    switch (tour) {
    case TOUR_KEYS: if (ev == TE_KEY && ++tour_n >= 3) tour_go(TOUR_PRESET); break;
    case TOUR_PRESET: if (ev == TE_PRESET && ++tour_n >= 3) tour_go(TOUR_KNOBS); break;
    case TOUR_KNOBS: if (ev == TE_KNOB && ++tour_n >= 6) tour_go(TOUR_PAGES); break;
    case TOUR_PAGES: if (ev == TE_PAGE) tour_go(TOUR_ARP); break;
    case TOUR_ARP: if (ev == TE_ARP && ++tour_n >= 12) tour_go(TOUR_SAVE); break;
    case TOUR_SAVE: if (ev == TE_SAVE) tour_go(TOUR_BYE); break;
    default: break;
    }
}

static void v_tour(void)
{
    const tour_text_t *x = &TOUR[tour];
    const int32_t y0 = 133;
    v_vgrad(0, y0, 240, 240 - y0, S_TOP, S_BOT);
    v_bevel(0, y0, 240, 240 - y0, T->box_hi, S_INK);
    cv_rect(1, y0 + 1, 238, 15, S_BAND);
    v_pix(6, y0 + 5, "TUTORIAL", 1, S_WHITE);
    if (tour < TOUR_BYE) {
        char step[8];
        step[0] = (char)('0' + tour); step[1] = '/'; step[2] = '6'; step[3] = 0;
        v_pix(240 - 6 - v_pix_w(step, 1), y0 + 5, step, 1, S_ORANGE);
    }
    cv_text(10, y0 + 22, &FONT_B, x->title, S_ORANGE);
    cv_text(10, y0 + 42, &FONT_XS, x->l1, S_WHITE);
    cv_text(10, y0 + 58, &FONT_XS, x->l2, S_WHITE);
    cv_text(10, y0 + 80, &FONT_XS, x->l3, (ui.now / 500u) & 1u ? S_CYAN : S_WHITE);
}

/* ================================================================== the frame */
static uint32_t row_sum[240];
static int rows_valid;
static uint32_t last_draw, last_sig;

static uint32_t fnv(uint32_t h, const void *p, uint32_t n)
{
    const uint8_t *b = (const uint8_t *)p;
    while (n--) { h ^= *b++; h *= 16777619u; }
    return h;
}

static uint32_t view_sig(int theme)
{
    uint32_t h = 2166136261u;
    int32_t v[24];
    int n = 0;
    v[n++] = ui.page; v[n++] = ui.alt; v[n++] = ui.mode; v[n++] = ui.preset_idx; v[n++] = ui.edited;
    v[n++] = ui.save_slot; v[n++] = ui.name_cur; v[n++] = ui.octave; v[n++] = ui.hold; v[n++] = theme;
    v[n++] = ui.now < ui.toast_until; v[n++] = ui.now < ui.browse_until;
    v[n++] = ui.touched >= 0 && ui.now - ui.touched_at < 1200u ? ui.touched : -1;
    v[n++] = ui.touched >= 0 && ui.now - ui.touched_at < 900u;
    v[n++] = tour; v[n++] = tour == TOUR_OFF ? 0 : (int32_t)((ui.now / 500u) & 1u);
    v[n++] = eng.clock_ext;
    v[n++] = ui.now < ui.wave_view_until ? ui.wave_view_id + 1 : 0;
    switch (ui.page) {   /* the live parts of a page */
    case PG_LFO: v[n++] = (int32_t)(eng.lfo_phase * 40.0f); break;
    case PG_AMPENV: v[n++] = (int32_t)(eng.meter_amp * 40.0f); break;
    case PG_FLTENV: v[n++] = (int32_t)(eng.meter_flt * 40.0f); break;
    case PG_CHORUS: v[n++] = (int32_t)(eng.chorus.phase * 30.0f); break;
    case PG_MASTER: v[n++] = (int32_t)(eng.meter_l * 20.0f) + 100 * (int32_t)(eng.meter_r * 20.0f) + 10000 * (int32_t)eng.meter_gr; break;
    case PG_ARP: v[n++] = (int32_t)eng.arp_ticks; v[n++] = eng.arp.n; v[n++] = (int32_t)eng.tempo_now; v[n++] = eng.clock_ext; break;
    case PG_DELAY: v[n++] = (int32_t)eng.tempo_now; v[n++] = eng.clock_ext; break;
    default: break;
    }
    h = fnv(h, v, (uint32_t)n * 4u);
    h = fnv(h, ui.vals, sizeof ui.vals);
    h = fnv(h, ui.name_buf, sizeof ui.name_buf);
    h = fnv(h, ui.toast, sizeof ui.toast);
    return h;
}

/* only the band's rows that changed go out */
static void view_present_band(int valid)
{
    int32_t y;
    static uint32_t sums[BAND_H];
    for (y = 0; y < BAND_H; y++) sums[y] = fnv(2166136261u, &cv_px[(uint32_t)y * 240u], 480u);
    y = 0;
    while (y < BAND_H) {
        int32_t y1;
        if (valid && sums[y] == row_sum[band_y0 + y]) { y++; continue; }
        y1 = y;
        while (y1 + 1 < BAND_H && !(valid && sums[y1 + 1] == row_sum[band_y0 + y1 + 1])) y1++;
        lcd_blit(0, (uint32_t)(band_y0 + y), 240, (uint32_t)(y1 - y + 1), cv_px + (uint32_t)y * 240u);
        y = y1 + 1;
    }
    for (y = 0; y < BAND_H; y++) row_sum[band_y0 + y] = sums[y];
}

static void view_draw_main(void)
{
    v_vgrad(0, 0, 240, 240, T->bg0, T->bg1);
    if (ui.page == UI_ABOUT_PAGE) {
        if (egg_on) v_egg(ui.now);
        else v_about();
        return;
    }
    v_header();
    if (ui.mode == UI_SAVE_SLOT) v_save();
    else if (ui.mode == UI_SAVE_NAME) v_name();
    else if (ui.now < ui.wave_view_until) v_wave_view();
    else if (ui.now < ui.browse_until && tour != TOUR_KNOBS) v_browser();
    else {
        v_section();
        v_scope();
        if (ui.now < ui.toast_until) v_toast();
    }
    v_footer();
}

static void view_draw(uint32_t ms)
{
    if (intro_on) {
        const uint32_t t = ms - intro_t0;
        if (intro_wiping) {
            view_draw_main();
            v_boot_wipe(ms - wipe_t0);
        } else if (t < INTRO_TERM) v_boot_term(t);
        else v_boot_sleeve(t - INTRO_TERM);
    } else {
        view_draw_main();
        if (tour != TOUR_OFF) v_tour();
    }
}

static void view_frame(uint32_t ms, int theme)
{
    uint32_t sig;
    int valid;
    int anim;
    T = &THEMES[theme % N_THEMES];
    if (egg_on && (ms - egg_t0 >= EGG_MS || ui.page != UI_ABOUT_PAGE)) egg_on = 0;
    anim = intro_on || egg_on;
    if (ms - last_draw < (anim ? 30u : 25u)) return;
    if (intro_on) {   /* HOME / EDIT (or any key) on the boot: the wipe, then the panel (and the tutorial) */
        if (intro_go && !intro_wiping) { intro_wiping = 1; wipe_t0 = ms; }
        if (intro_wiping && ms - wipe_t0 >= INTRO_WIPE) {
            intro_on = 0;
            if (intro_tour) tour_go(TOUR_KEYS);
        }
    }
    sig = view_sig(theme);
    if (!anim && rows_valid && sig == last_sig) return;
    last_draw = ms;
    last_sig = sig;
    valid = rows_valid;
    for (band_y0 = 0; band_y0 < 240; band_y0 += BAND_H) {
        cv_begin(240, BAND_H, C_BLACK);
        cv_oy = -band_y0;              /* screen rows in, band rows out */
        view_draw(ms);
        cv_oy = 0;
        view_present_band(valid);
    }
    band_y0 = 0;
    rows_valid = 1;
}
