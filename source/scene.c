/*
 * Moonline's top-screen 3D renderer.
 * Geometry is built from small low-poly helpers so the game needs no external
 * model files. All scene colours use 5-bit-per-channel Nintendo DS RGB values.
 */
#include <nds.h>
#include "scene.h"

typedef struct { float x, y, z; } Point;

/* Current scene-wide dusk shading factor (0 = daylight, higher = darker). */
static unsigned shade;

/* Linear interpolation for colour transitions. */
static int blend(int a, int b, unsigned amount)
{
    return a + (b-a) * (int)amount / 256;
}

/* Keep an RGB15 colour component in the valid 0-31 range. */
static int channel(int value)
{
    return value < 0 ? 0 : value > 31 ? 31 : value;
}

/* Set the current GL colour after applying global dusk shading. */
static void color(int r, int g, int b)
{
    glColor(RGB15(blend(channel(r),2,shade),
                  blend(channel(g),3,shade),
                  blend(channel(b),8,shade)));
}

/* Apply a small light/dark adjustment to a palette triplet. */
static void tint(const uint8_t c[3], int light)
{
    color(c[0] + light, c[1] + light, c[2] + light);
}

/* Convert a floating-point world point to the DS 3D fixed-point format. */
static void vertex(Point p)
{
    glVertex3v16(floattov16(p.x*.5f), floattov16(p.y), floattov16(p.z));
}

/* Emit one triangle using the current GL colour. */
static void tri(Point a, Point b, Point c)
{
    vertex(a); vertex(b); vertex(c);
}

/* Split a four-corner polygon into two triangles. */
static void quad(Point a, Point b, Point c, Point d)
{
    tri(a, b, c);
    tri(a, c, d);
}

/* Draw a horizontal rectangular surface, used for water and dock planks. */
static void flat(float x, float y, float z, float w, float d)
{
    quad((Point){x-w,y,z-d}, (Point){x+w,y,z-d},
         (Point){x+w,y,z+d}, (Point){x-w,y,z+d});
}

/* Draw the irregular dark-blue casting hotspot on the water. */
static void patch(float x, float y, float width, float depth)
{
    const float z = -1.45f;
    flat(x,y,z,width*.68f,depth);
    quad((Point){x-width*.68f,y,z-depth},(Point){x-width,y,z-depth*.42f},
         (Point){x-width,y,z+depth*.42f},(Point){x-width*.68f,y,z+depth});
    quad((Point){x+width*.68f,y,z-depth},(Point){x+width,y,z-depth*.42f},
         (Point){x+width,y,z+depth*.42f},(Point){x+width*.68f,y,z+depth});
}

/* Draw a four-sided low-poly rock/crystal peak. */
static void peak(float x, float y, float z, float w, float h, const uint8_t rgb[3])
{
    Point top = {x, y+h, z}, l = {x-w,y,z-w}, r = {x+w,y,z-w};
    Point a = {x-w,y,z+w}, b = {x+w,y,z+w};
    tint(rgb, -3); tri(l, r, top);
    tint(rgb, 1); tri(r, b, top);
    tint(rgb, 4); tri(b, a, top);
    tint(rgb, -1); tri(a, l, top);
}

/* Draw an inverted low-poly rock point hanging from a cave ceiling. */
static void stalactite(float x, float y, float z, float w, float h, const uint8_t rgb[3])
{
    Point tip = {x, y-h, z};
    Point a = {x-w, y, z-w}, b = {x+w, y, z-w};
    Point c = {x+w, y, z+w}, d = {x-w, y, z+w};
    tint(rgb, -3); tri(a, b, tip);
    tint(rgb, 2);  tri(b, c, tip);
    tint(rgb, 4);  tri(c, d, tip);
    tint(rgb, -1); tri(d, a, tip);
}

/* Draw one broad ribbon between two 3D points. */
static void beam(Point a, Point b, float w)
{
    quad((Point){a.x-w,a.y,a.z}, (Point){a.x+w,a.y,a.z},
         (Point){b.x+w,b.y,b.z}, (Point){b.x-w,b.y,b.z});
}

