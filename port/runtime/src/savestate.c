/* Save state slots: states/slotN.pst, one file per slot with header, machine snapshot and
 * thumbnail; states/slotN.bak keeps the previous good one. Each edition of the game has its
 * own folder (states-jp, ...: game_file_name).
 *
 * PUNISHER: file format "PNST", version 1 (docs/SAVESTATE_FORMAT.md). Every number in the
 * header is big-endian, so a file is the same on the PC and on the console:
 *
 *   off  size  field
 *   0    4     magic "PNST"
 *   4    2     format version (1)
 *   6    2     header size (128)
 *   8    32    game title, NUL-padded
 *   40   40    ROM SHA-1, lowercase hex
 *   80   8     saved at (seconds since 1970)
 *   88   4     frame counter
 *   92   4     snapshot size
 *   96   4     snapshot CRC-32
 *   100  2     thumbnail width     102  2  thumbnail height
 *   104  4     thumbnail CRC-32
 *   108  16    reserved (0)
 *   124  4     CRC-32 of bytes 0-123
 *   128  ...   snapshot (state.c: its own magic, version and layout fingerprint)
 *   ...  w*h*4 thumbnail, 0x00RRGGBB big-endian
 *
 * Saving never touches the good file until the new one is complete: write slotN.tmp, close,
 * read it back and check both CRCs, move slotN.pst to slotN.bak, then slotN.tmp to slotN.pst.
 * A power cut at any point leaves either the old state, or the new one, or the old one in .bak. */
#include "savestate.h"
#include "genesis.h"
#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#if defined(_WIN32) && !defined(_XBOX)
#include <direct.h>
#define make_dir(p) _mkdir(p)
#else
#define make_dir(p) mkdir(p, 0755)
#endif

#define PST_MAGIC    "PNST"
#define PST_VERSION  1
#define PST_HEADER   128
#define THUMB_MAX_W  256
#define THUMB_MAX_H  128

static char dir[1100];
static const char *last_error = "";
static uint32_t frame_now;

void savestate_set_frame(uint32_t frame) { frame_now = frame; }
const char *savestate_error(void) { return last_error; }

const char *savestate_status_text(SlotStatus s) {
    switch (s) {
    case SLOT_OK:            return "OK";
    case SLOT_EMPTY:         return "Empty slot";
    case SLOT_CORRUPT:       return "Damaged save state";
    case SLOT_OTHER_ROM:     return "Saved from another ROM";
    case SLOT_OTHER_VERSION: return "Saved by another version";
    case SLOT_IO_ERROR:      return "Could not access the storage";
    }
    return "?";
}

/* ---- CRC-32 (IEEE 802.3, the zip one) ------------------------------------------------- */
static uint32_t crc_table[256];
static uint32_t crc32_of(const uint8_t *p, size_t n) {
    if (!crc_table[1])
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            crc_table[i] = c;
        }
    uint32_t c = 0xFFFFFFFFu;
    while (n--) c = crc_table[(c ^ *p++) & 255] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static void put16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static uint32_t get16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

/* ---- Paths ----------------------------------------------------------------------------- */
void savestate_init(const char *base_dir) {
    snprintf(dir, sizeof dir, "%sstates", base_dir);
}

static void slot_path(char *out, size_t n, int slot, const char *ext) {
    char own[1200];
    game_file_name(own, sizeof own, dir);
    make_dir(own);
#ifdef _XBOX
    /* X360: game:\states\slotN (the console's file system takes only backslashes). */
    snprintf(out, n, "%s\\slot%d.%s", own, slot, ext);
#else
    snprintf(out, n, "%s/slot%d.%s", own, slot, ext);
#endif
}

static bool file_exists(const char *p) { struct stat st; return stat(p, &st) == 0; }

/* ---- Reading and checking one file ----------------------------------------------------- */
typedef struct {
    SlotStatus status;
    uint8_t header[PST_HEADER];
    uint8_t *data;                      /* the whole file */
    size_t len;
} PstFile;

static void pst_free(PstFile *f) { free(f->data); f->data = NULL; }

