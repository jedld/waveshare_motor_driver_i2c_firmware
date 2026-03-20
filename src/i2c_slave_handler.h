/*
 * I2C slave handler
 *
 * Runs on I2C1 (GP14/GP15) as a slave device, accepting register reads/writes
 * from the master Pico. Motor/servo updates are deferred to the main loop to
 * avoid calling blocking I2C0 operations from ISR context.
 */

#ifndef I2C_SLAVE_HANDLER_H
#define I2C_SLAVE_HANDLER_H

#include <stdbool.h>

/**
 * Initialize I2C1 as a slave at SLAVE_I2C_ADDR.
 * Call after motor_control_init().
 */
void i2c_slave_handler_init(void);

/**
 * Process pending register writes (motor/servo updates).
 * Must be called frequently from the main loop.
 * Returns true if any updates were applied.
 */
bool i2c_slave_process_updates(void);

/**
 * Check if the command watchdog has timed out.
 * Returns true if no motor/servo command has been received for
 * longer than the watchdog period (motors should be stopped).
 */
bool i2c_slave_watchdog_expired(void);

#endif /* I2C_SLAVE_HANDLER_H */
