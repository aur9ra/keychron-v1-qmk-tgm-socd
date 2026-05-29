#include "socd_rgb_indicators.h"
#include "socd.h"
#include "rgb_matrix.h"

#ifdef RGB_MATRIX_ENABLE

// LED indices for the indicator keys on Keychron V1 ANSI Encoder
// hard-coded because this file is keyboard-specific and user-specific
#define SOCD_LED_SPACE    75  // KC_SPC   [5, 6]
#define SOCD_LED_FN       77  // MO(1/3)  [5, 11]
#define SOCD_LED_RCTL     78  // KC_RCTL  [5, 12]
#define SOCD_LED_DOWN     80  // KC_DOWN  [5, 14]

bool rgb_matrix_indicators_user(void) {
    if (!socd_get_enabled()) {
        return true;
    }

    // input mode: spacebar lit white when mode 1 is active
    if (socd_get_input_mode() == 1) {
        rgb_matrix_set_color(SOCD_LED_SPACE, 255, 255, 255);
    } else {
        rgb_matrix_set_color(SOCD_LED_DOWN, 255, 255, 255);
    }

    // n-way mode: Fn lit for 2-way, RightCtrl lit for 4-way
    if (socd_get_axis_mode()) {
        rgb_matrix_set_color(SOCD_LED_FN, 255, 255, 255);
    } else {
        rgb_matrix_set_color(SOCD_LED_RCTL, 255, 255, 255);
    }

    return true;
}

#endif // RGB_MATRIX_ENABLE
