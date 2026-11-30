#include <nds.h>
#include <stdio.h>
#include "font.h"
#include "game.h"
#include "scene.h"
#include "save.h"
#include "music.h"

#define RGB(r,g,b) (BIT(15) | RGB15(r,g,b))
#define INK RGB(31,29,22)
#define MINT RGB(13,30,24)
#define GOLD RGB(31,23,11)
#define ROSE RGB(31,13,12)
#define PANEL RGB(4,12,12)
#define MUTED RGB(24,21,15)
#define EDGE RGB(8,18,16)
#define BRASS RGB(22,14,6)
#define SHADE RGB(7,3,2)

enum { FISH_MARK, HOOK_MARK, REEL_MARK, COIN_MARK, ROD_MARK, BAIT_MARK, MAP_MARK, LOG_MARK };
static const uint16_t marks[][9] = {
    {0, 0x038, 0x044, 0x283, 0x1C1, 0x283, 0x044, 0x038, 0},
    {0x018, 0x024, 0x018, 0x010, 0x090, 0x190, 0x110, 0x0A0, 0x040},
    {0x078, 0x084, 0x102, 0x152, 0x12A, 0x142, 0x084, 0x278, 0x300},
    {0x078, 0x084, 0x122, 0x152, 0x132, 0x12A, 0x144, 0x084, 0x078},
    {0x080, 0x160, 0x190, 0x088, 0x084, 0x082, 0x0C1, 0x120, 0x0C0},
    {0, 0x038, 0x044, 0x0C4, 0x130, 0x206, 0x209, 0x1F6, 0},
    {0, 0x27E, 0x349, 0x249, 0x269, 0x259, 0x249, 0x19F, 0},
    {0x0FE, 0x183, 0x1B3, 0x183, 0x1F3, 0x183, 0x1B3, 0x183, 0x0FE},
};
static uint8_t grain[256 * 192];
static const uint16_t oak[8] = {
    RGB(10,5,3), RGB(12,6,3), RGB(13,7,4), RGB(14,8,4),
    RGB(15,8,4), RGB(16,9,5), RGB(17,10,5), RGB(20,12,6)
};
static const uint16_t walnut[8] = {
    SHADE, RGB(9,4,2), RGB(10,5,3), RGB(11,6,3),
    RGB(12,6,3), RGB(13,7,4), RGB(14,8,4), RGB(16,9,4)
};

static uint16_t canvas[256 * 192] __attribute__((aligned(32)));
static uint16_t *bottom;
static unsigned journal_page;
static bool storage_available;
static unsigned save_notice_until;
static const char *save_notice;
static volatile unsigned clock_ticks;
static bool at_title = true;
static bool title_help;
static bool has_checkpoint;

static void clock_tick(void)
{
    ++clock_ticks;
}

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

