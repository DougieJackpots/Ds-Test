/*
 * Moonline game rules and content tables.
 * This file contains fish/location data, random fish selection, fishing
 * difficulty, size-based sale prices, upgrades, travel, and the day clock.
 */

#include "game.h"

/*
 * Destinations are deliberately ordered to match the fish[] table below.
 * RGB colours use the DS's 0-31 channel range rather than 0-255 RGB.
 */
const Location locations[LOCATION_COUNT] = {
    {"Willow Pond", "WILLOWS & LILY PADS", 0, {14,24,28}, {3,16,18}, {9,20,10}, {18,25,11}},
    {"Copper River", "RAPIDS & PINES", 90, {25,22,15}, {5,16,22}, {15,12,8}, {24,16,8}},
    {"Sunbreak Beach", "PALMS & TIDAL POOLS", 190, {12,24,29}, {2,21,24}, {28,22,12}, {30,26,16}},
    {"Lantern Reef", "CORAL & DEEP WATER", 330, {17,13,26}, {5,10,23}, {12,8,19}, {27,10,22}},
    {"Frostglass Lake", "ICEBERGS & AURORA", 520, {8,14,24}, {6,19,25}, {19,24,29}, {14,24,29}},
    {"Moon Sea", "THE SEA OF TRANQUILITY", 760, {2,3,8}, {11,9,21}, {15,15,20}, {23,20,30}},
    {"Mosslight Marsh", "CYPRESS & FIREFLIES", 1050, {10,19,18}, {4,15,15}, {10,15,10}, {18,25,13}},
    {"Emberfall Caldera", "ASH & FLOWING LAVA", 1350, {25,10,7}, {12,7,14}, {8,7,7}, {31,13,4}},
    {"Glimmerdeep Cavern", "CRYSTALS & HIDDEN POOLS", 1650, {3,8,19}, {4,13,23}, {7,10,18}, {14,27,31}},
    {"Cinderheart Grotto", "THERMAL VENTS & OBSIDIAN", 2100, {13,5,7}, {11,7,12}, {7,5,7}, {31,15,4}},
};

/* Hotspot centres are measured in hundredths of a world unit. */
const int hotspots[LOCATION_COUNT][HOTSPOT_COUNT] = {
    {-310, -102, 278}, {-278, 105, 323}, {-329, -110, 219},
    {-242, 83, 337}, {-330, -65, 250}, {-262, 116, 312},
    {-308, -82, 274}, {-322, 94, 309}, {-300, 68, 292},
    {-326, 118, 264},
};

/*
 * Fish are grouped in blocks of eight: the first eight live in Willow Pond,
 * the next eight in Copper River, and so on. value is the average-size price.
 */
