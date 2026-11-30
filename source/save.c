#include <fat.h>
#include <stddef.h>
#include <stdio.h>
#include "save.h"

enum {
    SAVE_MAGIC_V1 = 0x4D4F4F31, /* Original Moonline save format. */
    SAVE_MAGIC = 0x4D4F4F32  /* Current format, including in-day progress. */
};

typedef struct {
    uint32_t magic, generation;
    uint32_t day, coins, rod, bait, location, unlocked, rng;
    uint32_t collection_low, collection_high, checksum;
} CheckpointV1;

typedef struct {
    uint32_t magic, generation;
    uint32_t day, coins, rod, bait, location, unlocked, rng;
    uint32_t daylight, basket_count, basket_value;
    uint32_t collection_low, collection_high, checksum;
} Checkpoint;

static const char *const slots[] = {
    "fat:/moonline-a.sav", "fat:/moonline-b.sav"
};
static uint32_t generation;
static bool storage_ready;
static bool checkpoint_exists;

static uint32_t checksum_bytes(const void *data, size_t size)
{
    const unsigned char *bytes = (const unsigned char *)data;
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < size; ++i)
        hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
}

static uint32_t checkpoint_checksum(const Checkpoint *checkpoint)
{
    return checksum_bytes(checkpoint, offsetof(Checkpoint, checksum));
}

static uint32_t legacy_checksum(const CheckpointV1 *checkpoint)
{
    return checksum_bytes(checkpoint, offsetof(CheckpointV1, checksum));
}

static bool valid_collection(uint32_t high)
{
    if (FISH_COUNT <= 32)
        return high == 0;
    /* Use a 64-bit shift so the 64-species case does not shift by 32 bits. */
    uint64_t valid_high_bits = (UINT64_C(1) << (FISH_COUNT - 32)) - 1;
    return (((uint64_t)high) & ~valid_high_bits) == 0;
}

static bool valid_checkpoint(const Checkpoint *p)
{
    const uint32_t allowed_locations = (UINT32_C(1) << LOCATION_COUNT) - 1;
    return p->magic == SAVE_MAGIC &&
           p->checksum == checkpoint_checksum(p) &&
           p->day >= 1 && p->rod <= MAX_GEAR && p->bait <= MAX_GEAR &&
           p->location < LOCATION_COUNT && (p->unlocked & 1u) &&
           !(p->unlocked & ~allowed_locations) &&
           (p->unlocked & (UINT32_C(1) << p->location)) &&
           p->daylight <= DAY_TICKS && valid_collection(p->collection_high);
}

static bool read_slot(unsigned slot, Checkpoint *out)
{
    FILE *file = fopen(slots[slot], "rb");
    if (!file)
        return false;

    uint32_t magic = 0;
    bool read_magic = fread(&magic, sizeof(magic), 1, file) == 1;
    bool valid = false;
    rewind(file);

    if (read_magic && magic == SAVE_MAGIC) {
        Checkpoint current;
        if (fread(&current, sizeof(current), 1, file) == 1 &&
            valid_checkpoint(&current)) {
            *out = current;
            valid = true;
        }
    } else if (read_magic && magic == SAVE_MAGIC_V1) {
        CheckpointV1 old;
        if (fread(&old, sizeof(old), 1, file) == 1) {
            Checkpoint converted = {
                .magic = SAVE_MAGIC,
                .generation = old.generation,
                .day = old.day,
                .coins = old.coins,
                .rod = old.rod,
                .bait = old.bait,
                .location = old.location,
                .unlocked = old.unlocked,
                .rng = old.rng,
                .daylight = 0,
                .basket_count = 0,
                .basket_value = 0,
                .collection_low = old.collection_low,
                .collection_high = old.collection_high,
            };
            /* Validate the old checksum before accepting the converted data. */
            bool old_valid = old.checksum == legacy_checksum(&old);
            converted.checksum = checkpoint_checksum(&converted);
            if (old_valid && converted.day >= 1 &&
                converted.rod <= MAX_GEAR && converted.bait <= MAX_GEAR &&
                converted.location < LOCATION_COUNT &&
                (converted.unlocked & 1u) &&
                !(converted.unlocked & ~((UINT32_C(1) << LOCATION_COUNT) - 1)) &&
                (converted.unlocked & (UINT32_C(1) << converted.location)) &&
                /* V1 saves came from the original 48-fish (six-place) game. */
                converted.collection_high < (UINT32_C(1) << 16)) {
                *out = converted;
                valid = true;
            }
        }
    }

    fclose(file);
    return valid;
}

bool save_open(Game *g)
{
    storage_ready = fatInitDefault();
    checkpoint_exists = false;
    generation = 0;
    if (!storage_ready)
        return false;

    Checkpoint a, b;
    bool first = read_slot(0, &a);
    bool second = read_slot(1, &b);
    if (!first && !second)
        return true; /* Storage works; this is a new game. */

    /* Signed subtraction handles the generation counter wrapping around. */
    const Checkpoint *p = first &&
        (!second || (int32_t)(a.generation - b.generation) >= 0) ? &a : &b;
    game_init(g, p->rng);
    generation = p->generation;
    g->day = p->day;
    g->coins = p->coins;
    g->rod = p->rod;
    g->bait = p->bait;
    g->location = p->location;
    g->unlocked = p->unlocked;
    g->daylight = p->daylight;
    g->basket_count = p->basket_count;
    g->basket_value = p->basket_value;
    g->collection = ((uint64_t)p->collection_high << 32) | p->collection_low;
    for (unsigned i = 0; i < FISH_COUNT; ++i)
        g->discovered += (unsigned)((g->collection >> i) & 1u);
    g->mode = g->daylight == DAY_TICKS ? MARKET : READY;
    checkpoint_exists = true;
    return true;
}

bool save_has_checkpoint(void)
{
    return checkpoint_exists;
}

bool save_checkpoint(const Game *g)
{
    if (!storage_ready)
        return false;

    Checkpoint p = {
        .magic = SAVE_MAGIC,
        .generation = generation + 1,
        .day = g->day,
        .coins = g->coins,
        .rod = g->rod,
        .bait = g->bait,
        .location = g->location,
        .unlocked = g->unlocked,
        .rng = g->rng ? g->rng : 1,
        .daylight = g->daylight,
        .basket_count = g->basket_count,
        .basket_value = g->basket_value,
        .collection_low = (uint32_t)g->collection,
        .collection_high = (uint32_t)(g->collection >> 32),
    };
    p.checksum = checkpoint_checksum(&p);

    /* Never overwrite the newest good slot: alternate between the two files. */
    unsigned slot = p.generation & 1u;
    FILE *file = fopen(slots[slot], "wb");
    if (!file)
        return false;
    bool complete = fwrite(&p, sizeof(p), 1, file) == 1;
    if (fflush(file) != 0)
        complete = false;
    if (fclose(file) != 0)
        complete = false;
    if (!complete)
        return false;

    /* Read back the file so a failed or truncated write is reported immediately. */
    Checkpoint verify;
    if (!read_slot(slot, &verify) || verify.generation != p.generation)
        return false;

    generation = p.generation;
    checkpoint_exists = true;
    return true;
}
