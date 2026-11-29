#include <nds.h>
#include <stdio.h>
#include "font.h"
#include "game.h"
#include "scene.h"
#include "save.h"

#define INK (BIT(15) | RGB15(30,31,29))
#define MINT (BIT(15) | RGB15(11,31,23))
#define GOLD (BIT(15) | RGB15(31,25,11))
#define ROSE (BIT(15) | RGB15(31,11,14))
#define BACK (BIT(15) | RGB15(2,5,9))
#define PANEL (BIT(15) | RGB15(5,10,15))
#define MUTED (BIT(15) | RGB15(18,23,25))
#define EDGE (BIT(15) | RGB15(8,17,21))

static uint16_t canvas[256 * 192] __attribute__((aligned(32)));
static uint16_t *bottom;
static unsigned journal_page;
static bool storage_available;
static unsigned save_notice_until;
static const char *save_notice;

static void rect(int x, int y, int w, int h, uint16_t c)
{
    for (int j = y; j < y+h; ++j)
        for (int i = x; i < x+w; ++i)
            canvas[256*j+i] = c;
}

static void label(int x, int y, const char *s, unsigned scale, uint16_t c)
{
    for (; *s && x + (int)(6*scale) <= 256; ++s, x += 6*scale) {
        unsigned ch = (unsigned char)*s;
        if (ch < 32 || ch > 126) ch = '?';
        for (unsigned j = 0; j < 8; ++j)
            for (unsigned i = 0; i < 6; ++i)
                if (glyphs[ch-32][j] & (1u << i))
                    rect(x+i*scale,y+j*scale,scale,scale,c);
    }
}

static void button(int x, int y, int w, int h, const char *s, uint16_t c)
{
    rect(x,y,w,h,PANEL);
    rect(x,y,w,2,c);
    label(x+7,y+(h-8)/2,s,1,c);
}

static void meter(int x, int y, unsigned fill, uint16_t c)
{
    rect(x,y,154,8,EDGE);
    rect(x,y,fill > 154 ? 154 : fill,8,c);
}

static void fishing_ui(const Game *g)
{
    const Fish *f = &fish[g->target];
    const char *hint = "Tap CAST to drop your line.";
    const char *action = "CAST  [A]";
    uint16_t color = MINT;
    rect(8,44,240,85,PANEL);
    label(15,52,locations[g->location].subtitle,1,MUTED);
    switch (g->mode) {
    case READY:
        label(15,70,"Cast a line",2,INK);
        break;
    case WAITING:
        label(15,70,"Waiting...",2,INK);
        hint = "Watch the bobber for a bite.";
        action = "LINE IN THE WATER";
        color = MUTED;
        break;
    case BITE:
        label(15,70,"BITE!",2,GOLD);
        hint = "Tap the reel quickly to hook it!";
        action = "SET HOOK  [A]";
        color = GOLD;
        break;
    case FIGHT:
        label(15,68,"REEL IN",1,INK);
        label(15,83,"TENSION",1,INK);
        meter(83,68,g->progress*154/(850+f->strength*33),MINT);
        meter(83,83,g->tension*154/1000,g->tension >= 720 ? ROSE : GOLD);
        hint = g->tension >= 720 ? "LET GO! Give the fish some slack." :
               g->surge ? "Fish is surging. Watch tension." : "Hold to reel. Release for slack.";
        action = g->pulling ? "REELING..." : "HOLD TO REEL  [A]";
        color = g->tension >= 720 ? ROSE : MINT;
        break;
    case RESULT:
        if (g->landed) {
            static const char *const rarity[] = {"Common","Uncommon","Rare","Epic","Legendary"};
            char line[40];
            label(15,69,f->name,2,GOLD);
            snprintf(line,sizeof(line),"%s / %u coins%s",rarity[f->rarity],f->value,
                     g->first ? " / NEW!" : "");
            label(15,94,line,1,MINT);
            hint = "Added to today's catch.";
        } else {
            label(15,70,"Fish escaped",2,ROSE);
            hint = "Set the hook fast. Ease off when red.";
        }
        action = "CONTINUE  [A]";
        break;
    default:
        break;
    }
    if (g->mode == READY && g->tick < save_notice_until) hint = save_notice;
    label(15,113,hint,1,INK);
    button(8,134,240,28,action,color);
    if (g->mode == READY) {
        button(8,167,78,20,"TRAVEL",MUTED);
        button(89,167,78,20,"FISH LOG",MUTED);
        button(170,167,78,20,"END DAY",GOLD);
    }
}

