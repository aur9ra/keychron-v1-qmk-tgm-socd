// tgm_socd keymap — local configuration overrides
//
// Overrides for the Keychron V1 ANSI Encoder to enable:
//   - SOCD toggle keycode (used on Fn layers to switch SOCD on/off)

#pragma once

// Custom keycode placed on Fn layers (position [5,12] in the keymap).
// Fn + RightCtrl toggles 4-way SOCD cleaning on/off.
#define SOCD_TOGGLE_KEYCODE QK_KB_4