/* Draw an eight-sided ellipsoid used for clouds, fish bodies, flowers, etc. */
static void round_shape(float x, float y, float z, float rx, float ry, float rz,
                        const uint8_t rgb[3])
{
    static const float ring[8][2] = {
        {1,0}, {.707f,.707f}, {0,1}, {-.707f,.707f},
        {-1,0}, {-.707f,-.707f}, {0,-1}, {.707f,-.707f}
    };
    for (int i = 0; i < 8; ++i) {
        int j = (i+1)%8;
        Point a = {x+rx*ring[i][0], y, z+rz*ring[i][1]};
        Point b = {x+rx*ring[j][0], y, z+rz*ring[j][1]};
        tint(rgb, (i+2)%5);
        tri(a,b,(Point){x,y+ry,z});
        tint(rgb, -(i+1)%6);
        tri(b,a,(Point){x,y-ry,z});
    }
}

/* Draw the shoreline/rock wall that frames the far edge of each location. */
static void banks(const Game *g, const Location *place)
{
    int first = 3 + g->aim / 8;
    for (int i = first; i < first + 8; ++i) {
        float x = -14.1f + i*2.0f;
        float front = -4.6f + ((i*7)%5)*.27f;
        tint(place->bank, i%3);
        quad((Point){x,0,front}, (Point){x+2.1f,0,front-.1f},
             (Point){x+2.1f,.35f,-7.9f}, (Point){x,.35f,-7.9f});
        float z = -5.6f - (i%3)*.64f;
        if (g->location == POND || g->location == RIVER || g->location == BEACH) {
            color(14,9,5);
            float height = 1.42f + (i*13%5)*.12f;
            beam((Point){x,.15f,z}, (Point){x+.18f,height,z}, .12f);
            if (g->location == POND) {
                round_shape(x+.2f,height+.12f,z,.77f+(i%3)*.10f,.52f,.72f,place->accent);
                round_shape(x-.34f,height-.14f,z+.14f,.41f,.52f,.42f,place->bank);
            } else if (g->location == RIVER) {
                const uint8_t pine[] = {8,18,12};
                peak(x,.56f,z,.76f,1.78f,pine);
                peak(x,1.2f,z,.57f,1.4f,pine);
            } else {
                const uint8_t palm[] = {8,23,12};
                for (int j = 0; j < 6; ++j) {
                    float dx = ((j*7)%9-4)*.25f;
                    float dz = ((j*5)%7-3)*.28f;
                    tint(palm,j%3);
                    tri((Point){x+.04f,height-.03f,z}, (Point){x+.35f,height+.05f,z},
                        (Point){x+dx,height-.33f,z+dz});
                }
            }
        } else if (g->location == MOON) {
            round_shape(x,.25f,z,.85f,.38f+(i%3)*.17f,.74f,place->bank);
            round_shape(x+.7f,.12f,z+1.1f,.28f,.2f,.25f,place->accent);
        } else if (g->location == MARSH) {
            const uint8_t cypress[] = {8,17,12};
            beam((Point){x,.05f,z},(Point){x+.10f,1.75f+(i%3)*.13f,z},.12f);
            round_shape(x+.1f,1.43f+(i%3)*.13f,z,.63f,.78f,.52f,cypress);
            round_shape(x-.2f,.22f,z+.28f,.36f,.19f,.29f,place->bank);
        } else if (g->location == CALDERA) {
            /* Jagged black rocks ring the open volcanic lake. */
            const uint8_t obsidian[] = {8,6,8};
            peak(x,.03f,z,.91f,1.02f+(i%3)*.43f,obsidian);
            peak(x+.6f,.06f,z+.42f,.47f,.66f+(i%4)*.19f,place->bank);
            tint(place->accent,0);
            beam((Point){x-.4f,.15f,z+.14f},(Point){x+.15f,.19f,z+.14f},.035f);
        } else if (g->location == CAVERN) {
            /* Crystal clusters and dark cave pillars frame the underground pool. */
            const uint8_t crystal[] = {8,20,29};
            peak(x,.02f,z,.84f,1.02f+(i%3)*.38f,place->bank);
            peak(x+.34f,.05f,z+.28f,.26f,.68f+(i%4)*.16f,crystal);
            tint(place->accent,(i%3)-1);
            round_shape(x-.25f,.42f,z+.18f,.18f,.34f,.15f,place->accent);
        } else if (g->location == CINDER_GROTTO) {
            /* Basalt columns with glowing seams at the water line. */
            const uint8_t basalt[] = {7,5,8};
            peak(x,.02f,z,.90f,1.15f+(i%3)*.37f,basalt);
            peak(x+.52f,.05f,z+.35f,.38f,.72f+(i%4)*.17f,place->bank);
            tint(place->accent,0);
            beam((Point){x-.35f,.18f,z+.16f},(Point){x+.20f,.44f,z+.16f},.045f);
        } else {
            peak(x,.04f,z,.75f,.7f+(i%3)*.46f,place->accent);
            peak(x+.6f,.08f,z+.44f,.47f,.47f+(i%4)*.19f,place->bank);
        }
    }
}

