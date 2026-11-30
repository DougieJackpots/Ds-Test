/*
 * Moonline's lower-screen interface, player input, and main loop.
 * The top screen is rendered by scene.c; this file draws the bitmap/pixel UI,
 * translates D-pad/touch input into game actions, and requests save checkpoints.
 */
#include <nds.h>
#include <stdio.h>
#include <string.h>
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
#define PAPER RGB(27,25,18)
#define PAPER_INK RGB(8,13,11)
#define PAPER_RULE RGB(19,20,15)
#define LEAF RGB(11,22,14)

/* Icon IDs used by the pixel-art marks table immediately below. */
enum { FISH_MARK, HOOK_MARK, REEL_MARK, COIN_MARK, ROD_MARK, BAIT_MARK, MAP_MARK, LOG_MARK };
/* Each row is a 9x10 monochrome bitmap for a tiny UI symbol. */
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
/* Precomputed wood-grain shade for every pixel of the lower screen. */
static uint8_t grain[256 * 192];
/* Eight shades used for the warm oak boards behind the interface. */
static const uint16_t oak[8] = {
    RGB(10,5,3), RGB(12,6,3), RGB(13,7,4), RGB(14,8,4),
    RGB(15,8,4), RGB(16,9,5), RGB(17,10,5), RGB(20,12,6)
};
/* Darker wood palette used inside buttons and inset panels. */
static const uint16_t walnut[8] = {
    SHADE, RGB(9,4,2), RGB(10,5,3), RGB(11,6,3),
    RGB(12,6,3), RGB(13,7,4), RGB(14,8,4), RGB(16,9,4)
};

/* Off-screen bitmap; it is copied to the lower screen after each UI redraw. */
static uint16_t canvas[256 * 192] __attribute__((aligned(32)));
static uint16_t *bottom;              /* Pointer to the lower-screen bitmap VRAM. */
static unsigned journal_page;         /* Which location's eight fish the log shows. */
static bool storage_available;        /* True when DLDI/FAT initialised successfully. */
static unsigned save_notice_until;    /* Tick when the temporary save message expires. */
static const char *save_notice;        /* Text displayed after a save or storage error. */
static volatile unsigned clock_ticks; /* Updated by the DS timer callback. */
static bool at_title = true;           /* True until the player starts a new/resumed game. */
static bool title_help;                /* Whether the title's help page is open. */
static bool title_code;                /* Whether the concealed title code panel is open. */
static char title_code_input[5];       /* Four letters plus the C string terminator. */
static unsigned title_code_length;
static const char *title_code_message = "";
static bool has_checkpoint;            /* Controls START vs CONTINUE wording. */

/* Timer interrupt callback: main loop consumes this monotonically increasing count. */
static void clock_tick(void)
{
    ++clock_ticks;
}

/* Fill an axis-aligned rectangle in the off-screen 256x192 bitmap. */
static void rect(int x, int y, int w, int h, uint16_t c)
{
    for (int j = y; j < y+h; ++j)
        for (int i = x; i < x+w; ++i)
            canvas[256*j+i] = c;
}

/* Draw small bitmap text using the 5x7 font data in font.h. */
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

/* Draw the larger all-caps pixel heading used for titles and section names. */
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

/* Draw one tiny pixel-art icon from the marks table. */
static void mark(int x, int y, unsigned icon, int size, uint16_t c)
{
    for (int row = 0; row < 9; ++row)
        for (int col = 0; col < 10; ++col)
            if (marks[icon][row] & (1u << col))
                rect(x+col*size,y+row*size,size,size,c);
}

/* Precompute a repeating wood-grain texture so drawing stays fast each frame. */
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

/* Fill a rectangle with the precomputed timber texture palette. */
static void wood(int x, int y, int w, int h, const uint16_t *colors)
{
    for (int row = y; row < y+h; ++row)
        for (int col = x; col < x+w; ++col) {
            int i = row*256 + col;
            canvas[i] = colors[grain[i]];
        }
}

/* Draw a small brass nail/rivet at a panel corner. */
static void rivet(int x, int y)
{
    rect(x,y,3,3,SHADE);
    rect(x,y,2,2,BRASS);
    rect(x,y,1,1,GOLD);
}

/* Create the dark shadow, brass edge, and coloured face of a panel. */
static void frame(int x, int y, int w, int h, uint16_t face)
{
    rect(x,y,w,h,SHADE);
    rect(x+1,y+1,w-2,h-2,BRASS);
    rect(x+2,y+2,w-4,h-4,face);
}

