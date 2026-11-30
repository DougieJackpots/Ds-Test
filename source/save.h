#ifndef SAVE_H
#define SAVE_H
#include "game.h"
bool save_open(Game *g);
bool save_has_checkpoint(void);
bool save_checkpoint(const Game *g);
#endif
