/* SDL2 GameController support for Dangerous Dave, adapted from mario_sdl2:
 * up to two pads, hot-plug, d-pad + left stick, face buttons, Start/Back. */
#include "gamepad.h"
#include <string.h>

#define GAMEPAD_MAX 2
#define GAMEPAD_STICK_DEADZONE 0.5f

static SDL_GameController *s_pads[GAMEPAD_MAX];
static bool s_inited;

void gamepad_stick_to_dpad(float x, float y, GamepadState *st) {
    if (!st) return;
    if (x <= -GAMEPAD_STICK_DEADZONE) st->left = true;
    else if (x >= GAMEPAD_STICK_DEADZONE) st->right = true;
    if (y <= -GAMEPAD_STICK_DEADZONE) st->up = true;
    else if (y >= GAMEPAD_STICK_DEADZONE) st->down = true;
}

/* Same table as ControlKBD(): xmove/ymove in {-1,0,1}, ymove*3+xmove -> dirtype. */
static dirtype bits_to_dir(int up, int down, int left, int right) {
    int ymove = (down ? 1 : 0) - (up ? 1 : 0);
    int xmove = (right ? 1 : 0) - (left ? 1 : 0);
    switch (ymove * 3 + xmove) {
    case -4: return northwest;
    case -3: return north;
    case -2: return northeast;
    case -1: return west;
    case  0: return nodir;
    case  1: return east;
    case  2: return southwest;
    case  3: return south;
    case  4: return southeast;
    default: return nodir;
    }
}

dirtype gamepad_dir_from_state(const GamepadState *st) {
    if (!st) return nodir;
    return bits_to_dir(st->up, st->down, st->left, st->right);
}

void gamepad_merge_state(const GamepadState *st, ControlStruct *io) {
    int up = 0, down = 0, left = 0, right = 0;
    if (!io) return;
    switch (io->dir) {
    case north:     up = 1; break;
    case northeast: up = 1; right = 1; break;
    case east:      right = 1; break;
    case southeast: down = 1; right = 1; break;
    case south:     down = 1; break;
    case southwest: down = 1; left = 1; break;
    case west:      left = 1; break;
    case northwest: up = 1; left = 1; break;
    case nodir:
    default: break;
    }
    if (st) {
        if (st->up) up = 1;
        if (st->down) down = 1;
        if (st->left) left = 1;
        if (st->right) right = 1;
    }
    io->dir = bits_to_dir(up, down, left, right);
    if (st) {
        if (st->a) io->button1 = 1;
        if (st->b) io->button2 = 1;
        if (st->start) io->start = 1;
        if (st->select) io->select = 1;
    }
}

static int slot_of_instance(SDL_JoystickID id) {
    int i;
    for (i = 0; i < GAMEPAD_MAX; i++) {
        SDL_Joystick *js;
        if (!s_pads[i]) continue;
        js = SDL_GameControllerGetJoystick(s_pads[i]);
        if (js && SDL_JoystickInstanceID(js) == id) return i;
    }
    return -1;
}

static int first_free_slot(void) {
    int i;
    for (i = 0; i < GAMEPAD_MAX; i++) if (!s_pads[i]) return i;
    return -1;
}

static void open_device(int device_index) {
    int slot = first_free_slot();
    SDL_GameController *gc;
    SDL_Joystick *js;
    if (slot < 0) return;
    gc = SDL_GameControllerOpen(device_index);
    if (!gc) return;
    /* The same physical device can be announced again after a remap/duplicate event: do not
     * keep two handles for one instance id in two slots. */
    js = SDL_GameControllerGetJoystick(gc);
    if (js && slot_of_instance(SDL_JoystickInstanceID(js)) >= 0) {
        SDL_GameControllerClose(gc);
        return;
    }
    s_pads[slot] = gc;
}

