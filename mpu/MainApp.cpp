#include "led_controller.hpp"
#include "gpio_controller.hpp"
#include <iostream>
#include <thread>
#include <chrono>
#include <atomic>

/**
 * @brief Startup LED sequence: cycle LED3 through RED -> GREEN -> BLUE.
 * @param leds       Connected LED controller.
 * @param iterations Number of color cycles to run.
 */
void startupSequence(LedController& leds, int iterations) {
    const LedColor colors[] = {LedColor::RED, LedColor::GREEN, LedColor::BLUE};

    for (int i = 0; i < iterations; i++) {
        LedColor color = colors[i % 3];   // cycle RED -> GREEN -> BLUE

        // Turn the selected LED/color ON
        if (leds.setMCUState(LedIndex::LED3, color, true))
        std::this_thread::sleep_for(std::chrono::milliseconds(400));

        // Turn it back OFF
        if (leds.setMCUState(LedIndex::LED3, color, false)) 
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    std::cout << "Pinged STM32..." << std::endl;
}

/**
 * @brief Blink the two Linux-core user LEDs (LED1 and LED2) alternately.
 * @param leds       Connected LED controller.
 * @param iterations Number of blink cycles to run.
 * @details These LEDs are driven directly by the Linux core through sysfs, so
 *          they do not depend on the Router Bridge / MCU connection.
 */
void blinkLinuxLeds(LedController& leds, int iterations) {
    for (int i = 0; i < iterations; i++) {
        // LED1 ON, LED2 OFF
        leds.setLinuxState(LedIndex::LED1, true);
        leds.setLinuxState(LedIndex::LED2, false);
        std::this_thread::sleep_for(std::chrono::milliseconds(300));

        // LED1 OFF, LED2 ON
        leds.setLinuxState(LedIndex::LED1, false);
        leds.setLinuxState(LedIndex::LED2, true);
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }

    // Leave both LEDs OFF.
    leds.setLinuxState(LedIndex::LED1, true);
    leds.setLinuxState(LedIndex::LED2, false);
}

/**
 * @brief Toggle the color of the Linux-core user RGB LED.
 * @param leds       Connected LED controller.
 * @param iterations Number of color steps to run.
 * @details LED1 (green) and LED2 (red) share the single user RGB LED together
 *          with the blue channel. This walks that LED through a color wheel,
 *          toggling the combined output on each step:
 *          RED -> GREEN -> BLUE -> YELLOW -> CYAN -> MAGENTA -> WHITE.
 */
void toggleLinuxColors(LedController& leds, int iterations) {
    // Color wheel as {red, green, blue} channel states.
    struct Rgb { bool r, g, b; const char* name; };
    const Rgb wheel[] = {
        {true,  false, false, "RED"},
        {false, true,  false, "GREEN"},
        {false, false, true,  "BLUE"},
        {true,  true,  false, "YELLOW"},
        {false, true,  true,  "CYAN"},
        {true,  false, true,  "MAGENTA"},
        {true,  true,  true,  "WHITE"},
    };
    const int steps = sizeof(wheel) / sizeof(wheel[0]);

    for (int i = 0; i < iterations; i++) {
        const Rgb& c = wheel[i % steps];
        leds.setLinuxRGB(LedIndex::LED1, c.r, c.g, c.b);
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
    }

    // Leave the default LED state.
    leds.setLinuxRGB(LedIndex::LED1, true, false, false);
}

/**
 * @brief Reset the MCU by strobing GPIO38 (Linux-core) via libgpiod.
 * @param gpio GPIO controller (defaults to gpiochip1, where GPIO38 = line 38).
 * @details GPIO38 is driven directly by the Linux core through the libgpiod
 *          character-device interface, so it does not depend on the Router
 *          Bridge / MCU connection. This asserts the (active-low) MCU reset by
 *          pulling the line LOW for 100 ms, then releases it so the pin's
 *          pull-up returns it HIGH and the MCU boots.
 * @note If your reset line is active-high, change the pulse level to
 *       GpioValue::HIGH.
 */
void ResetMCU(GpioController& gpio) {
    const int RESET_LINE = 38;   // gpiochip1 line 38

    if (!gpio.pulse(RESET_LINE, GpioValue::LOW, 100)) {
        std::cerr << "Error: failed to pulse GPIO" << RESET_LINE << std::endl;
    }
}

/**
 * @brief Program entry point.
 * @details Orchestrates the MPU-side demo:
 *          1. Create the LED controller (wraps the Router Bridge client).
 *          2. Connect to the arduino-router Unix socket.
 *          3. Run the startup LED sequence via RPC to the MCU.
 *          4. Cleanly disconnect before exiting.
 * @return 0 on success, 1 if the bridge connection fails.
 */
int main() {
    // Create the LED controller. This constructs the underlying ArduinoBridge
    // but does not open the socket yet.
    LedController leds;
    GpioController gpio;

    // Attempt to connect to the arduino-router socket (the controller prints
    // "Connecting to arduino-router..."). On failure, report the error to stderr
    // and abort with a non-zero exit code.
    if (!leds.connect()) {
        std::cerr << "Failed to connect!" << std::endl;
        return 1;
    }

    // Connection established: drive the MCU LED via RPC. Runs 10 color cycles.
    std::cout << "Connected! Running MCU startup sequence..." << std::endl;
    startupSequence(leds, 10);

    // Toggle the color of the Linux-core user RGB LED. Runs 14 color steps.
    std::cout << "Toggling Linux-core LED colors..." << std::endl;
    toggleLinuxColors(leds, 14);

    // Reset the MCU via GPIO38.
    std::cout << "Resetting MCU via GPIO38..." << std::endl;
    ResetMCU(gpio);

    std::cout << "Startup Complete" << std::endl;

    // Close the socket and stop the background receive thread.
    leds.disconnect();

    // Success.
    return 0;
}