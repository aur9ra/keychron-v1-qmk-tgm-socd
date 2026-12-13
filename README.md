# keychron-v1-qmk-tgm-socd

QMK firmware implementing hardware-level 4-way SOCD (Simultaneous Opposing Cardinal Directions) resolution. Designed for arcade games requiring a 4-way stick, specifically the Tetris: The Grand Master series, but this will work for any game where diagonal keyboard input causes incorrect behavior.

## Context (why does this exist)

On a keyboard, pressing opposing or diagonal keys simultaneously is trivial, but impossible on a physical joystick. In arcade games, diagonal inputs can cause unintended, game-breaking behavior. This firmware resolves opposing/diagonal inputs via a flexible SOCD state machine.

### 1. 4-way Mode (Default)

Emulates a strict physical 4-way joystick gate. At most one direction is active. Any new directional press makes all other held directions permanently `STALE`. They will not re-fire on release; the player must fully release and re-press them.

- **Example**: Hold Left, press Down → Down is `ACTIVE`, Left becomes `STALE`.
- **Example**: Release Down → Left is still held but `STALE`, returning inputs to neutral. You must lift and re-press Left to reactivate it.

### 2. 2-way Mode

Allows cross-axis (diagonal) inputs while preventing opposing (same-axis) conflicts.

- **Same-Axis (L/R, U/D)**: Conflicting presses permanently stale each other (requires release and re-press).
- **Cross-Axis (L/D, R/U, etc.)**: The cross-axis press temporarily suppresses the existing hold (`SUPPRESSED`). When the active key is released, the suppressed direction automatically recovers and becomes `ACTIVE` again.
- **Example**: Hold Left, press Down → Down is `ACTIVE`, Left becomes `SUPPRESSED`.
- **Example**: Release Down → Left automatically recovers and becomes `ACTIVE` again.

## Usage & Default Keybindings (Keychron V1)

When using the provided Keychron V1 keymap (`keyboards/keychron-v1`), the SOCD resolver is controlled via the following keyboard shortcuts:

| Action                 | Shortcut          | Description                                                                                                                                                            |
| ---------------------- | ----------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Toggle SOCD On/Off** | `Fn + RightCtrl`  | Enable or disable SOCD filtering.                                                                                                                                      |
| **Toggle Input Mode**  | `Fn + Space`      | Switch layout mode between Mode 0 and Mode 1.                                                                                                                          |
| **Toggle Axis Mode**   | `Fn + Down Arrow` | Switch SOCD behavior between 4-way (emulate strict physical gate, recommended for TGM1-3) and 2-way (allow cross-axis/diagonals, recommended for modern Tetris games). |

## Setup Guide

You are about to flash custom firmware to your keyboard. Before starting,
consult your manufacturer's guides/documentation, and back up any
VIA keymaps or custom settings you don't want to lose.

This project uses two directories on your machine:

- **This repository**: the SOCD keymap files and `mv.sh`
- **Your QMK checkout**: the full firmware build system (~2 GB), created by `qmk setup`
  (see details on creating the QMK checkout below)

`mv.sh` copies files from this repository into your QMK checkout and
prints the commands to build and flash.

### 1. Prerequisites & Verification

Install qmk on a Debian-based distribution:

```bash
sudo apt install qmk
```

Check whether your keyboard has QMK support:

```bash
qmk list-keyboards | grep -i <brand>
# Or browse: https://github.com/qmk/qmk_firmware/tree/master/keyboards
```

If your keyboard is in mainline QMK, use `qmk/qmk_firmware` in step 2.
If your keyboard has QMK support through a vendor fork (Keychron,
Massdrop, etc.), use that fork in step 2.

If your keyboard has no QMK support, this SOCD module cannot help.

### 2. Set Up QMK

Create a project directory somewhere you're comfortable allocating
around 2 Gb.

