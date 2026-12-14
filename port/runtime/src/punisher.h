/* PUNISHER: The Punisher's remembered fighter choice (punisher.c). */
#ifndef PUNISHER_H
#define PUNISHER_H

#include <stdbool.h>

void punisher_reset(void);              /* machine_reset */
void punisher_frame(void);              /* end of each machine_run_frame */
void punisher_after_load(void);         /* a save state was loaded */
bool punisher_settings_changed(void);   /* the player changed it: write settings.ini (once) */

#endif
