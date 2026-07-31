#include "led_control.h"   // LED pin map, index/color enums and function prototypes

// Configure every RGB LED channel pin as a digital output.
void init_led_pins() {
    pinMode(MCU_LED1_RED, OUTPUT);   // LED1 red channel -> output
    pinMode(MCU_LED1_GRN, OUTPUT);   // LED1 green channel -> output
    pinMode(MCU_LED1_BLU, OUTPUT);   // LED1 blue channel -> output
    pinMode(MCU_LED2_RED, OUTPUT);   // LED2 red channel -> output
    pinMode(MCU_LED2_GRN, OUTPUT);   // LED2 green channel -> output
    pinMode(MCU_LED2_BLU, OUTPUT);   // LED2 blue channel -> output
}

// Turn every LED channel off (LEDs are active low, so HIGH = OFF).
void turn_off_all_leds() {
    digitalWrite(MCU_LED1_RED, HIGH);   // LED1 red off
    digitalWrite(MCU_LED1_GRN, HIGH);   // LED1 green off
    digitalWrite(MCU_LED1_BLU, HIGH);   // LED1 blue off
    digitalWrite(MCU_LED2_RED, HIGH);   // LED2 red off
    digitalWrite(MCU_LED2_GRN, HIGH);   // LED2 green off
    digitalWrite(MCU_LED2_BLU, HIGH);   // LED2 blue off
}

// Startup animation: blink each channel in turn, then leave LED2 green on.
void startup_led_sequence() {
    // List of all six channel pins to iterate over.
    int colors[] = {MCU_LED1_RED, MCU_LED1_GRN, MCU_LED1_BLU,
                    MCU_LED2_RED, MCU_LED2_GRN, MCU_LED2_BLU};

    // Repeat the whole blink pattern twice.
    for (int cycle = 0; cycle < 2; cycle++) {
        // Walk through each of the six channels.
        for (int i = 0; i < 6; i++) {
            digitalWrite(colors[i], LOW);   // drive pin LOW -> channel ON
            delay(150);                     // keep it on for 150 ms
            digitalWrite(colors[i], HIGH);  // drive pin HIGH -> channel OFF
            delay(100);                     // short gap before the next channel
        }
    }
    digitalWrite(MCU_LED2_GRN, LOW);   // finish with LED2 green left ON
}

// Set one LED color channel on/off. Called remotely by the MPU over the Bridge.
void set_led_state(int led, int color, bool state) {
    int pin = -1;   // resolved GPIO pin; stays -1 if led/color is invalid

    if (led == LED_INDEX_1) {                       // requested LED module 1?
        switch (color) {                            // pick the matching channel pin
            case LED_COLOR_RED:   pin = MCU_LED1_RED; break;   // LED1 red
            case LED_COLOR_GREEN: pin = MCU_LED1_GRN; break;   // LED1 green
            case LED_COLOR_BLUE:  pin = MCU_LED1_BLU; break;   // LED1 blue
        }
    } else if (led == LED_INDEX_2) {                // requested LED module 2?
        switch (color) {                            // pick the matching channel pin
            case LED_COLOR_RED:   pin = MCU_LED2_RED; break;   // LED2 red
            case LED_COLOR_GREEN: pin = MCU_LED2_GRN; break;   // LED2 green
            case LED_COLOR_BLUE:  pin = MCU_LED2_BLU; break;   // LED2 blue
        }
    }

    // Guard: unknown LED index or color leaves pin unset -> do nothing.
    if (pin < 0) {
        return;   // ignore invalid led/color combinations
    }

    digitalWrite(pin, state ? LOW : HIGH);  // active low: state=true -> LOW (ON)
}