static void title_label(int x, int y, const char *s, uint16_t c)
{
    for (; *s && x < 246; ++s, x += 12) {
        unsigned ch = (unsigned char)*s;
        if (ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
        if (ch < 'A' || ch > 'Z') {
            if (ch != ' ') label(x,y,s[0] == '!' ? "!" : ".",2,c);
            continue;
        }
        for (int row = 0; row < 7; ++row)
            for (int col = 0; col < 5; ++col)
                if (capitals[ch-'A'][row] & (1u << col)) {
                    rect(x+2*col+1,y+2*row+1,2,2,SHADE);
                    rect(x+2*col,y+2*row,2,2,c);
                }
    }
}

static void mark(int x, int y, unsigned icon, int size, uint16_t c)
{
    for (int row = 0; row < 9; ++row)
        for (int col = 0; col < 10; ++col)
            if (marks[icon][row] & (1u << col))
                rect(x+col*size,y+row*size,size,size,c);
}

static void prepare_grain(void)
{
    for (int y = 0; y < 192; ++y)
        for (int x = 0; x < 256; ++x) {
            int plank = y % 24;
            int curve = ((x + y/24*33) % 96) - 48;
            int wave = (curve*curve/280 + x/42 + y*5) % 17;
            unsigned fleck = ((unsigned)x*1973u ^ (unsigned)y*9277u)*0x9e3779b9u;
            int shade = 3 + (y/24 % 2) + (int)(fleck>>31);
            if (wave < 2) shade -= 2;
            if (wave == 7) shade += 1;
            if (plank == 0) shade = 0;
            if (plank == 1) shade = 7;
            grain[256*y+x] = shade;
        }
}

static void wood(int x, int y, int w, int h, const uint16_t *colors)
{
    for (int row = y; row < y+h; ++row)
        for (int col = x; col < x+w; ++col) {
            int i = row*256 + col;
            canvas[i] = colors[grain[i]];
        }
}

static void rivet(int x, int y)
{
    rect(x,y,3,3,SHADE);
    rect(x,y,2,2,BRASS);
    rect(x,y,1,1,GOLD);
}

static void frame(int x, int y, int w, int h, uint16_t face)
{
    rect(x,y,w,h,SHADE);
    rect(x+1,y+1,w-2,h-2,BRASS);
    rect(x+2,y+2,w-4,h-4,face);
}

static void button(int x, int y, int w, int h, const char *s, uint16_t c)
{
    frame(x,y,w,h,PANEL);
    wood(x+2,y+2,w-4,h-4,walnut);
    rect(x+1,y,3,2,c);
    label(x+7,y+(h-8)/2,s,1,c);
    rivet(x+w-6,y+(h-3)/2);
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
    frame(8,44,240,85,PANEL);
    label(15,52,locations[g->location].subtitle,1,MUTED);
    switch (g->mode) {
    case READY:
        title_label(15,70,"Cast a line",INK);
        button(108,83,31,23,"<",GOLD);
        button(142,83,31,23,"^",GOLD);
        button(176,83,31,23,"v",GOLD);
        button(210,83,31,23,">",GOLD);
        if (game_hotspot(g->location,game_aim_x(g))) {
            hint = "Fish here! Cast into the patch.";
            color = GOLD;
        } else {
            hint = "Look for dark blue water.";
        }
        break;
    case CASTING:
        title_label(15,70,"Casting",INK);
        mark(199,66,ROD_MARK,3,GOLD);
        hint = "Your bobber is in the air.";
        action = "CASTING...";
        color = MUTED;
        break;
    case WAITING:
        title_label(15,70,"Waiting",INK);
        mark(199,66,HOOK_MARK,3,MUTED);
        hint = "Watch the bobber for a bite.";
        action = "LINE IN THE WATER";
        color = MUTED;
        break;
    case BITE:
        title_label(15,70,"BITE!",GOLD);
        mark(199,66,HOOK_MARK,3,GOLD);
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
            title_label(15,69,f->name,GOLD);
            mark(219,92,FISH_MARK,2,MINT);
            snprintf(line,sizeof(line),"%s / %u coins%s",rarity[f->rarity],(unsigned)f->value,
                     g->first ? " / NEW!" : "");
            label(15,94,line,1,MINT);
            hint = "Added to today's catch.";
        } else {
            title_label(15,70,"Fish escaped",ROSE);
            hint = "Set the hook fast. Ease off when red.";
        }
        action = "CONTINUE  [A]";
        break;
    default:
        break;
    }
    if (g->mode == READY && g->tick < save_notice_until) hint = save_notice;
    label(15,113,hint,1,INK);
    frame(8,134,240,28,EDGE);
    rect(9,134,3,2,color);
    mark(16,139,REEL_MARK,2,color);
    label(46,144,action,1,color);
    rivet(240,146);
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
        button(8,42+i*15,240,14,text,open ? MINT : g->coins >= locations[i].fee ? GOLD : MUTED);
    }
    button(8,166,240,20,g->daylight == DAY_TICKS ? "BACK TO MARKET  [B]" : "BACK  [B]",INK);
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
        if (known) mark(161,58+13*i,FISH_MARK,1,MINT);
        label(13,59+13*i,known ? fish[index].name : "Undiscovered",1,known ? INK : MUTED);
        if (known) {
            snprintf(text,sizeof(text),"%u coins",(unsigned)fish[index].value);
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
    mark(10,74,ROD_MARK,1,GOLD);
    label(26,75,text,1,INK);
    if (g->rod < MAX_GEAR)
        snprintf(text,sizeof(text),"%s / %u coins",rods[g->rod+1],rod_prices[g->rod]);
    button(8,85,240,20,g->rod < MAX_GEAR ? text : "Rod fully upgraded",
           g->rod < MAX_GEAR && g->coins >= rod_prices[g->rod] ? MINT : MUTED);
    snprintf(text,sizeof(text),"BAIT  %s",baits[g->bait]);
    mark(10,112,BAIT_MARK,1,GOLD);
    label(26,113,text,1,INK);
    if (g->bait < MAX_GEAR)
        snprintf(text,sizeof(text),"%s / %u coins",baits[g->bait+1],bait_prices[g->bait]);
    button(8,123,240,20,g->bait < MAX_GEAR ? text : "Bait fully upgraded",
           g->bait < MAX_GEAR && g->coins >= bait_prices[g->bait] ? MINT : MUTED);
    label(10,152,g->tick < save_notice_until ? save_notice :
          "Choose a spot or stay here tomorrow.",1,INK);
    button(8,166,88,20,"TRAVEL [X]",MINT);
    button(101,166,147,20,"NEXT DAY  [START]",GOLD);
}

