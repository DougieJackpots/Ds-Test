#include "game.h"

const Location locations[LOCATION_COUNT] = {
    {"Willow Pond", "WILLOWS & LILY PADS", 0, {14,24,28}, {3,16,18}, {9,20,10}, {18,25,11}},
    {"Copper River", "RAPIDS & PINES", 36, {25,22,15}, {5,16,22}, {15,12,8}, {24,16,8}},
    {"Sunbreak Beach", "PALMS & TIDAL POOLS", 82, {12,24,29}, {2,21,24}, {28,22,12}, {30,26,16}},
    {"Lantern Reef", "CORAL & DEEP WATER", 150, {17,13,26}, {5,10,23}, {12,8,19}, {27,10,22}},
    {"Frostglass Lake", "ICEBERGS & AURORA", 245, {8,14,24}, {6,19,25}, {19,24,29}, {14,24,29}},
    {"Moon Sea", "THE SEA OF TRANQUILITY", 400, {2,3,8}, {11,9,21}, {15,15,20}, {23,20,30}},
    {"Mosslight Marsh", "CYPRESS & FIREFLIES", 600, {10,19,18}, {4,15,15}, {10,15,10}, {18,25,13}},
    {"Emberfall Caldera", "ASH & FLOWING LAVA", 850, {25,10,7}, {12,7,14}, {8,7,7}, {31,13,4}},
};

/* Centers are in hundredths of a world unit, matching the cast range. */
const int hotspots[LOCATION_COUNT][HOTSPOT_COUNT] = {
    {-310, -102, 278}, {-278, 105, 323}, {-329, -110, 219},
    {-242, 83, 337}, {-330, -65, 250}, {-262, 116, 312},
    {-308, -82, 274}, {-322, 94, 309},
};

int game_aim_x(const Game *g)
{
    return g->aim * 15;
}

bool game_hotspot(unsigned location, int x)
{
    for (unsigned i = 0; i < HOTSPOT_COUNT; ++i) {
        int offset = x - hotspots[location][i];
        if (offset >= -HOTSPOT_RADIUS && offset <= HOTSPOT_RADIUS)
            return true;
    }
    return false;
}