static SlotStatus pst_read(const char *path, PstFile *out) {
    memset(out, 0, sizeof *out);
    FILE *f = fopen(path, "rb");
    if (!f) return out->status = SLOT_EMPTY;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size < PST_HEADER || size > (long)(PST_HEADER + STATE_MAX + THUMB_MAX_W * THUMB_MAX_H * 4)) {
        fclose(f);
        return out->status = SLOT_CORRUPT;
    }
    out->data = malloc((size_t)size);
    if (!out->data) { fclose(f); return out->status = SLOT_IO_ERROR; }
    out->len = fread(out->data, 1, (size_t)size, f);
    fclose(f);
    if (out->len != (size_t)size) return out->status = SLOT_IO_ERROR;
    const uint8_t *h = out->data;
    memcpy(out->header, h, PST_HEADER);
    if (memcmp(h, PST_MAGIC, 4)) return out->status = SLOT_CORRUPT;
    if (get32(h + 124) != crc32_of(h, 124)) return out->status = SLOT_CORRUPT;
    if (get16(h + 4) != PST_VERSION || get16(h + 6) != PST_HEADER) return out->status = SLOT_OTHER_VERSION;
    uint32_t snap = get32(h + 92), tw = get16(h + 100), th = get16(h + 102);
    if (tw > THUMB_MAX_W || th > THUMB_MAX_H || (size_t)PST_HEADER + snap + (size_t)tw * th * 4 != out->len)
        return out->status = SLOT_CORRUPT;
    if (crc32_of(h + PST_HEADER, snap) != get32(h + 96)) return out->status = SLOT_CORRUPT;
    if (tw && crc32_of(h + PST_HEADER + snap, (size_t)tw * th * 4) != get32(h + 104)) return out->status = SLOT_CORRUPT;
    if (game && game->sha1 && memcmp(h + 40, game->sha1, 40)) return out->status = SLOT_OTHER_ROM;
    return out->status = SLOT_OK;
}

/* The slot's file, or its backup when the main one is missing or damaged. */
static SlotStatus slot_read(int slot, PstFile *f, bool *from_backup) {
    char p[1200];
    *from_backup = false;
    slot_path(p, sizeof p, slot, "pst");
    SlotStatus s = pst_read(p, f);
    if (s == SLOT_OK || s == SLOT_OTHER_ROM) return s;
    PstFile b;
    slot_path(p, sizeof p, slot, "bak");
    if (pst_read(p, &b) == SLOT_OK) {
        pst_free(f);
        *f = b;
        *from_backup = true;
        return SLOT_OK;
    }
    pst_free(&b);
    return s;
}