/* Draw sun, moon, stars, clouds, or the enclosed cave ceiling backdrop. */
static void sky_details(const Game *g)
{
    bool deep_sky = g->location == MOON || g->location == ICE;
    bool enclosed = g->location == CAVERN || g->location == CINDER_GROTTO;
    if (deep_sky || (!enclosed && g->daylight >= DAY_TICKS * 2 / 3)) {
        unsigned ground_shade = shade;
        shade = 0;
        unsigned stars = deep_sky ? 34 :
                         (g->daylight - DAY_TICKS * 2 / 3) * 34 / (DAY_TICKS / 3);
        for (unsigned i = 0; i < stars; ++i) {
            float x = -13.4f + ((i * 163) % 267) * .10f;
            float y = 1.9f + ((i * 37) % 29) * .135f;
            color(19+i%12,22+i%10,26+i%6);
            beam((Point){x,y,-7.9f}, (Point){x,y+.027f*(1+i%3),-7.9f},.022f);
        }
        if (deep_sky) {
            const uint8_t earth[] = {10,18,29}, aurora[] = {10,25,21};
            round_shape(4.2f,4.1f,-7.55f,1.07f,.92f,.40f,g->location == MOON ? earth : aurora);
            if (g->location == MOON) {
                color(12,26,18);
                tri((Point){3.6f,4.2f,-7.10f},(Point){4.1f,4.76f,-7.11f},
                    (Point){4.52f,4.35f,-7.12f});
                tri((Point){4.36f,4.26f,-7.11f},(Point){4.84f,4.3f,-7.12f},
                    (Point){4.59f,3.65f,-7.11f});
            }
            shade = ground_shade;
            return;
        }
        if (g->daylight >= DAY_TICKS * 3 / 4) {
            const uint8_t moon[] = {23,26,30};
            float y = 2.4f + (g->daylight - DAY_TICKS * 3 / 4) * .0013f;
            round_shape(4.45f,y,-7.55f,.52f,.52f,.25f,moon);
        }
        shade = ground_shade;
    }
    /* Underground locations have a rock ceiling instead of a visible sky. */
    if (enclosed)
        return;
    if (g->daylight < DAY_TICKS * 2 / 3) {
        const uint8_t sun[] = {31,24,10};
        float y = 5.2f - g->daylight * .00081f;
        unsigned ground_shade = shade;
        shade = 0;
        round_shape(-4.15f,y,-7.6f,.54f,.54f,.28f,sun);
        shade = ground_shade;
    }
    const uint8_t cloud[] = {29,28,25};
    int first = 1 + g->aim / 14;
    for (int i = first; i < first + 5; ++i) {
        float x = -11.95f + i*3.75f;
        float y = 3.1f + (i%3)*.41f;
        round_shape(x,y,-7.6f,.95f,.15f,.36f,cloud);
        round_shape(x+.5f,y+.05f,-7.48f,.62f,.15f,.32f,cloud);
    }
}

