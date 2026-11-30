/*
 * Optional Maxmod music routing. Music remains disabled until the user places
 * a supported tracker module in assets/music/moonline.*.
 */
#include "music.h"
#include "game.h"

#ifdef HAVE_MUSIC
#include <nds.h>
#include <maxmod9.h>
#include "soundbank.h"

/* The Makefile only enables Maxmod when assets/music/moonline.* exists. */
/* Linker symbol for the soundbank binary embedded by the Makefile. */
extern const unsigned char soundbank_bin[];

static bool music_ready;
static int current_module = -1;

/* Translate a location ID into the generated Maxmod soundbank module ID. */
static int module_for_location(unsigned location)
{
    switch (location) {
    case POND:
#ifdef MOD_POND
        return MOD_POND;
#else
        return MOD_MOONLINE;
#endif
    case RIVER:
#ifdef MOD_RIVER
        return MOD_RIVER;
#else
        return MOD_MOONLINE;
#endif
    case BEACH:
#ifdef MOD_BEACH
        return MOD_BEACH;
#else
        return MOD_MOONLINE;
#endif
    case REEF:
#ifdef MOD_REEF
        return MOD_REEF;
#else
        return MOD_MOONLINE;
#endif
    case ICE:
#ifdef MOD_ICE
        return MOD_ICE;
#else
        return MOD_MOONLINE;
#endif
    case MOON:
#ifdef MOD_MOON
        return MOD_MOON;
#else
        return MOD_MOONLINE;
#endif
    case MARSH:
#ifdef MOD_MARSH
        return MOD_MARSH;
#else
        return MOD_MOONLINE;
#endif
    case CALDERA:
#ifdef MOD_CALDERA
        return MOD_CALDERA;
#else
        return MOD_MOONLINE;
#endif
    case CAVERN:
#ifdef MOD_CAVERN
        return MOD_CAVERN;
#else
        return MOD_MOONLINE;
#endif
    case CINDER_GROTTO:
#ifdef MOD_CINDER_GROTTO
        return MOD_CINDER_GROTTO;
#else
        return MOD_MOONLINE;
#endif
    default:
        return MOD_MOONLINE;
    }
}

/* Start the Maxmod soundbank when audio assets were packaged into this ROM. */
void music_init(void)
{
    soundEnable();
    music_ready = mmInitDefaultMem((mm_addr)soundbank_bin);
    current_module = -1;
}

/* Stop the previous track and loop the track assigned to the new location. */
void music_update_location(unsigned location)
{
    if (!music_ready)
        return;

    int next_module = module_for_location(location);
    if (next_module == current_module)
        return;

    if (current_module >= 0) {
        mmStop();
        current_module = -1;
    }
    if (mmLoad((mm_word)next_module) == 0) {
        mmStart((mm_word)next_module, MM_PLAY_LOOP);
        current_module = next_module;
    }
}

#else

/* No-op implementation keeps the game buildable before a music file is added. */
void music_init(void)
{
}

/* Ignore location changes when this build has no music soundbank. */
void music_update_location(unsigned location)
{
    (void)location;
}

#endif