/* Draw a clickable-looking wood button; hit-testing happens in update(). */
static void button(int x, int y, int w, int h, const char *s, uint16_t c)
{
    frame(x,y,w,h,PANEL);
    wood(x+2,y+2,w-4,h-4,walnut);
    rect(x+1,y,3,2,c);
    label(x+7,y+(h-8)/2,s,1,c);
    rivet(x+w-6,y+(h-3)/2);
}

/* Draw a horizontal progress/tension bar, clamped to its 154-pixel width. */
static void meter(int x, int y, unsigned fill, uint16_t c)
{
    rect(x,y,154,8,EDGE);
    rect(x,y,fill > 154 ? 154 : fill,8,c);
}

/* Draw the current fishing prompt and controls on the lower screen. */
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
        if (game_hotspot(g,game_aim_x(g))) {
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
        hint = "A fish shadow is swimming below.";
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
            char line[40];
            title_label(15,69,f->name,GOLD);
            mark(219,92,FISH_MARK,2,MINT);
            static const char *const size_names[] = {"SMALL", "AVERAGE", "BIG"};
            snprintf(line,sizeof(line),"%s %ucm / %u coins%s",
                     size_names[g->target_size > 2 ? 1 : g->target_size],
                     game_fish_length_cm(g->target,g->target_size),
                     game_fish_sale_price(g->target,g->target_size),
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
        /* The collection log is intentionally unavailable until night. */
        button(8,167,88,20,"TRAVEL",MUTED);
        button(160,167,88,20,"END DAY",GOLD);
    }
}

/* Show all destinations in a compact illustrated travel list. */
static void travel_ui(const Game *g)
{
    for (unsigned i = 0; i < LOCATION_COUNT; ++i) {
        char text[40];
        bool open = (g->unlocked & (1u<<i)) != 0;
        if (open) snprintf(text,sizeof(text),"%s  /  %s",locations[i].name,
                           g->location == i ? "HERE" : "OPEN");
        else snprintf(text,sizeof(text),"%s  /  %u coins",locations[i].name,locations[i].fee);
        button(8,42+i*12,240,11,text,open ? MINT : g->coins >= locations[i].fee ? GOLD : MUTED);
    }
    button(8,166,240,20,g->daylight == DAY_TICKS ? "BACK TO MARKET  [B]" : "BACK  [B]",INK);
}

/*
 * Draw a field-notebook page instead of the normal dark status panel. Each row
 * records whether the species has been found, how many were caught, and the
 * player's largest recorded specimen. Unknown species remain silhouettes in
 * the catalogue as the text "Undiscovered".
 */
static void journal_ui(const Game *g)
{
    char text[40];
    frame(6,40,244,122,PAPER_INK);
    rect(9,43,238,115,PAPER);
    rect(9,43,238,2,BRASS);
    rect(9,156,238,2,BRASS);
    label(14,45,"FIELD NOTES  /  CATCH COLLECTION",1,LEAF);
    snprintf(text,sizeof(text),"%s  %u/%u",locations[journal_page].name,
             g->discovered,FISH_COUNT);
    label(14,54,text,1,GOLD);
    label(14,61,"TAP A CAUGHT FISH TO VIEW IT",1,LEAF);

    /* Thin ruled lines and alternating row tones make the list read like a log. */
    for (unsigned i = 0; i < FISH_PER_LOCATION; ++i) {
        unsigned index = journal_page*FISH_PER_LOCATION+i;
        bool known = game_fish_discovered(g,index);
        int y = 70 + (int)i*10;
        if (i % 2 == 0)
            rect(12,y-1,232,9,RGB(24,23,17));
        rect(12,y+8,232,1,PAPER_RULE);
        if (known) {
            mark(15,y,FISH_MARK,1,LEAF);
            label(27,y+1,fish[index].name,1,PAPER_INK);
            snprintf(text,sizeof(text),"x%u",(unsigned)g->catch_count[index]);
            label(151,y+1,text,1,LEAF);
            snprintf(text,sizeof(text),"BEST %ucm",(unsigned)g->best_size_cm[index]);
            label(177,y+1,text,1,GOLD);
        } else {
            label(27,y+1,"Undiscovered",1,MUTED);
            label(151,y+1,"--",1,MUTED);
            label(177,y+1,"--",1,MUTED);
        }
    }
    button(8,166,65,20,"<  PREV",MUTED);
    button(78,166,100,20,"BACK  [B]",INK);
    button(183,166,65,20,"NEXT  >",MUTED);
}

