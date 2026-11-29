#include <nds.h>
#include "scene.h"

typedef struct { float x, y, z; } Point;

static unsigned shade;

static int blend(int a, int b, unsigned amount)
{
    return a + (b-a) * (int)amount / 256;
}

static int channel(int value)
{
    return value < 0 ? 0 : value > 31 ? 31 : value;
}

static void color(int r, int g, int b)
{
    glColor(RGB15(blend(channel(r),2,shade),
                  blend(channel(g),3,shade),
                  blend(channel(b),8,shade)));
}

static void tint(const uint8_t c[3], int light)
{
    color(c[0] + light, c[1] + light, c[2] + light);
}

static void vertex(Point p)
{
    glVertex3v16(floattov16(p.x), floattov16(p.y), floattov16(p.z));
}

static void tri(Point a, Point b, Point c)
{
    vertex(a); vertex(b); vertex(c);
}

static void quad(Point a, Point b, Point c, Point d)
{
    tri(a, b, c);
    tri(a, c, d);
}

static void flat(float x, float y, float z, float w, float d)
{
    quad((Point){x-w,y,z-d}, (Point){x+w,y,z-d},
         (Point){x+w,y,z+d}, (Point){x-w,y,z+d});
}

static void peak(float x, float y, float z, float w, float h, const uint8_t rgb[3])
{
    Point top = {x, y+h, z}, l = {x-w,y,z-w}, r = {x+w,y,z-w};
    Point a = {x-w,y,z+w}, b = {x+w,y,z+w};
    tint(rgb, -3); tri(l, r, top);
    tint(rgb, 1); tri(r, b, top);
    tint(rgb, 4); tri(b, a, top);
    tint(rgb, -1); tri(a, l, top);
}

static void beam(Point a, Point b, float w)
{
    quad((Point){a.x-w,a.y,a.z}, (Point){a.x+w,a.y,a.z},
         (Point){b.x+w,b.y,b.z}, (Point){b.x-w,b.y,b.z});
}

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

static void banks(const Game *g, const Location *place)
{
    for (int i = 0; i < 8; ++i) {
        float x = -7.1f + i*2.0f;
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
        } else {
            peak(x,.04f,z,.75f,.7f+(i%3)*.46f,place->accent);
            peak(x+.6f,.08f,z+.44f,.47f,.47f+(i%4)*.19f,place->bank);
        }
    }
}

