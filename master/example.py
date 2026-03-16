"""
Example: Control Waveshare Pico Motor Driver from Cytron ROBO Pico.

Wiring: Connect ROBO Pico Grove I2C port (GP0/GP1) to the Waveshare
Motor Driver breakout pins (GP14/GP15) — see README for details.

Upload this file and pico_motor_client.py to the master Pico 2.
"""

from machine import I2C, Pin
import time
from pico_motor_client import PicoMotorDriver

# --- Initialize I2C master on Grove port (GP0=SDA, GP1=SCL) ---
i2c = I2C(0, sda=Pin(0), scl=Pin(1), freq=400_000)

# --- Connect to motor driver slave ---
print("Scanning I2C bus...")
devices = i2c.scan()
print("Found devices:", ["0x{:02X}".format(d) for d in devices])

driver = PicoMotorDriver(i2c)
print("Motor driver connected! FW version:", driver.firmware_version())

# --- Demo: Test all motors ---
print("\n--- Motor Test ---")
for motor in range(1, 5):
    print(f"Motor {motor} forward 60%")
    driver.set_motor(motor, 60)
    time.sleep(1)

    print(f"Motor {motor} reverse 40%")
    driver.set_motor(motor, -40)
    time.sleep(1)

    print(f"Motor {motor} stop")
    driver.set_motor(motor, 0)
    time.sleep(0.5)

# --- Demo: Test all servos ---
print("\n--- Servo Test ---")
for servo in range(1, 5):
    print(f"Servo {servo} -> 0°")
    driver.set_servo(servo, 0)
    time.sleep(0.5)

    print(f"Servo {servo} -> 90°")
    driver.set_servo(servo, 90)
    time.sleep(0.5)

    print(f"Servo {servo} -> 180°")
    driver.set_servo(servo, 180)
    time.sleep(0.5)

    print(f"Servo {servo} -> 90°")
    driver.set_servo(servo, 90)
    time.sleep(0.5)

# --- Demo: Burst set all motors at once ---
print("\n--- Burst Motor Test ---")
print("All motors forward 50%")
driver.set_motors([50, 50, 50, 50])
time.sleep(2)

print("All motors reverse 30%")
driver.set_motors([-30, -30, -30, -30])
time.sleep(2)

# --- Emergency stop ---
print("\nEmergency stop!")
driver.stop_all()

print("\nDone.")
