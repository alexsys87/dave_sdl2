#include "dd2.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PIT_HZ 1193182.0
#define TIMER_SPEED 0x2147
#define TICK_US (TIMER_SPEED * 1000000.0 / PIT_HZ)
#define AUDIO_RATE 44100

char keydown[128];
uint16_t NBKscan = 0;
uint16_t NBKascii = 0;
int32_t timecount = 0;
uint16_t timerspeed = 0x2147;
void (*int8hook)(void) = NULL;

static int g_headless = 0;
static int g_initialized = 0;
static SDL_Window *g_window = NULL;
static SDL_Renderer *g_renderer = NULL;
static SDL_Texture *g_texture = NULL;
static SDL_AudioDeviceID g_audio = 0;
static uint8_t g_rgb[320 * 200 * 3];

static uint64_t g_perf_freq = 0;
static uint64_t g_perf_start = 0;
static double g_tick_next_us = 0.0;
static double g_frame_next_us = 0.0;

/* PC speaker state (UpdateSPKR). */
static const uint8_t *g_sounds = NULL;
static int g_snd_offset = 0;
static int g_snd_priority = 0;
static int g_snd_div = 0;
static double g_direct_freq = 0.0;
static double g_phase = 0.0;
static double g_sample_credit = 0.0;
static int16_t g_audio_buf[2048];
int16_t soundmode = 1;

void platform_set_sounds(const uint8_t *data) {
    g_sounds = data;
}

static double elapsed_us(void) {
    uint64_t now = SDL_GetPerformanceCounter();
    return (double)(now - g_perf_start) * 1000000.0 / (double)g_perf_freq;
}

/* ---------------- input ---------------- */

static int sdl_to_bios_scan(SDL_Scancode sc) {
    switch (sc) {
    case SDL_SCANCODE_ESCAPE: return 0x01;
    case SDL_SCANCODE_1: return 0x02;
    case SDL_SCANCODE_2: return 0x03;
    case SDL_SCANCODE_3: return 0x04;
    case SDL_SCANCODE_4: return 0x05;
    case SDL_SCANCODE_5: return 0x06;
    case SDL_SCANCODE_6: return 0x07;
    case SDL_SCANCODE_7: return 0x08;
    case SDL_SCANCODE_8: return 0x09;
    case SDL_SCANCODE_9: return 0x0a;
    case SDL_SCANCODE_0: return 0x0b;
    case SDL_SCANCODE_MINUS: return 0x0c;
    case SDL_SCANCODE_EQUALS: return 0x0d;
    case SDL_SCANCODE_BACKSPACE: return 0x0e;
    case SDL_SCANCODE_TAB: return 0x0f;
    case SDL_SCANCODE_Q: return 0x10;
    case SDL_SCANCODE_W: return 0x11;
    case SDL_SCANCODE_E: return 0x12;
    case SDL_SCANCODE_R: return 0x13;
    case SDL_SCANCODE_T: return 0x14;
    case SDL_SCANCODE_Y: return 0x15;
    case SDL_SCANCODE_U: return 0x16;
    case SDL_SCANCODE_I: return 0x17;
    case SDL_SCANCODE_O: return 0x18;
    case SDL_SCANCODE_P: return 0x19;
    case SDL_SCANCODE_LEFTBRACKET: return 0x1a;
    case SDL_SCANCODE_RIGHTBRACKET: return 0x1b;
    case SDL_SCANCODE_RETURN: return 0x1c;
    case SDL_SCANCODE_LCTRL: return 0x1d;
    case SDL_SCANCODE_A: return 0x1e;
    case SDL_SCANCODE_S: return 0x1f;
    case SDL_SCANCODE_D: return 0x20;
    case SDL_SCANCODE_F: return 0x21;
    case SDL_SCANCODE_G: return 0x22;
    case SDL_SCANCODE_H: return 0x23;
    case SDL_SCANCODE_J: return 0x24;
    case SDL_SCANCODE_K: return 0x25;
    case SDL_SCANCODE_L: return 0x26;
    case SDL_SCANCODE_SEMICOLON: return 0x27;
    case SDL_SCANCODE_APOSTROPHE: return 0x28;
    case SDL_SCANCODE_GRAVE: return 0x29;
    case SDL_SCANCODE_LSHIFT: return 0x2a;
    case SDL_SCANCODE_BACKSLASH: return 0x2b;
    case SDL_SCANCODE_Z: return 0x2c;
    case SDL_SCANCODE_X: return 0x2d;
    case SDL_SCANCODE_C: return 0x2e;
    case SDL_SCANCODE_V: return 0x2f;
    case SDL_SCANCODE_B: return 0x30;
    case SDL_SCANCODE_N: return 0x31;
    case SDL_SCANCODE_M: return 0x32;
    case SDL_SCANCODE_COMMA: return 0x33;
    case SDL_SCANCODE_PERIOD: return 0x34;
    case SDL_SCANCODE_SLASH: return 0x35;
    case SDL_SCANCODE_RSHIFT: return 0x36;
    case SDL_SCANCODE_KP_MULTIPLY: return 0x37;
    case SDL_SCANCODE_LALT: return 0x38;
    case SDL_SCANCODE_SPACE: return 0x39;
    case SDL_SCANCODE_CAPSLOCK: return 0x3a;
    case SDL_SCANCODE_F1: return 0x3b;
    case SDL_SCANCODE_F2: return 0x3c;
    case SDL_SCANCODE_F3: return 0x3d;
    case SDL_SCANCODE_F4: return 0x3e;
    case SDL_SCANCODE_F5: return 0x3f;
    case SDL_SCANCODE_F6: return 0x40;
    case SDL_SCANCODE_F7: return 0x41;
    case SDL_SCANCODE_F8: return 0x42;
    case SDL_SCANCODE_F9: return 0x43;
    case SDL_SCANCODE_F10: return 0x44;
    case SDL_SCANCODE_NUMLOCKCLEAR: return 0x45;
    case SDL_SCANCODE_SCROLLLOCK: return 0x46;
    case SDL_SCANCODE_HOME: return 0x47;
    case SDL_SCANCODE_UP: return 0x48;
    case SDL_SCANCODE_PAGEUP: return 0x49;
    case SDL_SCANCODE_KP_MINUS: return 0x4a;
    case SDL_SCANCODE_LEFT: return 0x4b;
    case SDL_SCANCODE_KP_5: return 0x4c;
    case SDL_SCANCODE_RIGHT: return 0x4d;
    case SDL_SCANCODE_KP_PLUS: return 0x4e;
    case SDL_SCANCODE_END: return 0x4f;
    case SDL_SCANCODE_DOWN: return 0x50;
    case SDL_SCANCODE_PAGEDOWN: return 0x51;
    case SDL_SCANCODE_INSERT: return 0x52;
    case SDL_SCANCODE_DELETE: return 0x53;
    case SDL_SCANCODE_RALT: return 0x38;
    case SDL_SCANCODE_RCTRL: return 0x1d;
    case SDL_SCANCODE_F11: return 0x57;
    case SDL_SCANCODE_F12: return 0x58;
    default: return 0;
    }
}

