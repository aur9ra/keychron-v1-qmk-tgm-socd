# Enable VIA for GUI remapping (keymap stored in EEPROM).
# SOCD intercepts KC_{UP/DOWN/LEFT/RIGHT/SPC} by keycode regardless of VIA overrides
VIA_ENABLE = yes

# compile the SOCD resolver and its QMK adapter
SRC += socd_resolver.c
SRC += socd.c
SRC += socd_rgb_indicators.c
