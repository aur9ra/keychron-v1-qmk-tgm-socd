// TGM 4-Way SOCD (Simultaneous Opposing Cardinal Directions) Resolver
//
// each cardinal direction is in one of three states:
// FREE (not held), ACTIVE (held, not stale), or STALE (held, overridden).
// at most one direction is ACTIVE at any time. pressing a direction
// marks all other held directions STALE, they cannot fire until the
// player fully releases and re-presses, matching a physical 4-way stick
//
// two input modes define which keycodes map to each direction.
// toggle between modes at runtime with socd_toggle_input_mode().
//
// Integration:
//   - socd_init()              from keyboard_post_init_user()
//   - socd_process(kc, r)      from process_record_user()
//   - socd_toggle()            bound to a key or layer combo
//   - socd_toggle_input_mode() bound to a key or layer combo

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
uint16_t socd_get_dir_kc(socd_dir_t dir);
bool     socd_process(uint16_t keycode, keyrecord_t *record);