static int key_ascii(const SDL_Keysym *ks) {
    switch (ks->sym) {
    case SDLK_RETURN: return 13;
    case SDLK_KP_ENTER: return 13;
    case SDLK_BACKSPACE: return 8;
    case SDLK_ESCAPE: return 27;
    case SDLK_TAB: return 9;
    default:
        if (ks->sym >= 32 && ks->sym <= 126) {
            int ch = (int)ks->sym;
            if (ch >= 'A' && ch <= 'Z') ch = ch - 'A' + 'a';
            return ch;
        }
        return 0;
    }
}

void host_key_event(int scancode, int ascii, int down) {
    if (scancode <= 0 || scancode >= 128) return;
    if (down) {
        keydown[scancode] = 1;
        NBKscan = (uint16_t)(scancode | 0x80);
        NBKascii = (uint16_t)(ascii & 0xff);
    } else {
        keydown[scancode] = 0;
    }
}

/* ---------------- timer / audio ---------------- */

static void audio_generate_tick(void) {
    int count, i;
    double freq = 0.0;
    double n;

    if (g_snd_offset != 0 && g_snd_div > 0) freq = PIT_HZ / (double)g_snd_div;
    else if (g_snd_offset == 0 && g_direct_freq > 0.0) freq = g_direct_freq;
    if (!soundmode) freq = 0.0;

    if (!g_audio) return;
    n = g_sample_credit + (double)AUDIO_RATE * (double)TIMER_SPEED / PIT_HZ;
    count = (int)n;
    g_sample_credit = n - (double)count;
    if (count <= 0) return;
    if (count > (int)(sizeof(g_audio_buf) / sizeof(g_audio_buf[0]))) count = (int)(sizeof(g_audio_buf) / sizeof(g_audio_buf[0]));

    if (freq > 0.0) {
        double inc = freq / (double)AUDIO_RATE;
        for (i = 0; i < count; i++) {
            g_phase += inc;
            if (g_phase >= 1.0) g_phase -= (double)(long long)g_phase;
            g_audio_buf[i] = (g_phase < 0.5) ? 5200 : -5200;
        }
    } else {
        memset(g_audio_buf, 0, (size_t)count * sizeof(int16_t));
        g_phase = 0.0;
    }
    if (SDL_GetQueuedAudioSize(g_audio) < (uint32_t)(AUDIO_RATE * 2 / 3))
        SDL_QueueAudio(g_audio, g_audio_buf, (Uint32)(count * sizeof(int16_t)));
}

