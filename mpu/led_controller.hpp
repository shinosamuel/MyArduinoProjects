#ifndef LED_CONTROLLER_HPP
#define LED_CONTROLLER_HPP

#include "../rpclib/arduino_bridge.hpp"

/**
 * @brief LED module index (which of the two RGB LEDs on the MCU).
 */
enum class LedIndex {
    LED1 = 1,
    LED2 = 2,
    LED3 = 3,
    LED4 = 4
};

/**
 * @brief RGB color channel of an LED.
 */
enum class LedColor {
    RED   = 0,
    GREEN = 1,
    BLUE  = 2
};

/**
 * @brief High-level controller for the MCU RGB LEDs over the Router Bridge.
 *
 * Wraps an ArduinoBridge connection and exposes typed helpers that map to the
 * MCU-side "set_led_state" RPC handler (signature: int led, int color, bool state).
 */
class LedController {
public:
    LedController();

    /**
     * @brief Connect to the arduino-router socket.
     * @return true on success, false otherwise.
     */
    bool connect();

    /**
     * @brief Disconnect from the arduino-router socket.
     */
    void disconnect();

    /**
     * @brief Set a single LED color channel on or off.
     * @param led   Which RGB LED module.
     * @param color Which color channel.
     * @param on    true = ON, false = OFF.
     * @return true if the notify was sent successfully.
     */
    bool setMCUState(LedIndex led, LedColor color, bool on);

    /**
     * @brief Set an LED that is wired directly to the Linux core (MPU) on or off.
     * @details Controls the on-board user LEDs through the Linux sysfs LED
     *          interface (/sys/class/leds/.../brightness). LED1 and LED2 are the
     *          two user LEDs owned by the Linux core; no Router Bridge / MCU
     *          connection is required for these.
     * @param led Which Linux-core LED (LED1 or LED2).
     * @param on  true = ON, false = OFF.
     * @return true if the brightness write succeeded.
     */
    bool setLinuxState(LedIndex led, bool on);

    /**
     * @brief Set a single color channel of the Linux-core user RGB LED.
     * @details The Linux core owns one on-board user RGB LED whose channels are
     *          exposed as red:user / green:user / blue:user in sysfs. LED1 (green)
     *          and LED2 (red) are two of those channels.
     * @param color Which color channel (RED, GREEN or BLUE).
     * @param on    true = ON, false = OFF.
     * @return true if the brightness write succeeded.
     */
    bool setLinuxColor(LedColor color, bool on);

    /**
     * @brief Drive all three channels of the Linux-core user RGB LED at once.
     * @details Combines the red/green/blue channels so the single user LED can
     *          display mixed colors (e.g. red+green = yellow).
     * @param led   Which Linux-core LED to drive (LED1 or LED2).
     * @param red   Red channel ON/OFF.
     * @param green Green channel ON/OFF.
     * @param blue  Blue channel ON/OFF.
     * @return true if every channel write succeeded.
     */
    bool setLinuxRGB(LedIndex led, bool red, bool green, bool blue);

    /**
     * @brief Human-readable name for a color channel.
     */
    static const char* colorName(LedColor color);

private:
    ArduinoBridge bridge_;
};

#endif // LED_CONTROLLER_HPP
