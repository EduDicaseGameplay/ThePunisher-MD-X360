/* Save state slots on disk (savestate.c). */
#ifndef SAVESTATE_H
#define SAVESTATE_H

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

/* PUNISHER: why a slot cannot be used (SlotInfo.status, savestate_error). */
typedef enum {
    SLOT_OK = 0,
    SLOT_EMPTY,
    SLOT_CORRUPT,                       /* bad header or CRC, and no good backup */
    SLOT_OTHER_ROM,                     /* saved from another cartridge (SHA-1 differs) */
    SLOT_OTHER_VERSION,                 /* another file format or machine layout */
    SLOT_IO_ERROR                       /* could not write or read the file */
} SlotStatus;

typedef struct {
    bool exists;                        /* a usable state is there (status SLOT_OK) */
    SlotStatus status;
    bool from_backup;                   /* the main file was bad; the backup is the one used */
    time_t saved_at;
    uint32_t frame;                     /* game frames since power on, when it was saved */
    char game[32];                      /* the game's title, as saved */
    char rom_sha1[41];                  /* the cartridge it was saved from */
    int w, h;                           /* thumbnail size; 0 when there is none */
    uint32_t *thumb;                    /* 0x00RRGGBB */
} SlotInfo;

void savestate_init(const char *base_dir);          /* files go in <base_dir>states/ */
/* Saves the machine to `slot`, with a thumbnail of the frame fb (w x h, pitch in pixels).
 * Atomic: the new file is written beside the old one, read back and checked, and only then
 * takes its place; the previous good state is kept as slotN.bak. */
bool savestate_save(int slot, const uint32_t *fb, int w, int h, int pitch);
/* Loads `slot` (or its backup when the main file is damaged); on any failure the machine is
 * left exactly as it was. */
bool savestate_load(int slot);
bool savestate_info(int slot, SlotInfo *info);      /* false if the slot has no usable state */
void savestate_info_free(SlotInfo *info);
const char *savestate_error(void);                  /* why the last save/load failed */
const char *savestate_status_text(SlotStatus s);
void savestate_set_frame(uint32_t frame);           /* the frame counter saved in the header */

#endif
