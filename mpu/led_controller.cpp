#include "led_controller.hpp"
#include <iostream>
#include <fstream>

LedController::LedController() = default;

// Map a Linux-core LED index to its sysfs brightness node. Only LED1 and LED2
// are wired to the Linux core (the on-board user LEDs); other indices belong to
// the MCU and return nullptr.
static const char* linuxLedPath(LedIndex led) {
    switch (led) {
        case LedIndex::LED1: return "/sys/class/leds/green:user/brightness";
        case LedIndex::LED2: return "/sys/class/leds/red:user/brightness";
        default:             return nullptr;
    }
}

// Map a color channel of the Linux-core user RGB LED to its sysfs brightness
// node.
static const char* linuxColorPath(LedColor color) {
    switch (color) {
        case LedColor::RED:   return "/sys/class/leds/red:user/brightness";
        case LedColor::GREEN: return "/sys/class/leds/green:user/brightness";
        case LedColor::BLUE:  return "/sys/class/leds/blue:user/brightness";
    }
    return nullptr;
}

// Write "1"/"0" to a sysfs LED brightness node. Returns false on any I/O error.
static bool writeLedNode(const char* path, bool on) {
    std::ofstream node(path);
    if (!node) {
        std::cerr << "Error: cannot open " << path
                  << " (is the arduino user in the gpiod group?)" << std::endl;
        return false;
    }
    node << (on ? '1' : '0');
    return node.good();
}

bool LedController::connect() {
    std::cout << "Connecting to arduino-router..." << std::endl;
    return bridge_.connect();
}

void LedController::disconnect() {
    bridge_.disconnect();
}

bool LedController::setMCUState(LedIndex led, LedColor color, bool on) {
    // The MCU only has two physical RGB LEDs (LED1, LED2). Indices 3 and 4 are
    // not wired, so reject them with an error instead of sending a bad RPC.
    if (led == LedIndex::LED1 || led == LedIndex::LED2) {
        std::cerr << "Error: invalid LED index " << static_cast<int>(led)
                  << " (only LED1 and LED2 are not supported in MCU)" << std::endl;
        return false;
    }

    return bridge_.notify("set_led_state",
                          static_cast<int>(led),
                          static_cast<int>(color),
                          on);
}

bool LedController::setLinuxState(LedIndex led, bool on) {
    // Only LED1 and LED2 are wired to the Linux core (user LEDs).
    const char* path = linuxLedPath(led);
    if (!path) {
        std::cerr << "Error: LED index " << static_cast<int>(led)
                  << " is not connected to the Linux core (use LED1 or LED2)"
                  << std::endl;
        return false;
    }

    // The sysfs LED interface takes brightness as text: "1" = ON, "0" = OFF.
    return writeLedNode(path, on);
}

bool LedController::setLinuxColor(LedColor color, bool on) {
    const char* path = linuxColorPath(color);
    if (!path) {
        std::cerr << "Error: unknown Linux-core color channel" << std::endl;
        return false;
    }
    return writeLedNode(path, on);
}

bool LedController::setLinuxRGB(LedIndex led, bool red, bool green, bool blue) {
    // Only LED1 and LED2 are wired to the Linux core (user LEDs).
    if (led != LedIndex::LED1 && led != LedIndex::LED2) {
        std::cerr << "Error: LED index " << static_cast<int>(led)
                  << " is not connected to the Linux core (use LED1 or LED2)"
                  << std::endl;
        return false;
    }

    // Drive all three channels; report success only if every write succeeds.
    bool ok = true;
    ok &= setLinuxColor(LedColor::RED,   red);
    ok &= setLinuxColor(LedColor::GREEN, green);
    ok &= setLinuxColor(LedColor::BLUE,  blue);
    return ok;
}

const char* LedController::colorName(LedColor color) {
    switch (color) {
        case LedColor::RED:   return "RED";
        case LedColor::GREEN: return "GREEN";
        case LedColor::BLUE:  return "BLUE";
    }
    return "UNKNOWN";
}
