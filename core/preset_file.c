#include "preset_file.h"

static void put16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static uint32_t get16(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }

uint32_t pf_encode(uint8_t *out, const char *name, const char *category, const float *values)
{
    uint32_t i;
    for (i = 0; i < PF_SIZE; ++i) out[i] = 0;
    out[0] = 'J'; out[1] = 'N'; out[2] = 'G'; out[3] = 'P';
    put16(out + 4, PF_VERSION);
    put16(out + 6, P_COUNT);
    for (i = 0; name && name[i] && i < 12; ++i) out[8 + i] = (uint8_t)name[i];
    for (i = 0; category && category[i] && i < 7; ++i) out[24 + i] = (uint8_t)category[i];
    for (i = 0; i < P_COUNT; ++i) {
        float v = values[i] < 0.0f ? 0.0f : (values[i] > 1.0f ? 1.0f : values[i]);
        put16(out + PF_HEAD + 2 * i, (uint32_t)(v * 65535.0f + 0.5f));
    }
    return PF_SIZE;
}

int pf_decode(const uint8_t *in, uint32_t n, char *name, char *category, float *values)
{
    uint32_t i, count;
    if (n < PF_HEAD || in[0] != 'J' || in[1] != 'N' || in[2] != 'G' || in[3] != 'P' || get16(in + 4) != PF_VERSION)
        return -1;
    count = get16(in + 6);
    if (n < PF_HEAD + 2 * count) return -1;
    for (i = 0; i < 12; ++i) name[i] = (char)in[8 + i];
    name[12] = 0;
    for (i = 0; i < 12 && name[i]; ++i)   /* the screen's characters only */
        if (name[i] < ' ' || name[i] > '~') name[i] = '?';
    if (category) {
        for (i = 0; i < 8; ++i) category[i] = (char)in[24 + i];
        category[8] = 0;
    }
    for (i = 0; i < P_COUNT; ++i)
        values[i] = i < count ? jp_quantize((int)i, (float)get16(in + PF_HEAD + 2 * i) / 65535.0f) : JP[i].def;
    return 0;
}
