#include "user_bank.h"
#include "jmath.h"

static uint32_t ub_checksum(const ub_part_t *p)
{
    /* FNV-1a over everything before the checksum */
    const uint8_t *d = (const uint8_t *)p;
    const uint32_t n = (uint32_t)((const uint8_t *)&p->checksum - d);
    uint32_t h = 2166136261u, i;
    for (i = 0; i < n; ++i) { h ^= d[i]; h *= 16777619u; }
    return h;
}

static void ub_zero(void *p, uint32_t n)
{
    uint8_t *d = (uint8_t *)p;
    while (n--) *d++ = 0;
}

static void ub_empty_part(ub_part_t *p, int part)
{
    ub_zero(p, (uint32_t)sizeof(*p));
    p->magic = UB_MAGIC;
    p->version = UB_VERSION;
    p->param_count = P_COUNT;
    p->part = (uint16_t)part;
}

/* v3 (v0.4 .. v0.9.1): the same, with room for 96 parameters */
#define V3_PARAMS 96
#define V3_SLOT (16 + 2 * V3_PARAMS)
#define V3_SUM_AT (12 + UB_PER_PART * V3_SLOT)
#define V3_SIZE (V3_SUM_AT + 4)
typedef char ub_v3_fits[(V3_SIZE <= (int)sizeof(ub_part_t)) ? 1 : -1];

static uint32_t fnv(const uint8_t *d, uint32_t n)
{
    uint32_t h = 2166136261u, i;
    for (i = 0; i < n; ++i) { h ^= d[i]; h *= 16777619u; }
    return h;
}

/* a v3 part (raw bytes) into p; 1 = it was one */
static int ub_from_v3(ub_part_t *p, const uint8_t *raw, int got, int part)
{
    int i, k;
    uint32_t sum;
    const uint16_t version = (uint16_t)(raw[4] | raw[5] << 8), count = (uint16_t)(raw[6] | raw[7] << 8);
    if (got < V3_SIZE || version != 3 || (uint16_t)(raw[8] | raw[9] << 8) != part || !count || count > V3_PARAMS) return 0;
    sum = (uint32_t)raw[V3_SUM_AT] | (uint32_t)raw[V3_SUM_AT + 1] << 8 | (uint32_t)raw[V3_SUM_AT + 2] << 16 |
          (uint32_t)raw[V3_SUM_AT + 3] << 24;
    if (sum != fnv(raw, V3_SUM_AT)) return 0;
    ub_empty_part(p, part);
    p->param_count = count;
    for (k = 0; k < UB_PER_PART; ++k) {
        const uint8_t *s = raw + 12 + k * V3_SLOT;
        for (i = 0; i < 16; ++i) ((uint8_t *)&p->slots[k])[i] = s[i];   /* name, used, pad */
        for (i = 0; i < count; ++i) p->slots[k].values[i] = (uint16_t)(s[16 + 2 * i] | s[17 + 2 * i] << 8);
    }
    p->checksum = ub_checksum(p);
    return 1;
}

void ub_init(user_bank_t *b, const ub_io_t *io)
{
    int k;
    b->io = io;
    for (k = 0; k < UB_PARTS; ++k) {
        ub_part_t *p = &b->parts[k];
        const int got = io && io->read ? io->read(io->ctx, k, p, (uint32_t)sizeof(*p)) : 0;
        int ok = got == (int)sizeof(*p) && p->magic == UB_MAGIC && p->version == UB_VERSION && p->part == k &&
                 p->param_count > 0 && p->param_count <= UB_MAX_PARAMS && p->checksum == ub_checksum(p);
        if (!ok && got > 0 && p->magic == UB_MAGIC && p->version == 3) {   /* an older bank: converted, kept */
            static uint8_t raw[sizeof(ub_part_t)];
            const uint8_t *src = (const uint8_t *)p;
            int i;
            for (i = 0; i < got && i < (int)sizeof(raw); ++i) raw[i] = src[i];
            ok = ub_from_v3(p, raw, got, k);
            if (ok && io->write) io->write(io->ctx, k, p, (uint32_t)sizeof(*p));   /* saved in the new format */
        }
        if (!ok) ub_empty_part(p, k);   /* a damaged part costs its 16 slots, not all 32 */
    }
}

static const ub_preset_t *slot_c(const user_bank_t *b, int slot)
{
    return &b->parts[slot / UB_PER_PART].slots[slot % UB_PER_PART];
}

int ub_used(const user_bank_t *b, int slot) { return slot >= 0 && slot < UB_SLOTS && slot_c(b, slot)->used; }
const char *ub_name(const user_bank_t *b, int slot) { return slot_c(b, slot)->name; }

void ub_get(const user_bank_t *b, int slot, preset_t *out)
{
    const ub_part_t *part;
    const ub_preset_t *s;
    int i, n;
    preset_init(out);
    if (!ub_used(b, slot)) return;
    part = &b->parts[slot / UB_PER_PART];
    s = slot_c(b, slot);
    for (i = 0; i < 12; ++i) out->name[i] = s->name[i];
    out->name[12] = 0;
    n = part->param_count < P_COUNT ? part->param_count : P_COUNT;
    for (i = 0; i < n; ++i) {
        const uint16_t v = s->values[i];
        if (jp_is_enum(i)) {
            const int steps = JP[i].steps > 1 ? JP[i].steps : 2;
            out->values[i] = v < steps ? jp_unmap(i, (float)v) : JP[i].def;
        } else {
            out->values[i] = (float)v / 65535.0f;
        }
    }
}

int ub_store(user_bank_t *b, int slot, const char *name, const float *values)
{
    ub_part_t *part;
    ub_preset_t *s;
    int i, p;
    if (slot < 0 || slot >= UB_SLOTS) return 0;
    part = &b->parts[slot / UB_PER_PART];
    s = &part->slots[slot % UB_PER_PART];
    ub_zero(s, (uint32_t)sizeof(*s));
    for (i = 0; name && name[i] && i < 12; ++i) s->name[i] = name[i];
    s->used = 1;
    for (p = 0; p < P_COUNT; ++p)
        s->values[p] = jp_is_enum(p) ? (uint16_t)jp_enum(p, values[p])
                                     : (uint16_t)j_lrintf(j_clampf(values[p], 0.0f, 1.0f) * 65535.0f);
    part->param_count = P_COUNT;
    part->checksum = ub_checksum(part);
    if (!b->io || !b->io->write) return 1;   /* RAM only: kept until power off */
    return b->io->write(b->io->ctx, slot / UB_PER_PART, part, (uint32_t)sizeof(*part));
}

int ub_clear(user_bank_t *b, int slot)
{
    ub_part_t *part;
    if (slot < 0 || slot >= UB_SLOTS) return 0;
    part = &b->parts[slot / UB_PER_PART];
    ub_zero(&part->slots[slot % UB_PER_PART], (uint32_t)sizeof(part->slots[0]));
    part->checksum = ub_checksum(part);
    if (!b->io || !b->io->write) return 1;
    return b->io->write(b->io->ctx, slot / UB_PER_PART, part, (uint32_t)sizeof(*part));
}

int ub_first_free(const user_bank_t *b)
{
    int i;
    for (i = 0; i < UB_SLOTS; ++i)
        if (!ub_used(b, i)) return i;
    return 0;
}

int ub_count(const user_bank_t *b)
{
    int i, n = 0;
    for (i = 0; i < UB_SLOTS; ++i) n += ub_used(b, i);
    return n;
}