static void travel_ui(const Game *g)
{
    for (unsigned i = 0; i < LOCATION_COUNT; ++i) {
        char text[40];
        bool open = (g->unlocked & (1u<<i)) != 0;
        if (open) snprintf(text,sizeof(text),"%s  /  %s",locations[i].name,
                           g->location == i ? "HERE" : "OPEN");
        else snprintf(text,sizeof(text),"%s  /  %u coins",locations[i].name,locations[i].fee);
        button(8,43+i*20,240,18,text,open ? MINT : g->coins >= locations[i].fee ? GOLD : MUTED);
    }
    button(8,166,240,20,"BACK  [B]",INK);
}

static void journal_ui(const Game *g)
{
    char text[40];
    snprintf(text,sizeof(text),"%s  %u/%u",locations[journal_page].name,g->discovered,FISH_COUNT);
    label(10,44,text,1,GOLD);
    for (unsigned i = 0; i < FISH_PER_LOCATION; ++i) {
        unsigned index = journal_page*FISH_PER_LOCATION+i;
        bool known = (g->collection & (UINT64_C(1)<<index)) != 0;
        rect(8,57+13*i,240,12,PANEL);
        label(13,59+13*i,known ? fish[index].name : "Undiscovered",1,known ? INK : MUTED);
        if (known) {
            snprintf(text,sizeof(text),"%u coins",fish[index].value);
            label(181,59+13*i,text,1,MINT);
        }
    }
    button(8,166,65,20,"<  PREV",MUTED);
    button(78,166,100,20,"BACK  [B]",INK);
    button(183,166,65,20,"NEXT  >",MUTED);
}

static void market_ui(const Game *g)
{
    char text[40];
    snprintf(text,sizeof(text),"Sell %u fish  /  +%u coins",g->basket_count,g->basket_value);
    button(8,44,240,24,g->basket_count ? text : "Basket empty",g->basket_count ? GOLD : MUTED);
    snprintf(text,sizeof(text),"ROD   %s",rods[g->rod]);
    label(11,75,text,1,INK);
    if (g->rod < MAX_GEAR)
        snprintf(text,sizeof(text),"%s / %u coins",rods[g->rod+1],rod_prices[g->rod]);
    button(8,85,240,20,g->rod < MAX_GEAR ? text : "Rod fully upgraded",
           g->rod < MAX_GEAR && g->coins >= rod_prices[g->rod] ? MINT : MUTED);
    snprintf(text,sizeof(text),"BAIT  %s",baits[g->bait]);
    label(11,113,text,1,INK);
    if (g->bait < MAX_GEAR)
        snprintf(text,sizeof(text),"%s / %u coins",baits[g->bait+1],bait_prices[g->bait]);
    button(8,123,240,20,g->bait < MAX_GEAR ? text : "Bait fully upgraded",
           g->bait < MAX_GEAR && g->coins >= bait_prices[g->bait] ? MINT : MUTED);
    if (!g->forced_market) button(8,166,72,20,"BACK [B]",INK);
    button(g->forced_market ? 8 : 85,166,g->forced_market ? 240 : 163,20,"NEXT DAY  [START]",GOLD);
}

