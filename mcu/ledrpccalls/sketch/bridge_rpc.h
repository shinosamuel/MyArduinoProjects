#ifndef BRIDGE_RPC_H
#define BRIDGE_RPC_H

/**
 * @brief Initialize Bridge communication and register RPC callbacks
 * @details Starts the Router Bridge and registers the "set_led_state"
 *          handler for remote calls from the MPU (Python) side.
 */
void init_bridge_communication();

#endif // BRIDGE_RPC_H
