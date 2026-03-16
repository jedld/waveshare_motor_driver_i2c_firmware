/*
 * Motor and servo control implementation
 *
 * PCA9685 channel mapping for the Waveshare Pico Motor Driver:
 *   (from Waveshare reference code MotorDriver.h)
 *
 * TB6612FNG #1:
 *   Motor A:  CH0 = PWMA, CH1 = AIN1, CH2 = AIN2
 *   Motor B:  CH3 = PWMB, CH4 = BIN1, CH5 = BIN2
 *
 * TB6612FNG #2:
 *   Motor C:  CH6 = PWMC, CH7 = CIN1, CH8 = CIN2
 *   Motor D:  CH9 = PWMD, CH10 = DIN1, CH11 = DIN2
 *
 * Direction truth table (TB6612FNG):
 *   Forward:  IN1 = LOW,  IN2 = HIGH
 *   Backward: IN1 = HIGH, IN2 = LOW
 *   Stop:     IN1 = LOW,  IN2 = LOW
 *
 * Servos: CH12, CH13, CH14, CH15
 *
 * PCA9685 connected via I2C0: GP0 (SDA), GP1 (SCL)
 */

#include "motor_control.h"
#include "pca9685.h"
#include "hardware/i2c.h"
#include "pico/stdlib.h"
#include <stdlib.h>

/* I2C0 configuration for PCA9685
 * Waveshare Pico Motor Driver routes PCA9685 to GP20/GP21 (I2C0) */
#define PCA9685_I2C       i2c0
#define PCA9685_SDA_PIN   20
#define PCA9685_SCL_PIN   21
#define PCA9685_I2C_FREQ  100000  /* 100kHz (matches Waveshare demo) */

/* Per-motor PCA9685 channel configuration */
typedef struct {
    uint8_t ch_pwm;   /* PWM speed control channel */
    uint8_t ch_in1;   /* direction input 1 */
    uint8_t ch_in2;   /* direction input 2 */
} motor_config_t;

static const motor_config_t motor_configs[NUM_MOTORS] = {
    { 0,  1,  2},  /* Motor A: PWMA=CH0, AIN1=CH1, AIN2=CH2 */
    { 3,  4,  5},  /* Motor B: PWMB=CH3, BIN1=CH4, BIN2=CH5 */
    { 6,  7,  8},  /* Motor C: PWMC=CH6, CIN1=CH7, CIN2=CH8 */
    { 9, 10, 11},  /* Motor D: PWMD=CH9, DIN1=CH10, DIN2=CH11 */
};

/* Servo channels (PCA9685 CH12-CH15) */
static const uint8_t servo_channels[NUM_SERVOS] = {12, 13, 14, 15};

/*
 * Servo PWM pulse range at 100Hz (10ms period, 4096 counts):
 *   500us  (0°)   = 500  / 10000 * 4096 ≈ 205
 *   2500us (180°) = 2500 / 10000 * 4096 ≈ 1024
 */
#define SERVO_MIN_PULSE  205
#define SERVO_MAX_PULSE  1024

void motor_control_init(void) {
    /* Set up I2C0 pins */
    gpio_set_function(PCA9685_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(PCA9685_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(PCA9685_SDA_PIN);
    gpio_pull_up(PCA9685_SCL_PIN);

    /* Initialize I2C0 as master */
    i2c_init(PCA9685_I2C, PCA9685_I2C_FREQ);

    /* Initialize PCA9685 and set 100Hz PWM (matches Waveshare demo) */
    pca9685_init(PCA9685_I2C, PCA9685_ADDR);
    pca9685_set_freq(PCA9685_I2C, PCA9685_ADDR, 100.0f);

    /* Ensure all outputs are off */
    motor_stop_all();
}

void motor_set_speed(uint8_t motor_idx, int8_t speed) {
    if (motor_idx >= NUM_MOTORS) return;

    const motor_config_t *cfg = &motor_configs[motor_idx];

    /* Clamp */
    if (speed > 100) speed = 100;
    if (speed < -100) speed = -100;

    /* Map |speed| (0-100) to PWM duty (0-4095) */
    uint16_t duty = (uint16_t)(((uint32_t)abs(speed) * 4095) / 100);

    if (speed > 0) {
        /* Forward: IN1=LOW, IN2=HIGH */
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, cfg->ch_in1, 0);
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, cfg->ch_in2, 4095);
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, cfg->ch_pwm, duty);
    } else if (speed < 0) {
        /* Backward: IN1=HIGH, IN2=LOW */
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, cfg->ch_in1, 4095);
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, cfg->ch_in2, 0);
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, cfg->ch_pwm, duty);
    } else {
        /* Stop: IN1=LOW, IN2=LOW, PWM=0 */
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, cfg->ch_in1, 0);
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, cfg->ch_in2, 0);
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, cfg->ch_pwm, 0);
    }
}

void motor_stop_all(void) {
    for (uint8_t i = 0; i < NUM_MOTORS; i++) {
        const motor_config_t *cfg = &motor_configs[i];
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, cfg->ch_in1, 0);
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, cfg->ch_in2, 0);
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, cfg->ch_pwm, 0);
    }
    for (uint8_t i = 0; i < NUM_SERVOS; i++) {
        pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, servo_channels[i], 0);
    }
}

void servo_set_angle(uint8_t servo_idx, uint8_t angle) {
    if (servo_idx >= NUM_SERVOS) return;
    if (angle > 180) angle = 180;

    /* Map angle (0-180) to pulse count */
    uint16_t duty = SERVO_MIN_PULSE +
        (uint16_t)(((uint32_t)angle * (SERVO_MAX_PULSE - SERVO_MIN_PULSE)) / 180);

    pca9685_set_duty(PCA9685_I2C, PCA9685_ADDR, servo_channels[servo_idx], duty);
}
