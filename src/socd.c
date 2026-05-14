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
// configure tracked keys and aliases in socd_dir_to_kc[] and
// socd_dir_alias[] below

#include "socd.h"
#include "quantum.h"

// ---------------------------------------------------------------------------
// per-direction state
// ---------------------------------------------------------------------------

// TODO: make the state machine better for 2 way vs 4 way T_T

typedef enum {
    SOCD_FREE,    // not held
    SOCD_ACTIVE,  // held, not stale
    SOCD_STALE    // held, overridden, cannot fire until released and re-pressed
} socd_dir_state_t;

static bool socd_enabled = false;
// TODO: static bool two_way_enabled = false;

// at most one entry can be SOCD_ACTIVE at any time
static socd_dir_state_t socd_state[SOCD_DIR_COUNT];

// which keycode the host currently sees as pressed. SOCD_DIR_COUNT = neutral.
static socd_dir_t socd_registered_dir = SOCD_DIR_COUNT;

// ---------------------------------------------------------------------------
// QMK keycodes -> SOCD directions
//
// keycode reference: https://docs.qmk.fm/keycodes
//                    https://yanfali.github.io/keycodes/
// ---------------------------------------------------------------------------

// primary keycodes per direction
// up, down, left, right
static const uint16_t socd_dir_to_kc[SOCD_DIR_COUNT] = {
    KC_UP, KC_DOWN, KC_LEFT, KC_RIGHT
};

// alias keycodes per direction
// for world rule freaks or classic rule freaks take your pick
// TODO: recognize alias inputs rather than simple bool
// to dispatch/undispatch proper inputs
// but it's 2:50 and my girlfriend might do this and more for me :)
// because i haven't written c in years and i'm totally slogging through this
//
// KC_NO means no alias for that direction
static const uint16_t socd_dir_alias[SOCD_DIR_COUNT] = {
    KC_SPC, KC_NO, KC_NO, KC_NO
};

static int8_t socd_kc_to_dir(uint16_t keycode) {
    for (int8_t i = 0; i < SOCD_DIR_COUNT; i++) {
        if (keycode == socd_dir_to_kc[i] || keycode == socd_dir_alias[i]) return i;
    }
    return -1;
}

// ---------------------------------------------------------------------------
// public API
// ---------------------------------------------------------------------------

void socd_init(void) {
    socd_enabled = false;
    for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
        socd_state[i] = SOCD_FREE;
    }
    socd_registered_dir = SOCD_DIR_COUNT;
}

bool socd_get_enabled(void) {
    return socd_enabled;
}

void socd_set_enabled(bool enabled) {
    if (socd_enabled && !enabled) {
        if (socd_registered_dir < SOCD_DIR_COUNT) {
            unregister_code(socd_dir_to_kc[socd_registered_dir]);
        }
    }
    socd_enabled = enabled;
    for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
        socd_state[i] = SOCD_FREE;
    }
    socd_registered_dir = SOCD_DIR_COUNT;
}

void socd_toggle(void) {
    socd_set_enabled(!socd_enabled);
}

// ---------------------------------------------------------------------------
// entry point from process_record_user()
// ---------------------------------------------------------------------------

bool socd_process(uint16_t keycode, keyrecord_t *record) {
    if (!socd_enabled) return true;

    int8_t dir = socd_kc_to_dir(keycode);
    if (dir < 0) return true;

    // mutate state
    if (record->event.pressed) {
        socd_state[dir] = SOCD_ACTIVE;
        for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
            if (i != dir && socd_state[i] != SOCD_FREE) {
                socd_state[i] = SOCD_STALE;
            }
        }
    } else {
        socd_state[dir] = SOCD_FREE;
    }

    // resolve active direction
    socd_dir_t new_active = SOCD_DIR_COUNT;
    for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
        if (socd_state[i] == SOCD_ACTIVE) { new_active = i; break; }
    }

    // sync to host
    if (new_active != socd_registered_dir) {
        if (socd_registered_dir < SOCD_DIR_COUNT) {
            unregister_code(socd_dir_to_kc[socd_registered_dir]);
        }
        if (new_active < SOCD_DIR_COUNT) {
            register_code(socd_dir_to_kc[new_active]);
        }
        socd_registered_dir = new_active;
    }

    return false;
}
