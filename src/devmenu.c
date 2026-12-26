/*
 * devmenu.c - in-game engineering (developer) menu for Dangerous Dave SDL2.
 *
 * Everything related to the menu lives in this single file.  To exclude it
 * from a release build, set DEV_MENU_ENABLED to 0 below (or pass
 * -DDEV_MENU_ENABLED=0 to the compiler).  The small stub API at the bottom
 * then keeps the rest of the game compiling unchanged and leaves the
 * original gameplay behaviour.
 *
 * Controls while the menu is open:
 *   Up / Down        - choose a row
 *   Left / Right     - change the value (level, ON/OFF)
 *   Enter / Space    - toggle a cheat, or jump to the selected level
 *   1..8             - jump directly to that level
 *   F9 / Esc         - close the menu
 *   Gamepad          - D-pad/stick: choose/change, A/Start: toggle or jump, B/Back: close
 *
 * The menu is opened at any time with F9.  The game timer is paused while
 * the menu is open and the EGA screen is saved and restored around it.
 */
#include "dd2.h"
#include "gamepad.h"

#ifndef DEV_MENU_ENABLED
#define DEV_MENU_ENABLED 1
#endif

#if DEV_MENU_ENABLED

/* BIOS scan codes (IBM PC set 1) used by the modal input pump. */
#define KEY_ESC    0x01
#define KEY_1      0x02
#define KEY_8      0x09
#define KEY_ENTER  0x1c
#define KEY_SPACE  0x39
#define KEY_F9     0x43
#define KEY_LEFT   0x4b
#define KEY_RIGHT  0x4d
#define KEY_UP     0x48
#define KEY_DOWN   0x50

#define MENU_ITEMS 5

static int s_request = 0;
static int s_sel = 0;
static int s_level = 1;
static int s_god = 0;
static int s_lives = 0;
static int s_highjump = 0;
static int s_ammo = 0;
static int s_jump_pending = 0;
static int16_t s_jump_level = 1;

static const char *s_labels[MENU_ITEMS] = {
    "LEVEL SELECT", "INVINCIBILITY", "INFINITE LIVES", "HIGH JUMP", "INFINITE AMMO"
};

int devmenu_enabled(void) { return 1; }

void devmenu_request(void) { s_request = 1; }

int devmenu_take_request(void)
{
    int r = s_request;
    s_request = 0;
    return r;
}

int devmenu_invincible(void) { return s_god; }
int devmenu_infinite_lives(void) { return s_lives; }
int devmenu_high_jump(void) { return s_highjump; }
int devmenu_jump_time(void) { return s_highjump ? 24 : 14; }
int devmenu_jump_speed(void) { return s_highjump ? -52 : -40; }
int devmenu_infinite_ammo(void) { return s_ammo; }

int devmenu_has_level_jump(void) { return s_jump_pending; }

int devmenu_take_level_jump(int16_t *level_out)
{
    if (!s_jump_pending) return 0;
    s_jump_pending = 0;
    if (level_out) *level_out = s_jump_level;
    return 1;
}

static int get_toggle(int item)
{
    switch (item) {
    case 1: return s_god;
    case 2: return s_lives;
    case 3: return s_highjump;
    case 4: return s_ammo;
    default: return 0;
    }
}

static void set_toggle(int item, int on)
{
    switch (item) {
    case 1: s_god = on ? 1 : 0; break;
    case 2: s_lives = on ? 1 : 0; break;
    case 3: s_highjump = on ? 1 : 0; break;
    case 4: s_ammo = on ? 1 : 0; break;
    default: break;
    }
}

static void jump_to_selected(void)
{
    s_jump_level = (int16_t)s_level;
    s_jump_pending = 1;
}

static void draw_devmenu(void)
{
    int i;
    uint16_t old_color = fontcolor;

    fontcolor = 15;
    DrawWindow(4, 2, 35, 22);

    px = pxl;
    py = pyl;
    CPPrint("ENGINEERING MENU");
    py = (uint16_t)(py + 12);

    CPPrint("----------------");
    py = (uint16_t)(py + 12);

    for (i = 0; i < MENU_ITEMS; i++) {
        char value[8];
        if (i == 0)
            snprintf(value, sizeof(value), "%d", s_level);
        else
            snprintf(value, sizeof(value), "%s", get_toggle(i) ? "ON" : "OFF");

        if (i == s_sel)
            Bar(5, (int)py, 30, 10, 0x00);   /* dark bar, bright text */

        px = (uint16_t)(pxl + 4);
        PPrint(i == s_sel ? "> " : "  ");
        PPrint(s_labels[i]);
        px = (uint16_t)(pxl + 136);          /* fixed value column */
        PPrint(value);
        py = (uint16_t)(py + 12);
    }

    CPPrint("----------------");
    py = (uint16_t)(py + 12);

    CPPrint("UP/DOWN: SELECT ITEM");
    py = (uint16_t)(py + 12);
    CPPrint("LEFT/RIGHT/ENTER: CHANGE");
    py = (uint16_t)(py + 12);
    CPPrint("ENTER LEVEL OR 1-8: JUMP");
    py = (uint16_t)(py + 12);
    CPPrint("F9 OR ESC: CLOSE");

    fontcolor = old_color;
}