const Fish fish[FISH_COUNT] = {
    /* Willow Pond */
    {"Bluegill", 9,0,1,0,7,21,29}, {"Speckled Perch", 9,0,2,0,25,23,7},
    {"Mud Catfish", 14,1,3,2,15,12,9}, {"Pumpkinseed", 17,1,2,0,31,15,4},
    {"Mirror Carp", 24,2,4,0,25,23,15}, {"Lily Koi", 31,2,4,0,31,9,13},
    {"Glass Goby", 43,3,4,1,12,28,27}, {"Willow Ghost", 65,4,5,2,24,29,20},

    /* Copper River */
    {"Rainbow Trout", 15,0,2,1,18,22,28}, {"Red Shiner", 16,0,3,1,31,9,9},
    {"Copper Chub", 24,1,3,0,24,14,7}, {"Smallmouth Bass", 29,1,4,0,13,22,8},
    {"River Sturgeon", 40,2,4,2,15,20,23}, {"Lantern Eel", 48,2,5,2,22,27,10},
    {"Golden Pike", 66,3,6,1,31,21,8}, {"Thunder Salmon", 92,4,7,1,17,13,31},

    /* Sunbreak Beach */
    {"Sand Flounder", 24,0,3,3,25,19,10}, {"Striped Mullet", 26,0,4,1,22,25,27},
    {"Pink Porgy", 35,1,4,0,31,14,18}, {"Blue Runner", 40,1,5,1,10,20,31},
    {"Sunset Snapper", 54,2,5,0,31,13,6}, {"Kite Ray", 65,2,6,3,24,14,28},
    {"Crown Seahorse", 88,3,7,0,31,24,5}, {"Foam Marlin", 123,4,8,1,11,24,31},

    /* Lantern Reef */
    {"Clownfish", 36,0,4,0,31,14,4}, {"Neon Wrasse", 39,0,5,1,8,29,18},
    {"Parrotfish", 52,1,5,0,7,27,28}, {"Ink Puffer", 60,1,6,0,21,7,27},
    {"Ribbon Moray", 76,2,6,2,24,28,8}, {"Prism Lionfish", 90,2,7,3,31,12,22},
    {"Disco Manta", 121,3,8,3,18,10,31}, {"Abyss Angler", 158,4,9,0,13,25,19},

    /* Frostglass Lake */
    {"Ice Smelt", 51,0,5,1,18,26,31}, {"Snowfin", 55,0,6,0,26,29,31},
    {"Blue Char", 69,1,6,1,7,18,31}, {"Glacier Burbot", 75,1,7,2,14,22,28},
    {"Frost Pike", 95,2,7,1,18,29,30}, {"Crystal Skate", 108,2,8,3,24,20,31},
    {"Aurora Koi", 142,3,9,0,16,31,22}, {"Whiteout Serpent", 181,4,10,2,27,30,31},

    /* Moon Sea */
    {"Comet Minnow", 68,0,6,1,15,24,31}, {"Moon Jelly", 75,0,7,3,27,14,31},
    {"Orbit Oscar", 94,1,7,0,17,15,28}, {"Meteor Mackerel", 103,1,8,1,29,13,8},
    {"Crater Crab", 128,2,8,3,31,17,25}, {"Stardust Eel", 146,2,9,2,23,20,31},
    {"Eclipse Ray", 178,3,10,3,15,12,28}, {"Lunar Leviathan", 240,4,11,2,30,25,31},

    /* Mosslight Marsh */
    {"Bog Minnow", 88,0,7,1,14,23,17}, {"Firefly Tetra", 96,0,7,0,27,29,12},
    {"Silt Loach", 118,1,8,2,17,16,9}, {"Ghost Carp", 135,1,8,0,20,27,22},
    {"Lantern Gar", 166,2,9,1,31,22,9}, {"Mossback Turtle", 198,2,9,2,13,24,14},
    {"Wisp Sturgeon", 252,3,11,2,22,28,24}, {"Marsh Wyrm", 330,4,12,2,18,29,21},

    /* Emberfall Caldera */
    {"Ash Sardine", 120,0,8,1,27,13,8}, {"Ember Perch", 138,0,8,0,31,19,6},
    {"Magma Eel", 166,1,9,2,31,9,3}, {"Basalt Crab", 192,1,9,3,18,13,12},
    {"Cinder Ray", 230,2,10,3,31,15,5}, {"Furnace Grouper", 268,2,11,0,25,9,5},
    {"Inferno Pike", 342,3,12,1,31,24,7}, {"Caldera Dragonfish", 440,4,14,2,31,11,4},

    /* Glimmerdeep Cavern: glow-in-the-dark and crystal-adapted cave species. */
    {"Prism Cavefish", 205,0,8,1,10,27,31}, {"Blind Lanternfish", 225,0,8,0,20,24,31},
    {"Quartz Loach", 260,1,9,2,16,19,29}, {"Echo Catfish", 295,1,9,2,12,18,24},
    {"Crystalfin Pike", 350,2,10,1,22,28,31}, {"Grotto Ray", 410,2,11,3,12,24,30},
    {"Cavern Crownfish", 490,3,12,0,31,24,16}, {"Gemstone Leviathan", 620,4,14,2,25,31,29},

    /* Cinderheart Grotto: heat-loving fish from the volcanic cave pools. */
    {"Steam Guppy", 245,0,9,0,31,21,10}, {"Charcoal Darter", 270,0,9,1,19,13,10},
    {"Sulfur Eel", 315,1,10,2,31,16,5}, {"Obsidian Crab", 360,1,10,3,13,10,12},
    {"Lava Lanternfish", 430,2,11,0,31,12,4}, {"Scorchfin Grouper", 510,2,12,0,25,9,5},
    {"Magma Crown Ray", 620,3,13,3,31,19,6}, {"Heartfire Dragon", 760,4,15,2,31,8,3},
};