bool gamepad_init(void) {
    int n, i;
    if (s_inited) return true;
    /* Report face buttons by physical position (bottom = A, right = B, left = X) on every
     * controller layout, including Nintendo-style pads whose labels are swapped. */
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) return false;
    s_inited = true;
    n = SDL_NumJoysticks();
    for (i = 0; i < n && first_free_slot() >= 0; i++) {
        if (!SDL_IsGameController(i)) continue;
        open_device(i);
    }
    return true;
}

void gamepad_shutdown(void) {
    int i;
    for (i = 0; i < GAMEPAD_MAX; i++) {
        if (s_pads[i]) {
            SDL_GameControllerClose(s_pads[i]);
            s_pads[i] = NULL;
        }
    }
    if (s_inited) {
        SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
        s_inited = false;
    }
}

void gamepad_handle_event(const SDL_Event *ev) {
    if (!ev || !s_inited) return;
    if (ev->type == SDL_CONTROLLERDEVICEADDED) {
        /* cdevice.which is a device index for ADDED */
        open_device(ev->cdevice.which);
    } else if (ev->type == SDL_CONTROLLERDEVICEREMOVED) {
        /* cdevice.which is a joystick instance id for REMOVED */
        int slot = slot_of_instance((SDL_JoystickID)ev->cdevice.which);
        if (slot >= 0) {
            SDL_GameControllerClose(s_pads[slot]);
            s_pads[slot] = NULL;
        }
    }
}

static void read_pad_state(SDL_GameController *gc, GamepadState *st) {
    float lx, ly;
    memset(st, 0, sizeof(*st));
    if (!gc) return;
    st->up = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_UP) != 0;
    st->down = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_DOWN) != 0;
    st->left = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_LEFT) != 0;
    st->right = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) != 0;
    lx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
    ly = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
    gamepad_stick_to_dpad(lx, ly, st);
    st->a = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_A) != 0;
    st->b = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_B) != 0 ||
            SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_X) != 0 ||
            SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) != 0 ||
            SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) != 0 ||
            SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000 ||
            SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000;
    st->start = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_START) != 0;
    st->select = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_BACK) != 0;
}

void gamepad_poll(GamepadState *out) {
    int i;
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (s_pads[0] || s_pads[1]) SDL_GameControllerUpdate(); /* refresh axes/buttons once */
    for (i = 0; i < GAMEPAD_MAX; i++) {
        GamepadState st;
        if (!s_pads[i]) continue;
        read_pad_state(s_pads[i], &st);
        /* Dave is single-player: every opened pad contributes to the one state. */
        out->up = out->up || st.up;
        out->down = out->down || st.down;
        out->left = out->left || st.left;
        out->right = out->right || st.right;
        out->a = out->a || st.a;
        out->b = out->b || st.b;
        out->start = out->start || st.start;
        out->select = out->select || st.select;
    }
}

void gamepad_edge_reset(GamepadEdge *edge) {
    if (!edge) return;
    memset(edge, 0, sizeof(*edge));
    gamepad_poll(&edge->prev);
    edge->primed = true;
}

void gamepad_poll_pressed(GamepadEdge *edge, GamepadState *pressed) {
    GamepadState now;
    if (!pressed) return;
    memset(pressed, 0, sizeof(*pressed));
    if (!edge) return;
    gamepad_poll(&now);
    if (!edge->primed) {
        edge->prev = now;
        edge->primed = true;
        return;
    }
    pressed->up = now.up && !edge->prev.up;
    pressed->down = now.down && !edge->prev.down;
    pressed->left = now.left && !edge->prev.left;
    pressed->right = now.right && !edge->prev.right;
    pressed->a = now.a && !edge->prev.a;
    pressed->b = now.b && !edge->prev.b;
    pressed->start = now.start && !edge->prev.start;
    pressed->select = now.select && !edge->prev.select;
    edge->prev = now;
}

int gamepad_count(void) {
    int i, n = 0;
    for (i = 0; i < GAMEPAD_MAX; i++) if (s_pads[i]) n++;
    return n;
}
