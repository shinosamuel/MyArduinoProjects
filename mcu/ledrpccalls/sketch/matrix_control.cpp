#include "matrix_control.h"
#include <Arduino_LED_Matrix.h>
#include <string.h>

// Driver instance for the on-board 8x13 LED matrix.
static ArduinoLEDMatrix matrix;

// Frame buffer: one grayscale value (0..7) per LED, stored row-major so that
// pixel (row, col) lives at index (row * MATRIX_COLS + col).
static uint8_t frame[MATRIX_PIXELS];

// --- Pattern bitmaps (1 = lit, 0 = off), laid out as [row][col] --------------

// Happy face centered on the 13-wide matrix.
static const uint8_t SMILEY[MATRIX_ROWS][MATRIX_COLS] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,1,1,0,0,0,1,1,0,0,0},
    {0,0,0,1,1,0,0,0,1,1,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,1,0,0,0,0,0,0,0,1,0,0},
    {0,0,0,1,0,0,0,0,0,1,0,0,0},
    {0,0,0,0,1,0,0,0,1,0,0,0,0},
    {0,0,0,0,0,1,1,1,0,0,0,0,0},
};

void init_matrix() {
    matrix.begin();     // start the LED matrix driver (call once before drawing)
    matrix_clear();     // ensure the matrix starts blank
}

void matrix_clear() {
    memset(frame, 0, sizeof(frame));   // set every pixel in the buffer to 0 (off)
    matrix.draw(frame);                // push the cleared buffer to the hardware
}

// Copy a 1-bit pattern into the frame buffer at brightness 'level' and display it.
void matrix_draw_bitmap(const uint8_t bitmap[MATRIX_ROWS][MATRIX_COLS], uint8_t level) {
    if (level > MATRIX_MAX_LEVEL) {    // clamp brightness to the 3-bit range (0..7)
        level = MATRIX_MAX_LEVEL;
    }
    for (int r = 0; r < MATRIX_ROWS; r++) {          // iterate over each row
        for (int c = 0; c < MATRIX_COLS; c++) {      // iterate over each column
            // Lit pixels (bitmap==1) get 'level'; unlit pixels get 0.
            frame[r * MATRIX_COLS + c] = bitmap[r][c] ? level : 0;
        }
    }
    matrix.draw(frame);                // render the assembled frame
}

// Display the happy-face pattern at full brightness.
void matrix_show_smiley() {
    matrix_draw_bitmap(SMILEY, MATRIX_MAX_LEVEL);
}

// Light only the outer edge of the matrix (a hollow rectangle border).
void matrix_show_border() {
    for (int r = 0; r < MATRIX_ROWS; r++) {          // for every row
        for (int c = 0; c < MATRIX_COLS; c++) {      // for every column
            // A pixel is on the edge if it sits on the first/last row or column.
            bool edge = (r == 0) || (r == MATRIX_ROWS - 1) ||
                        (c == 0) || (c == MATRIX_COLS - 1);
            frame[r * MATRIX_COLS + c] = edge ? MATRIX_MAX_LEVEL : 0;  // edge on, inside off
        }
    }
    matrix.draw(frame);                // render the border
}

// Display an alternating on/off checkerboard pattern.
void matrix_show_checkerboard() {
    for (int r = 0; r < MATRIX_ROWS; r++) {          // for every row
        for (int c = 0; c < MATRIX_COLS; c++) {      // for every column
            // (r + c) odd -> lit, even -> off, producing the checker pattern.
            frame[r * MATRIX_COLS + c] = ((r + c) & 1) ? MATRIX_MAX_LEVEL : 0;
        }
    }
    matrix.draw(frame);                // render the checkerboard
}