const Fish fish[FISH_COUNT] = {
    {"Bluegill", 8,0,1,0,7,21,29}, {"Speckled Perch", 9,0,2,0,25,23,7},
    {"Mud Catfish", 14,1,3,2,15,12,9}, {"Pumpkinseed", 17,1,2,0,31,15,4},
    {"Mirror Carp", 24,2,4,0,25,23,15}, {"Lily Koi", 31,2,4,0,31,9,13},
    {"Glass Goby", 43,3,4,1,12,28,27}, {"Willow Ghost", 65,4,5,2,24,29,20},
    {"Rainbow Trout", 15,0,2,1,18,22,28}, {"Red Shiner", 16,0,3,1,31,9,9},
    {"Copper Chub", 24,1,3,0,24,14,7}, {"Smallmouth Bass", 29,1,4,0,13,22,8},
    {"River Sturgeon", 40,2,4,2,15,20,23}, {"Lantern Eel", 48,2,5,2,22,27,10},
    {"Golden Pike", 66,3,6,1,31,21,8}, {"Thunder Salmon", 92,4,7,1,17,13,31},
    {"Sand Flounder", 24,0,3,3,25,19,10}, {"Striped Mullet", 26,0,4,1,22,25,27},
    {"Pink Porgy", 35,1,4,0,31,14,18}, {"Blue Runner", 40,1,5,1,10,20,31},
    {"Sunset Snapper", 54,2,5,0,31,13,6}, {"Kite Ray", 65,2,6,3,24,14,28},
    {"Crown Seahorse", 88,3,7,0,31,24,5}, {"Foam Marlin", 123,4,8,1,11,24,31},
    {"Clownfish", 36,0,4,0,31,14,4}, {"Neon Wrasse", 39,0,5,1,8,29,18},
    {"Parrotfish", 52,1,5,0,7,27,28}, {"Ink Puffer", 60,1,6,0,21,7,27},
    {"Ribbon Moray", 76,2,6,2,24,28,8}, {"Prism Lionfish", 90,2,7,3,31,12,22},
    {"Disco Manta", 121,3,8,3,18,10,31}, {"Abyss Angler", 158,4,9,0,13,25,19},
    {"Ice Smelt", 51,0,5,1,18,26,31}, {"Snowfin", 55,0,6,0,26,29,31},
    {"Blue Char", 69,1,6,1,7,18,31}, {"Glacier Burbot", 75,1,7,2,14,22,28},
    {"Frost Pike", 95,2,7,1,18,29,30}, {"Crystal Skate", 108,2,8,3,24,20,31},
    {"Aurora Koi", 142,3,9,0,16,31,22}, {"Whiteout Serpent", 181,4,10,2,27,30,31},
    {"Comet Minnow", 68,0,6,1,15,24,31}, {"Moon Jelly", 75,0,7,3,27,14,31},
    {"Orbit Oscar", 94,1,7,0,17,15,28}, {"Meteor Mackerel", 103,1,8,1,29,13,8},
    {"Crater Crab", 128,2,8,3,31,17,25}, {"Stardust Eel", 146,2,9,2,23,20,31},
    {"Eclipse Ray", 178,3,10,3,15,12,28}, {"Lunar Leviathan", 240,4,11,2,30,25,31},
    {"Bog Minnow", 88,0,7,1,14,23,17}, {"Firefly Tetra", 96,0,7,0,27,29,12},
    {"Silt Loach", 118,1,8,2,17,16,9}, {"Ghost Carp", 135,1,8,0,20,27,22},
    {"Lantern Gar", 166,2,9,1,31,22,9}, {"Mossback Turtle", 198,2,9,2,13,24,14},
    {"Wisp Sturgeon", 252,3,11,2,22,28,24}, {"Marsh Wyrm", 330,4,12,2,18,29,21},
    {"Ash Sardine", 120,0,8,1,27,13,8}, {"Ember Perch", 138,0,8,0,31,19,6},
    {"Magma Eel", 166,1,9,2,31,9,3}, {"Basalt Crab", 192,1,9,3,18,13,12},
    {"Cinder Ray", 230,2,10,3,31,15,5}, {"Furnace Grouper", 268,2,11,0,25,9,5},
    {"Inferno Pike", 342,3,12,1,31,24,7}, {"Caldera Dragonfish", 440,4,14,2,31,11,4},
};

const unsigned rod_prices[] = {35, 90, 175, 300};
const unsigned bait_prices[] = {25, 65, 130, 230};
const char *const rods[] = {"Twig Rod", "River Reed", "Carbon Cast", "Tidebreaker", "Starline"};
const char *const baits[] = {"Worms", "Glow Grubs", "Silver Lures", "Prism Flies", "Moon Dust"};

static unsigned random_below(Game *g, unsigned bound)
{
    uint32_t x = g->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->rng = x;
    return x % bound;
}

void game_init(Game *g, uint32_t seed)
{
    *g = (Game){.day = 1, .unlocked = 1, .rng = seed ? seed : 1};
}

static unsigned choose_fish(Game *g, bool hotspot)
{
    unsigned weights[FISH_PER_LOCATION];
    unsigned total = 0;
    for (unsigned i = 0; i < FISH_PER_LOCATION; ++i) {
        unsigned rarity = fish[g->location * FISH_PER_LOCATION + i].rarity;
        const unsigned base[] = {28, 17, 8, 3, 1};
        weights[i] = base[rarity] + (g->bait * 2 + (hotspot ? 2 : 0)) * rarity;
        total += weights[i];
    }
    unsigned roll = random_below(g, total);
    for (unsigned i = 0; i < FISH_PER_LOCATION; ++i) {
        if (roll < weights[i])
            return g->location * FISH_PER_LOCATION + i;
        roll -= weights[i];
    }
    return g->location * FISH_PER_LOCATION;
}