/* Display one caught fish as a quiet 3D specimen in the upper-screen scene. */
static void fish_view_ui(const Game *g)
{
    char text[40];
    unsigned index = g->target < FISH_COUNT ? g->target : 0;
    frame(8,44,240,104,PAPER_INK);
    rect(10,46,236,100,PAPER);
    rect(10,46,236,2,BRASS);
    title_label(18,55,fish[index].name,GOLD);
    snprintf(text,sizeof(text),"CAUGHT  %u TIMES",(unsigned)g->catch_count[index]);
    label(18,76,text,1,PAPER_INK);
    snprintf(text,sizeof(text),"PERSONAL BEST  %ucm",(unsigned)g->best_size_cm[index]);
    label(18,90,text,1,LEAF);
    snprintf(text,sizeof(text),"AVERAGE VALUE  %u COINS",(unsigned)fish[index].value);
    label(18,104,text,1,PAPER_INK);
    label(18,126,"A LITTLE MEMORY FROM YOUR CATCHES",1,LEAF);
    button(8,166,240,20,"BACK TO FIELD NOTES  [B]",GOLD);
}

/* A small letter pad is opened from the title emblem; typed characters stay masked. */
static void title_code_ui(void)
{
    static const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    char masked[16] = "CODE: ";
    for (unsigned i = 0; i < title_code_length && i < 4; ++i)
        masked[6+i] = '*';
    masked[6 + (title_code_length < 4 ? title_code_length : 4)] = '\0';

    frame(8,8,240,176,PANEL);
    title_label(18,16,"ENTER CODE",GOLD);
    label(18,33,masked,1,MINT);
    label(104,33,title_code_message,1,GOLD);
    for (unsigned i = 0; i < 26; ++i) {
        unsigned row = i / 6, col = i % 6;
        char key[2] = {letters[i], '\0'};
        button(11+(int)col*39,49+(int)row*19,36,17,key,MINT);
    }
    button(9,153,72,24,"DEL",MUTED);
    button(91,153,72,24,"OK",GOLD);
    button(173,153,74,24,"BACK",MUTED);
}

/* Night market: sell the basket and buy the next rod or bait upgrade. */
static void market_ui(const Game *g)
{
    char text[40];
    snprintf(text,sizeof(text),"Sell %u fish  /  +%u coins",g->basket_count,g->basket_value);
    button(8,44,240,24,g->basket_count ? text : "Basket empty",g->basket_count ? GOLD : MUTED);
    snprintf(text,sizeof(text),"ROD   %s",rods[g->rod]);
    mark(10,74,ROD_MARK,1,GOLD);
    label(26,75,text,1,INK);
    if (g->rod < MAX_ROD)
        snprintf(text,sizeof(text),"%s / %u coins",rods[g->rod+1],rod_prices[g->rod]);
    button(8,85,240,20,g->rod < MAX_ROD ? text : "Rod fully upgraded",
           g->rod < MAX_ROD && g->coins >= rod_prices[g->rod] ? MINT : MUTED);
    snprintf(text,sizeof(text),"BAIT  %s",baits[g->bait]);
    mark(10,112,BAIT_MARK,1,GOLD);
    label(26,113,text,1,INK);
    if (g->bait < MAX_BAIT)
        snprintf(text,sizeof(text),"%s / %u coins",baits[g->bait+1],bait_prices[g->bait]);
    button(8,123,240,20,g->bait < MAX_BAIT ? text : "Bait fully upgraded",
           g->bait < MAX_BAIT && g->coins >= bait_prices[g->bait] ? MINT : MUTED);
    label(10,152,g->tick < save_notice_until ? save_notice :
          "Choose a spot or stay here tomorrow.",1,INK);
    button(8,166,76,20,"TRAVEL [X]",MINT);
    button(88,166,76,20,"FISH LOG [Y]",GOLD);
    button(168,166,80,20,"NEXT DAY",GOLD);
}

