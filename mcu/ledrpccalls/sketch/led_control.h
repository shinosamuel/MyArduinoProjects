#ifndef LED_CONTROL_H
#define LED_CONTROL_H

#include <Arduino.h>

/**
 * @brief MCU RGB LED pin assignments (2 RGB LEDs)
 */
typedef enum {
    MCU_LED1_RED = 50,   /* PH5  */
    MCU_LED1_GRN,        /* 51 - PH10 */
    MCU_LED1_BLU,        /* 52 - PH11 */
    MCU_LED2_RED,        /* 53 - PH12 */
    MCU_LED2_GRN,        /* 54 - PH13 */
    MCU_LED2_BLU         /* 55 - PH14 */
} mcu_led_pin_t;

/**
 * @brief LED module index (which of the two RGB LEDs)
 */
typedef enum {
    LED_INDEX_1 = 3,
    LED_INDEX_2 = 4
} led_index_t;

/**
 * @brief LED color channel
 */
typedef enum {
    LED_COLOR_RED = 0,
    LED_COLOR_GREEN = 1,
    LED_COLOR_BLUE = 2
} led_color_t;

/**
 * @brief Initialize all LED pins as outputs
 */
void init_led_pins();

/**
 * @brief Turn off all LEDs (active low -> HIGH)
 */
void turn_off_all_leds();

/**
 * @brief Startup animation blinking all colors
 */
void startup_led_sequence();

/**
 * @brief Set a specific LED color channel on/off via RPC call (active low)
 * @param led   LED module index: 1 (LED_INDEX_1) or 2 (LED_INDEX_2)
 * @param color Color channel: 0 = RED, 1 = GREEN, 2 = BLUE
 * @param state true = ON (LOW), false = OFF (HIGH)
 */
void set_led_state(int led, int color, bool state);

/**
 * @brief Non-blocking heartbeat blink to show the program is alive
 * @details Toggles MCU_LED2_BLU every HEARTBEAT_INTERVAL_MS using millis()
 *          so it never blocks Bridge RPC handling. Call this from loop().
 */
void heartbeat_led();

#endif // LED_CONTROL_H
