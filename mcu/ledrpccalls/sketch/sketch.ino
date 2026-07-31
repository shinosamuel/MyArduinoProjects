#include "led_control.h"
#include "bridge_rpc.h"
#include "matrix_control.h"

/**
 * @brief Arduino setup function
 * @details Initializes serial communication, LED pins, and Bridge RPC interface.
 *          Performs a startup LED sequence on initialization.
 */
void setup() {
    // Initialize serial communication at 115200 baud
    Serial.begin(115200);
    delay(50); // small delay to let serial settle
    Serial.println(F("[setup] Boot start"));

    // Initialize all LED pins
    Serial.println(F("[setup] Initializing LED pins..."));
    init_led_pins();

    // Turn off all LEDs initially
    Serial.println(F("[setup] Turning off all LEDs..."));
    turn_off_all_leds();

    // Perform startup LED sequence
    Serial.println(F("[setup] Running startup LED sequence..."));
    startup_led_sequence();

    // Initialize the LED matrix and cycle through a few demo patterns
    Serial.println(F("[setup] Initializing LED matrix..."));
    init_matrix();

    Serial.println(F("[setup] Matrix demo: border"));
    matrix_show_border();
    delay(700);

    Serial.println(F("[setup] Matrix demo: checkerboard"));
    matrix_show_checkerboard();
    delay(700);

    Serial.println(F("[setup] Matrix demo: smiley"));
    matrix_show_smiley();

    // Initialize Bridge and register RPC handlers
    Serial.println(F("[setup] Initializing Bridge RPC..."));
    init_bridge_communication();

    Serial.println(F("[setup] Setup complete"));
}

/**
 * @brief Arduino loop function
 * @details The main loop is empty because all LED control is handled via RPC calls from the MPU.
 */
void loop() {

}