/* Title and help screens shown before the player enters the game. */
static void title_ui(void)
{
    if (title_code) {
        title_code_ui();
        return;
    }
    frame(8,8,240,96,PANEL);
    rivet(12,12);
    rivet(241,12);
    if (title_help) {
        title_label(24,20,"How to fish",INK);
        label(22,43,"Look with D-pad or touch arrows.",1,INK);
        label(22,55,"Cast into dark blue water.",1,INK);
        label(22,67,"Watch for a shadow under the float.",1,INK);
        label(22,79,"Tap when the bobber shows a bite.",1,INK);
        label(22,91,"Hold to reel. Release for slack.",1,MINT);
        button(8,113,240,32,"BACK  [B]",GOLD);
    } else {
        title_label(25,26,"Moonline",GOLD);
        mark(188,20,FISH_MARK,4,MINT);
        label(25,59,"A NINTENDO DS FISHING GAME",1,INK);
        button(8,113,240,32,has_checkpoint ? "CONTINUE  [START]" : "START FISHING  [START]",GOLD);
        button(8,151,240,32,"HOW TO FISH",MINT);
    }
}

/* Shared header plus the correct sub-screen for the current game mode. */
static void active_ui(const Game *g)
{
    char text[44];
    frame(4,2,248,37,PANEL);
    rivet(7,5);
    rivet(246,5);
    const char *title = g->mode == MARKET ? "Night Market" :
                        g->mode == TRAVEL ? "Travel Map" :
                        g->mode == JOURNAL ? "Fish Log" :
                        g->mode == FISH_VIEWER ? "Specimen Viewer" : locations[g->location].name;
    title_label(13,7,title,INK);
    mark(229,10,g->mode == MARKET ? COIN_MARK : g->mode == TRAVEL ? MAP_MARK :
         (g->mode == JOURNAL || g->mode == FISH_VIEWER) ? LOG_MARK : FISH_MARK,1,GOLD);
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
    case FISH_VIEWER: fish_view_ui(g); break;
    case TRAVEL: travel_ui(g); break;
    default: fishing_ui(g); break;
    }
}

/* Paint the lower display into the back buffer, then copy it to VRAM. */
static void draw_ui(const Game *g)
{
    wood(0,0,256,192,oak);
    if (at_title) title_ui();
    else active_ui(g);
    DC_FlushRange(canvas,sizeof(canvas));
    dmaCopyHalfWords(3,canvas,bottom,sizeof(canvas));
}

/* Save now and show a short success/failure message in the fishing panel. */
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

/* Validate the concealed four-letter title entry and checkpoint the result. */
static void accept_title_code(Game *g)
{
    title_code_input[title_code_length] = '\0';
    if (title_code_length == 4 && strcmp(title_code_input, "MULA") == 0) {
        /* Give the player the combined budget needed to unlock every destination. */
        unsigned all_destination_fees = 0;
        for (unsigned i = 0; i < LOCATION_COUNT; ++i)
            all_destination_fees += locations[i].fee;
        if (g->coins < all_destination_fees)
            g->coins = all_destination_fees;
        title_code_message = "ACCEPTED";
        if (storage_available) {
            if (save_checkpoint(g))
                has_checkpoint = true;
            else
                title_code_message = "SAVE FAILED";
        }
    } else {
        title_code_message = "NOT RECOGNISED";
    }
    title_code_length = 0;
    title_code_input[0] = '\0';
}