/* Upgrade prices are the amount paid to move from the matching level. */
const unsigned rod_prices[MAX_ROD] = {55, 150, 340, 650, 1050, 1600};
const unsigned bait_prices[MAX_BAIT] = {40, 100, 220, 400};
const char *const rods[MAX_ROD + 1] = {
    "Twig Rod", "River Reed", "Carbon Cast", "Tidebreaker", "Starline",
    "Pearlbranch", "Deepstar"
};
const char *const baits[MAX_BAIT + 1] = {
    "Worms", "Glow Grubs", "Silver Lures", "Prism Flies", "Moon Dust"
};

/* Move the xorshift generator forward and return a value in [0, bound). */
static unsigned random_below(Game *g, unsigned bound)
{
    uint32_t x = g->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->rng = x;
    return bound ? x % bound : 0;
}

/* Start a clean playthrough; seed zero is replaced because xorshift needs it. */
void game_init(Game *g, uint32_t seed)
{
    *g = (Game){.day = 1, .unlocked = 1, .rng = seed ? seed : 1};
}

/* Check one discovery bit without exposing bit-shift details to the UI. */
bool game_fish_discovered(const Game *g, unsigned fish_index)
{
    if (fish_index >= FISH_COUNT)
        return false;
    return (g->collection[fish_index / 64] & (UINT64_C(1) << (fish_index % 64))) != 0;
}

/*
 * Give every species a plausible average length based on its body type and
 * fight strength. The exact formula is easy to tune without editing 80 rows.
 * Bluegill (the first species) averages 20 cm for the small/medium/big example.
 */
unsigned game_fish_average_cm(unsigned fish_index)
{
    if (fish_index >= FISH_COUNT)
        return 1;
    const Fish *f = &fish[fish_index];
    unsigned shape_bonus = f->shape == 2 ? 12 : f->shape == 3 ? 7 : f->shape == 1 ? 3 : 0;
    return 18 + f->strength * 2 + shape_bonus + (fish_index % 5) * 2;
}

/*
 * size_class: 0 = small (75% of average), 1 = average, 2 = large (180%).
 * Rounded integer scaling makes Bluegill pay 5, 9, and 16 coins respectively.
 */
unsigned game_fish_sale_price(unsigned fish_index, unsigned size_class)
{
    static const unsigned multiplier[] = {55, 100, 180};
    if (fish_index >= FISH_COUNT)
        return 0;
    if (size_class > 2)
        size_class = 1;
    return ((unsigned)fish[fish_index].value * multiplier[size_class] + 50) / 100;
}

/* Turn the fish's size category into the length shown in the catch and log UI. */
unsigned game_fish_length_cm(unsigned fish_index, unsigned size_class)
{
    static const unsigned multiplier[] = {75, 100, 180};
    if (size_class > 2)
        size_class = 1;
    return (game_fish_average_cm(fish_index) * multiplier[size_class] + 50) / 100;
}

/* Convert the horizontal camera angle to the world-space casting coordinate. */
int game_aim_x(const Game *g)
{
    return g->aim * 15;
}

/*
 * Each row is a different daily arrangement of the three deep-water pools.
 * The offsets are deliberately modest: pools move far enough to feel new, but
 * remain inside the player's normal camera/casting range. The day and location
 * select the layout, so the same save always reproduces the same pool positions.
 */
static const int daily_hotspot_translation[6] = {-42, -28, -14, 14, 28, 42};
static const int daily_hotspot_variation[6][HOTSPOT_COUNT] = {
    { 0,  4, -4},
    { 4,  0, -4},
    { 4, -4,  0},
    { 0, -4,  4},
    {-4,  0,  4},
    {-4,  4,  0}
};

/* Return one pool's current world-space centre in hundredths of a unit. */
int game_hotspot_x(const Game *g, unsigned hotspot_index)
{
    if (!g || g->location >= LOCATION_COUNT || hotspot_index >= HOTSPOT_COUNT)
        return 0;

    unsigned day_layout = ((g->day ? g->day : 1) - 1 + g->location * 2) % 6;
    return hotspots[g->location][hotspot_index] +
           daily_hotspot_translation[day_layout] +
           daily_hotspot_variation[day_layout][hotspot_index];
}

/* Return true when the cast point overlaps a pool in this day's arrangement. */
bool game_hotspot(const Game *g, int x)
{
    if (!g || g->location >= LOCATION_COUNT)
        return false;
    for (unsigned i = 0; i < HOTSPOT_COUNT; ++i) {
        int offset = x - game_hotspot_x(g, i);
        if (offset >= -HOTSPOT_RADIUS && offset <= HOTSPOT_RADIUS)
            return true;
    }
    return false;
}

