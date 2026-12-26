#ifndef DD2_GAMEPAD_H
#define DD2_GAMEPAD_H

#include <SDL2/SDL.h>
#include <stdbool.h>
#include "dd2.h"

/*
 * SDL2 GameController (gamepad) support for Dangerous Dave, adapted from mario_sdl2.
 *
 * Up to two controllers are opened (hot-plug is handled at runtime).  Dave is a
 * one-player game, so all opened pads control the single player: their states are
 * ORed into one GamepadState.  The keyboard stays active in parallel:
 * gamepad_merge_state() only ORs the pad state into the ControlStruct already filled
 * from the keyboard by ControlKBD().
 *
 * Mapping (also shown by F1 and the F4 gamepad info window, documented in README):
 *   D-pad / left stick (deadzone 0.5) -> 8-way direction (up/down/left/right + diagonals)
 *   A (bottom face button)            -> button1 (jump; confirm on title, dialogs, Y/N)
 *   B / X / LB / RB / triggers        -> button2 (fire; B = "No" in Y/N prompts)
 *   START                             -> start (start on title, confirm, Enter)
 *   BACK (Select)                     -> select (cancel / "No")
 *
 * Hot-plugging is handled from the SDL_CONTROLLERDEVICEADDED / SDL_CONTROLLERDEVICEREMOVED
 * events forwarded to gamepad_handle_event().  Everything is safe when SDL controller
 * support or hardware is unavailable (the functions simply report no pad input).
 */

typedef struct {
    bool up, down, left, right;
    bool a, b;
    bool start, select;
} GamepadState;

/* Fresh-press detector for menus and dialogs: gamepad_edge_reset() remembers the buttons
 * held at that moment, gamepad_poll_pressed() reports only buttons pressed since then. */
typedef struct {
    GamepadState prev;
    bool primed;
} GamepadEdge;

/* Pure mapping helpers (exposed for the automated tests).  They never clear bits that are
 * already set in the output, matching the keyboard+gamepad OR merge. */
void gamepad_stick_to_dpad(float x, float y, GamepadState *st);
dirtype gamepad_dir_from_state(const GamepadState *st);
void gamepad_merge_state(const GamepadState *st, ControlStruct *io);

/* Initialize the controller subsystem and open up to two connected game controllers.
 * Returns false if SDL controller support is unavailable (no hardware is not an error). */
bool gamepad_init(void);
void gamepad_shutdown(void);

/* Feed one SDL event: opens a pad on SDL_CONTROLLERDEVICEADDED (device index) and closes
 * the matching pad on SDL_CONTROLLERDEVICEREMOVED (instance id).  Other events are ignored. */
void gamepad_handle_event(const SDL_Event *ev);

/* Poll all opened pads (ORed together) into *out.  *out is always cleared first; NULL is
 * allowed and ignored.  With no pads opened it is a no-op yielding an all-false state. */
void gamepad_poll(GamepadState *out);

/* Record the currently held pad buttons as the baseline (no press is reported for them). */
void gamepad_edge_reset(GamepadEdge *edge);
/* Poll the pads and report buttons that were not held at the previous poll / reset.
 * *pressed is cleared first; NULL edge or pressed is allowed and ignored. */
void gamepad_poll_pressed(GamepadEdge *edge, GamepadState *pressed);

/* Number of currently opened controllers (0..2). */
int gamepad_count(void);

#endif /* DD2_GAMEPAD_H */
