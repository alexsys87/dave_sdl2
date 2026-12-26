/* DD2INTRO.C: the title sequence of Dangerous Dave in the Haunted Mansion.
 * Ported to 32/64-bit C11 from the recovered Borland C++ 2.0 source.
 * Shows STARPIC.DD2, flies INTRO.DD2 in along a curve with the PC speaker
 * sweeping, then waits a few seconds; 'I' shows the Gamer's Edge panel.
 */
#include "dd2.h"
#include "gamepad.h"
#include <math.h>

void ScaleLine(int pixels, const uint8_t *scaleptr, const uint8_t *picptr,
               unsigned dest, uint8_t bitmask);

typedef struct shapetype {
    int16_t width, height;
    uint8_t *columns[256]; /* each points at: first, count, pixel run... */
} shapetype;

static uint16_t scrleft, scrtop;
static int16_t updx, updy;
static uint16_t scrright, scrbottom;
static uint8_t *shapemem = NULL;      /* allocated compiled shape block */
static uint8_t *shapedata = NULL;     /* run data for the compiled shape */
static shapetype *compiled_shape = NULL;
static uint8_t *tabmem = NULL;
static uint8_t *growtab = NULL;
static uint8_t *shrinktab = NULL;
static const uint8_t *rawpic = NULL;
static uint16_t updateofs, updheight, updwidth;
static int16_t inttime = 0;
static uint8_t pixbyte[320];
static uint8_t pixelmask[320];

void CompileShape(const uint8_t *source, int16_t width, int16_t height, void *shapeptr) {
    shapetype *shape = (shapetype *)shapeptr;
    const uint8_t *plane0, *plane1, *plane2, *plane3;
    int16_t x, shift, y;
    uint8_t *out;

    shape->width = (int16_t)(width * 8 - 1);
    shape->height = height;
    out = shapedata;

    plane0 = source;
    plane1 = plane0 + width * height;
    plane2 = plane1 + width * height;
    plane3 = plane2 + width * height;

    for (x = 0; x < width; x++) {
        for (shift = 0; shift < 8; shift++) {
            int srcofs = x;
            int bit = 7 - shift;
            uint8_t *header = out;
            int16_t first = 0, count = 0;
            int found = 0;
            shape->columns[x * 8 + shift] = out;
            out += 2;
            for (y = 0; y < height; y++) {
                uint8_t c0 = plane0[srcofs];
                uint8_t c1 = plane1[srcofs];
                uint8_t c2 = plane2[srcofs];
                uint8_t c3 = plane3[srcofs];
                int pixel;
                srcofs += width;
                pixel = (((c3 >> bit) & 1) << 3) |
                        (((c2 >> bit) & 1) << 2) |
                        (((c1 >> bit) & 1) << 1) |
                        (((c0 >> bit) & 1) << 0);
                if (pixel != 1) {
                    if (!found) { found = 1; first = y; }
                    count++;
                    *out++ = (uint8_t)pixel;
                } else if (found) {
                    break;
                }
            }
            header[0] = (uint8_t)first;
            header[1] = (uint8_t)count;
        }
    }
}

void InitScaler(void) {
    uint16_t mask;
    uint8_t *grow, *shrink;
    uint16_t i, size;

    mask = 0x80;
    for (i = 0; i < 320; i++) {
        pixbyte[i] = (uint8_t)(i / 8);
        pixelmask[i] = (uint8_t)mask;
        if (!(mask >>= 1)) mask = 0x80;
    }

    tabmem = (uint8_t *)malloc(0x10000);
    growtab = grow = tabmem;
    shrinktab = shrink = growtab + 0x8000;
    for (size = 2; size <= 256; size += 2) {
        for (i = 0; i < 256; i++) {
            *grow++ = (uint8_t)((size * i) >> 8);
            *shrink++ = (uint8_t)((i << 8) / size);
        }
    }
    scrleft = 0; scrtop = 0; scrright = 319; scrbottom = 179;
}

void DrawScaled(unsigned x, unsigned y, unsigned scale, void *shapeptr) {
    shapetype *shape = (shapetype *)shapeptr;
    int width, height, swidth, sheight;
    int left, right, top, bottom;
    int px, cleft, cright, ctop, cbottom;
    uint16_t dest;
    int first, col, skip;
    const uint8_t *grow, *shrink, *src;
    int count, ystart;

    scale /= 2;
    if (scale > 0) scale--;
    grow = growtab + (scale << 8);
    shrink = shrinktab + (scale << 8);

    updwidth = 0;
    width = shape->width;
    height = shape->height;
    swidth = grow[width];
    sheight = grow[height];

    left = (int)x - swidth / 2;
    right = left + swidth;
    top = (int)y - sheight / 2;
    bottom = top + sheight;

    if (left > (int)scrright || right < (int)scrleft ||
        bottom < (int)scrtop || top > (int)scrbottom)
        return;

    cleft = left < (int)scrleft ? (int)scrleft : left;
    cright = right > (int)scrright ? (int)scrright : right;
    ctop = top < (int)scrtop ? (int)scrtop : top;
    cbottom = bottom > (int)scrbottom ? (int)scrbottom : bottom;

    updx = (int16_t)(cleft / 8);
    updy = (int16_t)ctop;
    updateofs = (uint16_t)(bufferofs + updx + ylookup[(uint8_t)updy]);
    updwidth = (uint16_t)(cright / 8 - updx + 1);
    updheight = (uint16_t)(cbottom - ctop + 1);

    for (px = cleft; px < cright; px++) {
        uint8_t bitmask = pixelmask[px];
        uint16_t cellx = pixbyte[px];
        col = shrink[px - left];
        if (col < 0) col = 0;
        src = shape->columns[col];
        first = grow[*src++];
        count = grow[*src++];
        ystart = top + first;
        if (ystart < (int)scrtop) {
            skip = (int)scrtop - ystart;
            src += skip;
            count -= skip;
            ystart = (int)scrtop;
        }
        if (ystart + count > (int)scrbottom) count = (int)scrbottom - ystart;
        if (count > 0) {
            dest = (uint16_t)(cellx + bufferofs + ylookup[(uint8_t)(top + first)]);
            ScaleLine(count, shrink, src, dest, bitmask);
        }
    }
}

