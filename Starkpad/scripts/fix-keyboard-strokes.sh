#!/bin/bash
#
# Fix for Starkpad Keyboard Strokes Not Working
# 
# Problem: arduino-router service is blocking /dev/ttyHS1
# Solution: Stop and disable arduino-router, restart Starkpad
#

echo "=========================================="
echo "  Starkpad Keyboard Fix"
echo "=========================================="
echo ""

# Check if arduino-router is running
if systemctl is-active --quiet arduino-router; then
    echo "✗ arduino-router is RUNNING (blocking /dev/ttyHS1)"
    echo "  Stopping arduino-router..."
    sudo systemctl stop arduino-router
    
    if [ $? -eq 0 ]; then
        echo "✓ arduino-router stopped"
    else
        echo "✗ Failed to stop arduino-router (need sudo)"
        exit 1
    fi
else
    echo "✓ arduino-router is already stopped"
fi

# Check if arduino-router is enabled (auto-starts on boot)
if systemctl is-enabled --quiet arduino-router 2>/dev/null; then
    echo ""
    echo "arduino-router is set to auto-start on boot."
    echo "Do you want to disable it? (y/n)"
    read -r response
    if [[ "$response" =~ ^[Yy]$ ]]; then
        sudo systemctl disable arduino-router
        echo "✓ arduino-router disabled (won't auto-start)"
    fi
fi

echo ""
echo "=========================================="
echo "  Status Check"
echo "=========================================="

# Check serial port
if [ -c /dev/ttyHS1 ]; then
    echo "✓ /dev/ttyHS1 exists"
    ls -l /dev/ttyHS1
else
    echo "✗ /dev/ttyHS1 not found!"
fi

# Check permissions
if [ -w /dev/ttyHS1 ]; then
    echo "✓ /dev/ttyHS1 is writable"
else
    echo "✗ /dev/ttyHS1 is not writable (fixing permissions...)"
    sudo chmod 666 /dev/ttyHS1
fi

# Check if lvglsim is running
if pgrep -x lvglsim > /dev/null; then
    echo "✓ lvglsim is running"
    echo ""
    echo "You should now be able to send keystrokes!"
    echo "Try pressing keys in the Starkpad UI."
else
    echo "✗ lvglsim is not running"
    echo ""
    echo "Start Starkpad with:"
    echo "  cd /home/arduino/Starkpad/lv_port_linux"
    echo "  ./build-sdl/bin/lvglsim"
fi

echo ""
echo "=========================================="
echo "  Troubleshooting"
echo "=========================================="
echo ""
echo "If keys still don't work, check:"
echo "1. MCU firmware: uno-q-echo/echobridgetoserial.ino"
echo "2. RP2040 firmware: shidp_receiver/shidp_receiver.ino"
echo "3. Wiring: MCU Pin 1 TX → RP2040 D7 RX"
echo ""
echo "Manual test:"
echo "  cd /home/arduino/Starkpad"
echo "  sudo python3 send_shidp.py"
echo ""
