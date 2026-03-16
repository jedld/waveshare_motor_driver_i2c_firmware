/*
 * Motor and servo control layer
 * Abstracts PCA9685 channels into motor/servo interfaces for the
 * Waveshare Pico Motor Driver (2x TB6612FNG, 4 DC motors, 4 servos)
 */

#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <stdint.h>

#define NUM_MOTORS  4
#define NUM_SERVOS  4

/**
 * Initialize I2C0 bus and PCA9685 chip.
 * Must be called before any motor/servo operations.
 */
void motor_control_init(void);

/**
 * Set DC motor speed.
 * motor_idx: 0-3 (Motor A, B, C, D)
 * speed:     -100 to +100 (negative = reverse, 0 = stop)
 */
void motor_set_speed(uint8_t motor_idx, int8_t speed);

/**
 * Emergency stop all motors (all channels to 0).
 */
void motor_stop_all(void);

/**
 * Set servo angle.
 * servo_idx: 0-3 (Servo 1-4 on PCA9685 CH12-CH15)
 * angle:     0-180 degrees
 */
void servo_set_angle(uint8_t servo_idx, uint8_t angle);

#endif /* MOTOR_CONTROL_H */
