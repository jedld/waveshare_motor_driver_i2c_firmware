/*
 * PCA9685 16-channel PWM driver implementation
 *
 * Closely follows the Waveshare Pico Motor Driver demo code
 * (register-at-a-time writes, 0.9 correction factor, same
 * full-on/full-off approach) to ensure hardware compatibility.
 */

#include "pca9685.h"
#include "pico/stdlib.h"
#include <math.h>

static void write_reg(i2c_inst_t *i2c, uint8_t addr, uint8_t reg, uint8_t val) {
    uint8_t buf[2] = {reg, val};
    i2c_write_blocking(i2c, addr, buf, 2, false);
}

static uint8_t read_reg(i2c_inst_t *i2c, uint8_t addr, uint8_t reg) {
    uint8_t val;
    i2c_write_blocking(i2c, addr, &reg, 1, true);
    i2c_read_blocking(i2c, addr, &val, 1, false);
    return val;
}

/* Write ON/OFF values one register at a time (matches Waveshare demo) */
static void set_pwm_raw(i2c_inst_t *i2c, uint8_t addr, uint8_t channel,
                        uint16_t on, uint16_t off) {
    write_reg(i2c, addr, PCA9685_LED0_ON_L  + 4 * channel, on  & 0xFF);
    write_reg(i2c, addr, PCA9685_LED0_ON_H  + 4 * channel, on  >> 8);
    write_reg(i2c, addr, PCA9685_LED0_OFF_L + 4 * channel, off & 0xFF);
    write_reg(i2c, addr, PCA9685_LED0_OFF_H + 4 * channel, off >> 8);
}

void pca9685_init(i2c_inst_t *i2c, uint8_t addr) {
    /* Minimal init — matches Waveshare: MODE1 = 0x00 */
    write_reg(i2c, addr, PCA9685_MODE1, 0x00);
    sleep_ms(5);
}

void pca9685_set_freq(i2c_inst_t *i2c, uint8_t addr, float freq_hz) {
    /* Apply 0.9 correction factor (matches Waveshare demo) */
    double freq = (double)freq_hz * 0.9;

    double prescale_val = 25000000.0;
    prescale_val /= 4096.0;
    prescale_val /= freq;
    prescale_val -= 1.0;

    uint8_t prescale = (uint8_t)floor(prescale_val + 0.5);

    /* Must enter sleep mode to change prescaler */
    uint8_t old_mode = read_reg(i2c, addr, PCA9685_MODE1);
    uint8_t sleep_mode = (old_mode & 0x7F) | 0x10; /* SLEEP bit set */
    write_reg(i2c, addr, PCA9685_MODE1, sleep_mode);
    write_reg(i2c, addr, PCA9685_PRE_SCALE, prescale);
    write_reg(i2c, addr, PCA9685_MODE1, old_mode);
    sleep_ms(5);
    /* Set RESTART (matches Waveshare: oldmode | 0x80) */
    write_reg(i2c, addr, PCA9685_MODE1, old_mode | 0x80);
}

void pca9685_set_pwm(i2c_inst_t *i2c, uint8_t addr, uint8_t channel,
                     uint16_t on, uint16_t off) {
    set_pwm_raw(i2c, addr, channel, on, off);
}

void pca9685_set_duty(i2c_inst_t *i2c, uint8_t addr, uint8_t channel,
                      uint16_t duty) {
    if (duty == 0) {
        /* OFF: SetPWM(ch, 0, 0) — matches Waveshare SetLevel(ch, 0) */
        set_pwm_raw(i2c, addr, channel, 0, 0);
    } else if (duty >= 4095) {
        /* Full ON: SetPWM(ch, 0, 4095) — matches Waveshare SetLevel(ch, 1) */
        set_pwm_raw(i2c, addr, channel, 0, 4095);
    } else {
        set_pwm_raw(i2c, addr, channel, 0, duty);
    }
}

void pca9685_set_full_on(i2c_inst_t *i2c, uint8_t addr, uint8_t channel) {
    /* SetLevel(ch, 1) → SetPWM(ch, 0, 4095) — matches Waveshare */
    set_pwm_raw(i2c, addr, channel, 0, 4095);
}

void pca9685_set_full_off(i2c_inst_t *i2c, uint8_t addr, uint8_t channel) {
    /* SetLevel(ch, 0) → SetPWM(ch, 0, 0) — matches Waveshare */
    set_pwm_raw(i2c, addr, channel, 0, 0);
}