```bash
# Keychron users: use Keychron's fork
qmk setup -H <path-to-your-qmk-checkout> Keychron/qmk_firmware -y

# Users of keyboards made by other manufacturers:
# set up your manufacturer's fork of QMK, and read their documentation

# Many keyboards: use mainline QMK
qmk setup -H <path-to-your-qmk-checkout> qmk/qmk_firmware -y
```

Find your keyboard's path in the tree:

```bash
# From your QMK checkout:
find keyboards -name info.json | grep -i <brand>
```

The build target is `<keyboard_path_with_slashes>:<your-keymap>`, e.g.
`keychron/v1/ansi_encoder:tgm_socd`.

### 3. Create New Keymap

From the root of your QMK firmware directory, copy your keyboard's
default keymap as a starting point:

```bash
cp -r keyboards/<your-keyboard>/keymaps/default \
      keyboards/<your-keyboard>/keymaps/<your-keymap>
```

This creates a new keymap directory alongside `keymaps/default/` with
the stock layout, which you'll customize in the following steps.

### 4. Link SOCD Functionality

Copy `socd.h`, `socd.c`, and `socd_keybinds.h` from `src/interface/`, and `socd_resolver.h` and `socd_resolver.c` from `src/` in this repository into your keymap directory in the QMK checkout (the installed keymap is flat; both source directories collapse into it). `socd_keybinds.h` contains the compile-time input and output keycode tables. `socd_resolver.c` contains the QMK-free direction state machine, and `socd.c` is the small QMK adapter that maps keycodes, handles pass-through, and calls `register_code` / `unregister_code`. The core logic requires no per-keyboard changes. You will configure your keybinds in the next step.

Add to your keymap's `rules.mk`:

```mk
SRC += socd_resolver.c
SRC += socd.c
```

Add to your keymap's `keymap.c`:

```c
#include "socd.h"
```

### 5. Configure Keybinds

The SOCD resolver recognizes keys by their HID keycode, not physical matrix position. The input and output tables are defined in `socd_keybinds.h` in your keymap directory. Table columns are ordered `UP`, `DOWN`, `LEFT`, `RIGHT`, matching `socd_dir_t`; rows correspond to the input mode selected by the runtime mode toggle.

```c
static const uint16_t socd_input_keycodes[2][SOCD_DIR_COUNT] = {
    { KC_UP,  KC_DOWN, KC_LEFT, KC_RIGHT },  // mode 0: all arrows
    { KC_SPC, KC_DOWN, KC_LEFT, KC_RIGHT },  // mode 1: space = UP
};

static const uint16_t socd_output_keycodes[2][SOCD_DIR_COUNT] = {
    { KC_I, KC_K, KC_J, KC_L },  // mode 0: UP, DOWN, LEFT, RIGHT
    { KC_I, KC_K, KC_J, KC_L },  // mode 1: same output mapping
};
```

Mode 0 matches all four arrow keys as directional input. Mode 1 matches `KC_SPC` as UP and the arrow keys as DOWN, LEFT, and RIGHT. `Fn + Space` selects the input-table row; the output rows are currently identical in both modes and emit the standard IJKL cross: UP=`KC_I`, DOWN=`KC_K`, LEFT=`KC_J`, RIGHT=`KC_L`.

Because synthetic output shares the keyboard's HID report with physical keys, while SOCD is active avoid holding or typing the key that matches the active output. Toggle SOCD off for normal typing.

To change the input or output keybinds, edit the corresponding table in `socd_keybinds.h`. The default mode toggle is mapped to `Fn + Space`; to change this binding, see Step 6.

Keycode reference: https://docs.qmk.fm/keycodes, UI version at
https://yanfali.github.io/keycodes/

### 6. Integration Points

In your keymap's `config.h`, define the custom toggle keycodes:

```c
#pragma once
// Fn + RightCtrl toggles SOCD cleaning on/off
#define SOCD_TOGGLE_KEYCODE QK_KB_4

// Fn + Space selects the input row in socd_keybinds.h (mode 0 vs mode 1).
// Host output is mapped separately by socd_output_keycodes in that header.
#define SOCD_INPUT_MODE_TOGGLE_KEYCODE QK_KB_5

// Fn + Down toggles between 4-way and 2-way axis modes
#define SOCD_AXIS_MODE_KEYCODE QK_KB_6
```

