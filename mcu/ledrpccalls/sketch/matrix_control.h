#ifndef MATRIX_CONTROL_H
#define MATRIX_CONTROL_H

#include <Arduino.h>

/**
 * @brief On-board LED matrix geometry (UNO Q: 8 rows x 13 columns = 104 LEDs).
 *        Each LED supports 3-bit grayscale (brightness 0..7).
 */
#define MATRIX_ROWS   8
#define MATRIX_COLS   13
#define MATRIX_PIXELS (MATRIX_ROWS * MATRIX_COLS)
#define MATRIX_MAX_LEVEL 7

/**
 * @brief Initialize the LED matrix and clear it.
 */
void init_matrix();

/**
 * @brief Turn every LED off.
 */
void matrix_clear();

/**
 * @brief Draw a 1-bit pattern onto the matrix at a given brightness.
 * @param bitmap 8x13 array of 0/1 values (1 = lit).
 * @param level  Brightness for lit pixels (0..7).
 */
void matrix_draw_bitmap(const uint8_t bitmap[MATRIX_ROWS][MATRIX_COLS], uint8_t level);

/**
 * @brief Show a happy-face pattern.
 */
void matrix_show_smiley();

/**
 * @brief Show a full outline/border frame.
 */
void matrix_show_border();

/**
 * @brief Show a checkerboard pattern.
 */
void matrix_show_checkerboard();

#endif // MATRIX_CONTROL_H