/*
 * Draw surface markings on the fish's camera-facing side. The pattern is
 * derived from the species index so every entry in the fish catalogue has a
 * repeatable design without needing a separate texture file.
 */
static void fish_markings(unsigned species, float x, float y, float z,
                          float body, float height, float width, float size)
{
    static const uint8_t accents[6][3] = {
        {31,24,12}, {5,26,31}, {31,10,20},
        {19,31,10}, {23,14,31}, {31,18,6}
    };
    unsigned pattern = (species * 5u + species / 3u) % 6u;
    const uint8_t *accent = accents[(species + species / 8u) % 6u];

    switch (pattern) {
    case 0: /* Three bright vertical stripes. */
        tint(accent, 0);
        for (int i = -1; i <= 1; ++i) {
            float stripe_x = x + i * body * .34f;
            beam((Point){stripe_x,y-height*.68f,z+width*.78f},
                 (Point){stripe_x,y+height*.68f,z+width*.78f},.025f*size);
        }
        break;
    case 1: /* A neat row of rounded spots. */
        for (int i = -1; i <= 1; ++i) {
            round_shape(x+i*body*.34f,y+height*.05f,z+width*.91f,
                        .075f*size,.055f*size,.018f*size,accent);
        }
        break;
    case 2: /* Two broad bands around the body. */
        tint(accent, 0);
        beam((Point){x-body*.35f,y-height*.54f,z+width*.79f},
             (Point){x-body*.35f,y+height*.54f,z+width*.79f},.045f*size);
        beam((Point){x+body*.28f,y-height*.54f,z+width*.79f},
             (Point){x+body*.28f,y+height*.54f,z+width*.79f},.045f*size);
        break;
    case 3: /* Irregular patches, like koi or mottled reef fish. */
        round_shape(x-body*.34f,y+height*.18f,z+width*.91f,
                    .18f*size,.11f*size,.025f*size,accent);
        round_shape(x+body*.28f,y-height*.18f,z+width*.91f,
                    .14f*size,.10f*size,.025f*size,accent);
        break;
    case 4: /* A contrasting tail flash and dorsal fin. */
        tint(accent, 0);
        tri((Point){x-body*.66f,y,z+width*.45f},
            (Point){x-body*1.49f,y+height*.67f,z+width*.5f},
            (Point){x-body*1.37f,y-height*.67f,z+width*.5f});
        tri((Point){x-body*.25f,y+height*.05f,z},
            (Point){x-body*.02f,y+height*1.38f,z},
            (Point){x+body*.32f,y+height*.25f,z+width*.2f});
        break;
    default: /* Tiny speckles for a shimmering/scaled appearance. */
        for (int i = 0; i < 5; ++i) {
            float px = x + (i-2)*body*.22f;
            float py = y + ((i%2) ? height*.30f : -height*.28f);
            round_shape(px,py,z+width*.92f,.026f*size,.026f*size,
                        .012f*size,accent);
        }
        break;
    }
}

/*
 * Draw a fish model. silhouette=true uses deep-water colours and hides all
 * small details, so hooked fish remain mysterious shadows until they are landed.
 */
static void fish_model(const Fish *f, unsigned species, float x, float y, float z,
                       float phase, float size, bool silhouette)
{
    float body = (f->shape == 2 ? 1.22f : f->shape == 1 ? 1.04f : .85f)*size;
    float height = (f->shape == 2 ? .22f : f->shape == 3 ? .28f : .45f)*size;
    float width = (f->shape == 3 ? .65f : .33f)*size;
    const uint8_t normal[] = {f->r,f->g,f->b};
    const uint8_t shadow[] = {2,5,10};
    const uint8_t dark[] = {1,3,7};
    const uint8_t *body_color = silhouette ? shadow : normal;

    round_shape(x,y,z,body,height,width,body_color);
    tint(body_color,-4);
    tri((Point){x-body*.70f,y,z},
        (Point){x-body*1.52f,y+height*.91f,z+phase*size},
        (Point){x-body*1.39f,y-height*.9f,z+phase*size});
    tint(body_color,3);
    tri((Point){x-body*.45f,y,z}, (Point){x,y+height*1.47f,z},
        (Point){x+body*.28f,y+height*.33f,z});

    if (f->shape == 3) {
        tint(body_color,3);
        tri((Point){x+body*.5f,y,z}, (Point){x-body*.18f,y,z+size*1.16f},
            (Point){x-body*.65f,y,z+width*.38f});
        tri((Point){x+body*.5f,y,z}, (Point){x-body*.18f,y,z-size*1.16f},
            (Point){x-body*.65f,y,z-width*.38f});
    }

    /* Surface designs are only drawn on the colourful caught-fish model. */
    if (!silhouette) {
        fish_markings(species,x,y,z,body,height,width,size);
        round_shape(x+body*.54f,y+height*.31f,z+width*.54f,
                    size*.09f,size*.09f,size*.07f,dark);
    }
}