#define PI 3.141592657
#define ANGLE (PI * 0.6)
#define STEPS 300.0

void Intro(void) {
    uint8_t *source;
    shapetype *dest;
    int i, x, y;
    uint16_t upofs[2], upwidth[2], upheight[2];
    float wx, wy, z, angle, t, sina, cosa, focal, scale, ystep, xradius, startz, yoffset, xoffset;
    int page, frame;
    GamepadEdge pad_edge;
    GamepadState pad_pressed;

    screenofs = 0;
    Bar(0, 0, 40, 200, 0);
    screenofs = 0x4000;
    Bar(0, 0, 40, 200, 0);
    SetLineWidth(80);
    LoadPage("STARPIC.DD2", 0);
    EGAWRITEMODE(1);
    EGAMAPMASK(15);
    CopyEGA(40, 200, 0, 0x4000);
    CopyEGA(40, 200, 0, 0x8000);
    InitScaler();
    StopDrive();

    for (bufferofs = 0; bufferofs <= 0x4000; bufferofs += 0x4000) {
        pxl = 0; pxh = 320; py = 180;
        screenofs = bufferofs;
        CPPrint("Copyright (c) 1991 Softdisk inc.\n");
        CPPrint("'I' for information");
    }

    BloadinRLEMM("INTRO.DD2", (void **)&rawpic);
    shapemem = (uint8_t *)malloc(sizeof(shapetype) + 64);
    shapedata = (uint8_t *)malloc(65536);
    compiled_shape = (shapetype *)shapemem;
    dest = compiled_shape;
    source = (uint8_t *)rawpic;
    CompileShape(source, 32, 64, dest);
    if (rawpic) { free((void *)rawpic); rawpic = NULL; }

    x = 160; y = 180;
    startz = cosf(ANGLE) * 1000.0f;
    startz += 1000.0f;
    focal = 256.0f * startz;
    ystep = 80.0f - focal / 1000.0f * 32.0f / 256.0f;
    z = focal / 256000.0f;
    ystep = ystep / z;
    yoffset = ystep - 1000.0f;
    xradius = sinf(ANGLE) * 1000.0f / 2.0f;
    xoffset = -xradius;

    frame = page = 1;
    inttime = bufferofs = upwidth[0] = upwidth[1] = 0;

    do {
        t = (float)frame / (float)STEPS;
        angle = t * (float)ANGLE;
        sina = sinf(angle);
        cosa = cosf(angle);
        wx = xoffset + sina * 1000.0f / 2.0f;
        wy = yoffset + sina * 1000.0f;
        z = cosa * 1000.0f + 1000.0f;
        scale = focal / z;
        x = (int)(wx * scale / 256.0f) + 160;
        y = 100 - (int)(wy * scale / 256.0f);
        inttime = 0;
        platform_sound_tone((double)(sina * 1500.0f));

        if (upwidth[page]) {
            EGAWRITEMODE(1);
            EGAMAPMASK(15);
            CopyEGA(upwidth[page], upheight[page],
                    upofs[page] + (page ? 0x4000 : 0x8000), upofs[page]);
        }
        DrawScaled((unsigned)x, (unsigned)y, (unsigned)scale, dest);
        upwidth[page] = updwidth;
        upheight[page] = updheight;
        upofs[page] = updateofs;

        SetScreen(bufferofs, 0);
        page ^= 1;
        bufferofs = screenofs = (uint16_t)(page << 14);

        frame++;
        if (frame < STEPS) {
            frame = frame + inttime;
            if (frame > STEPS) frame = 300;
        } else {
            frame++;
        }
    } while (NBKscan <= 127 && frame <= STEPS && !devmenu_has_level_jump());

    platform_sound_stop_tone();

    gamepad_edge_reset(&pad_edge); /* a pad button held earlier must not skip the intro */
    for (i = 0; i < 200; i++) {
        WaitVBL(1);
        if (devmenu_has_level_jump()) break;
        gamepad_poll_pressed(&pad_edge, &pad_pressed);
        if (pad_pressed.a || pad_pressed.b || pad_pressed.start || pad_pressed.select ||
            pad_pressed.up || pad_pressed.down || pad_pressed.left || pad_pressed.right) {
            ClearKeys();
            break;
        }
        if (NBKscan > 127) {
            if (NBKscan == 0x97) {
                screenofs = (uint16_t)(bufferofs ^ 0x4000);
                CenterWindow(24, 8);
                py += 2;
                CPPrint("Gamer's Edge delivers a\n");
                CPPrint("high quality EGA game to\n");
                CPPrint("your door every month!\n");
                CPPrint("Call 1-800-831-2694 for\n");
                CPPrint("subscription rates and\n");
                CPPrint("back issues.\n");
                ClearKeys();
                Ack();
            }
            ClearKeys();
            break;
        }
    }

    free(shapedata); shapedata = NULL;
    free(shapemem); shapemem = NULL;
    free(tabmem); tabmem = NULL;
    growtab = shrinktab = NULL;
    compiled_shape = NULL;
}