void devmenu_run(void)
{
    uint8_t prev[128];
    int running = 1;
    int i;
    uint16_t old_lw = linewidth;
    uint16_t old_so = screenofs;
    uint16_t old_px = px, old_py = py, old_pxl = pxl, old_pxh = pxh;
    uint16_t old_pyl = pyl, old_pyh = pyh;
    uint16_t old_fontcolor = fontcolor, old_pdrawmode = pdrawmode;
    int16_t old_sx = sx, old_sy = sy, old_leftedge = leftedge;
    int16_t old_scx = screencenterx, old_scy = screencentery;
    int16_t old_wxl = win_xl, old_wyl = win_yl, old_wxh = win_xh, old_wyh = win_yh;
    uint16_t old_crtc = 0, old_off = 0;
    uint8_t old_pel = 0;
    int old_step;
    uint8_t *saved_ega;
    GamepadEdge pad_edge;
    GamepadState pad_pressed;

    if (!fontseg || !picsegs[0]) return;

    saved_ega = (uint8_t *)malloc(sizeof(ega_planes));
    if (!saved_ega) return;

    if (level >= 1 && level <= 8) s_level = level;
    if (s_level < 1 || s_level > 8) s_level = 1;
    s_sel = 0;

    ega_get_display(&old_crtc, &old_off, &old_pel);
    old_step = ega_get_palette_step();
    memcpy(saved_ega, ega_planes, sizeof(ega_planes));

    /* Use the normal gameplay playfield geometry and a clean dark backdrop. */
    linewidth = 64;
    screenofs = 0;
    GenYlookup();
    ega_set_display(0, 32, 0);
    ega_set_palette_step(3);
    memset(ega_planes, 0, sizeof(ega_planes));

    platform_modal_begin();
    memset(prev, 0, sizeof(prev));
    draw_devmenu();
    platform_modal_update();
    gamepad_edge_reset(&pad_edge);

    while (running) {
        int up, down, left, right, enter, esc, changed = 0;

        platform_sleep_ms(14);
        platform_modal_update();
        gamepad_poll_pressed(&pad_edge, &pad_pressed);

        up = (platform_modal_key(KEY_UP) && !prev[KEY_UP]) || pad_pressed.up;
        down = (platform_modal_key(KEY_DOWN) && !prev[KEY_DOWN]) || pad_pressed.down;
        left = (platform_modal_key(KEY_LEFT) && !prev[KEY_LEFT]) || pad_pressed.left;
        right = (platform_modal_key(KEY_RIGHT) && !prev[KEY_RIGHT]) || pad_pressed.right;
        enter = (platform_modal_key(KEY_ENTER) && !prev[KEY_ENTER]) ||
                (platform_modal_key(KEY_SPACE) && !prev[KEY_SPACE]) ||
                pad_pressed.a || pad_pressed.start;
        esc = (platform_modal_key(KEY_ESC) && !prev[KEY_ESC]) ||
              (platform_modal_key(KEY_F9) && !prev[KEY_F9]) ||
              pad_pressed.b || pad_pressed.select;

        if (esc) {
            running = 0;
        } else if (up) {
            s_sel = (s_sel + MENU_ITEMS - 1) % MENU_ITEMS;
            changed = 1;
        } else if (down) {
            s_sel = (s_sel + 1) % MENU_ITEMS;
            changed = 1;
        } else if (left || right) {
            if (s_sel == 0) {
                s_level += right ? 1 : -1;
                if (s_level < 1) s_level = 8;
                if (s_level > 8) s_level = 1;
            } else {
                set_toggle(s_sel, right ? 1 : 0);
            }
            changed = 1;
        } else if (enter) {
            if (s_sel == 0) {
                jump_to_selected();
                running = 0;
            } else {
                set_toggle(s_sel, !get_toggle(s_sel));
                changed = 1;
            }
        } else {
            for (i = 1; i <= 8; i++) {
                int sc = 0x01 + i; /* 1 -> 0x02 ... 8 -> 0x09 */
                if (sc >= KEY_1 && sc <= KEY_8 &&
                    platform_modal_key(sc) && !prev[sc]) {
                    s_level = i;
                    jump_to_selected();
                    running = 0;
                    break;
                }
            }
        }

        for (i = 0; i < 128; i++)
            prev[i] = (uint8_t)platform_modal_key(i);

        if (!running) break;
        if (changed) {
            draw_devmenu();
            platform_modal_update();
        }
    }

    memcpy(ega_planes, saved_ega, sizeof(ega_planes));
    free(saved_ega);
    linewidth = old_lw;
    screenofs = old_so;
    GenYlookup();
    ega_set_display(old_crtc, old_off, old_pel);
    ega_set_palette_step(old_step);

    px = old_px; py = old_py; pxl = old_pxl; pxh = old_pxh;
    pyl = old_pyl; pyh = old_pyh;
    fontcolor = old_fontcolor; pdrawmode = old_pdrawmode;
    sx = old_sx; sy = old_sy; leftedge = old_leftedge;
    screencenterx = old_scx; screencentery = old_scy;
    win_xl = old_wxl; win_yl = old_wyl; win_xh = old_wxh; win_yh = old_wyh;

    platform_modal_end();
    platform_modal_update();
}

#else /* !DEV_MENU_ENABLED */

int devmenu_enabled(void) { return 0; }
void devmenu_request(void) { }
int devmenu_take_request(void) { return 0; }
void devmenu_run(void) { }
int devmenu_invincible(void) { return 0; }
int devmenu_infinite_lives(void) { return 0; }
int devmenu_high_jump(void) { return 0; }
int devmenu_jump_time(void) { return 14; }
int devmenu_jump_speed(void) { return -40; }
int devmenu_infinite_ammo(void) { return 0; }
int devmenu_has_level_jump(void) { return 0; }
int devmenu_take_level_jump(int16_t *level_out) { (void)level_out; return 0; }

#endif
