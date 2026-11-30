#ifndef GAME_H
#define GAME_H

/*
 * Shared game definitions.
 * This header is included by the gameplay rules, 3D renderer, UI, and save
 * system. Keep the constants and structure fields in sync with save.c.
 */

#include <stdbool.h>
#include <stdint.h>

/* Every location owns a consecutive block of FISH_PER_LOCATION species. */
enum {
    POND,
    RIVER,
    BEACH,
    REEF,
    ICE,
    MOON,
    MARSH,
    CALDERA,
    CAVERN,
    CINDER_GROTTO,
    LOCATION_COUNT
};

/*
 * Collection data is stored in 64-bit words. Two words provide room for up to
 * 128 species, which is enough for the current ten locations (80 fish).
 */
enum {
    FISH_PER_LOCATION = 8,
    FISH_COUNT = LOCATION_COUNT * FISH_PER_LOCATION,
    COLLECTION_WORDS = (FISH_COUNT + 63) / 64,
    DAY_SECONDS = 600,
    CLOCK_HZ = 10,
    DAY_TICKS = DAY_SECONDS * CLOCK_HZ,
    MAX_ROD = 6,
    MAX_BAIT = 4,
    AIM_LIMIT = 26, TILT_LIMIT = 8,
    CAST_FRAMES = 26,
    HOTSPOT_COUNT = 3,
    HOTSPOT_RADIUS = 76
};

/* Fail at compile time if someone adds more fish than the save bitset allows. */
typedef char collection_must_fit[(FISH_COUNT <= COLLECTION_WORDS * 64) ? 1 : -1];
typedef char collection_words_must_fit[(COLLECTION_WORDS <= 2) ? 1 : -1];

/* Main menu/gameplay states. game_step() handles the fishing states. */
typedef enum {
    READY,
    CASTING,
    WAITING,
    BITE,
    FIGHT,
    RESULT,
    TRAVEL,
    MARKET,
    JOURNAL,
    FISH_VIEWER
} Mode;

/* Static information shared by every individual of a species. */
typedef struct {
    const char *name;
    uint16_t value;       /* Sale value for an average-sized fish, in coins. */
    uint8_t rarity;       /* 0 = common, 4 = legendary. */
    uint8_t strength;     /* Higher values make the fishing minigame harder. */
    uint8_t shape;        /* Selects the body proportions in scene.c. */
    uint8_t r, g, b;      /* Main body colour in Nintendo DS RGB15 range (0-31). */
} Fish;

/* Palette and travel data for one fishing destination. */
typedef struct {
    const char *name;
    const char *subtitle;
    unsigned fee;
    uint8_t sky[3], water[3], bank[3], accent[3];
} Location;

/*
 * Runtime state for one play session. Persistent fields are copied by save.c.
 * collection[] stores discovered species; catch_count[] and best_size_cm[]
 * store the player's personal records for each species.
 */
typedef struct {
    unsigned day, coins, rod, bait, location, unlocked;
    unsigned daylight, basket_count, basket_value, discovered;
    uint64_t collection[COLLECTION_WORDS];
    uint16_t catch_count[FISH_COUNT];
    uint8_t best_size_cm[FISH_COUNT];

    Mode mode;
    unsigned age, tick, target, target_size, bite_at;
    unsigned progress, tension, surge;
    int aim, tilt, cast_x;
    bool pulling, landed, first;
    uint32_t rng;
} Game;

/* Stage data used by both the casting rules and the water graphics. */
extern const int hotspots[LOCATION_COUNT][HOTSPOT_COUNT];
extern const Fish fish[FISH_COUNT];
extern const Location locations[LOCATION_COUNT];

/* Upgrade prices are indexed by the level being purchased. */
extern const unsigned rod_prices[MAX_ROD];
extern const unsigned bait_prices[MAX_BAIT];
extern const char *const rods[MAX_ROD + 1];
extern const char *const baits[MAX_BAIT + 1];

/* Initialise a new game with a deterministic, non-zero random seed. */
void game_init(Game *g, uint32_t seed);

/* Return true when a species has been caught at least once. */
bool game_fish_discovered(const Game *g, unsigned fish_index);

/* Return the player's sale price and measured length for a size category. */
unsigned game_fish_sale_price(unsigned fish_index, unsigned size_class);
unsigned game_fish_length_cm(unsigned fish_index, unsigned size_class);
unsigned game_fish_average_cm(unsigned fish_index);

/* Camera/casting helpers shared by input handling and the 3D scene. */
int game_aim_x(const Game *g);
int game_hotspot_x(const Game *g, unsigned hotspot_index);
bool game_hotspot(const Game *g, int x);

/* Advance fishing by one video frame. press is a new action; hold is held A. */
void game_step(Game *g, bool press, bool hold);

/* Advance the in-game clock and report whether nightfall has started. */
bool game_clock(Game *g, unsigned elapsed);

/* Market, day, travel, and equipment rules. */
void game_end_day(Game *g);
void game_start_day(Game *g);
void game_sell(Game *g);
bool game_travel(Game *g, unsigned location);
bool game_buy(Game *g, bool bait);

#endif
