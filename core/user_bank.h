/* User preset bank: 32 slots in two parts of 16 (each part fits one FM-1 store
 * object, 3840 bytes). The platform supplies "read / write part N".
 *   FM-1:   two store objects (OBJ_BANK0, OBJ_BANK1)
 *   host:   a file per part, or RAM only
 *
 * Values are stored as 16-bit numbers; enum params as their choice index, so
 * appending choices never breaks saved presets. Params are stored by index:
 * params.h is APPEND ONLY. Params missing from an older bank get defaults. */
#ifndef JNGL_USER_BANK_H
#define JNGL_USER_BANK_H
#include <stdint.h>
#include "params.h"
#include "presets.h"

#ifdef __cplusplus
extern "C" {
#endif

#define UB_SLOTS 32
#define UB_PER_PART 16
#define UB_PARTS 2
#define UB_MAX_PARAMS 111                 /* (v4: a part of 16 is then 3824 bytes, under the FM-1's 3840) */
typedef char ub_param_room[(P_COUNT <= UB_MAX_PARAMS) ? 1 : -1];

typedef struct {
    int (*read)(void *ctx, int part, void *dst, uint32_t size);          /* the bytes read (up to size); <= 0 none */
    int (*write)(void *ctx, int part, const void *src, uint32_t size);   /* 1 = written */
    void *ctx;
} ub_io_t;

typedef struct {
    char name[13];
    uint8_t used;
    uint8_t pad[2];
    uint16_t values[UB_MAX_PARAMS];
} ub_preset_t;

typedef struct {
    uint32_t magic;        /* 'JNG3' */
    uint16_t version;
    uint16_t param_count;  /* P_COUNT at save time */
    uint16_t part;
    uint16_t pad;
    ub_preset_t slots[UB_PER_PART];
    uint32_t checksum;
} ub_part_t;

typedef struct {
    const ub_io_t *io;
    ub_part_t parts[UB_PARTS];
} user_bank_t;

#define UB_MAGIC 0x33474E4Au   /* "JNG3" (the format's magic since v0.4) */
#define UB_VERSION 4           /* v4 (0.9.2): room for 111 parameters; a v3 bank (96) is read and converted */

void ub_init(user_bank_t *b, const ub_io_t *io);
int ub_used(const user_bank_t *b, int slot);
const char *ub_name(const user_bank_t *b, int slot);
void ub_get(const user_bank_t *b, int slot, preset_t *out);
int ub_store(user_bank_t *b, int slot, const char *name, const float *values);   /* 1 = saved */
int ub_clear(user_bank_t *b, int slot);                                         /* 1 = emptied */
int ub_first_free(const user_bank_t *b);
int ub_count(const user_bank_t *b);

#ifdef __cplusplus
}
#endif
#endif
