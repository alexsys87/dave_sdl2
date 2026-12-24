#include "dd2.h"
#include <stdio.h>
#include <string.h>

uint8_t ega_planes[4][65536];
static uint16_t crtc_start = 0;
static uint16_t crtc_offset_words = 32;
static uint8_t pel_pan = 0;
static uint8_t palette_map[16];
static uint8_t border_color = 0;
static int palette_step = 3;

uint16_t linewidth = 64;
uint16_t screenofs = 0;
uint16_t ylookup[256];

/* Palette steps from the game's EGA BIOS palette calls. */
static const uint8_t ega_colors[4][17] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,1,2,3,4,5,6,7,0},
    {0,0,0,0,0,0,0,0,0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,0},
    {0,1,2,3,4,5,6,7,0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,0}
};

static void ega_rgb(uint8_t c, uint8_t *r, uint8_t *g, uint8_t *b) {
    static const uint8_t lv[4] = {0, 85, 170, 255};
    int ri = ((c >> 2) & 1) * 2 + ((c >> 5) & 1);
    int gi = ((c >> 1) & 1) * 2 + ((c >> 4) & 1);
    int bi = ((c >> 0) & 1) * 2 + ((c >> 3) & 1);
    *r = lv[ri]; *g = lv[gi]; *b = lv[bi];
}

void ega_init(void) {
    memset(ega_planes, 0, sizeof(ega_planes));
    crtc_start = 0;
    crtc_offset_words = 32;
    pel_pan = 0;
    linewidth = 64;
    screenofs = 0;
    ega_set_palette_step(3);
    border_color = ega_colors[3][16];
    GenYlookup();
}

void ega_set_palette_step(int step) {
    int i;
    if (step < 0) step = 0;
    if (step > 3) step = 3;
    palette_step = step;
    for (i = 0; i < 16; i++) palette_map[i] = ega_colors[step][i];
    border_color = ega_colors[step][16];
}

int ega_get_palette_step(void) {
    return palette_step;
}

void ega_get_display(uint16_t *crtc, uint16_t *offset_words, uint8_t *pel) {
    if (crtc) *crtc = crtc_start;
    if (offset_words) *offset_words = crtc_offset_words;
    if (pel) *pel = pel_pan;
}

void ega_set_display(uint16_t crtc, uint16_t offset_words, uint8_t pel) {
    crtc_start = crtc;
    crtc_offset_words = offset_words;
    pel_pan = (uint8_t)(pel & 7);
}

void ega_set_default_colors(void) {
    ega_set_palette_step(3);
    border_color = ega_colors[3][16];
}

void EGAplane(int plane) { (void)plane; }

void CRTCstart(unsigned start) {
    platform_wait_vbl(1);
    crtc_start = (uint16_t)start;
}

void SetScreen(unsigned crtc, unsigned pel) {
    crtc_start = (uint16_t)crtc;
    pel_pan = (uint8_t)(pel & 7);
    platform_wait_vbl(1);
}

void SetLineWidth(int width) {
    platform_wait_vbl(1);
    linewidth = (uint16_t)width;
    crtc_offset_words = (uint16_t)(width / 2);
    GenYlookup();
}

void ColorBorder(int color) {
    border_color = (uint8_t)color;
}

/* Extract the displayed 320x200 pixels from the planar EGA memory. */
void ega_render_rgb(uint8_t *rgb) {
    int x, y;
    uint32_t offbytes = (uint32_t)crtc_offset_words * 2;
    for (y = 0; y < 200; y++) {
        uint16_t rowbase = (uint16_t)(crtc_start + (uint32_t)y * offbytes);
        uint8_t *out = rgb + y * 320 * 3;
        for (x = 0; x < 320; x++) {
            int sx = x + pel_pan;
            uint16_t addr = (uint16_t)(rowbase + (sx >> 3));
            int bit = 7 - (sx & 7);
            uint8_t idx = (uint8_t)(
                (((ega_planes[0][addr] >> bit) & 1) << 0) |
                (((ega_planes[1][addr] >> bit) & 1) << 1) |
                (((ega_planes[2][addr] >> bit) & 1) << 2) |
                (((ega_planes[3][addr] >> bit) & 1) << 3));
            uint8_t r, g, b;
            ega_rgb(palette_map[idx], &r, &g, &b);
            out[x * 3 + 0] = r;
            out[x * 3 + 1] = g;
            out[x * 3 + 2] = b;
        }
    }
}