/* Add overhead stalactites and coloured cave crystals to enclosed stages. */
static void cave_ceiling(const Game *g)
{
    const uint8_t rock[] = {7,8,15};
    const uint8_t crystal[] = {8,22,31};
    const uint8_t ember[] = {31,12,3};

    for (int i = 0; i < 11; ++i) {
        float x = -10.8f + i * 2.15f;
        float depth = -7.7f + (i % 3) * .16f;
        stalactite(x,4.95f,depth,.42f+(i%3)*.10f,.55f+(i%4)*.22f,
                   g->location == CINDER_GROTTO ? ember : rock);

        if (g->location == CAVERN && i % 2 == 0) {
            /* Small glowing crystal points make the cave recognisable. */
            peak(x+.42f,.12f,depth+.55f,.19f,.64f+(i%3)*.16f,crystal);
        } else if (g->location == CINDER_GROTTO && i % 3 == 0) {
            /* Smoke/steam puffs rise from the hottest cracks. */
            round_shape(x+.34f,1.18f,depth+.42f,.20f,.39f,.18f,rock);
        }
    }
}

/* Configure the DS top screen for textured-free low-poly 3D rendering. */
void scene_init(void)
{
    videoSetMode(MODE_0_3D);
    lcdMainOnTop();
    glInit();
    glViewport(0,0,255,191);
    glClearDepth(0x7FFF);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(51, 256.0f/192, .15f, 32);
    glMatrixMode(GL_MODELVIEW);
}

