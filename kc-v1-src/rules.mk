# Enable VIA for GUI remapping (keymap stored in EEPROM).
# SOCD intercepts KC_{UP/DOWN/LEFT/RIGHT/SPC} by keycode regardless of VIA overrides
VIA_ENABLE = yes

# compile the 4-way SOCD module
SRC += socd.c
SRC += socd_rgb_indicators.c
