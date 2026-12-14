/* PUNISHER: The Punisher (USA) only. Remembers the game's own Options choice of fighter
 * between sessions.
 *
 * The cartridge has no battery: its Options screen's "P1-PUNISHER  P2-NICK FURY" row (Left or
 * Right gives "P1-NICK FURY  P2-PUNISHER": controller 1 plays Nick Fury, alone or with a
 * friend as the Punisher) goes back to the Punisher at every power on. The byte is $FF7FDD
 * (0 Punisher, 1 Nick Fury on controller 1): found by comparing RAM with and without the
 * change; the game writes it only at power on (cleared) and in Options, and keeps it through
 * the demo and the title.
 *
 *   - power on and Reset: 30 frames in (the game has cleared its RAM), the remembered choice
 *     is written there, as if picked in Options;
 *   - every frame: a change made by the game (the player in Options) becomes the setting,
 *     and main.c writes settings.ini at once (on the console the game is often left through
 *     the Guide);
 *   - a loaded save state keeps the choice it has; the setting stays the last one picked. */
#include "punisher.h"
#include "genesis.h"
#include "game.h"
#include "settings.h"
#include <string.h>

#define PUNISHER_SHA1   "4ef2675e728903925a7b865daa75ed66bbe24829"
#define FIGHTER_BYTE    0x7FDD          /* $FF7FDD */
#define APPLY_AFTER     30              /* frames after a reset */

static int apply_in;                    /* frames until the setting is written; 0: done */
static int last = -1;                   /* the byte as last seen */
static bool dirty;

static bool is_punisher(void) { return game && game->sha1 && !strcmp(game->sha1, PUNISHER_SHA1); }

void punisher_reset(void) {
    if (!is_punisher()) return;
    apply_in = APPLY_AFTER;
    last = -1;
}

void punisher_frame(void) {
    if (!is_punisher()) return;
    uint8_t *b = &bus.ram[FIGHTER_BYTE];
    if (apply_in) {
        if (--apply_in == 0) {
            if (settings.p1_fury) *b = 1;
            last = *b;
        }
        return;
    }
    if (last < 0) { last = *b; return; }
    if (*b != last) {
        last = *b;
        if (*b <= 1 && settings.p1_fury != (*b == 1)) {
            settings.p1_fury = *b == 1;
            dirty = true;
        }
    }
}

void punisher_after_load(void) {
    if (!is_punisher()) return;
    apply_in = 0;                       /* the state has its own choice */
    last = bus.ram[FIGHTER_BYTE];
}

bool punisher_settings_changed(void) {
    bool d = dirty;
    dirty = false;
    return d;
}
