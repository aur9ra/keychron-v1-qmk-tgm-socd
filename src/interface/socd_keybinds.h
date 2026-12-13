// compile-time keycode tables for socd input matching and host output.
//
// both tables are indexed [mode][direction], with directions ordered
// UP, DOWN, LEFT, RIGHT (socd_dir_t) and the row selected by the active
// socd_input_mode. input matching and output emission are decoupled so the
// physical input keycode can differ from what the host receives.

#pragma once

#include <stdint.h>
#include "quantum.h"
#include "socd_resolver.h"
#include "socd.h"

// keycodes socd intercepts as directional input, per input mode
static const uint16_t socd_input_keycodes[2][SOCD_DIR_COUNT] = {
    { KC_UP,  KC_DOWN, KC_LEFT, KC_RIGHT },  // mode 0: all arrows
    { KC_SPC, KC_DOWN, KC_LEFT, KC_RIGHT },  // mode 1: space = UP
};

// keycodes emitted to the host for the active direction, per input mode
static const uint16_t socd_output_keycodes[2][SOCD_DIR_COUNT] = {
    { KC_I, KC_K, KC_J, KC_L },  // mode 0: UP, DOWN, LEFT, RIGHT
    { KC_I, KC_K, KC_J, KC_L },  // mode 1: same output mapping
};
