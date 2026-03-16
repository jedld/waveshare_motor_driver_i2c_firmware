# Waveshare Pico Motor Driver — I2C Slave Firmware

Firmware that turns a **Waveshare Pico Motor Driver** board into an **I2C slave
peripheral**, controllable from a second Pi Pico 2 (e.g. on a **Cytron ROBO Pico**
board). This gives the master Pico access to **4 DC motors** and **4 servo channels**
over a simple two-wire I2C connection via a Grove port.

## Features

- **4 DC motor channels** (2× TB6612FNG, bidirectional, 0-100% speed)
- **4 servo channels** (0-180°, on PCA9685 channels 12-15)
- **I2C slave** at address `0x55` (400 kHz fast mode)
- **Register-based protocol** — simple, low-latency single-byte writes
- **Burst writes** — set all 4 motors in one I2C transaction
- **Emergency stop** register
- **MicroPython client library** included for the master

## Hardware

| Board | Role | MCU |
|-------|------|-----|
| [Waveshare Pico Motor Driver](https://www.waveshare.com/wiki/Pico-Motor-Driver) | Slave (motor controller) | Pi Pico 2 (RP2350) |
| [Cytron ROBO Pico](https://www.cytron.io/p-robo-pico) | Master (main controller) | Pi Pico 2 (RP2350) |

### Internal Architecture (Waveshare board)

```
Pi Pico 2 (Slave)
  ├── I2C0 (GP0/GP1) ──→ PCA9685 ──→ TB6612FNG #1 (Motor A, B)
  │                          └────→ TB6612FNG #2 (Motor C, D)
  │                          └────→ Servo CH12-CH15
  │
  └── I2C1 (GP14/GP15) ←── External I2C bus ←── Master Pico
```

## Wiring Guide

### Connections: Cytron ROBO Pico ↔ Waveshare Motor Driver

You need **4 wires** from a Grove I2C port on the ROBO Pico to the breakout
header pins on the Waveshare Motor Driver board.

#### Option A: Using a Grove-to-Female-Dupont cable (recommended)

Cut or use a Grove breakout cable. Connect to the **ROBO Pico Grove port 1
(GP0/GP1)** — this is the I2C-capable Grove port.

| Grove Wire | ROBO Pico Pin | →  | Waveshare Motor Driver Pin | Function |
|------------|---------------|-----|---------------------------|----------|
| Yellow     | GP1 (SCL)     | →  | GP15 (physical pin 20)    | I2C SCL  |
| White      | GP0 (SDA)     | →  | GP14 (physical pin 19)    | I2C SDA  |
| Red        | 3V3           | →  | 3V3 (physical pin 36)     | Power    |
| Black      | GND           | →  | GND (physical pin 18/38)  | Ground   |

> **Note:** The 3V3 connection is optional if both boards have independent power.
> The **GND connection is mandatory** — both boards must share a common ground.

#### Option B: Direct wire connections

If not using a Grove cable, connect with female-to-female jumper wires:

```
Cytron ROBO Pico                Waveshare Pico Motor Driver
┌─────────────────┐             ┌─────────────────────────┐
│                  │             │                         │
│  GP0 (pin 1) ───────SDA──────── GP14 (pin 19)          │
│  GP1 (pin 2) ───────SCL──────── GP15 (pin 20)          │
│  GND (pin 3) ───────GND──────── GND  (pin 18)          │
│  3V3 (pin 36)───────3V3──────── 3V3  (pin 36) optional │
│                  │             │                         │
└─────────────────┘             └─────────────────────────┘
```

#### Using a different Grove port on the ROBO Pico

Any I2C-capable Grove port works. Update the master code accordingly:

| Grove Port | GPIO Pins | I2C Peripheral | MicroPython Init |
|-----------|-----------|---------------|------------------|
| Grove 1   | GP0/GP1   | I2C0          | `I2C(0, sda=Pin(0), scl=Pin(1), freq=400_000)` |
| Grove 3   | GP4/GP5   | I2C1          | `I2C(1, sda=Pin(4), scl=Pin(5), freq=400_000)` |
| Grove 4   | GP6/GP7   | I2C1          | `I2C(1, sda=Pin(6), scl=Pin(7), freq=400_000)` |

### Motor & Servo Connections (Waveshare board)

Connect motors and servos to the Waveshare Pico Motor Driver's screw terminals
and servo headers as shown in the
[Waveshare wiki](https://www.waveshare.com/wiki/Pico-Motor-Driver).

- **Motor A-D**: Screw terminals on the board edge
- **Servo 1-4**: Connect to breakout pins on PCA9685 channels 12-15
- **Power**: 6-12V via the VIN screw terminal

### Power

- The Waveshare Motor Driver board needs **6-12V** via the VIN terminal for motors
- The onboard 5V regulator powers the Pico and PCA9685
- The ROBO Pico is powered separately via USB or its own power source
- **Both boards must share a common GND**

## Building the Slave Firmware

### Prerequisites

- [Raspberry Pi Pico SDK 2.0+](https://github.com/raspberrypi/pico-sdk) (for RP2350 support)
- CMake 3.13+
- ARM GCC toolchain (`arm-none-eabi-gcc`)

### Build

```bash
# Set your SDK path
export PICO_SDK_PATH=/path/to/pico-sdk

# Build
mkdir build && cd build
cmake ..
make -j$(nproc)
```

This produces `pico_motor_driver_slave.uf2`.

### Flash

1. Hold the **BOOTSEL** button on the Pico 2 on the Waveshare board
2. Connect it to your computer via USB
3. Release BOOTSEL — a `RPI-RP2` drive appears
4. Copy `build/pico_motor_driver_slave.uf2` to the drive
5. The Pico reboots automatically and the LED begins blinking (heartbeat)

## Master Setup (Cytron ROBO Pico)

The master Pico 2 runs **MicroPython**. Flash the
[MicroPython firmware for Pico 2](https://micropython.org/download/RPI_PICO2/)
onto it.

### Upload the client library

Copy these files to the master Pico 2 (via Thonny, mpremote, etc.):

- `master/pico_motor_client.py` → root of the Pico filesystem
- `master/example.py` → root of the Pico filesystem (optional)

### Quick Start

```python
from machine import I2C, Pin
from pico_motor_client import PicoMotorDriver

# Initialize I2C on Grove port 1 (GP0/GP1)
i2c = I2C(0, sda=Pin(0), scl=Pin(1), freq=400_000)
driver = PicoMotorDriver(i2c)

# Motor control: -100 (full reverse) to +100 (full forward)
driver.set_motor(1, 75)     # Motor A forward 75%
driver.set_motor(2, -50)    # Motor B reverse 50%
driver.set_motor(3, 0)      # Motor C stop

# Set all 4 motors at once (lower latency)
driver.set_motors([60, 60, -60, -60])

# Servo control: 0-180 degrees
driver.set_servo(1, 90)
driver.set_servo(2, 45)

# Emergency stop
driver.stop_all()
```

## I2C Register Map

Slave address: **0x55**

| Register | Name       | R/W | Description |
|----------|------------|-----|-------------|
| `0x00`   | WHO_AM_I   | R   | Device ID — returns `0xA4` |
| `0x01`   | STATUS     | R   | Bit 0: ready |
| `0x02`   | FW_VERSION | R   | Firmware version (`0x01`) |
| `0x10`   | MOTOR1     | R/W | Motor A speed (int8: -100 to +100) |
| `0x11`   | MOTOR2     | R/W | Motor B speed |
| `0x12`   | MOTOR3     | R/W | Motor C speed |
| `0x13`   | MOTOR4     | R/W | Motor D speed |
| `0x20`   | SERVO1     | R/W | Servo 1 angle (0-180°) |
| `0x21`   | SERVO2     | R/W | Servo 2 angle |
| `0x22`   | SERVO3     | R/W | Servo 3 angle |
| `0x23`   | SERVO4     | R/W | Servo 4 angle |
| `0x30`   | MOTOR_STOP | W   | Write any value → emergency stop all motors |

**Speed encoding:** Signed 8-bit two's complement.
`+100` = 0x64 (full forward), `-100` = 0x9C (full reverse), `0` = stop.

**Burst writes:** Writing to `0x10` with 4 data bytes sets all 4 motors in one
transaction (auto-incrementing register address).

## PCA9685 Channel Mapping

| PCA9685 Channel | TB6612FNG Pin | Motor |
|----------------|---------------|-------|
| CH0  | AIN2 (FWD) | Motor A |
| CH1  | AIN1 (REV) | Motor A |
| CH2  | PWMA       | Motor A |
| CH3  | PWMB       | Motor B |
| CH4  | BIN2 (REV) | Motor B |
| CH5  | BIN1 (FWD) | Motor B |
| CH6  | AIN2 (FWD) | Motor C |
| CH7  | AIN1 (REV) | Motor C |
| CH8  | PWMA       | Motor C |
| CH9  | PWMB       | Motor D |
| CH10 | BIN2 (REV) | Motor D |
| CH11 | BIN1 (FWD) | Motor D |
| CH12 | —          | Servo 1 |
| CH13 | —          | Servo 2 |
| CH14 | —          | Servo 3 |
| CH15 | —          | Servo 4 |

> **Note:** The PCA9685 runs at 50Hz to support both motor PWM and servo pulse
> control simultaneously. Motors work well at 50Hz with the TB6612FNG.

## Troubleshooting

- **I2C scan doesn't find 0x55**: Check wiring (SDA↔SDA, SCL↔SCL), verify
  common GND, and confirm the slave firmware is flashed and LED is blinking.
- **Motors don't spin**: Verify 6-12V power on the VIN terminal, check motor
  wire connections to the screw terminals.
- **Wrong motor direction**: Swap the two motor wires on the screw terminal, or
  negate the speed value in software.
- **Servos jitter**: Ensure adequate power supply; servos draw significant current.

## Project Structure

```
pico-motor-driver/
├── CMakeLists.txt              # Build configuration
├── pico_sdk_import.cmake       # Pico SDK locator
├── src/
│   ├── main.c                  # Entry point, main loop
│   ├── i2c_registers.h         # Register map definitions
│   ├── i2c_slave_handler.h     # I2C slave interface
│   ├── i2c_slave_handler.c     # I2C slave ISR + update processing
│   ├── motor_control.h         # Motor/servo control interface
│   ├── motor_control.c         # PCA9685 → TB6612FNG motor logic
│   ├── pca9685.h               # PCA9685 PWM driver
│   └── pca9685.c               # PCA9685 I2C register manipulation
├── master/
│   ├── pico_motor_client.py    # MicroPython client library
│   └── example.py              # Demo script
└── README.md
```

## License

MIT
