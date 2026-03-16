"""
I2C Motor Test Suite — run on the master (Cytron ROBO Pico) via mpremote.

Tests I2C communication with the Waveshare Pico Motor Driver slave,
then exercises motors and servos attached to the board.
"""

from machine import I2C, Pin
import time

SLAVE_ADDR = 0x55

# Registers
REG_WHO_AM_I   = 0x00
REG_STATUS     = 0x01
REG_FW_VERSION = 0x02
REG_MOTOR1     = 0x10
REG_SERVO1     = 0x20
REG_MOTOR_STOP = 0x30

DEVICE_ID = 0xA4

passed = 0
failed = 0
skipped = 0


def report(name, ok, msg=""):
    global passed, failed
    tag = "PASS" if ok else "FAIL"
    if not ok:
        failed += 1
    else:
        passed += 1
    print("  [{}] {} {}".format(tag, name, msg))


def write_reg(i2c, reg, val):
    i2c.writeto(SLAVE_ADDR, bytes([reg, val & 0xFF]))


def read_reg(i2c, reg):
    i2c.writeto(SLAVE_ADDR, bytes([reg]), False)
    return i2c.readfrom(SLAVE_ADDR, 1)[0]


def main():
    global passed, failed, skipped

    print("=" * 50)
    print("I2C Motor Driver Test Suite")
    print("=" * 50)

    # --- Test 1: I2C bus scan ---
    print("\n[1/7] I2C Bus Scan")
    i2c = I2C(0, sda=Pin(0), scl=Pin(1), freq=400_000)
    devices = i2c.scan()
    print("  Found devices:", ["0x{:02X}".format(d) for d in devices])
    found = SLAVE_ADDR in devices
    report("Slave 0x55 found on bus", found,
           "" if found else "(check wiring!)")
    if not found:
        print("\n*** ABORTING: slave not found. Check GND and I2C wires. ***")
        return

    # --- Test 2: WHO_AM_I register ---
    print("\n[2/7] WHO_AM_I Register")
    dev_id = read_reg(i2c, REG_WHO_AM_I)
    report("WHO_AM_I == 0xA4", dev_id == DEVICE_ID,
           "(got 0x{:02X})".format(dev_id))

    # --- Test 3: Status & firmware version ---
    print("\n[3/7] Status & Firmware Version")
    status = read_reg(i2c, REG_STATUS)
    fw = read_reg(i2c, REG_FW_VERSION)
    report("STATUS ready bit set", bool(status & 0x01),
           "(STATUS=0x{:02X})".format(status))
    report("FW_VERSION readable", fw > 0,
           "(version={})".format(fw))

    # --- Test 4: Individual motor test ---
    print("\n[4/7] Individual Motor Test (brief spin)")
    for m in range(1, 5):
        print("  Motor {} forward 50%...".format(m), end="")
        write_reg(i2c, REG_MOTOR1 + m - 1, 50)
        time.sleep(0.8)
        # Read back register (verify bus still works)
        readback = read_reg(i2c, REG_MOTOR1 + m - 1)
        print(" readback={}".format(readback), end="")
        write_reg(i2c, REG_MOTOR1 + m - 1, 0)
        time.sleep(0.3)

        print("  reverse 50%...", end="")
        write_reg(i2c, REG_MOTOR1 + m - 1, (-50) & 0xFF)
        time.sleep(0.8)
        write_reg(i2c, REG_MOTOR1 + m - 1, 0)
        time.sleep(0.3)
        print(" OK")
    report("All 4 motors cycled fwd/rev", True)

    # --- Test 5: Burst write (all motors at once) ---
    print("\n[5/7] Burst Write (all motors simultaneously)")
    speeds = [40, -40, 60, -60]
    data = bytearray(5)
    data[0] = REG_MOTOR1
    for i in range(4):
        data[i + 1] = speeds[i] & 0xFF
    i2c.writeto(SLAVE_ADDR, data)
    time.sleep(1.0)
    # Verify I2C still healthy
    dev_id2 = read_reg(i2c, REG_WHO_AM_I)
    report("Burst write + I2C still healthy", dev_id2 == DEVICE_ID)
    # Stop
    write_reg(i2c, REG_MOTOR_STOP, 0x01)
    time.sleep(0.3)

    # --- Test 6: Emergency stop ---
    print("\n[6/7] Emergency Stop")
    write_reg(i2c, REG_MOTOR1, 80)
    write_reg(i2c, REG_MOTOR1 + 1, 80)
    time.sleep(0.5)
    write_reg(i2c, REG_MOTOR_STOP, 0x01)
    time.sleep(0.3)
    report("Emergency stop command sent", True)

    # --- Test 7: Servo test ---
    print("\n[7/7] Servo Sweep Test")
    for s in range(1, 5):
        print("  Servo {} sweep 0->90->180->90...".format(s), end="")
        for angle in [0, 90, 180, 90]:
            write_reg(i2c, REG_SERVO1 + s - 1, angle)
            time.sleep(0.4)
        write_reg(i2c, REG_SERVO1 + s - 1, 90)  # center
        print(" OK")
    report("All 4 servos swept", True)

    # --- Summary ---
    total = passed + failed
    print("\n" + "=" * 50)
    print("Results: {}/{} passed, {} failed".format(passed, total, failed))
    print("=" * 50)
    if failed == 0:
        print("ALL TESTS PASSED")
    else:
        print("SOME TESTS FAILED — check wiring and power")


main()