int ega_write_ppm(const char *path) {
    static uint8_t rgb[320 * 200 * 3];
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    ega_render_rgb(rgb);
    fprintf(f, "P6\n320 200\n255\n");
    fwrite(rgb, 1, sizeof(rgb), f);
    fclose(f);
    return 1;
}

/* ---------------- planar drawing primitives ---------------- */

static void draw_tile(const uint8_t *source, uint16_t dest) {
    int p, row;
    if (!source) return;
    for (p = 0; p < 4; p++) {
        const uint8_t *src = source + p * 32;
        uint16_t a = dest;
        for (row = 0; row < 16; row++) {
            ega_planes[p][a] = src[0];
            ega_planes[p][(uint16_t)(a + 1)] = src[1];
            src += 2;
            a = (uint16_t)(a + linewidth);
        }
    }
}

void DrawTileAt(const uint8_t *source, uint16_t dest) {
    draw_tile(source, dest);
}

void DrawMapRow(uint16_t mapofs, uint16_t dest) {
    int col;
    const uint8_t *map = (const uint8_t *)mapplane[0];
    for (col = 0; col < 21; col++) {
        uint16_t tile = rd16(map + (uint16_t)(mapofs + col * 2));
        draw_tile(tilesegs[tile & 1023], (uint16_t)(dest + col * 2));
    }
}

void DrawMapColumn(uint16_t mapofs, uint16_t dest) {
    int col;
    const uint8_t *map = (const uint8_t *)mapplane[0];
    for (col = 0; col < 14; col++) {
        uint16_t tile = rd16(map + (uint16_t)(mapofs + col * (uint16_t)mapbwide));
        draw_tile(tilesegs[tile & 1023], (uint16_t)(dest + col * 16 * linewidth));
    }
}

void CopyBand(uint16_t source, uint16_t dest) {
    int p, row;
    for (p = 0; p < 4; p++)
        for (row = 0; row < 8; row++) {
            uint16_t s = (uint16_t)(source + row * SCREENWIDTH);
            uint16_t d = (uint16_t)(dest + row * SCREENWIDTH);
            memcpy(&ega_planes[p][d], &ega_planes[p][s], 42);
        }
}

void CopyColumn(uint16_t source, uint16_t dest) {
    int p, row;
    for (p = 0; p < 4; p++)
        for (row = 0; row < 224; row++) {
            uint16_t s = (uint16_t)(source + row * SCREENWIDTH);
            uint16_t d = (uint16_t)(dest + row * SCREENWIDTH);
            ega_planes[p][d] = ega_planes[p][s];
        }
}

void XorPic(int wide, int height, const uint8_t *source, unsigned num, unsigned dest) {
    int x, y, p;
    const uint8_t *src = source + (size_t)num * 4;
    for (y = 0; y < height; y++) {
        for (x = 0; x < wide; x++) {
            uint8_t v = (uint8_t)~src[y * wide + x];
            uint16_t addr = (uint16_t)(dest + y * SCREENWIDTH + x);
            for (p = 0; p < 4; p++) ega_planes[p][addr] ^= v;
        }
    }
}

void CopyScreen(int wide, int height, unsigned source, unsigned dest) {
    int x, y, p;
    for (p = 0; p < 4; p++)
        for (y = 0; y < height; y++) {
            uint16_t s = (uint16_t)(source + y * SCREENWIDTH);
            uint16_t d = (uint16_t)(dest + y * SCREENWIDTH);
            for (x = 0; x < wide; x++) ega_planes[p][(uint16_t)(d + x)] = ega_planes[p][(uint16_t)(s + x)];
        }
}

void CopyEGA(int wide, int height, unsigned source, unsigned dest) {
    int x, y, p;
    for (p = 0; p < 4; p++)
        for (y = 0; y < height; y++) {
            uint16_t s = (uint16_t)(source + y * linewidth);
            uint16_t d = (uint16_t)(dest + y * linewidth);
            for (x = 0; x < wide; x++) ega_planes[p][(uint16_t)(d + x)] = ega_planes[p][(uint16_t)(s + x)];
        }
}

void DrawChar(int xcoord, int ycoord, int charnum) {
    uint16_t dest = (uint16_t)(screenofs + xcoord + ylookup[(uint8_t)ycoord]);
    int p, row;
    for (p = 0; p < 4; p++) {
        const uint8_t *src = picsegs[p] + charnum * 8;
        uint16_t a = dest;
        for (row = 0; row < 8; row++) {
            ega_planes[p][a] = src[row];
            a = (uint16_t)(a + linewidth);
        }
    }
}

