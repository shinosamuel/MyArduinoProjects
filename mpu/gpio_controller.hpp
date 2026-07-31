#ifndef GPIO_CONTROLLER_HPP
#define GPIO_CONTROLLER_HPP

#include <string>
#include <vector>
#include <map>

#include <sys/types.h>

/**
 * @brief Logic level of a GPIO line.
 */
enum class GpioValue {
    LOW  = 0,
    HIGH = 1
};

/**
 * @brief High-level controller for GPIO lines owned by the Linux core (MPU).
 *
 * Built on the libgpiod v2 character-device interface (/dev/gpiochipN). This
 * kernel does NOT expose the legacy /sys/class/gpio sysfs interface, so lines
 * are addressed as (chip, offset) and driven through the installed
 * gpioset / gpioget tools. Control is independent of the Router Bridge / MCU.
 *
 * Line numbers are chip-relative offsets. The default chip is @c gpiochip1
 * (500000.pinctrl), where the on-board user / Arduino GPIOs live — e.g. the
 * user LEDs (red:user = 41, green:user = 42) and GPIO38 = line 38.
 *
 * Example (pulse GPIO38 low for 100 ms):
 * @code
 *   GpioController gpio;                       // defaults to gpiochip1
 *   gpio.pulse(38, GpioValue::LOW, 100);
 * @endcode
 *
 * @note The running arduino user must have access to /dev/gpiochipN (the
 *       gpiod group). Because libgpiod releases a line when the requesting
 *       process exits, these helpers perform complete, atomic operations
 *       rather than holding a line open across calls.
 */
class GpioController {
public:
    /**
     * @brief Construct a controller bound to a specific GPIO chip.
     * @param chip Chip identifier accepted by libgpiod (number, name or path),
     *             e.g. "gpiochip1", "1" or "/dev/gpiochip1".
     */
    explicit GpioController(std::string chip = "gpiochip1");

    /**
     * @brief Release every line still held by write() and clean up.
     */
    ~GpioController();

    /**
     * @brief Drive a line to a level and hold it until changed or released.
     * @param line  Chip-relative line offset (e.g. 38 for GPIO38).
     * @param value Level to drive (LOW or HIGH).
     * @return true if the line is now being driven to @p value.
     * @details libgpiod releases a line when the requesting process exits, so
     *          the level is kept alive by a background @c gpioset process owned
     *          by this controller. Calling write() again for the same line
     *          updates the level; call release() (or destroy the controller) to
     *          let the line float back to its hardware bias.
     */
    bool write(int line, GpioValue value);

    /**
     * @brief Release a line previously driven with write().
     * @param line Chip-relative line offset.
     * @details No-op if the line is not currently held.
     */
    void release(int line);

    /**
     * @brief Drive a line to a level for a fixed time, then release it.
     * @param line   Chip-relative line offset (e.g. 38 for GPIO38).
     * @param value  Level to drive during the pulse (LOW or HIGH).
     * @param holdMs How long to hold the level, in milliseconds.
     * @return true if the pulse completed successfully.
     * @details Produces a clean strobe (e.g. an MCU reset pulse). Blocks for
     *          @p holdMs. After the pulse the line is released back to the
     *          kernel; its resulting idle level is set by the pin's hardware
     *          bias (pull-up / pull-down).
     */
    bool pulse(int line, GpioValue value, int holdMs);

    /**
     * @brief Read the current logic level of a line.
     * @param line  Chip-relative line offset.
     * @param value [out] Set to the line's current level on success.
     * @return true if the value was read successfully.
     */
    bool read(int line, GpioValue& value);

    /**
     * @brief The GPIO chip this controller is bound to.
     */
    const std::string& chip() const { return chip_; }

private:
    std::string chip_;

    // Lines currently driven by write(): offset -> pid of the background
    // gpioset process holding that line.
    std::map<int, pid_t> holders_;

    // Run a libgpiod CLI tool via fork/exec (no shell, so arguments are never
    // interpreted by a shell). Captures stdout into *out when non-null. Returns
    // true only if the tool exited with status 0.
    static bool runTool(const std::vector<std::string>& args, std::string* out);

    // Spawn a background process (no shell) and return its pid without waiting.
    // Returns -1 on failure.
    static pid_t spawnHolder(const std::vector<std::string>& args);
};

#endif // GPIO_CONTROLLER_HPP
