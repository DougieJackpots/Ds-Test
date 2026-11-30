/*
 * Moonline save system.
 * Two alternating FAT files are used so a partly-written checkpoint does not
 * overwrite the only known-good save. Every file includes a checksum and a
 * generation number. This version also migrates the previous MOO1 and MOO2
 * formats, so existing player progress remains usable after the update.
 */

#include <fat.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "save.h"

/* Save signatures distinguish the original, intermediate, and expanded data. */
enum {
    SAVE_MAGIC_V1 = 0x4D4F4F31, /* Original save structure. */
    SAVE_MAGIC_V2 = 0x4D4F4F32, /* Previous save structure with day/basket. */
    SAVE_MAGIC = 0x4D4F4F33      /* Current structure with 80 fish records. */
};

/* Exact layout of the earliest save version; do not change this structure. */
typedef struct {
    uint32_t magic, generation;
    uint32_t day, coins, rod, bait, location, unlocked, rng;
    uint32_t collection_low, collection_high, checksum;
} CheckpointV1;

/* Exact layout of the immediately previous save version; keep for migration. */
typedef struct {
    uint32_t magic, generation;
    uint32_t day, coins, rod, bait, location, unlocked, rng;
    uint32_t daylight, basket_count, basket_value;
    uint32_t collection_low, collection_high, checksum;
} CheckpointV2;

/*
 * Current save structure. Four 32-bit words store the 128-bit species set;
 * the two arrays then hold catch totals and best lengths for all 80 species.
 */
typedef struct {
    uint32_t magic, generation;
    uint32_t day, coins, rod, bait, location, unlocked, rng;
    uint32_t daylight, basket_count, basket_value;
    uint32_t collection_word[4];
    uint16_t catch_count[FISH_COUNT];
    uint8_t best_size_cm[FISH_COUNT];
    uint32_t checksum;
} Checkpoint;

/* Keep the two recovery files in the root of the flashcart/emulator FAT drive. */
static const char *const slots[] = {
    "fat:/moonline-a.sav", "fat:/moonline-b.sav"
};

static uint32_t generation;
static bool storage_ready;
static bool checkpoint_exists;

/* FNV-1a checksum: small, deterministic, and inexpensive on DS hardware. */
static uint32_t checksum_bytes(const void *data, size_t size)
{
    const unsigned char *bytes = (const unsigned char *)data;
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < size; ++i)
        hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
}

/* Hash only the bytes before the checksum field itself. */
static uint32_t checkpoint_checksum(const Checkpoint *checkpoint)
{
    return checksum_bytes(checkpoint, offsetof(Checkpoint, checksum));
}

/* Checksum helpers for the two legacy structures. */
static uint32_t v1_checksum(const CheckpointV1 *checkpoint)
{
    return checksum_bytes(checkpoint, offsetof(CheckpointV1, checksum));
}

/* Verify the save format that followed the original MOO1 layout. */
static uint32_t v2_checksum(const CheckpointV2 *checkpoint)
{
    return checksum_bytes(checkpoint, offsetof(CheckpointV2, checksum));
}

/* Check that only bits belonging to real fish species are set in the save. */
static bool valid_collection_words(const uint32_t words[4])
{
    for (unsigned i = 0; i < 4; ++i) {
        int remaining = FISH_COUNT - (int)(i * 32);
        if (remaining <= 0 && words[i] != 0)
            return false;
        if (remaining > 0 && remaining < 32) {
            uint32_t allowed = (UINT32_C(1) << remaining) - 1;
            if (words[i] & ~allowed)
                return false;
        }
    }
    return true;
}

/* Validate the common gameplay fields before accepting a checkpoint. */
static bool valid_core_fields(uint32_t day, uint32_t rod, uint32_t bait,
                              uint32_t location, uint32_t unlocked,
                              uint32_t daylight)
{
    const uint32_t allowed_locations = (UINT32_C(1) << LOCATION_COUNT) - 1;
    return day >= 1 && rod <= MAX_ROD && bait <= MAX_BAIT &&
           location < LOCATION_COUNT && (unlocked & 1u) &&
           !(unlocked & ~allowed_locations) &&
           (unlocked & (UINT32_C(1) << location)) && daylight <= DAY_TICKS;
}

