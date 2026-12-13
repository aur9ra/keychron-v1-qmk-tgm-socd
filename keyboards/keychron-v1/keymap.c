// Keychron V1 ANSI Encoder - TGM SOCD Keymap
//
// This keymap is based on the stock Keychron V1 default keymap with:
// SOCD resolver (socd.c) - 4-way and 2-way axis modes, toggleable at runtime
// VIA support (VIA_ENABLE) for GUI remapping
// SOCD toggle via Fn + RightCtrl (on both Mac and Windows FN layers)
// Input mode toggle via Fn + Space
// Axis mode toggle via Fn + Down (4-way ↔ 2-way)
//
// Arrow key positions (standard ANSI bottom-right):
// KC_UP    = row 4, col 14
// KC_LEFT  = row 5, col 13
// KC_DOWN  = row 5, col 14
// KC_RGHT  = row 5, col 15
//
// SOCD intercepts direction input keycodes from socd_input_keycodes in
// socd_keybinds.h, using the row selected by the active input mode:
//   mode 0: KC_UP, KC_DOWN, KC_LEFT, KC_RIGHT
//   mode 1: KC_SPC, KC_DOWN, KC_LEFT, KC_RIGHT
// the mode toggle selects the input row; socd_output_keycodes in the same
// header maps directions to host output (UP=I, DOWN=K, LEFT=J, RIGHT=L).
// untracked keys pass through normally
//
// Layers:
// [0] MAC_BASE  — macOS base layer
// [1] MAC_FN    — macOS function layer (held via MO(1))
// [2] WIN_BASE  — Windows base layer
// [3] WIN_FN    — Windows function layer (held via MO(3))
//
// DIP switch (position 0): toggles between MAC_BASE (layer 0) and WIN_BASE (layer 2).

#include QMK_KEYBOARD_H
#include "socd.h"

enum layers {
    MAC_BASE,
    MAC_FN,
    WIN_BASE,
    WIN_FN
};