static void sky_details(const Game *g)
{
    bool deep_sky = g->location == MOON || g->location == ICE;
    if (deep_sky || g->daylight >= DAY_TICKS * 2 / 3) {
        unsigned ground_shade = shade;
        shade = 0;
        unsigned stars = deep_sky ? 34 :
                         (g->daylight - DAY_TICKS * 2 / 3) * 34 / (DAY_TICKS / 3);
        for (unsigned i = 0; i < stars; ++i) {
            float x = -7.4f + ((i * 163) % 147) * .10f;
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
    if (g->daylight < DAY_TICKS * 2 / 3) {
        const uint8_t sun[] = {31,24,10};
        float y = 5.2f - g->daylight * .00081f;
        unsigned ground_shade = shade;
        shade = 0;
        round_shape(-4.15f,y,-7.6f,.54f,.54f,.28f,sun);
        shade = ground_shade;
    }
    const uint8_t cloud[] = {29,28,25};
    for (int i = 0; i < 4; ++i) {
        float x = -6.35f + i*3.75f;
        float y = 3.1f + (i%3)*.41f;
        round_shape(x,y,-7.6f,.95f,.15f,.36f,cloud);
        round_shape(x+.5f,y+.05f,-7.48f,.62f,.15f,.32f,cloud);
    }
}

static void fish_model(const Fish *f, float x, float y, float z, float phase, float size)
{
    float body = (f->shape == 2 ? 1.22f : f->shape == 1 ? 1.04f : .85f)*size;
    float height = (f->shape == 2 ? .22f : f->shape == 3 ? .28f : .45f)*size;
    float width = (f->shape == 3 ? .65f : .33f)*size;
    const uint8_t c[] = {f->r,f->g,f->b};
    const uint8_t dark[] = {4,5,8};
    round_shape(x,y,z,body,height,width,c);
    tint(c,-4);
    tri((Point){x-body*.70f,y,z},
        (Point){x-body*1.52f,y+height*.91f,z+phase*size},
        (Point){x-body*1.39f,y-height*.9f,z+phase*size});
    tint(c,3);
    tri((Point){x-body*.45f,y,z}, (Point){x,y+height*1.47f,z},
        (Point){x+body*.28f,y+height*.33f,z});
    if (f->shape == 3) {
        tint(c,3);
        tri((Point){x+body*.5f,y,z}, (Point){x-body*.18f,y,z+size*1.16f},
            (Point){x-body*.65f,y,z+width*.38f});
        tri((Point){x+body*.5f,y,z}, (Point){x-body*.18f,y,z-size*1.16f},
            (Point){x-body*.65f,y,z-width*.38f});
    }
    round_shape(x+body*.54f,y+height*.31f,z+width*.54f,
                size*.09f,size*.09f,size*.07f,dark);
}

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
    glTranslatef(0,-1.22f,-6.3f);
    glRotateX(12);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE);
    glBegin(GL_TRIANGLES);

    sky_details(g);
    banks(g,p);
    tint(p->water,0);
    flat(0,-.014f,-.72f,7.8f,5.65f);
    for (int i = 0; i < 58; ++i) {
        float x = -7.5f + ((i*139+(int)(g->tick/5))%149)*.1f;
        float z = -5.3f + ((i*41)%103)*.10f;
        tint(p->water, 3+i%7);
        flat(x,.011f+(i%2)*.003f,z,.11f+(i%5)*.10f,.019f+(i%3)*.013f);
    }

    if (g->location == POND) {
        const uint8_t lily[] = {11,22,10}, flower[] = {31,16,24};
        for (int i = 0; i < 13; ++i) {
            float x = -5.6f + ((i*19)%41)*.15f;
            float z = -3.0f + ((i*17)%37)*.12f;
            round_shape(x,.037f,z,.22f,.014f,.20f,lily);
            if (i%3 == 0) round_shape(x,.065f,z,.08f,.067f,.07f,flower);
        }
    }
    for (int i = 0; i < 8; ++i) {
        color(15+i%2*3,10+i%2*3,6);
        flat(2.18f,.11f,1.92f+i*.29f,.94f,.135f);
    }
    color(9,6,4);
    beam((Point){1.26f,-.12f,1.90f},(Point){1.26f,.46f,1.90f},.08f);
    beam((Point){3.10f,-.12f,1.90f},(Point){3.10f,.46f,1.90f},.08f);

    if (g->mode == WAITING || g->mode == BITE || g->mode == FIGHT) {
        const uint8_t float_red[] = {28,5,7}, float_white[] = {30,30,24};
        int wave = (int)(g->tick % 32);
        if (wave > 16) wave = 32-wave;
        float bob = wave*.006f;
        float x = -.65f;
        float z = -1.45f;
        if (g->mode == FIGHT) {
            x += ((int)(g->age/5%13)-6)*.052f;
            z += g->progress*.003f;
            fish_model(&fish[g->target],x,.055f+bob,z-.42f,(wave-8)*.026f,
                       .46f+fish[g->target].strength*.034f);
        }
        if (g->mode == BITE) bob += .13f;
        round_shape(x,.08f+bob,z,.125f,.109f,.125f,float_white);
        round_shape(x,.151f+bob,z,.10f,.094f,.10f,float_red);
        color(24,25,19);
        beam((Point){1.28f,1.56f,1.85f},(Point){x,.24f+bob,z},.013f);
        tint(p->water,11);
        flat(x-.24f,.026f,z+.16f,.18f+bob,.025f);
        flat(x+.26f,.026f,z-.10f,.15f+bob,.018f);
    }
    if (g->mode == RESULT && g->landed) {
        int wave = (int)(g->tick % 44);
        if (wave > 22) wave = 44-wave;
        fish_model(&fish[g->target],0,1.24f+wave*.011f,1.04f,(wave-11)*.03f,1.22f);
    }
    color(13,7,5);
    beam((Point){2.08f,.28f,3.35f},(Point){1.63f,1.02f,2.51f},.075f);
    color(29,20,9);
    beam((Point){1.63f,1.02f,2.51f},(Point){1.28f,1.56f,1.85f},.034f);

    glEnd();
    glFlush(0);
}
