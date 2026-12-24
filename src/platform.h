#ifndef DD2_PLATFORM_H
#define DD2_PLATFORM_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef uint8_t byte;

/* ---------------- generated asset table ---------------- */
typedef struct AssetEntry {
    const char *name;
    const unsigned char *data;
    size_t size;
} AssetEntry;

extern const AssetEntry g_assets[];
extern const size_t g_asset_count;

/* ---------------- software EGA video ---------------- */
#define EGA_SCREEN_WIDTH 64

extern uint16_t linewidth;
extern uint16_t screenofs;
extern uint16_t ylookup[256];

void ega_init(void);
void ega_render_rgb(uint8_t *rgb);
void ega_set_palette_step(int step);
int  ega_get_palette_step(void);
void ega_get_display(uint16_t *crtc, uint16_t *offset_words, uint8_t *pel);
void ega_set_display(uint16_t crtc, uint16_t offset_words, uint8_t pel);
void ega_set_default_colors(void);
int  ega_write_ppm(const char *path);

void EGAplane(int plane);
void SetScreen(unsigned crtc, unsigned pel);
void SetLineWidth(int width);
void ColorBorder(int color);
void CRTCstart(unsigned start);

void DrawTileAt(const uint8_t *source, uint16_t dest);
void DrawMapRow(uint16_t mapofs, uint16_t dest);
void DrawMapColumn(uint16_t mapofs, uint16_t dest);
void CopyBand(uint16_t source, uint16_t dest);
void CopyColumn(uint16_t source, uint16_t dest);
void XorPic(int wide, int height, const uint8_t *source, unsigned num, unsigned dest);
void CopyScreen(int wide, int height, unsigned source, unsigned dest);
void CopyEGA(int wide, int height, unsigned source, unsigned dest);
void DrawChar(int xcoord, int ycoord, int charnum);
void DrawPic(int xcoord, int ycoord, int picnum);
void Bar(int xl, int yl, int wide, int height, int fill);
void XorBar(int xl, int yl, int wide, int height);
void DrawSpriteT(unsigned wide, unsigned height, const uint8_t *source,
                 unsigned dest, unsigned plsize);
void DrawPchar(int charnum);
void ScaleLine(int pixels, const uint8_t *scaleptr, const uint8_t *picptr,
               unsigned dest, uint8_t bitmask);

/* ---------------- platform, input, timing, sound ---------------- */
extern char keydown[128];
extern uint16_t NBKscan;
extern uint16_t NBKascii;
extern int32_t timecount;
extern uint16_t timerspeed;
extern int16_t soundmode;
extern void (*int8hook)(void);

int  platform_init(int headless);
void platform_shutdown(void);
void platform_update(void);
void platform_wait_vbl(int frames);
void platform_sleep_ms(int ms);
int  platform_headless(void);
void platform_set_sounds(const uint8_t *data);

/* modal input/presentation for the developer menu (timers stay paused) */
void platform_modal_begin(void);
void platform_modal_end(void);
int  platform_modal_update(void);
int  platform_modal_key(int scancode);

/* input helpers used by the platform event pump */
void host_key_event(int scancode, int ascii, int down);

/* sound routines (ported from IDASM.ASM) */
void StartupSound(void);
void ShutdownSound(void);
void CallTimer(void);
void PlaySound(int sound);
void StopSound(void);
void PauseSound(void);
void ContinueSound(void);
void WaitEndSound(void);
void platform_sound_tone(double freq);
void platform_sound_stop_tone(void);

#endif
