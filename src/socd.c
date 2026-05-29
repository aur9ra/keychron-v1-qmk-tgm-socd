// TGM 4-Way SOCD Resolver
//
// each cardinal direction is in one of three states:
//
// SOCD_FREE    — not held
// SOCD_ACTIVE  — held and not stale (at most one direction is active)
// SOCD_STALE   — held but overridden by a later press; cannot fire
//                until fully released and re-pressed
//
// on a directional press: set the pressed direction to ACTIVE, set every
// other held direction to STALE
//
// on a directional release: set the direction to FREE
//
// a STALE direction never reactivates on release, the player must let go
// and press again, matching a physical 4-way gate (no diags)
//
// two input modes are defined at compile time in socd_mode_keycodes[][]
// toggle between them at runtime via socd_toggle_input_mode()

#include "socd.h"
#include "quantum.h"

// ---------------------------------------------------------------------------
// per-direction state
// ---------------------------------------------------------------------------

typedef enum {
    SOCD_FREE,    // not held
    SOCD_ACTIVE,  // held, not stale
    SOCD_STALE    // held, overridden, cannot fire until released and re-pressed
} socd_dir_state_t;

static bool socd_enabled = false;

// at most one entry can be SOCD_ACTIVE at any time
static socd_dir_state_t socd_state[SOCD_DIR_COUNT];

// which keycode activated each direction (KC_NO if none)
static uint16_t socd_active_kc[SOCD_DIR_COUNT];

// which keycode the host currently sees as pressed (KC_NO = neutral)
static uint16_t socd_registered_kc = KC_NO;

// ---------------------------------------------------------------------------
// input modes: configurable keycode sets
//
// keycode reference: https://docs.qmk.fm/keycodes
//                    https://yanfali.github.io/keycodes/
// ---------------------------------------------------------------------------

// mode 0: standard arrow keys
// mode 1: space (up) + arrows (down/left/right)
// add or edit modes here to change available keybindings
static const uint16_t socd_mode_keycodes[2][SOCD_DIR_COUNT] = {
    { KC_UP,   KC_DOWN, KC_LEFT, KC_RIGHT },  // mode 0
    { KC_SPC,  KC_DOWN, KC_LEFT, KC_RIGHT },  // mode 1
};

// active mode index (0 or 1)
static uint8_t socd_input_mode = 0;

static int8_t socd_kc_to_dir(uint16_t keycode) {
    const uint16_t *mode = socd_mode_keycodes[socd_input_mode];
    for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
        if (keycode == mode[i]) return (int8_t)i;
    }
    return -1;
}

// ---------------------------------------------------------------------------
// internal helpers
// ---------------------------------------------------------------------------

// clear all directional state and release any registered keycode
static void socd_reset_state(void) {
    if (socd_registered_kc != KC_NO) {
        unregister_code(socd_registered_kc);
    }
    for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
        socd_state[i]     = SOCD_FREE;
        socd_active_kc[i] = KC_NO;
    }
    socd_registered_kc = KC_NO;
}

// record a directional press: activate this direction, stale all other held directions
static void socd_apply_press(uint8_t dir, uint16_t keycode) {
    socd_state[dir]     = SOCD_ACTIVE;
    socd_active_kc[dir] = keycode;
    for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
        if (i != dir && socd_state[i] != SOCD_FREE) {
            socd_state[i] = SOCD_STALE;
        }
    }
}

// record a directional release
static void socd_apply_release(uint8_t dir) {
    socd_state[dir]     = SOCD_FREE;
    socd_active_kc[dir] = KC_NO;
}

// find the active direction (if any) and sync to host
static void socd_resolve_and_sync(void) {
    uint16_t new_kc = KC_NO;
    for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
        if (socd_state[i] == SOCD_ACTIVE) {
            new_kc = socd_active_kc[i];
            break;
        }
    }

    if (new_kc != socd_registered_kc) {
        if (socd_registered_kc != KC_NO) {
            unregister_code(socd_registered_kc);
        }
        if (new_kc != KC_NO) {
            register_code(new_kc);
        }
        socd_registered_kc = new_kc;
    }
}

// ---------------------------------------------------------------------------
// public API
// ---------------------------------------------------------------------------

void socd_init(void) {
    socd_enabled    = false;
    socd_input_mode = 0;
    socd_reset_state();
}

bool socd_get_enabled(void) {
    return socd_enabled;
}

void socd_set_enabled(bool enabled) {
    if (socd_enabled && !enabled) {
        socd_reset_state();
    }
    socd_enabled = enabled;
}

void socd_toggle(void) {
    socd_set_enabled(!socd_enabled);
}

void socd_toggle_input_mode(void) {
    socd_reset_state();
    socd_input_mode = (socd_input_mode == 0) ? 1 : 0;
}

uint8_t socd_get_input_mode(void) {
    return socd_input_mode;
}

uint16_t socd_get_dir_kc(socd_dir_t dir) {
    if (dir >= SOCD_DIR_COUNT) return KC_NO;
    return socd_mode_keycodes[socd_input_mode][dir];
}

// ---------------------------------------------------------------------------
// entry point from process_record_user()
// ---------------------------------------------------------------------------

bool socd_process(uint16_t keycode, keyrecord_t *record) {
    if (!socd_enabled) return true;

    int8_t dir = socd_kc_to_dir(keycode);
    if (dir < 0) return true;

    if (record->event.pressed) {
        socd_apply_press((uint8_t)dir, keycode);
    } else {
        // if releasing a direction that is already FREE, the press occurred
        // before SOCD was enabled or during a layout toggle. pass the release
        // through to QMK to prevent unintended behavior.
        if (socd_state[dir] == SOCD_FREE) {
            return true;
        }
        socd_apply_release((uint8_t)dir);
    }

    socd_resolve_and_sync();
    return false;
}
