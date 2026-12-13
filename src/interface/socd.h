// QMK adapter for the TGM SOCD resolver.
//
// Supports two axis modes (toggleable at runtime):
//   4-WAY (default): all opposing directions permanently stale
//   2-WAY: cross-axis overrides are temporary, those directions resume
//
// two input modes define which keycodes map to each direction.
// toggle between modes at runtime with socd_toggle_input_mode().
// the resolver state machine lives in socd_resolver.h / socd_resolver.c.
//
// Integration:
//   - socd_init()              from keyboard_post_init_user()
//   - socd_process(kc, r)      from process_record_user()
//   - socd_toggle()            bound to a key or layer combo
//   - socd_toggle_input_mode() bound to a key or layer combo
//   - socd_toggle_axis_mode()  bound to a key or layer combo

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "action.h"

void     socd_init(void);
bool     socd_get_enabled(void);
void     socd_set_enabled(bool enabled);
void     socd_toggle(void);
void     socd_toggle_input_mode(void);
uint8_t  socd_get_input_mode(void);
bool     socd_get_axis_mode(void);
void     socd_set_axis_mode(bool axis_mode);
void     socd_toggle_axis_mode(void);
bool     socd_process(uint16_t keycode, keyrecord_t *record);