/* Render the current location, water, dock, line, fish silhouette, and catch. */
void scene_draw(const Game *g)
{
    const Location *p = &locations[g->location];
    const uint8_t dusk[] = {27,12,9}, moon_dusk[] = {11,7,18};
    const uint8_t midnight[] = {2,3,9};
    const uint8_t *sunset = g->location == MOON ? moon_dusk : dusk;
    const unsigned dusk_start = DAY_TICKS / 3, dusk_peak = DAY_TICKS * 2 / 3;
    unsigned time = g->daylight;
    if (time < dusk_start) {
        glClearColor(p->sky[0],p->sky[1],p->sky[2],31);
    } else {
        bool after_sunset = time >= dusk_peak;
        const uint8_t *from = after_sunset ? sunset : p->sky;
        const uint8_t *to = after_sunset ? midnight : sunset;
        unsigned phase = after_sunset ? time-dusk_peak : time-dusk_start;
        unsigned amount = phase * 256 / (DAY_TICKS / 3);
        glClearColor(blend(from[0],to[0],amount),blend(from[1],to[1],amount),
                     blend(from[2],to[2],amount),31);
    }
    shade = time > dusk_start ? (time - dusk_start) * 176 / (DAY_TICKS - dusk_start) : 0;
    glLoadIdentity();
    /* Move the world to the fishing viewpoint before applying look angles. */
    glTranslatef(0,-1.22f,-6.3f);
    glRotateX(12 - g->tilt);
    glTranslatef(0,0,6.3f);
    glRotateY(g->aim);          /* Horizontal look: yaw in degrees. */
    glTranslatef(0,0,-6.3f);
    glScalef(2,1,1);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE);
    glBegin(GL_TRIANGLES);

    sky_details(g);
    if (g->location == CAVERN || g->location == CINDER_GROTTO)
        cave_ceiling(g);
    banks(g,p);
    /* Main water plane. Fish shadows are drawn later but remain below y=0. */
    tint(p->water,0);
    flat(0,-.014f,-.72f,14.9f,5.65f);
    for (int i = 0; i < 58; ++i) {
        float x = -7.5f + ((i*139+(int)(g->tick/5))%149)*.1f;
        float z = -5.3f + ((i*41)%103)*.10f;
        tint(p->water, 3+i%7);
        flat(x,.011f+(i%2)*.003f,z,.11f+(i%5)*.10f,.019f+(i%3)*.013f);
    }

    if (g->daylight < DAY_TICKS) {
        const uint8_t shallows[] = {3,11,21}, deep[] = {2,6,15};
        const float radius = HOTSPOT_RADIUS * .01f;
        for (unsigned i = 0; i < HOTSPOT_COUNT; ++i) {
            float x = game_hotspot_x(g, i) * .01f;
            tint(shallows,0);
            patch(x,.020f,radius+.12f,.52f);
            tint(deep,0);
            patch(x,.025f,radius,.40f);
            for (unsigned j = 0; j < 3; ++j) {
                float ripple = ((int)((g->tick/3 + j*23 + i*31) % 73)-36) * .015f;
                color(7,15+j*2,23+j*2);
                flat(x+ripple,.035f,-1.63f+j*.15f,.075f+j*.025f,.014f);
            }
        }
        if (g->mode == READY) {
            int aim = game_aim_x(g);
            float x = aim * .01f;
            if (game_hotspot(g,aim)) color(31,25,10);
            else color(25,29,27);
            flat(x-.24f,.045f,-1.45f,.10f,.052f);
            flat(x+.24f,.045f,-1.45f,.10f,.052f);
            flat(x,.045f,-1.64f,.027f,.07f);
            flat(x,.045f,-1.26f,.027f,.07f);
        }
    }

    if (g->location == POND) {
        const uint8_t lily[] = {11,22,10}, flower[] = {31,16,24};
        /* Fixed, irregular positions keep the pads scattered across the pond
           without recalculating them every frame (which would make them flicker). */
        static const float lily_positions[][2] = {
            {-6.5f, -4.0f}, {-3.4f, -1.8f}, {-0.3f, -3.7f},
            { 4.2f, -4.4f}, { 6.5f, -2.5f}, {-5.2f,  0.7f},
            {-1.9f, -3.3f}, { 1.5f, -1.5f}, { 5.0f,  0.6f},
            {-6.3f, -1.4f}, {-2.8f,  1.1f}, { 0.4f,  0.4f},
            { 3.3f, -2.7f}, { 6.6f,  1.2f}, {-0.1f, -0.1f}
        };
        const unsigned lily_count = sizeof(lily_positions) / sizeof(lily_positions[0]);
        for (unsigned i = 0; i < lily_count; ++i) {
            float x = lily_positions[i][0];
            float z = lily_positions[i][1];
            round_shape(x,.037f,z,.22f,.014f,.20f,lily);
            if (i%3 == 0) round_shape(x,.065f,z,.08f,.067f,.07f,flower);
        }
    }
    /*
     * A hooked fish is visible only as a dark shape under the water. Its small
     * sideways drift makes it feel alive; full colour is reserved for RESULT.
     */
    if (g->mode == WAITING || g->mode == BITE || g->mode == FIGHT) {
        int swim = (int)((g->tick / 3) % 25) - 12;
        int depth_wave = (int)((g->tick / 11) % 7) - 3;
        float shadow_x = g->cast_x * .01f + swim * .026f;
        float shadow_z = -1.92f + depth_wave * .045f;
        float shadow_y = g->mode == BITE ? -.29f : -.36f;
        static const float size_factors[] = {.86f, 1.0f, 1.22f};
        unsigned size_class = g->target_size > 2 ? 1 : g->target_size;
        float shadow_size = (.40f + fish[g->target].strength * .026f) * size_factors[size_class];
        if (g->mode == FIGHT) {
            shadow_x += ((int)(g->age / 5 % 13) - 6) * .055f;
            shadow_z += g->progress * .0015f;
        }
        fish_model(&fish[g->target],g->target,shadow_x,shadow_y,shadow_z,
                   (swim-6)*.022f,shadow_size,true);
    }

    if (g->location == MARSH) {
        const uint8_t reed[] = {17,24,11}, firefly[] = {31,27,10};
        for (int i = 0; i < 12; ++i) {
            float x = -5.6f + ((i*17)%39)*.29f;
            float z = -2.9f + ((i*13)%23)*.12f;
            beam((Point){x,.03f,z},(Point){x-.04f,.58f+(i%4)*.11f,z},.018f);
            tint(reed,(i%3)-1);
            tri((Point){x,.28f,z},(Point){x-.24f,.47f,z+.05f},
                (Point){x-.04f,.42f,z+.14f});
            if (i%3 == 0) {
                tint(firefly,0);
                round_shape(x+.20f,.55f+(i%2)*.22f,z-.12f,.045f,.045f,.045f,firefly);
            }
        }
    }
    if (g->location == CALDERA) {
        const uint8_t lava[] = {31,12,3}, glow[] = {31,22,5};
        for (int i = 0; i < 7; ++i) {
            float x = -5.2f + i*1.65f;
            float z = -2.8f + (i%3)*.32f;
            tint(lava,0);
            flat(x,.055f,z,.36f,.075f);
            tint(glow,0);
            flat(x+.09f,.061f,z-.015f,.12f,.028f);
            if (i%2 == 0) {
                const uint8_t smoke[] = {17,13,13};
                round_shape(x-.20f,.72f,z,.18f,.30f,.18f,smoke);
            }
        }
    }
    if (g->location == CINDER_GROTTO) {
        const uint8_t vent[] = {31,10,2}, hot_core[] = {31,24,6};
        const uint8_t steam[] = {18,17,17};
        for (int i = 0; i < 8; ++i) {
            float x = -5.6f + i*1.55f;
            float z = -3.2f + (i%3)*.24f;
            /* Warm fissures glow through the dark water around thermal vents. */
            tint(vent,0);
            flat(x,.049f,z,.31f,.09f);
            tint(hot_core,0);
            flat(x+.04f,.055f,z-.01f,.11f,.035f);
            if (i%2 == 0)
                round_shape(x-.12f,.46f,z,.15f,.28f,.15f,steam);
        }
    }
    if (g->mode != FISH_VIEWER) {
    /*
     * Wider dock deck plus four long support posts. The posts continue below
     * the water plane so the platform remains visibly attached to the shore
     * even when the camera turns toward either edge of the pond.
     */
    for (int i = 0; i < 9; ++i) {
        color(15+i%2*3,10+i%2*3,6);
        flat(2.18f,.11f,1.62f+i*.29f,1.52f,.135f);
    }
    color(9,6,4);
    beam((Point){.66f,-1.42f,1.82f},(Point){.66f,.18f,1.82f},.10f);
    beam((Point){3.70f,-1.42f,1.82f},(Point){3.70f,.18f,1.82f},.10f);
    beam((Point){.66f,-1.42f,3.92f},(Point){.66f,.18f,3.92f},.10f);
    beam((Point){3.70f,-1.42f,3.92f},(Point){3.70f,.18f,3.92f},.10f);

    /* The rod is the player's view-anchored foreground object. Compensate
       for the camera yaw strongly enough that it stays beside the player
       instead of sliding away while the world turns behind it. */
    float aim_shift = game_aim_x(g) * .0044f;
    float cast = g->mode == CASTING ? g->age / (float)CAST_FRAMES : 0;
    float flick = 4 * cast * (1-cast);
    Point handle = {2.45f+aim_shift,.28f,3.35f};
    Point joint = {1.95f+aim_shift,1.02f+flick*.19f,2.51f-flick*.16f};
    Point tip = {1.60f+aim_shift-flick*.24f,1.56f+flick*.32f,1.85f-flick*.39f};

    if (g->mode == CASTING || g->mode == WAITING || g->mode == BITE || g->mode == FIGHT) {
        const uint8_t float_red[] = {28,5,7}, float_white[] = {30,30,24};
        int wave = (int)(g->tick % 32);
        if (wave > 16) wave = 32-wave;
        /* The float gently bobs around the waterline instead of hovering above it. */
        float bob = wave*.0018f;
        float x = g->cast_x * .01f;
        float z = -1.45f;
        if (g->mode == CASTING) {
            x = tip.x + (x-tip.x)*cast;
            z = tip.z + (z-tip.z)*cast;
            bob = (tip.y-.16f)*(1-cast) + 1.35f*flick;
        }
        if (g->mode == BITE) bob -= .035f;
        /* The white body straddles the water plane; only the red cap sits above it. */
        round_shape(x,-.010f+bob,z,.095f,.070f,.095f,float_white);
        round_shape(x,.047f+bob,z,.068f,.047f,.068f,float_red);
        color(24,25,19);
        beam(tip,(Point){x,.105f+bob,z},.013f);
        if (g->mode != CASTING) {
            tint(p->water,11);
            flat(x-.24f,.006f,z+.16f,.18f+bob,.018f);
            flat(x+.26f,.006f,z-.10f,.15f+bob,.014f);
        }
    }
    if (g->mode == RESULT && g->landed) {
        int wave = (int)(g->tick % 44);
        if (wave > 22) wave = 44-wave;
        static const float result_sizes[] = {.98f, 1.22f, 1.52f};
        unsigned size_class = g->target_size > 2 ? 1 : g->target_size;
        fish_model(&fish[g->target],g->target,aim_shift*1.6f,1.24f+wave*.011f,
                   1.04f,(wave-11)*.03f,result_sizes[size_class],false);
    }

    /* Each rod upgrade gets its own grip and shaft colours on the 3D model. */
    static const uint8_t rod_grips[MAX_ROD + 1][3] = {
        {13,7,5}, {20,10,4}, {10,13,16}, {7,18,23},
        {16,11,25}, {24,21,16}, {25,22,10}
    };
    static const uint8_t rod_shafts[MAX_ROD + 1][3] = {
        {29,20,9}, {31,16,7}, {18,22,25}, {12,26,31},
        {23,17,31}, {29,30,31}, {31,27,12}
    };
    unsigned rod_style = g->rod > MAX_ROD ? 0 : g->rod;
    tint(rod_grips[rod_style],0);
    beam(handle,joint,.075f);
    tint(rod_shafts[rod_style],0);
    beam(joint,tip,.034f);
    } else {
        /* A caught specimen gets a quiet, close-up display at night. Only its
           tail and body sway; the player cannot steer or interact while viewing. */
        unsigned index = g->target < FISH_COUNT ? g->target : 0;
        int tail_cycle = (int)((g->tick / 3) % 17) - 8;
        float phase = tail_cycle * .045f;
        float bob = ((int)((g->tick / 8) % 5) - 2) * .018f;
        float specimen_scale = 1.72f;
        unsigned average_cm = game_fish_average_cm(index);
        if (average_cm && g->best_size_cm[index]) {
            specimen_scale *= (float)g->best_size_cm[index] / (float)average_cm;
            if (specimen_scale < 1.25f) specimen_scale = 1.25f;
            if (specimen_scale > 1.95f) specimen_scale = 1.95f;
        }
        unsigned scene_shade = shade;
        shade = 0; /* Show the caught fish in its full saved colour, even at night. */
        fish_model(&fish[index],index,0.0f,1.02f+bob,1.02f,phase,specimen_scale,false);
        /* A few slow bubbles make the specimen display feel like a little tank. */
        const uint8_t bubble[] = {17,24,27};
        for (unsigned i = 0; i < 3; ++i) {
            float bx = -.78f + i*.76f;
            float by = .26f + ((g->tick/5 + i*7) % 19) * .045f;
            round_shape(bx,by,.78f,.035f,.035f,.035f,bubble);
        }
        shade = scene_shade;
    }

    glEnd();
    glFlush(0);
}
