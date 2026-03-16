/*
 * I2C Slave Register Map for Waveshare Pico Motor Driver
 *
 * This defines the register-based protocol used for I2C communication
 * between the master (Cytron ROBO Pico) and slave (Waveshare Motor Driver).
 *
 * I2C Slave Address: 0x55 (default)
 * I2C1 Pins: GP14 (SDA), GP15 (SCL) on the Waveshare board
 */

#ifndef I2C_REGISTERS_H
#define I2C_REGISTERS_H

/* I2C slave configuration */
#define SLAVE_I2C_ADDR    0x55
#define SLAVE_SDA_PIN     14    /* GP14 = I2C1 SDA */
#define SLAVE_SCL_PIN     15    /* GP15 = I2C1 SCL */

/* ---- Register Map ---- */

/* Read-only identification registers */
#define REG_WHO_AM_I      0x00  /* Device ID, returns 0xA4 */
#define REG_STATUS        0x01  /* Bit 0: ready */
#define REG_FW_VERSION    0x02  /* Firmware version */

/* Motor speed registers (R/W, int8_t: -100 to +100) */
#define REG_MOTOR1        0x10  /* Motor A speed */
#define REG_MOTOR2        0x11  /* Motor B speed */
#define REG_MOTOR3        0x12  /* Motor C speed */
#define REG_MOTOR4        0x13  /* Motor D speed */

/* Servo angle registers (R/W, uint8_t: 0 to 180 degrees) */
#define REG_SERVO1        0x20  /* Servo 1 (PCA9685 CH12) */
#define REG_SERVO2        0x21  /* Servo 2 (PCA9685 CH13) */
#define REG_SERVO3        0x22  /* Servo 3 (PCA9685 CH14) */
#define REG_SERVO4        0x23  /* Servo 4 (PCA9685 CH15) */

/* Command registers (write-only) */
#define REG_MOTOR_STOP    0x30  /* Write any value to emergency-stop all motors */

/* Total register space */
#define REG_COUNT         0x31

/* Constants */
#define DEVICE_ID         0xA4
#define FW_VERSION        0x01

#endif /* I2C_REGISTERS_H */
