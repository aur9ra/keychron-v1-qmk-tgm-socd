#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

if [ ! -f "$SCRIPT_DIR/.env" ]; then
  echo ".env file not found :("
  echo "copy .env.example to .env and set QMK_DIR to your QMK firmware directory"
  exit 1
fi

source "$SCRIPT_DIR/.env"

if [ -z "${QMK_DIR:-}" ]; then
  echo "Error: QMK_DIR is not set in .env"
  exit 1
fi

KEYBOARD_PATH="${KEYBOARD_PATH:-keychron/v1/ansi_encoder}"
KB_SRC="${KB_SRC:-keyboards/keychron-v1}"
# resolve the pre-rename layout: a .env from before the move still says kc-v1-src
if [ "$KB_SRC" = "kc-v1-src" ] && [ ! -d "$SCRIPT_DIR/$KB_SRC" ]; then
  KB_SRC="keyboards/keychron-v1"
fi
KEYMAP_DIR="$QMK_DIR/keyboards/$KEYBOARD_PATH/keymaps/tgm_socd"
mkdir -p "$KEYMAP_DIR"
cp "$SCRIPT_DIR"/"$KB_SRC"/config.h \
  "$SCRIPT_DIR"/"$KB_SRC"/keymap.c \
  "$SCRIPT_DIR"/"$KB_SRC"/rules.mk \
  "$SCRIPT_DIR"/"$KB_SRC"/socd_rgb_indicators.c \
  "$SCRIPT_DIR"/"$KB_SRC"/socd_rgb_indicators.h \
  "$SCRIPT_DIR"/src/interface/socd.c \
  "$SCRIPT_DIR"/src/interface/socd.h \
  "$SCRIPT_DIR"/src/socd_resolver.c \
  "$SCRIPT_DIR"/src/socd_resolver.h \
  "$SCRIPT_DIR"/src/interface/socd_keybinds.h \
  "$KEYMAP_DIR/"
echo "files successfully copied to $KEYMAP_DIR :)"
echo "run from your QMK checkout to compile/flash:"
echo ""
echo "cd $QMK_DIR"
echo "qmk compile -kb $KEYBOARD_PATH -km tgm_socd"
echo "sudo qmk flash -kb $KEYBOARD_PATH -km tgm_socd"
