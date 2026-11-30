#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>

enum { POND, RIVER, BEACH, REEF, ICE, MOON, MARSH, CALDERA, LOCATION_COUNT };
enum { FISH_PER_LOCATION = 8, FISH_COUNT = LOCATION_COUNT * FISH_PER_LOCATION,
       /* The collection is stored in a uint64_t. Keep this at 64 or fewer. */
       DAY_SECONDS = 600, CLOCK_HZ = 10, DAY_TICKS = DAY_SECONDS * CLOCK_HZ,
       MAX_GEAR = 4, AIM_LIMIT = 26, TILT_LIMIT = 8, CAST_FRAMES = 26,
       HOTSPOT_COUNT = 3, HOTSPOT_RADIUS = 76 };
typedef char collection_must_fit_uint64[(FISH_COUNT <= 64) ? 1 : -1];
typedef enum { READY, CASTING, WAITING, BITE, FIGHT, RESULT, TRAVEL, MARKET, JOURNAL } Mode;

typedef struct {
    const char *name;
    uint16_t value;
    uint8_t rarity, strength, shape, r, g, b;
} Fish;

typedef struct {
    const char *name;
    const char *subtitle;
    unsigned fee;
    uint8_t sky[3], water[3], bank[3], accent[3];
} Location;

typedef struct {
    unsigned day, coins, rod, bait, location, unlocked;
    unsigned daylight, basket_count, basket_value, discovered;
    uint64_t collection;
    Mode mode;
    unsigned age, tick, target, bite_at, progress, tension, surge;
    int aim, tilt, cast_x;
    bool pulling, landed, first;
    uint32_t rng;
} Game;

extern const int hotspots[LOCATION_COUNT][HOTSPOT_COUNT];
extern const Fish fish[FISH_COUNT];
extern const Location locations[LOCATION_COUNT];
extern const unsigned rod_prices[MAX_GEAR], bait_prices[MAX_GEAR];
extern const char *const rods[MAX_GEAR + 1], *const baits[MAX_GEAR + 1];

void game_init(Game *g, uint32_t seed);
int game_aim_x(const Game *g);
bool game_hotspot(unsigned location, int x);
void game_step(Game *g, bool press, bool hold);
bool game_clock(Game *g, unsigned elapsed);
void game_end_day(Game *g);
void game_start_day(Game *g);
void game_sell(Game *g);
bool game_travel(Game *g, unsigned location);
bool game_buy(Game *g, bool bait);
#endif
