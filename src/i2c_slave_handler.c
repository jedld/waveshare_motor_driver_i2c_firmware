/*
 * I2C slave handler implementation
 *
 * Protocol: standard register-based I2C
 *   Write: [addr+W] [reg] [data0] [data1] ...  (auto-increment register)
 *   Read:  [addr+W] [reg] [addr+R] [data0] [data1] ...
 *
 * Motor/servo changes are flagged in ISR and applied in main loop via
 * i2c_slave_process_updates() to avoid blocking I2C0 calls in ISR context.
 */

#include "i2c_slave_handler.h"
#include "i2c_registers.h"
#include "motor_control.h"
#include "hardware/i2c.h"
#include "pico/i2c_slave.h"
#include "pico/stdlib.h"
#include <string.h>

/* Command watchdog — if no motor/servo command is received within this
 * period, the main loop should stop all motors.  This prevents runaway
 * motors when the I2C master disappears (e.g. Pico crash/reboot). */
#define CMD_WATCHDOG_MS  2000u

/* Register storage */
static volatile uint8_t registers[REG_COUNT];

/* Current register pointer and state */
static volatile uint8_t reg_address;
static volatile bool address_written;

/* Dirty flags — set in ISR, cleared in main loop */
static volatile bool motor_dirty[NUM_MOTORS];
static volatile bool servo_dirty[NUM_SERVOS];
static volatile bool stop_all_dirty;

/* Timestamp of the last motor/servo command received via I2C. */
static volatile uint32_t last_cmd_time_ms;

/* ISR callback for I2C slave events */
static void slave_callback(i2c_inst_t *i2c, i2c_slave_event_t event) {
    switch (event) {
    case I2C_SLAVE_RECEIVE: {
        uint8_t data = i2c_read_byte_raw(i2c);
        if (!address_written) {
            /* First byte after START+W is the register address */
            reg_address = data;
            address_written = true;
        } else {
            /* Subsequent bytes are data writes */
            if (reg_address < REG_COUNT) {
                registers[reg_address] = data;

                /* Flag the appropriate update */
                if (reg_address >= REG_MOTOR1 && reg_address <= REG_MOTOR4) {
                    motor_dirty[reg_address - REG_MOTOR1] = true;
                    last_cmd_time_ms = to_ms_since_boot(get_absolute_time());
                } else if (reg_address >= REG_SERVO1 && reg_address <= REG_SERVO4) {
                    servo_dirty[reg_address - REG_SERVO1] = true;
                    last_cmd_time_ms = to_ms_since_boot(get_absolute_time());
                } else if (reg_address == REG_MOTOR_STOP) {
                    stop_all_dirty = true;
                    last_cmd_time_ms = to_ms_since_boot(get_absolute_time());
                }
            }
            reg_address++; /* auto-increment */
        }
        break;
    }

    case I2C_SLAVE_REQUEST: {
        /* Master is reading — send register value */
        uint8_t val = 0;
        if (reg_address < REG_COUNT) {
            val = registers[reg_address];
        }
        i2c_write_byte_raw(i2c, val);
        reg_address++; /* auto-increment */
        break;
    }

    case I2C_SLAVE_FINISH:
        address_written = false;
        break;
    }
}

void i2c_slave_handler_init(void) {
    /* Initialize register defaults */
    memset((void *)registers, 0, sizeof(registers));
    registers[REG_WHO_AM_I]   = DEVICE_ID;
    registers[REG_STATUS]     = 0x01; /* ready */
    registers[REG_FW_VERSION] = FW_VERSION;

    /* Clear dirty flags */
    memset((void *)motor_dirty, 0, sizeof(motor_dirty));
    memset((void *)servo_dirty, 0, sizeof(servo_dirty));
    stop_all_dirty = false;
    address_written = false;
    reg_address = 0;
    last_cmd_time_ms = to_ms_since_boot(get_absolute_time());

    /* Set up I2C1 pins */
    gpio_set_function(SLAVE_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SLAVE_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(SLAVE_SDA_PIN);
    gpio_pull_up(SLAVE_SCL_PIN);

    /* Initialize I2C1 peripheral (needed before i2c_slave_init) */
    i2c_init(i2c1, 400000);

    /* Switch I2C1 to slave mode with our address */
    i2c_slave_init(i2c1, SLAVE_I2C_ADDR, &slave_callback);
}

bool i2c_slave_process_updates(void) {
    bool did_work = false;

    /* Emergency stop takes priority */
    if (stop_all_dirty) {
        stop_all_dirty = false;
        motor_stop_all();
        registers[REG_MOTOR1] = 0;
        registers[REG_MOTOR2] = 0;
        registers[REG_MOTOR3] = 0;
        registers[REG_MOTOR4] = 0;
        for (int i = 0; i < NUM_MOTORS; i++) motor_dirty[i] = false;
        for (int i = 0; i < NUM_SERVOS; i++) servo_dirty[i] = false;
        return true;
    }

    /* Apply motor updates */
    for (int i = 0; i < NUM_MOTORS; i++) {
        if (motor_dirty[i]) {
            motor_dirty[i] = false;
            motor_set_speed(i, (int8_t)registers[REG_MOTOR1 + i]);
            did_work = true;
        }
    }

    /* Apply servo updates */
    for (int i = 0; i < NUM_SERVOS; i++) {
        if (servo_dirty[i]) {
            servo_dirty[i] = false;
            servo_set_angle(i, registers[REG_SERVO1 + i]);
            did_work = true;
        }
    }

    return did_work;
}

bool i2c_slave_watchdog_expired(void) {
    uint32_t now_ms = to_ms_since_boot(get_absolute_time());
    uint32_t last   = last_cmd_time_ms;  /* volatile read */
    return (now_ms - last) >= CMD_WATCHDOG_MS;
}
