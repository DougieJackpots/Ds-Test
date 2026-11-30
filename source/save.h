#ifndef SAVE_H
#define SAVE_H

/* Public interface to the redundant FAT save system. */
#include "game.h"

/* Load a checkpoint, or return true with a new game when storage is writable. */
bool save_open(Game *g);

/* Return true when a previous save was loaded. */
bool save_has_checkpoint(void);

/* Save and verify the current state in the alternating checkpoint files. */
bool save_checkpoint(const Game *g);

#endif