/* Validate a complete current-format record. */
static bool valid_checkpoint(const Checkpoint *p)
{
    return p->magic == SAVE_MAGIC &&
           p->checksum == checkpoint_checksum(p) &&
           valid_core_fields(p->day,p->rod,p->bait,p->location,p->unlocked,p->daylight) &&
           valid_collection_words(p->collection_word);
}

/* Copy the first 64 discovery bits from an older save into a new checkpoint. */
static void copy_legacy_collection(Checkpoint *out, uint32_t low, uint32_t high)
{
    out->collection_word[0] = low;
    out->collection_word[1] = high;
    out->collection_word[2] = 0;
    out->collection_word[3] = 0;

    /* Old saves knew the species but did not record count or best length. */
    for (unsigned i = 0; i < 64 && i < FISH_COUNT; ++i) {
        bool discovered = i < 32 ? ((low >> i) & 1u) != 0 :
                                   ((high >> (i - 32)) & 1u) != 0;
        if (discovered) {
            out->catch_count[i] = 1;
            out->best_size_cm[i] = (uint8_t)game_fish_average_cm(i);
        }
    }
}

/* Convert the MOO2 layout into the current in-memory checkpoint structure. */
static bool convert_v2(const CheckpointV2 *old, Checkpoint *out)
{
    if (old->magic != SAVE_MAGIC_V2 || old->checksum != v2_checksum(old) ||
        !valid_core_fields(old->day,old->rod,old->bait,old->location,
                           old->unlocked,old->daylight))
        return false;

    memset(out,0,sizeof(*out));
    out->magic = SAVE_MAGIC;
    out->generation = old->generation;
    out->day = old->day;
    out->coins = old->coins;
    out->rod = old->rod;
    out->bait = old->bait;
    out->location = old->location;
    out->unlocked = old->unlocked;
    out->rng = old->rng;
    out->daylight = old->daylight;
    out->basket_count = old->basket_count;
    out->basket_value = old->basket_value;
    copy_legacy_collection(out,old->collection_low,old->collection_high);
    out->checksum = checkpoint_checksum(out);
    return true;
}

/* Convert the oldest MOO1 layout; its missing clock and basket start at zero. */
static bool convert_v1(const CheckpointV1 *old, Checkpoint *out)
{
    const uint32_t allowed_locations = (UINT32_C(1) << LOCATION_COUNT) - 1;
    bool old_valid = old->magic == SAVE_MAGIC_V1 &&
                     old->checksum == v1_checksum(old) &&
                     old->day >= 1 && old->rod <= 4 && old->bait <= 4 &&
                     old->location < 6 && (old->unlocked & 1u) &&
                     !(old->unlocked & ~allowed_locations) &&
                     (old->unlocked & (UINT32_C(1) << old->location)) &&
                     old->collection_high < (UINT32_C(1) << 16);
    if (!old_valid)
        return false;

    memset(out,0,sizeof(*out));
    out->magic = SAVE_MAGIC;
    out->generation = old->generation;
    out->day = old->day;
    out->coins = old->coins;
    out->rod = old->rod;
    out->bait = old->bait;
    out->location = old->location;
    out->unlocked = old->unlocked;
    out->rng = old->rng;
    out->daylight = 0;
    copy_legacy_collection(out,old->collection_low,old->collection_high);
    out->checksum = checkpoint_checksum(out);
    return true;
}

/*
 * Read one save slot and convert it to the current format. The caller chooses
 * between the two slots using generation numbers after both have been read.
 */
static bool read_slot(unsigned slot, Checkpoint *out)
{
    FILE *file = fopen(slots[slot], "rb");
    if (!file)
        return false;

    uint32_t magic = 0;
    bool got_magic = fread(&magic,sizeof(magic),1,file) == 1;
    bool valid = false;
    rewind(file);

    if (got_magic && magic == SAVE_MAGIC) {
        Checkpoint current;
        if (fread(&current,sizeof(current),1,file) == 1 && valid_checkpoint(&current)) {
            *out = current;
            valid = true;
        }
    } else if (got_magic && magic == SAVE_MAGIC_V2) {
        CheckpointV2 previous;
        if (fread(&previous,sizeof(previous),1,file) == 1)
            valid = convert_v2(&previous,out);
    } else if (got_magic && magic == SAVE_MAGIC_V1) {
        CheckpointV1 original;
        if (fread(&original,sizeof(original),1,file) == 1)
            valid = convert_v1(&original,out);
    }

    fclose(file);
    return valid;
}

