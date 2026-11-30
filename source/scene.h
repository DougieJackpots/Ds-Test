#ifndef SCENE_H
#define SCENE_H

/* Public top-screen renderer interface. */
#include "game.h"

/* Configure the DS 3D engine before the first frame is drawn. */
void scene_init(void);

/* Draw the current scene using the active game state. */
void scene_draw(const Game *g);

#endif
