// tgm_socd keymap — local configuration overrides
//
// Overrides for the Keychron V1 ANSI Encoder to enable:
//   - SOCD toggle keycode (used on Fn layers to switch SOCD on/off)
//   - SOCD input mode toggle keycode (Fn + Space to switch between input layouts)

#pragma once

// Custom keycode placed on Fn layers (position [5,12] in the keymap).
// Fn + RightCtrl toggles 4-way SOCD cleaning on/off.
#define SOCD_TOGGLE_KEYCODE QK_KB_4

// Custom keycode placed on Fn layers (position [5,3] in the keymap).
// Fn + Space toggles between SOCD input modes:
//   mode 0: KC_UP/KC_DOWN/KC_LEFT/KC_RIGHT  (arrow keys)
//   mode 1: KC_SPC/KC_DOWN/KC_LEFT/KC_RIGHT (space for up)
#define SOCD_INPUT_MODE_TOGGLE_KEYCODE QK_KB_5
