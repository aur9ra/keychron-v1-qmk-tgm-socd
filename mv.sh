#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

if [ ! -f "$SCRIPT_DIR/.env" ]; then
  echo ".env file not found, copy .env.example to .env and set QMK_DIR to your QMK firmware directory"
  exit 1
fi

source "$SCRIPT_DIR/.env"

if [ -z "${QMK_DIR:-}" ]; then
  echo "Error: QMK_DIR is not set in .env"
  exit 1
fi

KEYBOARD_PATH="${KEYBOARD_PATH:-keychron/v1/ansi_encoder}"
KEYMAP_DIR="$QMK_DIR/keyboards/$KEYBOARD_PATH/keymaps/tgm_socd"
mkdir -p "$KEYMAP_DIR"
cp "$SCRIPT_DIR"/config.h "$SCRIPT_DIR"/keymap.c "$SCRIPT_DIR"/rules.mk \
  "$SCRIPT_DIR"/socd.c "$SCRIPT_DIR"/socd.h "$KEYMAP_DIR/"
echo "Files successfully copied to $KEYMAP_DIR."
echo "Run from your QMK checkout to compile/flash:"
echo ""
echo "cd $QMK_DIR"
echo "qmk compile -kb $KEYBOARD_PATH -km tgm_socd"
echo "sudo qmk flash -kb $KEYBOARD_PATH -km tgm_socd"