static void sound_tick_once(void) {
    timecount++;
    if (int8hook) int8hook();

    if (g_snd_offset != 0 && g_sounds) {
        uint16_t w = rd16(g_sounds + g_snd_offset);
        g_snd_offset += 2;
        if (w == 0xffff) {
            g_snd_offset = 0;
            g_snd_priority = 0;
            g_snd_div = 0;
        } else if (w == 0) {
            g_snd_div = 0; /* silence, keep playing */
        } else {
            g_snd_div = (int)w;
        }
    } else {
        g_snd_div = 0;
    }
    audio_generate_tick();
}

static void platform_present(void) {
    if (g_renderer && g_texture) {
        ega_render_rgb(g_rgb);
        SDL_UpdateTexture(g_texture, NULL, g_rgb, 320 * 3);
        SDL_RenderClear(g_renderer);
        SDL_RenderCopy(g_renderer, g_texture, NULL, NULL);
        SDL_RenderPresent(g_renderer);
    }
}

static char g_modal_keydown[128];

void platform_modal_begin(void) {
    memset(g_modal_keydown, 0, sizeof(g_modal_keydown));
    memset(keydown, 0, sizeof(keydown));
    NBKscan = 0;
    NBKascii = 0;
}

void platform_modal_end(void) {
    double now = elapsed_us();
    g_tick_next_us = now;
    g_frame_next_us = now + 1000000.0 / 70.0;
}

int platform_modal_update(void) {
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            platform_shutdown();
            exit(0);
        } else if (ev.type == SDL_KEYDOWN) {
            int sc;
            if (ev.key.repeat) continue;
            sc = sdl_to_bios_scan(ev.key.keysym.scancode);
            if (sc > 0 && sc < 128) g_modal_keydown[sc] = 1;
        } else if (ev.type == SDL_KEYUP) {
            int sc = sdl_to_bios_scan(ev.key.keysym.scancode);
            if (sc > 0 && sc < 128) g_modal_keydown[sc] = 0;
        } else if (ev.type == SDL_WINDOWEVENT &&
                   ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
            memset(g_modal_keydown, 0, sizeof(g_modal_keydown));
        }
    }
    platform_present();
    return 1;
}

int platform_modal_key(int scancode) {
    if (scancode <= 0 || scancode >= 128) return 0;
    return g_modal_keydown[scancode] ? 1 : 0;
}

void platform_update(void) {
    SDL_Event ev;
    double now;

    if (!g_initialized) return;

    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            platform_shutdown();
            exit(0);
        } else if (ev.type == SDL_KEYDOWN) {
            int sc;
            if (ev.key.keysym.scancode == SDL_SCANCODE_F9 && devmenu_enabled()) {
                if (!ev.key.repeat) devmenu_request();
                continue;
            }
            sc = sdl_to_bios_scan(ev.key.keysym.scancode);
            if (ev.key.repeat) continue;
            host_key_event(sc, key_ascii(&ev.key.keysym), 1);
        } else if (ev.type == SDL_KEYUP) {
            if (ev.key.keysym.scancode == SDL_SCANCODE_F9 && devmenu_enabled()) continue;
            int sc = sdl_to_bios_scan(ev.key.keysym.scancode);
            host_key_event(sc, 0, 0);
        }
    }

    now = elapsed_us();
    while (g_tick_next_us <= now) {
        sound_tick_once();
        g_tick_next_us += TICK_US;
    }

    platform_present();
    if (devmenu_enabled() && devmenu_take_request())
        devmenu_run();
}

