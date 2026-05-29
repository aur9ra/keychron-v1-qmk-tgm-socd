// TGM SOCD (Simultaneous Opposing Cardinal Directions) Resolver
//
// Supports two axis modes (toggleable at runtime):
//   4-WAY (default): all opposing directions permanently stale
//   2-WAY: cross-axis overrides are temporary, those directions resume
//
// each cardinal direction is in one of four states:
// FREE (not held), ACTIVE (held, not stale), STALE (held, overridden by
// same-axis rival; dead), or SUPPRESSED (held, overridden by cross-axis
// rival; resumes when cross-axis direction is released in 2-way mode).
// at most one direction is ACTIVE at any time.
//
// two input modes define which keycodes map to each direction.
// toggle between modes at runtime with socd_toggle_input_mode().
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

typedef enum socd_dir {
    SOCD_DIR_UP,
    SOCD_DIR_DOWN,
    SOCD_DIR_LEFT,
    SOCD_DIR_RIGHT,
    SOCD_DIR_COUNT
} socd_dir_t;

void     socd_init(void);
bool     socd_get_enabled(void);
void     socd_set_enabled(bool enabled);
void     socd_toggle(void);
void     socd_toggle_input_mode(void);
uint8_t  socd_get_input_mode(void);
bool     socd_get_axis_mode(void);
void     socd_set_axis_mode(bool axis_mode);
void     socd_toggle_axis_mode(void);
uint16_t socd_get_dir_kc(socd_dir_t dir);
bool     socd_process(uint16_t keycode, keyrecord_t *record);
