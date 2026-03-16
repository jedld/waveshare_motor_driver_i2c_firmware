/*
 * PCA9685 16-channel PWM driver
 * Used on the Waveshare Pico Motor Driver board
 */

#ifndef PCA9685_H
#define PCA9685_H

#include <stdint.h>
#include "hardware/i2c.h"

/* Default PCA9685 I2C address (all address jumpers open) */
#define PCA9685_ADDR          0x40

/* PCA9685 register addresses */
#define PCA9685_MODE1         0x00
#define PCA9685_MODE2         0x01
#define PCA9685_LED0_ON_L     0x06
#define PCA9685_LED0_ON_H     0x07
#define PCA9685_LED0_OFF_L    0x08
#define PCA9685_LED0_OFF_H    0x09
#define PCA9685_ALL_LED_ON_L  0xFA
#define PCA9685_ALL_LED_ON_H  0xFB
#define PCA9685_ALL_LED_OFF_L 0xFC
#define PCA9685_ALL_LED_OFF_H 0xFD
#define PCA9685_PRE_SCALE     0xFE

/**
 * Initialize the PCA9685 chip.
 * Performs a software reset, sets mode, and configures default frequency.
 */
void pca9685_init(i2c_inst_t *i2c, uint8_t addr);

/**
 * Set PWM frequency in Hz (applies to all channels).
 * Typical: 50Hz for servos, 1000-1600Hz for DC motors.
 * Using 50Hz allows both motor and servo control simultaneously.
 */
void pca9685_set_freq(i2c_inst_t *i2c, uint8_t addr, float freq_hz);

/**
 * Set raw PWM on/off counts for a channel.
 * on:  0-4095 (when to turn on within the cycle)
 * off: 0-4095 (when to turn off within the cycle)
 * Special: set on=0x1000 for full-on, off=0x1000 for full-off.
 */
void pca9685_set_pwm(i2c_inst_t *i2c, uint8_t addr, uint8_t channel,
                     uint16_t on, uint16_t off);

/**
 * Set PWM duty cycle for a channel.
 * duty: 0-4095 (0 = off, 4095 = fully on)
 */
void pca9685_set_duty(i2c_inst_t *i2c, uint8_t addr, uint8_t channel,
                      uint16_t duty);

/** Set a channel to constant HIGH (full on). */
void pca9685_set_full_on(i2c_inst_t *i2c, uint8_t addr, uint8_t channel);

/** Set a channel to constant LOW (full off). */
void pca9685_set_full_off(i2c_inst_t *i2c, uint8_t addr, uint8_t channel);

#endif /* PCA9685_H */
