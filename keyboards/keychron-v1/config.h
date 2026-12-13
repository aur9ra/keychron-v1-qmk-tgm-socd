// tgm_socd keymap — local configuration overrides
//
// Overrides for the Keychron V1 ANSI Encoder to enable:
//   - SOCD toggle keycode (used on Fn layers to switch SOCD on/off)
//   - SOCD input mode toggle keycode (Fn + Space selects the input row in socd_keybinds.h)
//   - SOCD axis mode toggle keycode (Fn + Down to switch between 4-way and 2-way)

#pragma once

// Custom keycode placed on Fn layers (position [5,12] in the keymap).
// Fn + RightCtrl toggles 4-way SOCD cleaning on/off.
#define SOCD_TOGGLE_KEYCODE QK_KB_4

// Custom keycode placed on Fn layers (position [5,3] in the keymap).
// Fn + Space toggles between SOCD input modes:
//   mode 0: KC_UP/KC_DOWN/KC_LEFT/KC_RIGHT  (arrow keys)
//   mode 1: KC_SPC/KC_DOWN/KC_LEFT/KC_RIGHT (space for up)
// Input/output keycode tables are in socd_keybinds.h; the mode toggle selects
// an input row, while host output is mapped separately there.
#define SOCD_INPUT_MODE_TOGGLE_KEYCODE QK_KB_5

// Custom keycode placed on Fn layers (position [5,8] in the keymap).
// Fn + Down toggles between SOCD axis modes:
//   4-way (default): all opposing inputs permanently stale
//   2-way: cross-axis overrides are temporary, resume on release
#define SOCD_AXIS_MODE_KEYCODE QK_KB_6
