#!/bin/bash
# Test SHIDP via RouterBridge
# Run this on the UNO Q Linux to test the full chain:
# Linux → RouterBridge → MCU → Serial TX → RP2040 → USB HID → PC

echo "=== SHIDP RouterBridge Test ==="
echo ""

# Check if arduino-router is running
if ! systemctl is-active --quiet arduino-router; then
    echo "ERROR: arduino-router is not running!"
    echo "Start it with: sudo systemctl start arduino-router"
    exit 1
fi
echo "✓ arduino-router is running"

# Check if arduino-bridge CLI is available
if ! command -v arduino-bridge &> /dev/null; then
    echo "ERROR: arduino-bridge command not found!"
    exit 1
fi
echo "✓ arduino-bridge CLI is available"

echo ""
echo "=== Test 1: Bridge Echo Test ==="
echo "Sending echo test to MCU (should blink LED)..."
arduino-bridge notify echo "test"
sleep 0.5
echo "✓ Echo sent (check if MCU LED blinked)"

echo ""
echo "=== Test 2: SHIDP Key Tap Test ==="
echo "This will send a key press to your PC via the RP2040!"
echo ""
echo "Make sure:"
echo "  1. RP2040 is connected to your PC via USB"
echo "  2. UNO Q TX (Pin 1) is wired to RP2040 RX (D7)"
echo "  3. UNO Q GND is wired to RP2040 GND"
echo "  4. A text editor or notepad is focused on your PC"
echo ""
read -p "Press Enter to send 'A' key, or Ctrl+C to cancel..."

# SHIDP frame for key 'A' tap:
# Byte 0: SYNC = 0xAA
# Byte 1: TYPE = 0x01 (KEY)
# Byte 2: ACTION = 0x00 (TAP)
# Byte 3: P1 = 0x00 (no modifiers)
# Byte 4: P2 = 0x04 (HID keycode for 'A')
# Byte 5: P3 = 0x00
# Byte 6: P4 = 0x00
# Byte 7: CHECKSUM = XOR of bytes 0-6 = 0xAA ^ 0x01 ^ 0x00 ^ 0x00 ^ 0x04 ^ 0x00 ^ 0x00 = 0xAF
FRAME_A="AA010000040000AF"

echo "Sending SHIDP frame: $FRAME_A"
arduino-bridge notify shidp "$FRAME_A"
echo "✓ Frame sent! Check if 'a' appeared in your text editor."

echo ""
echo "=== Test 3: SHIDP Ctrl+A Test ==="
read -p "Press Enter to send Ctrl+A (select all), or Ctrl+C to cancel..."

# SHIDP frame for Ctrl+A tap:
# Byte 0: SYNC = 0xAA
# Byte 1: TYPE = 0x01 (KEY)
# Byte 2: ACTION = 0x00 (TAP)
# Byte 3: P1 = 0x01 (LCTRL modifier)
# Byte 4: P2 = 0x04 (HID keycode for 'A')
# Byte 5: P3 = 0x00
# Byte 6: P4 = 0x00
# Byte 7: CHECKSUM = 0xAA ^ 0x01 ^ 0x00 ^ 0x01 ^ 0x04 ^ 0x00 ^ 0x00 = 0xAE
FRAME_CTRL_A="AA010001040000AE"

echo "Sending SHIDP frame: $FRAME_CTRL_A"
arduino-bridge notify shidp "$FRAME_CTRL_A"
echo "✓ Frame sent! Check if text was selected."

echo ""
echo "=== Tests Complete ==="
echo "If the keys appeared on your PC, the full chain is working!"