static void draw_ui(const Game *g)
{
    char text[44];
    rect(0,0,256,192,BACK);
    rect(0,0,256,38,PANEL);
    rect(0,37,256,2,EDGE);
    const char *title = g->mode == MARKET ? "Night Market" :
                        g->mode == TRAVEL ? "Travel Map" :
                        g->mode == JOURNAL ? "Fish Log" : locations[g->location].name;
    label(8,5,title,2,INK);
    snprintf(text,sizeof(text),"DAY %u   CASTS %u/%d   COINS %u",g->day,
             CASTS_PER_DAY-g->casts,CASTS_PER_DAY,g->coins);
    label(9,25,text,1,MINT);
    switch (g->mode) {
    case MARKET: market_ui(g); break;
    case JOURNAL: journal_ui(g); break;
    case TRAVEL: travel_ui(g); break;
    default: fishing_ui(g); break;
    }
    DC_FlushRange(canvas,sizeof(canvas));
    dmaCopyHalfWords(3,canvas,bottom,sizeof(canvas));
}

static void open_market(Game *g)
{
    g->forced_market = g->casts == CASTS_PER_DAY;
    g->mode = MARKET;
}

static void update(Game *g)
{
    static bool reel_touch;
    scanKeys();
    unsigned down = keysDown(), held = keysHeld();
    touchPosition t = {0};
    bool tap = (down & KEY_TOUCH) != 0;
    if (tap) {
        touchRead(&t);
        reel_touch = t.px >= 8 && t.px < 248 && t.py >= 134 && t.py < 163;
    }
    if (!(held & KEY_TOUCH)) reel_touch = false;
    bool press = (down & KEY_A) || (tap && reel_touch);
    bool hold = (held & KEY_A) || reel_touch;
    switch (g->mode) {
    case READY:
        if (down & KEY_START || (tap && t.py >= 167 && t.px >= 170))
            open_market(g);
        else if (down & KEY_X || (tap && t.py >= 167 && t.px < 89))
            g->mode = TRAVEL;
        else if (down & KEY_Y || (tap && t.py >= 167 && t.px < 170)) {
            journal_page = g->location;
            g->mode = JOURNAL;
        }
        break;
    case RESULT:
        if (press) {
            if (g->casts == CASTS_PER_DAY) open_market(g);
            else g->mode = READY;
            press = false;
        }
        break;
    case TRAVEL:
        if (down & KEY_B || (tap && t.py >= 166)) g->mode = READY;
        else if (tap && t.py >= 43 && t.py < 163)
            game_travel(g,(t.py-43)/20);
        press = false;
        break;
    case JOURNAL:
        if (down & KEY_B || (tap && t.py >= 166 && t.px >= 78 && t.px < 183))
            g->mode = READY;
        else if (down & KEY_LEFT || (tap && t.py >= 166 && t.px < 78))
            journal_page = (journal_page+LOCATION_COUNT-1)%LOCATION_COUNT;
        else if (down & KEY_RIGHT || (tap && t.py >= 166 && t.px >= 183))
            journal_page = (journal_page+1)%LOCATION_COUNT;
        press = false;
        break;
    case MARKET:
        if (down & KEY_START || (tap && t.py >= 166 && (g->forced_market || t.px >= 85))) {
            game_start_day(g);
            save_notice = storage_available && save_checkpoint(g) ? "New day. Progress saved." :
                          storage_available ? "New day. Save write failed." : "New day. No save storage.";
            save_notice_until = g->tick + 180;
        } else if (!g->forced_market && (down & KEY_B || (tap && t.py >= 166)))
            g->mode = READY;
        else if (tap && t.py >= 44 && t.py < 68) game_sell(g);
        else if (tap && t.py >= 85 && t.py < 105) game_buy(g,false);
        else if (tap && t.py >= 123 && t.py < 143) game_buy(g,true);
        press = false;
        break;
    default:
        break;
    }
    if (!g->casts && g->mode == READY && press)
        g->rng ^= g->tick + 0x468ad521u;
    if (!g->rng) g->rng = 1;
    game_step(g,press,hold);
}

int main(void)
{
    scene_init();
    videoSetModeSub(MODE_5_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    int bg = bgInitSub(3,BgType_Bmp16,BgSize_B16_256x256,0,0);
    bottom = bgGetGfxPtr(bg);
    Game game;
    game_init(&game,0x615f2311);
    storage_available = save_open(&game);
    while (true) {
        swiWaitForVBlank();
        update(&game);
        if (game.tick % 2 == 0) draw_ui(&game);
        scene_draw(&game);
    }
}