void platform_wait_vbl(int frames) {
    int i;
    if (g_headless) {
        for (i = 0; i < frames; i++) platform_update();
        return;
    }
    for (i = 0; i < frames; i++) {
        double now = elapsed_us();
        while (now < g_frame_next_us) {
            platform_update();
            if (g_frame_next_us - now > 2000.0) SDL_Delay(1);
            now = elapsed_us();
        }
        g_frame_next_us += 1000000.0 / 70.0;
        now = elapsed_us();
        if (g_frame_next_us < now) g_frame_next_us = now + 1000000.0 / 70.0;
        platform_update();
    }
}

int platform_headless(void) { return g_headless; }

int platform_init(int headless) {
    g_headless = headless;
    g_perf_freq = SDL_GetPerformanceFrequency();
    g_perf_start = SDL_GetPerformanceCounter();
    ega_init();

    if (headless) {
        SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
        SDL_SetHint(SDL_HINT_AUDIODRIVER, "dummy");
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 0;
    }
    if (!headless) {
        g_window = SDL_CreateWindow("Dangerous Dave in the Haunted Mansion",
            SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 600,
            SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
        if (g_window) {
            g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_ACCELERATED);
            if (!g_renderer) g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_SOFTWARE);
            if (g_renderer) {
                SDL_RenderSetLogicalSize(g_renderer, 320, 200);
                SDL_RenderSetIntegerScale(g_renderer, SDL_TRUE);
                g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_RGB24,
                    SDL_TEXTUREACCESS_STREAMING, 320, 200);
                if (g_texture) SDL_SetTextureBlendMode(g_texture, SDL_BLENDMODE_NONE);
            }
        }
        if (!g_window || !g_renderer || !g_texture) {
            fprintf(stderr, "SDL video init failed: %s\n", SDL_GetError());
            SDL_Quit();
            return 0;
        }
    }

    SDL_AudioSpec want, have;
    memset(&want, 0, sizeof(want));
    want.freq = AUDIO_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;
    want.callback = NULL;
    g_audio = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (g_audio) SDL_PauseAudioDevice(g_audio, 0);

    g_tick_next_us = 0.0;
    g_frame_next_us = elapsed_us() + 1000000.0 / 70.0;
    g_initialized = 1;
    platform_update();
    return 1;
}

void platform_shutdown(void) {
    if (g_audio) { SDL_CloseAudioDevice(g_audio); g_audio = 0; }
    if (g_texture) { SDL_DestroyTexture(g_texture); g_texture = NULL; }
    if (g_renderer) { SDL_DestroyRenderer(g_renderer); g_renderer = NULL; }
    if (g_window) { SDL_DestroyWindow(g_window); g_window = NULL; }
    if (g_initialized) { SDL_Quit(); g_initialized = 0; }
}

/* ---------------- sound routines ---------------- */

void StartupSound(void) {
    soundmode = 1;
    g_snd_offset = 0;
    g_snd_priority = 0;
    g_snd_div = 0;
}

void ShutdownSound(void) {
    StopSound();
    soundmode = 0;
    g_direct_freq = 0.0;
}

void CallTimer(void) {
    /* The old BIOS timer chain is not needed; stop-drive calls are harmless. */
}

void PlaySound(int sound) {
    const uint8_t *e;
    uint8_t prio;
    uint16_t start;
    if (!g_sounds || sound <= 0) return;
    e = g_sounds + 16 + (sound - 1) * 16;
    start = rd16(e);
    prio = e[2];
    if (prio < g_snd_priority) return;
    g_snd_priority = prio;
    g_snd_offset = (int)start;
}

void StopSound(void) {
    g_snd_offset = 0;
    g_snd_priority = 0;
    g_snd_div = 0;
}

static int pause_offset = 0, pause_priority = 0, pause_div = 0;

void PauseSound(void) {
    pause_offset = g_snd_offset;
    pause_priority = g_snd_priority;
    pause_div = g_snd_div;
    StopSound();
}

void ContinueSound(void) {
    g_snd_offset = pause_offset;
    g_snd_priority = pause_priority;
    g_snd_div = pause_div;
}

void platform_sleep_ms(int ms) {
    if (ms > 0 && !g_headless) SDL_Delay((Uint32)ms);
}

void WaitEndSound(void) {
    if (!g_initialized) return;
    while (g_snd_offset != 0) {
        platform_update();
        SDL_Delay(1);
    }
}

void platform_sound_tone(double freq) {
    g_direct_freq = freq;
}

void platform_sound_stop_tone(void) {
    g_direct_freq = 0.0;
}