#define KC_TASK LGUI(KC_TAB)
#define KC_FLXP LGUI(KC_E)

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

    // ---- macOS Base (layer 0) ----
    // F-row: media controls via RM_* (RGB matrix) since F-keys are macOS system keys.
    [MAC_BASE] = LAYOUT_ansi_82(
        KC_ESC,   KC_BRID,  KC_BRIU,  KC_NO,    KC_NO,    RM_VALD,  RM_VALU,  KC_MPRV,  KC_MPLY,  KC_MNXT,  KC_MUTE,  KC_VOLD,    KC_VOLU,  KC_DEL,             KC_MUTE,
        KC_GRV,   KC_1,     KC_2,     KC_3,     KC_4,     KC_5,     KC_6,     KC_7,     KC_8,     KC_9,     KC_0,     KC_MINS,    KC_EQL,   KC_BSPC,            KC_PGUP,
        KC_TAB,   KC_Q,     KC_W,     KC_E,     KC_R,     KC_T,     KC_Y,     KC_U,     KC_I,     KC_O,     KC_P,     KC_LBRC,    KC_RBRC,  KC_BSLS,            KC_PGDN,
        KC_CAPS,  KC_A,     KC_S,     KC_D,     KC_F,     KC_G,     KC_H,     KC_J,     KC_K,     KC_L,     KC_SCLN,  KC_QUOT,              KC_ENT,             KC_HOME,
        KC_LSFT,            KC_Z,     KC_X,     KC_C,     KC_V,     KC_B,     KC_N,     KC_M,     KC_COMM,  KC_DOT,   KC_SLSH,              KC_RSFT,  KC_UP,
        KC_LCTL,  KC_LALT,  KC_LGUI,                                KC_SPC,                                 KC_RGUI,  MO(MAC_FN), KC_RCTL,  KC_LEFT,  KC_DOWN,  KC_RGHT),

    // ---- macOS Fn (layer 1) ----
    // Fn held: F-keys, full RGB controls, NKRO toggle.
    // SOCD_TOGGLE_KEYCODE at RightCtrl = Fn + RightCtrl toggles SOCD on/off.
    // SOCD_INPUT_MODE_TOGGLE_KEYCODE at Space = Fn + Space selects the input
    // row in socd_keybinds.h; output comes from socd_output_keycodes there.
    // SOCD_AXIS_MODE_KEYCODE at Down = Fn + Down toggles 4-way ↔ 2-way axis mode.
    [MAC_FN] = LAYOUT_ansi_82(
        _______,  KC_F1,    KC_F2,    KC_F3,    KC_F4,    KC_F5,    KC_F6,    KC_F7,    KC_F8,    KC_F9,    KC_F10,   KC_F11,     KC_F12,   _______,            _______,
        _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,    _______,  _______,            _______,
        RM_TOGG,  RM_NEXT,  RM_VALU,  RM_HUEU,  RM_SATU,  RM_SPDU,  _______,  _______,  _______,  _______,  _______,  _______,    _______,  _______,            _______,
        _______,  RM_PREV,  RM_VALD,  RM_HUED,  RM_SATD,  RM_SPDD,  _______,  _______,  _______,  _______,  _______,  _______,              _______,            _______,
        _______,            _______,  _______,  _______,  _______,  _______,  NK_TOGG,  _______,  _______,  _______,  _______,              _______,  _______,
        _______,  _______,  _______,              SOCD_INPUT_MODE_TOGGLE_KEYCODE,              _______,  _______,    SOCD_TOGGLE_KEYCODE,_______,  SOCD_AXIS_MODE_KEYCODE,_______),

    // ---- Windows Base (layer 2) ----
    // F-row: F1-F12 as Win-standard function keys.
    // Super/Alt positions swapped vs Mac for Windows muscle memory.
    [WIN_BASE] = LAYOUT_ansi_82(
        KC_ESC,   KC_F1,    KC_F2,    KC_F3,    KC_F4,    KC_F5,    KC_F6,    KC_F7,    KC_F8,    KC_F9,    KC_F10,   KC_F11,     KC_F12,   KC_DEL,             KC_MUTE,
        KC_GRV,   KC_1,     KC_2,     KC_3,     KC_4,     KC_5,     KC_6,     KC_7,     KC_8,     KC_9,     KC_0,     KC_MINS,    KC_EQL,   KC_BSPC,            KC_PGUP,
        KC_TAB,   KC_Q,     KC_W,     KC_E,     KC_R,     KC_T,     KC_Y,     KC_U,     KC_I,     KC_O,     KC_P,     KC_LBRC,    KC_RBRC,  KC_BSLS,            KC_PGDN,
        KC_CAPS,  KC_A,     KC_S,     KC_D,     KC_F,     KC_G,     KC_H,     KC_J,     KC_K,     KC_L,     KC_SCLN,  KC_QUOT,              KC_ENT,             KC_HOME,
        KC_LSFT,            KC_Z,     KC_X,     KC_C,     KC_V,     KC_B,     KC_N,     KC_M,     KC_COMM,  KC_DOT,   KC_SLSH,              KC_RSFT,  KC_UP,
        KC_LCTL,  KC_LGUI,  KC_LALT,                                KC_SPC,                                 KC_RALT,  MO(WIN_FN), KC_RCTL,  KC_LEFT,  KC_DOWN,  KC_RGHT),

    // ---- Windows Fn (layer 3) ----
    // Fn held: media controls on F-row, full RGB controls, NKRO toggle.
    // SOCD_TOGGLE_KEYCODE at RightCtrl = Fn + RightCtrl toggles SOCD on/off.
    // SOCD_INPUT_MODE_TOGGLE_KEYCODE at Space = Fn + Space selects the input
    // row in socd_keybinds.h; output comes from socd_output_keycodes there.
    // SOCD_AXIS_MODE_KEYCODE at Down = Fn + Down toggles 4-way ↔ 2-way axis mode.
    [WIN_FN] = LAYOUT_ansi_82(
        _______,  KC_BRID,  KC_BRIU,  KC_TASK,  KC_FLXP,  RM_VALD,  RM_VALU,  KC_MPRV,  KC_MPLY,  KC_MNXT,  KC_MUTE,  KC_VOLD,    KC_VOLU,  _______,            _______,
        _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,  _______,    _______,  _______,            _______,
        RM_TOGG,  RM_NEXT,  RM_VALU,  RM_HUEU,  RM_SATU,  RM_SPDU,  _______,  _______,  _______,  _______,  _______,  _______,    _______,  _______,            _______,
        _______,  RM_PREV,  RM_VALD,  RM_HUED,  RM_SATD,  RM_SPDD,  _______,  _______,  _______,  _______,  _______,  _______,              _______,            _______,
        _______,            _______,  _______,  _______,  _______,  _______,  NK_TOGG,  _______,  _______,  _______,  _______,              _______,  _______,
        _______,  _______,  _______,              SOCD_INPUT_MODE_TOGGLE_KEYCODE,              _______,  _______,    SOCD_TOGGLE_KEYCODE,_______,  SOCD_AXIS_MODE_KEYCODE,_______),
};

// ---- encoder (knob) mappings ----
// Layers 0/2 (base): volume control.
// Layers 1/3 (Fn):    RGB brightness.
#if defined(ENCODER_MAP_ENABLE)
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][NUM_DIRECTIONS] = {
    [MAC_BASE] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)},
    [MAC_FN]   = {ENCODER_CCW_CW(RM_VALD, RM_VALU)},
    [WIN_BASE] = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU)},
    [WIN_FN]   = {ENCODER_CCW_CW(RM_VALD, RM_VALU)}
};
#endif

// ---- SOCD startup ----
// initialize SOCD resolver state.
void keyboard_post_init_user(void) {
    socd_init();
}

// ---- key processing ----
// 1. If the key is SOCD_TOGGLE_KEYCODE (on press): toggle SOCD on/off.
// 2. If the key is SOCD_INPUT_MODE_TOGGLE_KEYCODE (on press): toggle input mode.
// 3. If the key is SOCD_AXIS_MODE_KEYCODE (on press): toggle 4-way ↔ 2-way.
// 4. Otherwise: pass through socd_process() which intercepts tracked
//    direction keys when SOCD is enabled.
bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case SOCD_TOGGLE_KEYCODE:
            if (record->event.pressed) {
                socd_toggle();
            }
            return false;
        case SOCD_INPUT_MODE_TOGGLE_KEYCODE:
            if (record->event.pressed) {
                socd_toggle_input_mode();
            }
            return false;
        case SOCD_AXIS_MODE_KEYCODE:
            if (record->event.pressed) {
                socd_toggle_axis_mode();
            }
            return false;
    }

    return socd_process(keycode, record);
}