void DrawPic(int xcoord, int ycoord, int picnum) {
    uint16_t dest = (uint16_t)(screenofs + xcoord + ylookup[(uint8_t)ycoord]);
    pictype *pic = &pictable[picnum];
    int width = pic->width, height = pic->height;
    uint32_t offset = pic->offset + (uint32_t)(uint16_t)picoffset;
    int p, y;
    for (p = 0; p < 4; p++) {
        const uint8_t *src = picsegs[p] + offset;
        uint16_t d = dest;
        for (y = 0; y < height; y++) {
            memcpy(&ega_planes[p][d], src, (size_t)width);
            src += width;
            d = (uint16_t)(d + linewidth);
        }
    }
}

void Bar(int xl, int yl, int wide, int height, int fill) {
    uint16_t base = (uint16_t)(screenofs + xl + ylookup[(uint8_t)yl]);
    int p, x, y;
    uint8_t v = (uint8_t)fill;
    for (p = 0; p < 4; p++)
        for (y = 0; y < height; y++) {
            uint16_t d = (uint16_t)(base + y * linewidth);
            for (x = 0; x < wide; x++) ega_planes[p][(uint16_t)(d + x)] = v;
        }
}

void XorBar(int xl, int yl, int wide, int height) {
    uint16_t base = (uint16_t)(screenofs + xl + ylookup[(uint8_t)yl]);
    int p, x, y;
    for (p = 0; p < 4; p++)
        for (y = 0; y < height; y++) {
            uint16_t d = (uint16_t)(base + y * linewidth);
            for (x = 0; x < wide; x++) ega_planes[p][(uint16_t)(d + x)] ^= 0xff;
        }
}

void DrawSpriteT(unsigned wide, unsigned height, const uint8_t *source,
                 unsigned dest, unsigned plsize) {
    int p; unsigned x, y;
    if (!source) return;
    if (plsize == 0) plsize = wide * height;
    /* Sprite data: four colour planes followed by one mask plane.
       BG = plane p, mask = plane 4 always; output = (BG & mask) | data. */
    const uint8_t *mask = source + (size_t)4 * plsize;
    for (p = 0; p < 4; p++) {
        const uint8_t *data = source + (size_t)p * plsize;
        for (y = 0; y < height; y++) {
            uint16_t row = (uint16_t)(dest + y * linewidth);
            for (x = 0; x < wide; x++) {
                uint16_t a = (uint16_t)(row + x);
                uint8_t m = mask[y * wide + x];
                uint8_t d = data[y * wide + x];
                ega_planes[p][a] = (uint8_t)((ega_planes[p][a] & m) | d);
            }
        }
    }
}

void DrawPchar(int charnum) {
    uint8_t ch = (uint8_t)charnum;
    int16_t h = fontseg->height;
    uint16_t oldpx = px;
    int16_t w = fontseg->width[ch];
    uint32_t off = (uint32_t)(uint16_t)fontseg->location[ch];
    int bytes = (w + 7) >> 3;
    uint8_t *glyph = (uint8_t *)fontseg + off + (size_t)bytes * (size_t)(uint16_t)h;
    uint16_t dest = (uint16_t)(screenofs + (oldpx >> 3) + ylookup[(uint8_t)py]);
    int shift = oldpx & 7;
    int p, y, b;
    px = (uint16_t)(px + w);
    if (bytes <= 0) return;
    for (y = 0; y < h; y++) {
        uint16_t d = (uint16_t)(dest + y * linewidth);
        for (b = 0; b < bytes; b++) {
            uint8_t v = glyph[y * bytes + b];
            uint8_t lo = (uint8_t)(v >> shift);
            uint8_t hi = shift ? (uint8_t)(v << (8 - shift)) : 0;
            for (p = 0; p < 4; p++) {
                if (fontcolor & (1u << p)) {
                    ega_planes[p][d] ^= lo;
                    if (d != 0xffff) ega_planes[p][(uint16_t)(d + 1)] ^= hi;
                    else ega_planes[p][0] ^= hi;
                }
            }
            d = (uint16_t)(d + 1);
        }
    }
}

void ScaleLine(int pixels, const uint8_t *scaleptr, const uint8_t *picptr,
               unsigned dest, uint8_t bitmask) {
    int i, p;
    for (i = 0; i < pixels; i++) {
        uint8_t color = picptr[scaleptr[i]];
        uint16_t a = (uint16_t)(dest + (uint32_t)i * linewidth);
        for (p = 0; p < 4; p++) {
            if (color & (1u << p)) ega_planes[p][a] |= bitmask;
            else ega_planes[p][a] &= (uint8_t)~bitmask;
        }
    }
}