/*
 * Initialise FAT storage and restore the newest valid checkpoint. If no save
 * exists, return true to indicate that storage is working and a new game can
 * be saved. A false return means FAT/DLDI was unavailable.
 */
bool save_open(Game *g)
{
    storage_ready = fatInitDefault();
    checkpoint_exists = false;
    generation = 0;
    if (!storage_ready)
        return false;

    Checkpoint a, b;
    bool first = read_slot(0,&a);
    bool second = read_slot(1,&b);
    if (!first && !second)
        return true;

    /* Signed subtraction correctly compares generations across wrap-around. */
    const Checkpoint *p = first &&
        (!second || (int32_t)(a.generation - b.generation) >= 0) ? &a : &b;

    game_init(g,p->rng);
    g->day = p->day;
    g->coins = p->coins;
    g->rod = p->rod;
    g->bait = p->bait;
    g->location = p->location;
    g->unlocked = p->unlocked;
    g->daylight = p->daylight;
    g->basket_count = p->basket_count;
    g->basket_value = p->basket_value;

    g->collection[0] = ((uint64_t)p->collection_word[1] << 32) | p->collection_word[0];
    g->collection[1] = ((uint64_t)p->collection_word[3] << 32) | p->collection_word[2];
    memcpy(g->catch_count,p->catch_count,sizeof(g->catch_count));
    memcpy(g->best_size_cm,p->best_size_cm,sizeof(g->best_size_cm));

    for (unsigned i = 0; i < FISH_COUNT; ++i)
        g->discovered += (unsigned)((g->collection[i / 64] >> (i % 64)) & 1u);

    /* A resumed save always returns to a safe fishing/menu state. */
    g->mode = g->daylight == DAY_TICKS ? MARKET : READY;
    generation = p->generation;
    checkpoint_exists = true;
    return true;
}

/* Tell the title screen whether a valid checkpoint was restored. */
bool save_has_checkpoint(void)
{
    return checkpoint_exists;
}

/*
 * Write a new checkpoint to the older of the two slots, flush it, then reopen
 * and verify it. The latest verified slot is never overwritten by this write.
 */
bool save_checkpoint(const Game *g)
{
    if (!storage_ready)
        return false;

    Checkpoint p = {0};
    p.magic = SAVE_MAGIC;
    p.generation = generation + 1;
    p.day = g->day;
    p.coins = g->coins;
    p.rod = g->rod;
    p.bait = g->bait;
    p.location = g->location;
    p.unlocked = g->unlocked;
    p.rng = g->rng ? g->rng : 1;
    p.daylight = g->daylight;
    p.basket_count = g->basket_count;
    p.basket_value = g->basket_value;

    p.collection_word[0] = (uint32_t)g->collection[0];
    p.collection_word[1] = (uint32_t)(g->collection[0] >> 32);
    p.collection_word[2] = (uint32_t)g->collection[1];
    p.collection_word[3] = (uint32_t)(g->collection[1] >> 32);
    memcpy(p.catch_count,g->catch_count,sizeof(p.catch_count));
    memcpy(p.best_size_cm,g->best_size_cm,sizeof(p.best_size_cm));
    p.checksum = checkpoint_checksum(&p);

    /* Alternating slots preserve the previous good checkpoint on write error. */
    unsigned slot = p.generation & 1u;
    FILE *file = fopen(slots[slot], "wb");
    if (!file)
        return false;

    bool complete = fwrite(&p,sizeof(p),1,file) == 1;
    if (fflush(file) != 0)
        complete = false;
    if (fclose(file) != 0)
        complete = false;
    if (!complete)
        return false;

    /* A write is not considered successful until the file passes a read-back. */
    Checkpoint verify;
    if (!read_slot(slot,&verify) || verify.generation != p.generation)
        return false;

    generation = p.generation;
    checkpoint_exists = true;
    return true;
}