static void title_ui(void)
{
    frame(8,8,240,96,PANEL);
    rivet(12,12);
    rivet(241,12);
    if (title_help) {
        title_label(24,20,"How to fish",INK);
        label(22,45,"Look with D-pad or touch arrows.",1,INK);
        label(22,58,"Cast into dark blue water.",1,INK);
        label(22,71,"Tap again when a fish bites.",1,INK);
        label(22,84,"Hold to reel. Release for slack.",1,MINT);
        button(8,113,240,32,"BACK  [B]",GOLD);
    } else {
        title_label(25,26,"Moonline",GOLD);
        mark(188,20,FISH_MARK,4,MINT);
        label(25,59,"A NINTENDO DS FISHING GAME",1,INK);
        button(8,113,240,32,has_checkpoint ? "CONTINUE  [START]" : "START FISHING  [START]",GOLD);
        button(8,151,240,32,"HOW TO FISH",MINT);
    }
}

static void active_ui(const Game *g)
{
    char text[44];
    frame(4,2,248,37,PANEL);
    rivet(7,5);
    rivet(246,5);
    const char *title = g->mode == MARKET ? "Night Market" :
                        g->mode == TRAVEL ? "Travel Map" :
                        g->mode == JOURNAL ? "Fish Log" : locations[g->location].name;
    title_label(13,7,title,INK);
    mark(229,10,g->mode == MARKET ? COIN_MARK : g->mode == TRAVEL ? MAP_MARK :
         g->mode == JOURNAL ? LOG_MARK : FISH_MARK,1,GOLD);
    unsigned seconds = (DAY_TICKS - g->daylight + CLOCK_HZ - 1) / CLOCK_HZ;
    if (g->daylight == DAY_TICKS)
        snprintf(text,sizeof(text),"DAY %u   NIGHT",g->day);
    else
        snprintf(text,sizeof(text),"DAY %u   %02u:%02u LEFT",g->day,seconds/60,seconds%60);
    label(13,26,text,1,MINT);
    snprintf(text,sizeof(text),"%u",g->coins);
    mark(174,25,COIN_MARK,1,GOLD);
    label(188,26,text,1,GOLD);
    switch (g->mode) {
    case MARKET: market_ui(g); break;
    case JOURNAL: journal_ui(g); break;
    case TRAVEL: travel_ui(g); break;
    default: fishing_ui(g); break;
    }
}

static void draw_ui(const Game *g)
{
    wood(0,0,256,192,oak);
    if (at_title) title_ui();
    else active_ui(g);
    DC_FlushRange(canvas,sizeof(canvas));
    dmaCopyHalfWords(3,canvas,bottom,sizeof(canvas));
}

static void checkpoint_notice(Game *g, const char *success_text)
{
    if (!storage_available) {
        save_notice = "No save storage detected.";
    } else if (save_checkpoint(g)) {
        has_checkpoint = true;
        save_notice = success_text;
    } else {
        save_notice = "Save failed. Check SD storage.";
    }
    save_notice_until = g->tick + 180;
}

