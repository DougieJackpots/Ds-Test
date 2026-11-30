#ifndef MUSIC_H
#define MUSIC_H

/* Public interface for optional location-specific background music. */
#include <stdbool.h>

/* Initialise Maxmod when a soundbank is present in the build. */
void music_init(void);

/* Switch to the track for the current location, falling back to the main theme. */
void music_update_location(unsigned location);

#endif