Two hooks in `keymap.c` connect the SOCD functionality:

```c
void keyboard_post_init_user(void) {
    socd_init();
}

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
```

I recommend placing these keycodes on a secondary layer (like an Fn or MO(1) layer) rather than your base layer, as accidental triggers can disrupt gameplay input or normally intended input.

### 7. (Optional) LED Indicators

If your keyboard supports `RGB_MATRIX`, you can copy `socd_rgb_indicators.h` and `socd_rgb_indicators.c` into your keymap directory to visually indicate the active SOCD state. The default behavior is:

- **Spacebar** lit: Input mode 1 active.
- **Down Arrow** lit: Input mode 0 active.
- **Fn** lit: 2-way mode active.
- **RightCtrl** lit: 4-way mode active.
- **No keys** lit: SOCD disabled.

To integrate this:

1. Add `socd_rgb_indicators.c` to your `rules.mk`:
   ```mk
   SRC += socd_rgb_indicators.c
   ```
2. Note that the LED indices are keyboard-specific and hardcoded in `socd_rgb_indicators.c`. To adapt them to your keyboard, find your keyboard's LED map in its `info.json` or source files in the [QMK Keyboards Directory](https://github.com/qmk/qmk_firmware/tree/master/keyboards).

### 8. Build & Flash

`./mv.sh` prints the exact commands to run after copying files.

> **Note:** mv.sh requires .env configuration. See the Quick Start section below for setup instructions.

Or run directly from your QMK checkout:

```bash
# Compile only (produce .bin):
qmk compile -kb <your-keyboard> -km tgm_socd

# Flash (compiles and flashes in one step):
sudo qmk flash -kb <your-keyboard> -km tgm_socd
```

The flash tool polls for DFU mode. Enter it on the keyboard while it waits.
The method varies by board, check your keyboard's flashing guide.

### Quick Start

If you've set up your QMK checkout and customized the source files for
your keyboard, `./mv.sh` copies them into your QMK checkout and
prints the commands to build and flash:

1. Copy `.env.example` to `.env`
2. Set `QMK_DIR` to your QMK checkout path and `KEYBOARD_PATH` to your keyboard
3. Run `./mv.sh` from this repository's directory

## Relevant File Structure (for a Keychron V1)

```
keyboards/keychron/v1/ansi_encoder/keymaps/tgm_socd/
├── config.h                 — SOCD toggle keycode define
├── keymap.c                 — 4-layer keymap, encoder bindings, SOCD integration
├── rules.mk                 — Feature flags (VIA, extra source files)
├── socd_rgb_indicators.h    — SOCD RGB API
├── socd_rgb_indicators.c    — SOCD RGB Implementation
├── socd_keybinds.h          — input/output keycode tables
├── socd_resolver.h          — QMK-free resolver API
├── socd_resolver.c          — QMK-free resolver state machine
├── socd.h                   — QMK adapter API
└── socd.c                   — QMK adapter, keycode mapping, host output
```

## VIA Integration

`VIA_ENABLE = yes` is set in `rules.mk`. The SOCD module intercepts
directional keys by keycode, not by physical matrix position. Input
interception follows `socd_input_keycodes`, and host emission follows
`socd_output_keycodes`; both tables are in `socd_keybinds.h` (see Step 5).
You can remap the arrow keys (as well as the `SOCD_TOGGLE_KEYCODE`) anywhere
in VIA and the SOCD resolver will continue to follow the remap. While SOCD is
active, avoid holding or typing keys equal to the active synthetic output;
toggle SOCD off for normal typing.

## License

This project is licensed under the GNU General Public License v2.0 (GPL-2.0), matching the QMK firmware license. See the QMK license file for details.
