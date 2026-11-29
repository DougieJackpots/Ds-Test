#include <fat.h>
#include <stdio.h>
#include "save.h"

enum { SAVE_MAGIC = 0x4D4F4F31 };
typedef struct {
    uint32_t magic, generation;
    uint32_t day, coins, rod, bait, location, unlocked, rng;
    uint32_t collection_low, collection_high, checksum;
} Checkpoint;

static const char *const slots[] = {"fat:/moonline-a.sav", "fat:/moonline-b.sav"};
static uint32_t generation;

static uint32_t checksum(const Checkpoint *checkpoint)
{
    const unsigned char *bytes = (const unsigned char *)checkpoint;
    uint32_t hash = 2166136261u;
    for (unsigned i = 0; i < sizeof(*checkpoint) - sizeof(checkpoint->checksum); ++i)
        hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
}

static bool read_slot(unsigned slot, Checkpoint *checkpoint)
{
    FILE *file = fopen(slots[slot],"rb");
    if (!file) return false;
    bool complete = fread(checkpoint,sizeof(*checkpoint),1,file) == 1;
    fclose(file);
    return complete && checkpoint->magic == SAVE_MAGIC &&
           checkpoint->checksum == checksum(checkpoint) && checkpoint->day >= 1 &&
           checkpoint->rod <= MAX_GEAR && checkpoint->bait <= MAX_GEAR &&
           checkpoint->location < LOCATION_COUNT && (checkpoint->unlocked & 1) &&
           (checkpoint->unlocked & (1u << checkpoint->location)) &&
           checkpoint->collection_high < (1u << (FISH_COUNT - 32));
}

bool save_open(Game *g)
{
    if (!fatInitDefault()) return false;
    Checkpoint a, b;
    bool first = read_slot(0,&a);
    bool second = read_slot(1,&b);
    if (!first && !second) return true;
    const Checkpoint *p = first && (!second || a.generation >= b.generation) ? &a : &b;
    game_init(g,p->rng);
    generation = p->generation;
    g->day = p->day;
    g->coins = p->coins;
    g->rod = p->rod;
    g->bait = p->bait;
    g->location = p->location;
    g->unlocked = p->unlocked;
    g->collection = ((uint64_t)p->collection_high << 32) | p->collection_low;
    for (unsigned i = 0; i < FISH_COUNT; ++i)
        g->discovered += (g->collection >> i) & 1u;
    return true;
}

bool save_checkpoint(const Game *g)
{
    Checkpoint p = {
        .magic = SAVE_MAGIC, .generation = generation+1,
        .day = g->day, .coins = g->coins, .rod = g->rod, .bait = g->bait,
        .location = g->location, .unlocked = g->unlocked, .rng = g->rng,
        .collection_low = g->collection, .collection_high = g->collection >> 32,
    };
    p.checksum = checksum(&p);
    FILE *file = fopen(slots[p.generation % 2],"wb");
    if (!file) return false;
    bool complete = fwrite(&p,sizeof(p),1,file) == 1;
    if (fclose(file) != 0 || !complete) return false;
    generation = p.generation;
    return true;
}
