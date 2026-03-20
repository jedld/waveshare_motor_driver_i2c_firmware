/*
 * Waveshare Pico Motor Driver — I2C Slave Firmware
 *
 * Turns the Waveshare Pico Motor Driver board into an I2C slave peripheral
 * that can be controlled by another Pi Pico 2 (e.g. on a Cytron ROBO Pico).
 *
 * Internal bus (I2C0, GP0/GP1): Pico → PCA9685 → TB6612FNG motors
 * External bus (I2C1, GP14/GP15): Master Pico → this slave (addr 0x55)
 *
 * The main loop is a tight poll that applies deferred motor/servo updates
 * from I2C slave register writes, keeping latency minimal.
 */

#include "pico/stdlib.h"
#include "motor_control.h"
#include "i2c_slave_handler.h"
#include <stdio.h>

/*
 * LED patterns (onboard LED, GP25):
 *   Idle:     slow blink (1Hz, 500ms on/off)
 *   Activity: rapid flash on each motor/servo command, then back to idle
 */
#define IDLE_BLINK_MS      500   /* slow heartbeat when idle */
#define ACTIVITY_FLASH_MS   50   /* brief flash per motor/servo update */
#define ACTIVITY_TIMEOUT_MS 200  /* how long after last command to stay "active" */

int main(void) {
    stdio_init_all();

    /* Built-in LED for status indication */
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);

    printf("Pico Motor Driver Slave — initializing...\n");

    /* Initialize PCA9685 and motor outputs */
    motor_control_init();

    /* Initialize I2C slave on I2C1 */
    i2c_slave_handler_init();

    printf("Ready. I2C slave at 0x55, SDA=GP14, SCL=GP15\n");

    bool led_state = false;
    absolute_time_t next_blink = get_absolute_time();
    absolute_time_t activity_deadline = get_absolute_time(); /* no activity yet */
    bool activity_flash = false;
    bool watchdog_stopped = false;  /* true after watchdog kills motors */

    while (true) {
        /* Process any pending motor/servo commands from I2C writes */
        bool got_update = i2c_slave_process_updates();

        if (got_update) {
            watchdog_stopped = false;  /* master is alive again */
            /* Flash LED on for a brief pulse to indicate the command */
            gpio_put(PICO_DEFAULT_LED_PIN, true);
            activity_flash = true;
            next_blink = make_timeout_time_ms(ACTIVITY_FLASH_MS);
            activity_deadline = make_timeout_time_ms(ACTIVITY_TIMEOUT_MS);
        }

        /* Command watchdog: if no motor/servo command has arrived for
         * CMD_WATCHDOG_MS, force all motors off.  This prevents runaway
         * motors when the I2C master crashes or the bus is severed. */
        if (!watchdog_stopped && i2c_slave_watchdog_expired()) {
            motor_stop_all();
            watchdog_stopped = true;
        }

        /* LED timing */
        if (absolute_time_diff_us(next_blink, get_absolute_time()) >= 0) {
            bool recently_active =
                absolute_time_diff_us(activity_deadline, get_absolute_time()) < 0;

            if (activity_flash) {
                /* End the activity flash pulse */
                gpio_put(PICO_DEFAULT_LED_PIN, false);
                activity_flash = false;
                next_blink = make_timeout_time_ms(
                    recently_active ? ACTIVITY_FLASH_MS : IDLE_BLINK_MS);
            } else {
                /* Normal idle heartbeat */
                led_state = !led_state;
                gpio_put(PICO_DEFAULT_LED_PIN, led_state);
                next_blink = make_timeout_time_ms(IDLE_BLINK_MS);
            }
        }
    }

    return 0;
}
