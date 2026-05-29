// TGM SOCD (Simultaneous Opposing Cardinal Directions) Resolver
//
// supports two axis modes, toggleable at runtime:
//
// 4-WAY (default): every direction press stales ALL other held directions
// permanently. releasing the active direction never resumes stale ones.
// matches a physical 4-way stick gate.
//
// 2-WAY: direction presses on the SAME axis (L↔R, U↔D) behave like 4-way
// (permanent stale), but cross-axis presses only suppress the other axis
// temporarily. when the active direction is released, the suppressed
// cross-axis direction resumes. this allows "diagonal inputs" common in
// modern Tetris games and TGM clones.
//
// Each cardinal direction is in one of four states:
//
// SOCD_FREE       - not held
// SOCD_ACTIVE     - held and not stale (at most one direction is active)
// SOCD_STALE      - held but overridden by same-axis rival; permanently dead
//                    until fully released and re-pressed
// SOCD_SUPPRESSED - held but overridden by cross-axis active; resumes when
//                    the cross-axis direction is released (2-way mode only)
//
// two input modes are defined at compile time in socd_mode_keycodes[][]
// toggle between them at runtime via socd_toggle_input_mode()

#include "socd.h"
#include "quantum.h"

// ---------------------------------------------------------------------------
// per-direction state
// ---------------------------------------------------------------------------

typedef enum {
    SOCD_FREE,       // not held
    SOCD_ACTIVE,     // held, not stale
    SOCD_STALE,      // held, overridden by same-axis rival; permanently dead
    SOCD_SUPPRESSED  // held, overridden by cross-axis rival; resumes on release (2-way only)
} socd_dir_state_t;

static bool socd_enabled    = false;
static bool socd_axis_mode  = false;  // false = 4-way, true = 2-way

// at most one entry can be SOCD_ACTIVE at any time
static socd_dir_state_t socd_state[SOCD_DIR_COUNT];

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

// axis group for each direction: 0 = vertical (UP/DOWN), 1 = horizontal (LEFT/RIGHT)
// used in 2-way mode to classify same-axis vs cross-axis rivals.
// order-independent: keyed by socd_dir_t enum value, not by index
static const uint8_t socd_dir_axis[SOCD_DIR_COUNT] = {
    [SOCD_DIR_UP]    = 0,
    [SOCD_DIR_DOWN]  = 0,
    [SOCD_DIR_LEFT]  = 1,
    [SOCD_DIR_RIGHT] = 1,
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
        socd_state[i] = SOCD_FREE;
    }
    socd_registered_kc = KC_NO;
}

// record a directional press: activate this direction, override other held directions.
// in 4-way mode (default): all other held directions become STALE (permanent).
// in 2-way mode: same-axis rivals become STALE, cross-axis become SUPPRESSED (temporary).
static void socd_apply_press(uint8_t dir) {
    socd_state[dir] = SOCD_ACTIVE;
    for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
        if (i == dir || socd_state[i] == SOCD_FREE) continue;
        // classify same-axis vs cross-axis using the explicit lookup table
        if (socd_axis_mode && socd_dir_axis[dir] != socd_dir_axis[i]) {
            socd_state[i] = SOCD_SUPPRESSED;
        } else {
            socd_state[i] = SOCD_STALE;
        }
    }
}

// record a directional release.
// in 2-way mode: if the released direction was ACTIVE, promote the first
// SUPPRESSED direction to ACTIVE (cross-axis recovery).
static void socd_apply_release(uint8_t dir) {
    bool was_active = (socd_state[dir] == SOCD_ACTIVE);
    socd_state[dir] = SOCD_FREE;

    if (socd_axis_mode && was_active) {
        for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
            if (socd_state[i] == SOCD_SUPPRESSED) {
                socd_state[i] = SOCD_ACTIVE;
                break;
            }
        }
    }
}

// find the active direction (if any) and sync to host.
// keycode is read from the compile-time mode table: always authoritative,
// no per-direction keycode tracking needed.
static void socd_resolve_and_sync(void) {
    uint16_t new_kc = KC_NO;
    for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
        if (socd_state[i] == SOCD_ACTIVE) {
            new_kc = socd_mode_keycodes[socd_input_mode][i];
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
    socd_axis_mode  = false;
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

bool socd_get_axis_mode(void) {
    return socd_axis_mode;
}

void socd_set_axis_mode(bool axis_mode) {
    // avoid unnecessary reset state
    if (socd_axis_mode != axis_mode) {
        socd_reset_state();
    }
    socd_axis_mode = axis_mode;
}

void socd_toggle_axis_mode(void) {
    socd_set_axis_mode(!socd_axis_mode);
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
        socd_apply_press((uint8_t)dir);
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
