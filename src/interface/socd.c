// QMK adapter for the QMK-free SOCD resolver.
//
// maps input keycodes to logical directions, gates events on the enabled flag,
// translates the resolved direction to a host output keycode, and owns the
// register/unregister calls. the state machine lives in socd_resolver.c.
//
// two input modes are defined at compile time in socd_keybinds.h: one table
// maps input keycodes to directions, another maps directions to host output.
// toggle between modes at runtime via socd_toggle_input_mode().

#include "socd.h"
#include "socd_keybinds.h"
#include "socd_resolver.h"

static bool socd_enabled = false;

// which keycode the host currently sees as pressed (KC_NO = neutral)
static uint16_t socd_registered_kc = KC_NO;

// active mode index (0 or 1)
static uint8_t socd_input_mode = 0;

// ---------------------------------------------------------------------------
// keycode mapping
//
// keycode reference: https://docs.qmk.fm/keycodes
//                    https://yanfali.github.io/keycodes/
// ---------------------------------------------------------------------------

static int8_t socd_kc_to_dir(uint16_t keycode) {
    const uint16_t *inputs = socd_input_keycodes[socd_input_mode];
    for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
        if (keycode == inputs[i]) return (int8_t)i;
    }
    return -1;
}

// ---------------------------------------------------------------------------
// host output
// ---------------------------------------------------------------------------

// release any registered output without touching resolver state
static void socd_release_registered(void) {
    if (socd_registered_kc != KC_NO) {
        unregister_code(socd_registered_kc);
    }
    socd_registered_kc = KC_NO;
}

// clear resolver state and release any registered output
static void socd_reset_state(void) {
    socd_release_registered();
    socd_resolver_reset();
}

// find the active direction (if any) and sync to host.
// the active direction selects its host keycode from the output table, so
// input matching and emitted output stay independent. the table is always
// authoritative; no per-direction keycode tracking is needed.
static void socd_resolve_and_sync(void) {
    int active = socd_resolver_active_dir();
    uint16_t new_kc = (active < 0) ? KC_NO : socd_output_keycodes[socd_input_mode][active];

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
    socd_release_registered();
    socd_resolver_init();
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
    return socd_resolver_get_axis_mode();
}

void socd_set_axis_mode(bool axis_mode) {
    // avoid unnecessary reset state
    if (socd_resolver_get_axis_mode() != axis_mode) {
        socd_reset_state();
    }
    socd_resolver_set_axis_mode(axis_mode);
}

void socd_toggle_axis_mode(void) {
    socd_set_axis_mode(!socd_resolver_get_axis_mode());
}

// ---------------------------------------------------------------------------
// entry point from process_record_user()
// ---------------------------------------------------------------------------

bool socd_process(uint16_t keycode, keyrecord_t *record) {
    if (!socd_enabled) return true;

    int8_t dir = socd_kc_to_dir(keycode);
    if (dir < 0) return true;

    if (record->event.pressed) {
        socd_resolver_press((uint8_t)dir);
    } else {
        // if releasing a direction that is already FREE, the press occurred
        // before SOCD was enabled or during a layout toggle. pass the release
        // through to QMK to prevent unintended behavior.
        if (!socd_resolver_release((uint8_t)dir)) {
            return true;
        }
    }

    socd_resolve_and_sync();
    return false;
}