/* Read controls, run menu actions, advance gameplay, and auto-save progress. */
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
        if (title_code) {
            if (down & KEY_B) {
                title_code = false;
                title_code_message = "";
            } else if (tap && t.py >= 49 && t.py < 144 && t.px >= 11 && t.px < 245) {
                unsigned row = (unsigned)(t.py - 49) / 19;
                unsigned col = (unsigned)(t.px - 11) / 39;
                unsigned letter = row * 6 + col;
                if (col < 6 && row < 5 && letter < 26 && title_code_length < 4) {
                    title_code_input[title_code_length++] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"[letter];
                    title_code_input[title_code_length] = '\0';
                    title_code_message = "";
                }
            } else if (tap && t.py >= 153 && t.py < 181) {
                if (t.px >= 9 && t.px < 81) {
                    if (title_code_length) {
                        --title_code_length;
                        title_code_input[title_code_length] = '\0';
                    }
                } else if (t.px >= 91 && t.px < 163) {
                    accept_title_code(g);
                } else if (t.px >= 173 && t.px < 247) {
                    title_code = false;
                    title_code_message = "";
                }
            }
        } else if (title_help) {
            if ((down & (KEY_B | KEY_A)) || (tap && t.py >= 113 && t.py < 145))
                title_help = false;
        } else if (tap && t.px >= 184 && t.px < 232 && t.py >= 16 && t.py < 60) {
            /* The small title emblem opens the unadvertised letter-entry panel. */
            title_code = true;
            title_code_length = 0;
            title_code_input[0] = '\0';
            title_code_message = "";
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
    if (g->mode == FISH_VIEWER) {
        /* The specimen display is deliberately still: only the back action works. */
        if ((down & KEY_B) || (tap && t.py >= 166))
            g->mode = JOURNAL;
        ++g->tick; /* The upper-screen fish uses this tick to wriggle its tail. */
        return;
    }
    if (g->mode <= RESULT && g->mode != CASTING) {
        /* Horizontal D-pad/touch movement turns the camera around the player. */
        int direction = (held & KEY_RIGHT) != 0;
        direction -= (held & KEY_LEFT) != 0;
        if (!direction) direction = aim_touch;
        if ((direction < 0 && g->aim > -AIM_LIMIT) ||
            (direction > 0 && g->aim < AIM_LIMIT))
            g->aim += direction;
        /* Up adds camera tilt; scene.c subtracts tilt in glRotateX, so up looks up. */
        int vertical = (held & KEY_UP) != 0;
        vertical -= (held & KEY_DOWN) != 0;
        if (!vertical) vertical = tilt_touch;
        /* The scene camera rotates by (12 - tilt), so reverse the input
           sign here to make Up move the view up and Down move it down. */
        vertical = -vertical;
        if ((vertical < 0 && g->tilt > -TILT_LIMIT) ||
            (vertical > 0 && g->tilt < TILT_LIMIT))
            g->tilt += vertical;
    }
    switch (g->mode) {
    case READY:
        if (down & KEY_START || (tap && t.py >= 167 && t.px >= 160)) {
            game_end_day(g);
            checkpoint_notice(g, "Night market. Progress saved.");
        }
        else if (down & KEY_X || (tap && t.py >= 167 && t.px < 96))
            g->mode = TRAVEL;
        /* The fish log is a night-time activity and has no daytime button. */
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
            unsigned destination = (unsigned)(t.py-42)/12;
            if (destination < LOCATION_COUNT && game_travel(g,destination)) {
                music_update_location(g->location);
                checkpoint_notice(g, "Travel saved.");
            }
        }
        press = false;
        break;
    case JOURNAL:
        if (down & KEY_B || (tap && t.py >= 166 && t.px >= 78 && t.px < 183))
            g->mode = MARKET;
        else if (down & KEY_LEFT || (tap && t.py >= 166 && t.px < 78))
            journal_page = (journal_page+LOCATION_COUNT-1)%LOCATION_COUNT;
        else if (down & KEY_RIGHT || (tap && t.py >= 166 && t.px >= 183))
            journal_page = (journal_page+1)%LOCATION_COUNT;
        else if (tap && t.py >= 70 && t.py < 150 && t.px >= 12 && t.px < 244) {
            unsigned row = (unsigned)(t.py - 70) / 10;
            unsigned index = journal_page * FISH_PER_LOCATION + row;
            if (row < FISH_PER_LOCATION && game_fish_discovered(g,index)) {
                g->target = index;
                g->target_size = 1;
                g->age = 0;
                g->mode = FISH_VIEWER;
            }
        }
        press = false;
        break;
    case MARKET:
        if (down & KEY_START || (tap && t.py >= 166 && t.px >= 168)) {
            game_start_day(g);
            checkpoint_notice(g, "New day. Progress saved.");
        } else if (down & KEY_Y || (tap && t.py >= 166 && t.px >= 88 && t.px < 164)) {
            journal_page = g->location;
            g->mode = JOURNAL;
        } else if (down & KEY_X || (tap && t.py >= 166 && t.px < 84))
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
    /* Save when a fight changes into a successful catch result. */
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

/* Initialise graphics/audio/storage, then run the Nintendo DS frame loop. */
int main(void)
{
    prepare_grain();             /* Build the UI timber texture once. */
    scene_init();                 /* Configure the 3D top display. */
    videoSetModeSub(MODE_5_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    int bg = bgInitSub(3,BgType_Bmp16,BgSize_B16_256x256,0,0);
    bottom = bgGetGfxPtr(bg);
    static Game game;
    game_init(&game,0x615f2311);
    storage_available = save_open(&game); /* Restore the newest valid save, if present. */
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
