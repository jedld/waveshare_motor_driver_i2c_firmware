"""
MicroPython I2C client library for the Waveshare Pico Motor Driver slave.

Use this on the master Pi Pico 2 (e.g. Cytron ROBO Pico) to control
motors and servos on the remote Waveshare Motor Driver over I2C.

Example (Cytron ROBO Pico, Grove port GP0/GP1):

    from machine import I2C, Pin
    from pico_motor_client import PicoMotorDriver

    i2c = I2C(0, sda=Pin(0), scl=Pin(1), freq=400_000)
    driver = PicoMotorDriver(i2c)

    driver.set_motor(1, 80)     # Motor A forward 80%
    driver.set_motor(2, -50)    # Motor B reverse 50%
    driver.set_servo(1, 90)     # Servo 1 to 90 degrees
    driver.stop_all()           # Emergency stop
"""

from machine import I2C


class PicoMotorDriver:
    """I2C client for the Waveshare Pico Motor Driver slave firmware."""

    # Default I2C slave address (must match firmware)
    DEFAULT_ADDR = 0x55

    # Register addresses
    _REG_WHO_AM_I   = 0x00
    _REG_STATUS     = 0x01
    _REG_FW_VERSION = 0x02
    _REG_MOTOR1     = 0x10
    _REG_SERVO1     = 0x20
    _REG_MOTOR_STOP = 0x30

    # Expected device ID
    _DEVICE_ID = 0xA4

    def __init__(self, i2c: I2C, addr: int = DEFAULT_ADDR, verify: bool = True):
        """
        Args:
            i2c:    Initialized machine.I2C instance (master mode).
            addr:   I2C slave address of the motor driver (default 0x55).
            verify: If True, read WHO_AM_I register to confirm connection.
        """
        self.i2c = i2c
        self.addr = addr

        if verify:
            dev_id = self._read_reg(self._REG_WHO_AM_I)
            if dev_id != self._DEVICE_ID:
                raise RuntimeError(
                    "Motor driver not found at 0x{:02X}. "
                    "WHO_AM_I=0x{:02X}, expected 0x{:02X}".format(
                        addr, dev_id, self._DEVICE_ID
                    )
                )

    # ------------------------------------------------------------------ I2C helpers

    def _write_reg(self, reg: int, value: int) -> None:
        self.i2c.writeto(self.addr, bytes([reg, value & 0xFF]))

    def _read_reg(self, reg: int) -> int:
        self.i2c.writeto(self.addr, bytes([reg]), False)
        return self.i2c.readfrom(self.addr, 1)[0]

    # ------------------------------------------------------------------ Motors

    def set_motor(self, motor: int, speed: int) -> None:
        """
        Set DC motor speed.

        Args:
            motor: 1-4 (Motor A through D).
            speed: -100 to +100 (negative = reverse, 0 = stop).
        """
        if not 1 <= motor <= 4:
            raise ValueError("motor must be 1-4")
        speed = max(-100, min(100, speed))
        # Two's complement for negative values
        self._write_reg(self._REG_MOTOR1 + motor - 1, speed & 0xFF)

    def set_motors(self, speeds) -> None:
        """
        Set all four motor speeds at once.

        Args:
            speeds: List/tuple of 4 ints, each -100 to +100.
        """
        if len(speeds) != 4:
            raise ValueError("Expected 4 speed values")
        # Burst write: register address + 4 data bytes
        data = bytearray(5)
        data[0] = self._REG_MOTOR1
        for i in range(4):
            s = max(-100, min(100, speeds[i]))
            data[i + 1] = s & 0xFF
        self.i2c.writeto(self.addr, data)

    def stop_all(self) -> None:
        """Emergency stop all motors immediately."""
        self._write_reg(self._REG_MOTOR_STOP, 0x01)

    # ------------------------------------------------------------------ Servos

    def set_servo(self, servo: int, angle: int) -> None:
        """
        Set servo angle.

        Args:
            servo: 1-4 (Servo channels on PCA9685 CH12-CH15).
            angle: 0-180 degrees.
        """
        if not 1 <= servo <= 4:
            raise ValueError("servo must be 1-4")
        angle = max(0, min(180, angle))
        self._write_reg(self._REG_SERVO1 + servo - 1, angle)

    # ------------------------------------------------------------------ Status

    def is_ready(self) -> bool:
        """Check if the slave device is ready."""
        return bool(self._read_reg(self._REG_STATUS) & 0x01)

    def firmware_version(self) -> int:
        """Read firmware version byte."""
        return self._read_reg(self._REG_FW_VERSION)

    def who_am_i(self) -> int:
        """Read device ID register (should be 0xA4)."""
        return self._read_reg(self._REG_WHO_AM_I)
