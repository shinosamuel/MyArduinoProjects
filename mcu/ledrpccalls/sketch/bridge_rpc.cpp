#include "Arduino_RouterBridge.h"
#include "bridge_rpc.h"
#include "led_control.h"

/**
 * @brief Bring up the Router Bridge and expose the MCU's RPC handlers.
 *
 * @details
 * The Router Bridge is the RPC channel between the Linux/MPU side and this
 * MCU sketch. This function performs the two steps required before the MPU
 * can drive the LEDs:
 *
 *   1. Bridge.begin()
 *      Initializes the transport and starts servicing incoming RPC traffic.
 *      Must be called once (typically from setup()) before any provide()/
 *      call()/notify() is used.
 *
 *   2. Bridge.provide("set_led_state", set_led_state)
 *      Registers the local set_led_state() function under the name
 *      "set_led_state". Whenever the MPU issues Bridge.call("set_led_state", ...)
 *      or Bridge.notify("set_led_state", ...), the bridge unpacks the arguments
 *      and invokes set_led_state(int led, int color, bool state) here.
 *
 * @note The registered name ("set_led_state") is the lookup key used by the
 *       MPU. It must match exactly on both sides; a mismatch makes a call fail
 *       (error/timeout) and a notify fail silently.
 */
void init_bridge_communication() {
    // Start the Router Bridge transport (required before provide/call/notify).
    Bridge.begin();

    // Expose set_led_state() to the MPU under the name "set_led_state".
    Bridge.provide("set_led_state", set_led_state);
}