/* ---- Save ------------------------------------------------------------------------------ */
bool savestate_save(int slot, const uint32_t *fb, int w, int h, int pitch) {
    static uint8_t snap[STATE_MAX];
    size_t len = state_save(snap, sizeof snap);
    if (!len) { last_error = "The machine could not be saved"; return false; }

    uint32_t tw = fb ? (uint32_t)w / 2 : 0, th = fb ? (uint32_t)h / 2 : 0;
    if (tw > THUMB_MAX_W) tw = THUMB_MAX_W;
    if (th > THUMB_MAX_H) th = THUMB_MAX_H;
    size_t thumb_bytes = (size_t)tw * th * 4, total = PST_HEADER + len + thumb_bytes;
    uint8_t *file = calloc(1, total);
    if (!file) { last_error = "Out of memory"; return false; }

    /* Thumbnail: average 2x2 blocks. */
    uint8_t *t = file + PST_HEADER + len;
    for (uint32_t y = 0; y < th; y++)
        for (uint32_t x = 0; x < tw; x++) {
            uint32_t r = 0, g = 0, b = 0;
            for (int k = 0; k < 4; k++) {
                uint32_t px = fb[(y * 2 + (k >> 1)) * (uint32_t)pitch + x * 2 + (k & 1)];
                r += (px >> 16) & 255; g += (px >> 8) & 255; b += px & 255;
            }
            put32(t + (y * tw + x) * 4, (r / 4) << 16 | (g / 4) << 8 | (b / 4));
        }
    memcpy(file + PST_HEADER, snap, len);

    uint8_t *hd = file;
    memcpy(hd, PST_MAGIC, 4);
    put16(hd + 4, PST_VERSION);
    put16(hd + 6, PST_HEADER);
    snprintf((char *)hd + 8, 32, "%s", GAME_TITLE);
    if (game && game->sha1) memcpy(hd + 40, game->sha1, 40);
    uint64_t now = (uint64_t)time(NULL);
    put32(hd + 80, (uint32_t)(now >> 32));
    put32(hd + 84, (uint32_t)now);
    put32(hd + 88, frame_now);
    put32(hd + 92, (uint32_t)len);
    put32(hd + 96, crc32_of(file + PST_HEADER, len));
    put16(hd + 100, tw);
    put16(hd + 102, th);
    put32(hd + 104, tw ? crc32_of(t, thumb_bytes) : 0);
    put32(hd + 124, crc32_of(hd, 124));

    char tmp[1200], cur[1200], bak[1200];
    slot_path(tmp, sizeof tmp, slot, "tmp");
    slot_path(cur, sizeof cur, slot, "pst");
    slot_path(bak, sizeof bak, slot, "bak");

    FILE *f = fopen(tmp, "wb");
    bool ok = f && fwrite(file, 1, total, f) == total;
    if (f) {
        if (fflush(f) != 0) ok = false;
        if (fclose(f) != 0) ok = false;
    }
    free(file);
    if (!ok) { remove(tmp); last_error = "Could not write the save state"; return false; }

    /* Read it back before it replaces anything. */
    PstFile check;
    SlotStatus s = pst_read(tmp, &check);
    pst_free(&check);
    if (s != SLOT_OK) { remove(tmp); last_error = "The written save state did not verify"; return false; }

    /* The current one (if it is good) becomes the backup; then the new one takes its place. */
    if (file_exists(cur)) {
        PstFile old;
        SlotStatus os = pst_read(cur, &old);
        pst_free(&old);
        if (os == SLOT_OK) {
            remove(bak);
            if (rename(cur, bak) != 0) { remove(tmp); last_error = "Could not keep the previous save state"; return false; }
        } else {
            remove(cur);                /* damaged: the backup (if any) stays as it is */
        }
    }
    if (rename(tmp, cur) != 0) {
        /* Put the previous one back where it was. */
        if (!file_exists(cur) && file_exists(bak)) rename(bak, cur);
        remove(tmp);
        last_error = "Could not replace the save state";
        return false;
    }
    last_error = "";
    return true;
}

/* ---- Load ------------------------------------------------------------------------------ */
bool savestate_load(int slot) {
    PstFile f;
    bool from_backup;
    SlotStatus s = slot_read(slot, &f, &from_backup);
    if (s != SLOT_OK) {
        last_error = savestate_status_text(s);
        pst_free(&f);
        return false;
    }
    bool ok = state_load(f.data + PST_HEADER, get32(f.header + 92));
    pst_free(&f);
    last_error = ok ? (from_backup ? "Loaded from the backup copy" : "") : "Saved by another version";
    return ok;
}

bool savestate_info(int slot, SlotInfo *info) {
    memset(info, 0, sizeof *info);
    PstFile f;
    SlotStatus s = slot_read(slot, &f, &info->from_backup);
    info->status = s;
    if (s == SLOT_OK || s == SLOT_OTHER_ROM) {
        const uint8_t *h = f.header;
        info->saved_at = (time_t)((uint64_t)get32(h + 80) << 32 | get32(h + 84));
        info->frame = get32(h + 88);
        memcpy(info->game, h + 8, 31);
        memcpy(info->rom_sha1, h + 40, 40);
        uint32_t snap = get32(h + 92), tw = get16(h + 100), th = get16(h + 102);
        if (s == SLOT_OK && tw && th && (info->thumb = malloc((size_t)tw * th * 4))) {
            const uint8_t *t = f.data + PST_HEADER + snap;
            for (uint32_t i = 0; i < tw * th; i++) info->thumb[i] = get32(t + i * 4);
            info->w = (int)tw;
            info->h = (int)th;
        }
    }
    pst_free(&f);
    info->exists = s == SLOT_OK;
    return info->exists;
}

void savestate_info_free(SlotInfo *info) { free(info->thumb); info->thumb = NULL; }
