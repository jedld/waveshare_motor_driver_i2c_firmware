#!/usr/bin/env bash
#
# flash_and_test.sh — Build, flash, and run basic tests on the
# Waveshare Pico Motor Driver board.
#
# Usage: ./scripts/flash_and_test.sh
#
# Requirements:
#   - Board in BOOTSEL mode (hold BOOTSEL, plug USB) OR already flashed
#   - PICO_SDK_PATH set in environment
#   - arm-none-eabi-gcc, cmake installed
#   - python3 with pyserial installed
#
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$PROJECT_DIR/build"
UF2_FILE="$BUILD_DIR/pico_motor_driver_slave.uf2"
TEST_SCRIPT="$SCRIPT_DIR/test_board.py"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

info()  { echo -e "${GREEN}[INFO]${NC} $*"; }
warn()  { echo -e "${YELLOW}[WARN]${NC} $*"; }
error() { echo -e "${RED}[FAIL]${NC} $*"; }

# ── Step 1: Build firmware ─────────────────────────────────────────
info "Building firmware..."
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

if [ ! -f "$BUILD_DIR/Makefile" ]; then
    cmake "$PROJECT_DIR" -DPICO_SDK_PATH="${PICO_SDK_PATH:-/home/jedld/workspace/pico-sdk}"
fi

make -j"$(nproc)" 2>&1 | tail -5

if [ ! -f "$UF2_FILE" ]; then
    error "Build failed — UF2 file not found"
    exit 1
fi
info "Firmware built: $UF2_FILE ($(stat -c%s "$UF2_FILE") bytes)"

# ── Step 2: Flash firmware ─────────────────────────────────────────

# Try the 1200-baud trick to reboot into BOOTSEL without manual button press.
# Opening a serial port at 1200 baud then closing it triggers the RP2350
# USB CDC bootloader reset.
reboot_to_bootsel() {
    local port=""
    for p in /dev/ttyACM*; do
        [ -e "$p" ] && port="$p" && break
    done
    if [ -z "$port" ]; then
        return 1
    fi
    info "Sending 1200-baud reset on $port ..."
    stty -F "$port" 1200 2>/dev/null || true
    # Open and immediately close at 1200 baud
    exec 3<>"$port"
    exec 3>&-
    sleep 2
    return 0
}

info "Looking for RP2350 BOOTSEL drive..."

UF2_MOUNT=""
for mount_dir in /media/"$USER"/RP2350 /media/"$USER"/RPI-RP2 /run/media/"$USER"/RP2350 /run/media/"$USER"/RPI-RP2; do
    if [ -d "$mount_dir" ] && [ -f "$mount_dir/INFO_UF2.TXT" ]; then
        UF2_MOUNT="$mount_dir"
        break
    fi
done

# If not already in BOOTSEL, try the 1200-baud trick
if [ -z "$UF2_MOUNT" ]; then
    if reboot_to_bootsel; then
        info "Waiting for BOOTSEL drive to appear..."
        for i in $(seq 1 10); do
            for mount_dir in /media/"$USER"/RP2350 /media/"$USER"/RPI-RP2 /run/media/"$USER"/RP2350 /run/media/"$USER"/RPI-RP2; do
                if [ -d "$mount_dir" ] && [ -f "$mount_dir/INFO_UF2.TXT" ]; then
                    UF2_MOUNT="$mount_dir"
                    break 2
                fi
            done
            sleep 1
            printf "."
        done
        echo ""
    fi
fi

if [ -z "$UF2_MOUNT" ]; then
    warn "No BOOTSEL drive found (1200-baud trick may not be supported)."
    warn "Either the board is already flashed, or manually enter BOOTSEL:"
    warn "  1. Hold BOOTSEL button"
    warn "  2. Plug in USB (or press RESET while holding BOOTSEL)"
    warn "  3. Release BOOTSEL"
    warn ""
    warn "Skipping flash — proceeding to test..."
else
    info "Found BOOTSEL drive at: $UF2_MOUNT"
    cp "$UF2_FILE" "$UF2_MOUNT/"
    info "Firmware copied. Board will reboot automatically..."
    sleep 3
fi

# ── Step 3: Wait for serial port ───────────────────────────────────
info "Waiting for USB serial port..."

SERIAL_PORT=""
for i in $(seq 1 15); do
    # Look for Pico serial ports
    for port in /dev/ttyACM*; do
        if [ -e "$port" ]; then
            SERIAL_PORT="$port"
            break 2
        fi
    done
    sleep 1
    printf "."
done
echo ""

if [ -z "$SERIAL_PORT" ]; then
    error "No USB serial port found after 15 seconds."
    error "Check that the firmware booted (LED should be blinking)."
    exit 1
fi
info "Serial port found: $SERIAL_PORT"

# ── Step 4: Run tests ──────────────────────────────────────────────
info "Running board tests..."
python3 "$TEST_SCRIPT" "$SERIAL_PORT"