static void finish_cast(Game *g, bool landed)
{
    g->mode = RESULT;
    g->age = 0;
    g->landed = landed;
    g->pulling = false;
    if (landed) {
        uint64_t bit = UINT64_C(1) << g->target;
        g->first = !(g->collection & bit);
        g->collection |= bit;
        g->discovered += g->first;
        ++g->basket_count;
        g->basket_value += fish[g->target].value;
    }
}

void game_step(Game *g, bool press, bool hold)
{
    ++g->tick;
    ++g->age;
    switch (g->mode) {
    case READY: {
        if (!press)
            break;
        g->cast_x = game_aim_x(g);
        bool hotspot = game_hotspot(g->location,g->cast_x);
        g->target = choose_fish(g,hotspot);
        g->bite_at = 56 + random_below(g,130) - g->bait * 8;
        if (hotspot) g->bite_at = g->bite_at / 2 + 8;
        g->mode = CASTING;
        g->age = 0;
        break;
    }
    case CASTING:
        if (g->age >= CAST_FRAMES) {
            g->mode = WAITING;
            g->age = 0;
        }
        break;
    case WAITING:
        if (g->age >= g->bite_at) {
            g->mode = BITE;
            g->age = 0;
        }
        break;
    case BITE:
        if (press) {
            g->mode = FIGHT;
            g->age = 0;
            g->progress = 0;
            g->tension = 150;
        } else if (g->age > 92) {
            finish_cast(g, false);
        }
        break;
    case FIGHT: {
        unsigned strength = fish[g->target].strength;
        g->surge = (g->age % 126) >= 83;
        g->pulling = hold;
        if (hold) {
            g->progress += 7 + g->rod * 2;
            g->tension += 4 + (strength * (g->surge ? 2 : 1)) - g->rod;
        } else {
            g->tension = g->tension > 17 ? g->tension - 17 : 0;
            if (g->age % 3 == 0 && g->progress > 2)
                g->progress -= 2;
        }
        if (g->tension >= 1000 || g->age >= 1500)
            finish_cast(g, false);
        else if (g->progress >= 850 + strength * 33)
            finish_cast(g, true);
        break;
    }
    default:
        break;
    }
}

void game_sell(Game *g)
{
    g->coins += g->basket_value;
    g->basket_value = g->basket_count = 0;
}

void game_end_day(Game *g)
{
    g->daylight = DAY_TICKS;
    g->mode = MARKET;
    g->pulling = false;
}

bool game_clock(Game *g, unsigned elapsed)
{
    if (g->daylight == DAY_TICKS)
        return false;
    if (elapsed >= DAY_TICKS - g->daylight) {
        game_end_day(g);
        return true;
    }
    g->daylight += elapsed;
    return false;
}

void game_start_day(Game *g)
{
    game_sell(g);
    ++g->day;
    g->daylight = 0;
    g->mode = READY;
}

bool game_travel(Game *g, unsigned location)
{
    if (location >= LOCATION_COUNT)
        return false;
    unsigned bit = 1u << location;
    if (!(g->unlocked & bit)) {
        unsigned fee = locations[location].fee;
        if (g->coins < fee)
            return false;
        g->coins -= fee;
        g->unlocked |= bit;
    }
    g->location = location;
    g->aim = 0;
    g->tilt = 0;
    g->mode = g->daylight == DAY_TICKS ? MARKET : READY;
    return true;
}

bool game_buy(Game *g, bool bait)
{
    unsigned *level = bait ? &g->bait : &g->rod;
    if (*level == MAX_GEAR)
        return false;
    unsigned price = (bait ? bait_prices : rod_prices)[*level];
    if (g->coins < price)
        return false;
    g->coins -= price;
    ++*level;
    return true;
}
