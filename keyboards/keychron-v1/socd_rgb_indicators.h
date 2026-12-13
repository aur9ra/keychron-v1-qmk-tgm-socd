#pragma once

// SOCD LED indicators for the Keychron V1.
//
// defines rgb_matrix_indicators_user() to light specific keys
// showing SOCD state without requiring guesswork:
//   - spacebar lit  = input mode 1
//   - Down Arrow lit = input mode 0
//   - Fn lit        = 2-way mode
//   - RightCtrl lit = 4-way mode
//   - none lit      = SOCD disabled
//
// RGB_MATRIX_ENABLE guard is handled inside the .c file.
