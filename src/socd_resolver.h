// internal QMK-free SOCD resolver.
//
// accepts logical direction events and exposes the single resolved direction.
// the QMK adapter in socd.c owns keycode mapping, enable/input-mode controls,
// and host register/unregister calls. axis mode lives here because the
// resolver transitions depend on it.
//
// state and transitions are intentionally identical to the original resolver:
// at most one direction is ACTIVE. 4-way makes every other held direction
// STALE. 2-way makes same-axis rivals STALE and cross-axis rivals SUPPRESSED,
// promoting a SUPPRESSED direction when the ACTIVE direction is released.

#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum socd_dir {
    SOCD_DIR_UP,
    SOCD_DIR_DOWN,
    SOCD_DIR_LEFT,
    SOCD_DIR_RIGHT
} socd_dir_t;

// direction count, kept out of socd_dir_t so the enum holds only the four
// cardinal values
enum { SOCD_DIR_COUNT = 4 };

// clear all direction state and reset the axis mode to 4-way
void socd_resolver_init(void);

// clear all direction state without changing the axis mode
void socd_resolver_reset(void);

// set the transition policy (false = 4-way, true = 2-way).
// held state is left untouched; the caller resets around mode changes.
void socd_resolver_set_axis_mode(bool two_way);
bool socd_resolver_get_axis_mode(void);

// record a logical direction press
void socd_resolver_press(uint8_t dir);

// record a logical direction release.
// returns false when the direction was already FREE, so the caller can pass
// the unmatched release through to QMK.
bool socd_resolver_release(uint8_t dir);

// resolved direction, or -1 when no direction is active
int socd_resolver_active_dir(void);
