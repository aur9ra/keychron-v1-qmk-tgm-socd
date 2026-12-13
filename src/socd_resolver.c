// TGM SOCD (Simultaneous Opposing Cardinal Directions) resolver
//
// QMK-independent state machine for the two axis modes:
//
// 4-WAY (default): every direction press stales ALL other held directions
// permanently. releasing the active direction never resumes stale ones.
// matches a physical 4-way stick gate.
//
// 2-WAY: direction presses on the SAME axis (L<->R, U<->D) behave like 4-way
// (permanent stale), but cross-axis presses only suppress the other axis
// temporarily. when the active direction is released, the suppressed
// cross-axis direction resumes. this allows a player to move a piece
// laterally, lock, and not have to re-press the direction of lateral movement
// after lock input release.
//
// each cardinal direction is in one of four states:
//
// SOCD_FREE
//    not held
//
// SOCD_ACTIVE
//    held and not stale (at most one direction is active)
//
// SOCD_STALE
//    held but overridden by same-axis rival; permanently dead
//    until fully released and re-pressed
//
// SOCD_SUPPRESSED
//   held but overridden by cross-axis active; resumes when
//   the cross-axis direction is released (2-way mode only)

#include "socd_resolver.h"

typedef enum {
  SOCD_FREE,      // not held
  SOCD_ACTIVE,    // held, not stale
  SOCD_STALE,     // held, overridden by same-axis rival; permanently dead
  SOCD_SUPPRESSED // held, overridden by cross-axis rival; resumes on release
                  // (2-way only)
} socd_dir_state_t;

static bool socd_axis_mode = false; // false = 4-way, true = 2-way

// at most one entry can be SOCD_ACTIVE at any time
static socd_dir_state_t socd_state[SOCD_DIR_COUNT];

// axis group for each direction: 0 = vertical (UP/DOWN), 1 = horizontal
// (LEFT/RIGHT) used in 2-way mode to classify same-axis vs cross-axis rivals.
// order-independent: keyed by socd_dir_t enum value, not by index
static const uint8_t socd_dir_axis[SOCD_DIR_COUNT] = {
    [SOCD_DIR_UP] = 0,
    [SOCD_DIR_DOWN] = 0,
    [SOCD_DIR_LEFT] = 1,
    [SOCD_DIR_RIGHT] = 1,
};

// record a directional press: activate this direction, override other held
// directions. in 4-way mode (default): all other held directions become STALE
// (permanent). in 2-way mode: same-axis rivals become STALE, cross-axis become
// SUPPRESSED (temporary).
static void socd_apply_press(uint8_t dir) {
  socd_state[dir] = SOCD_ACTIVE;
  for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
    if (i == dir || socd_state[i] == SOCD_FREE)
      continue;
    // classify same-axis vs cross-axis using the explicit lookup table
    if (socd_axis_mode && socd_dir_axis[dir] != socd_dir_axis[i]) {
      socd_state[i] = SOCD_SUPPRESSED;
    } else {
      socd_state[i] = SOCD_STALE;
    }
  }
}

// record a directional release.
// in 2-way mode: if the released direction was ACTIVE, promote the first
// SUPPRESSED direction to ACTIVE (cross-axis recovery).
static void socd_apply_release(uint8_t dir) {
  bool was_active = (socd_state[dir] == SOCD_ACTIVE);
  socd_state[dir] = SOCD_FREE;

  if (socd_axis_mode && was_active) {
    for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
      if (socd_state[i] == SOCD_SUPPRESSED) {
        socd_state[i] = SOCD_ACTIVE;
        break;
      }
    }
  }
}

void socd_resolver_init(void) {
  socd_axis_mode = false;
  socd_resolver_reset();
}

void socd_resolver_reset(void) {
  for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
    socd_state[i] = SOCD_FREE;
  }
}

void socd_resolver_set_axis_mode(bool two_way) { socd_axis_mode = two_way; }

bool socd_resolver_get_axis_mode(void) { return socd_axis_mode; }

void socd_resolver_press(uint8_t dir) { socd_apply_press(dir); }

bool socd_resolver_release(uint8_t dir) {
  if (socd_state[dir] == SOCD_FREE)
    return false;

  socd_apply_release(dir);
  return true;
}

int socd_resolver_active_dir(void) {
  for (uint8_t i = 0; i < SOCD_DIR_COUNT; i++) {
    if (socd_state[i] == SOCD_ACTIVE) {
      return (int)i;
    }
  }
  return -1;
}