static void update(Game *g, unsigned elapsed)
{
    static bool reel_touch;
    static int aim_touch, tilt_touch;
    static unsigned last_autosave_tick;
    scanKeys();
    if (!at_title && game_clock(g,elapsed)) {
        reel_touch = false;
        checkpoint_notice(g, "Nightfall. Progress saved.");
        return;
    }
    unsigned down = keysDown(), held = keysHeld();
    touchPosition t = {0};
    bool tap = (down & KEY_TOUCH) != 0;
    if (tap) {
        touchRead(&t);
        reel_touch = t.px >= 8 && t.px < 248 && t.py >= 134 && t.py < 163;
        aim_touch = tilt_touch = 0;
        if (g->mode == READY && t.py >= 83 && t.py < 106) {
            if (t.px >= 108 && t.px < 139) aim_touch = -1;
            if (t.px >= 142 && t.px < 173) tilt_touch = 1;
            if (t.px >= 176 && t.px < 207) tilt_touch = -1;
            if (t.px >= 210 && t.px < 241) aim_touch = 1;
        }
    }
    if (at_title) {
        if (title_help) {
            if ((down & (KEY_B | KEY_A)) || (tap && t.py >= 113 && t.py < 145))
                title_help = false;
        } else if (tap && t.py >= 151 && t.py < 183) {
            title_help = true;
        } else if ((down & (KEY_START | KEY_A)) || (tap && t.py >= 113 && t.py < 145)) {
            at_title = false;
            reel_touch = false;
            aim_touch = tilt_touch = 0;
        }
        ++g->tick;
        return;
    }
    if (!(held & KEY_TOUCH)) {
        reel_touch = false;
        aim_touch = tilt_touch = 0;
    }
    bool press = (down & KEY_A) || (tap && reel_touch);
    bool hold = (held & KEY_A) || reel_touch;
    if (g->mode <= RESULT && g->mode != CASTING) {
        int direction = (held & KEY_RIGHT) != 0;
        direction -= (held & KEY_LEFT) != 0;
        if (!direction) direction = aim_touch;
        if ((direction < 0 && g->aim > -AIM_LIMIT) ||
            (direction > 0 && g->aim < AIM_LIMIT))
            g->aim += direction;
        int vertical = (held & KEY_UP) != 0;
        vertical -= (held & KEY_DOWN) != 0;
        if (!vertical) vertical = tilt_touch;
        if ((vertical < 0 && g->tilt > -TILT_LIMIT) ||
            (vertical > 0 && g->tilt < TILT_LIMIT))
            g->tilt += vertical;
    }
    switch (g->mode) {
    case READY:
        if (down & KEY_START || (tap && t.py >= 167 && t.px >= 170)) {
            game_end_day(g);
            checkpoint_notice(g, "Night market. Progress saved.");
        }
        else if (down & KEY_X || (tap && t.py >= 167 && t.px < 89))
            g->mode = TRAVEL;
        else if (down & KEY_Y || (tap && t.py >= 167 && t.px < 170)) {
            journal_page = g->location;
            g->mode = JOURNAL;
        }
        break;
    case RESULT:
        if (press) {
            g->mode = READY;
            press = false;
        }
        break;
    case TRAVEL:
        if (down & KEY_B || (tap && t.py >= 166))
            g->mode = g->daylight == DAY_TICKS ? MARKET : READY;
        else if (tap && t.py >= 42 && t.py < 162) {
            unsigned destination = (unsigned)(t.py-42)/15;
            if (destination < LOCATION_COUNT && game_travel(g,destination)) {
                music_update_location(g->location);
                checkpoint_notice(g, "Travel saved.");
            }
        }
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
        if (down & KEY_START || (tap && t.py >= 166 && t.px >= 101)) {
            game_start_day(g);
            checkpoint_notice(g, "New day. Progress saved.");
        } else if (down & KEY_X || (tap && t.py >= 166 && t.px < 96))
            g->mode = TRAVEL;
        else if (tap && t.py >= 44 && t.py < 68) {
            if (g->basket_count) {
                game_sell(g);
                checkpoint_notice(g, "Catch sold. Progress saved.");
            }
        } else if (tap && t.py >= 85 && t.py < 105) {
            if (game_buy(g,false))
                checkpoint_notice(g, "Rod upgrade saved.");
        } else if (tap && t.py >= 123 && t.py < 143) {
            if (game_buy(g,true))
                checkpoint_notice(g, "Bait upgrade saved.");
        }
        press = false;
        break;
    default:
        break;
    }
    if (g->mode == READY && press)
        g->rng ^= g->tick + 0x468ad521u;
    if (!g->rng) g->rng = 1;
    Mode previous_mode = g->mode;
    game_step(g,press,hold);

    /* Persist each completed catch (including new species) immediately. */
    if (previous_mode != RESULT && g->mode == RESULT && g->landed)
        checkpoint_notice(g, "Catch saved to your log.");

    /* Also checkpoint a quiet fishing session every 30 seconds. */
    if (g->mode == READY && g->tick - last_autosave_tick >= 1800) {
        checkpoint_notice(g, "Progress saved.");
        last_autosave_tick = g->tick;
    }
}

int main(void)
{
    prepare_grain();
    scene_init();
    videoSetModeSub(MODE_5_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    int bg = bgInitSub(3,BgType_Bmp16,BgSize_B16_256x256,0,0);
    bottom = bgGetGfxPtr(bg);
    static Game game;
    game_init(&game,0x615f2311);
    storage_available = save_open(&game);
    has_checkpoint = save_has_checkpoint();
    music_init();
    music_update_location(game.location);
    timerStart(2,ClockDivider_1024,TIMER_FREQ_1024(CLOCK_HZ),clock_tick);
    unsigned last_clock = clock_ticks;
    while (true) {
        swiWaitForVBlank();
        unsigned now = clock_ticks;
        update(&game,now - last_clock);
        last_clock = now;
        if (game.tick % 2 == 0) draw_ui(&game);
        scene_draw(&game);
    }
}