/*
 * Pick one of the current location's eight fish. Higher-rarity fish have lower
 * base weights; improved bait and a hotspot improve their chances slightly.
 */
static unsigned choose_fish(Game *g, bool hotspot)
{
    unsigned weights[FISH_PER_LOCATION];
    unsigned total = 0;
    static const unsigned base[] = {28, 17, 8, 3, 1};

    for (unsigned i = 0; i < FISH_PER_LOCATION; ++i) {
        unsigned rarity = fish[g->location * FISH_PER_LOCATION + i].rarity;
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

/*
 * Finish a cast. Successful catches update the species collection, catch count,
 * largest recorded size, and today's basket using the actual size-based price.
 */
static void finish_cast(Game *g, bool landed)
{
    g->mode = RESULT;
    g->age = 0;
    g->landed = landed;
    g->pulling = false;

    if (landed) {
        unsigned word = g->target / 64;
        uint64_t bit = UINT64_C(1) << (g->target % 64);
        g->first = !(g->collection[word] & bit);
        g->collection[word] |= bit;
        if (g->first)
            ++g->discovered;

        if (g->catch_count[g->target] < 65535)
            ++g->catch_count[g->target];

        unsigned length = game_fish_length_cm(g->target, g->target_size);
        if (length > g->best_size_cm[g->target])
            g->best_size_cm[g->target] = (uint8_t)length;

        ++g->basket_count;
        g->basket_value += game_fish_sale_price(g->target, g->target_size);
    }
}

/*
 * Advance the fishing state machine by one video frame. A press starts a cast
 * or sets the hook; holding the action reels, while releasing it reduces tension.
 */
void game_step(Game *g, bool press, bool hold)
{
    ++g->tick;
    ++g->age;

    switch (g->mode) {
    case READY: {
        if (!press)
            break;

        g->cast_x = game_aim_x(g);
        bool hotspot = game_hotspot(g, g->cast_x);
        g->target = choose_fish(g, hotspot);

        /* Fish sizes are random per encounter: 28% small, 58% average, 14% big. */
        unsigned size_roll = random_below(g, 100);
        g->target_size = size_roll < 28 ? 0 : size_roll < 86 ? 1 : 2;

        g->bite_at = 56 + random_below(g, 130) - g->bait * 8;
        if (hotspot)
            g->bite_at = g->bite_at / 2 + 8;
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

            /*
             * Work in signed arithmetic: a high rod level can exceed the
             * tension added by a weak fish. Unsigned subtraction would wrap
             * to a huge number and make the line snap immediately.
             */
            int tension_change = 4 + (int)strength * (g->surge ? 2 : 1) - (int)g->rod;
            if (tension_change >= 0) {
                g->tension += (unsigned)tension_change;
            } else {
                unsigned relief = (unsigned)(-tension_change);
                g->tension = g->tension > relief ? g->tension - relief : 0;
            }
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

/* Convert the entire unsold basket into coins and clear it. */
void game_sell(Game *g)
{
    g->coins += g->basket_value;
    g->basket_value = 0;
    g->basket_count = 0;
}

/* Move the game into its night market state and stop any active reeling. */
void game_end_day(Game *g)
{
    g->daylight = DAY_TICKS;
    g->mode = MARKET;
    g->pulling = false;
}

/* Advance the in-game clock; return true only on the frame nightfall begins. */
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

/* Sell any remaining basket automatically and begin the next fishing day. */
void game_start_day(Game *g)
{
    game_sell(g);
    ++g->day;
    g->daylight = 0;
    g->mode = READY;
}

/* Unlock a destination by paying once, then move there and reset the camera. */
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

/* Buy the next rod or bait level if the player has enough coins. */
bool game_buy(Game *g, bool bait)
{
    unsigned *level = bait ? &g->bait : &g->rod;
    unsigned maximum = bait ? MAX_BAIT : MAX_ROD;
    const unsigned *prices = bait ? bait_prices : rod_prices;

    if (*level >= maximum)
        return false;

    unsigned price = prices[*level];
    if (g->coins < price)
        return false;

    g->coins -= price;
    ++*level;
    return true;
}
