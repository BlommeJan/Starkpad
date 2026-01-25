#!/bin/bash
# Install StarkPad Web UI systemd service

echo "Installing StarkPad Web UI service..."

# Check if running as root
if [ "$EUID" -ne 0 ]; then 
    echo "Please run with sudo"
    exit 1
fi

# Install Python dependencies
echo "Installing Python dependencies..."
pip3 install -r /home/arduino/Starkpad/web-server/requirements.txt

# Copy service file
echo "Installing systemd service..."
cp /home/arduino/Starkpad/web-server/starkpad-webui.service /etc/systemd/system/

# Reload systemd
echo "Reloading systemd..."
systemctl daemon-reload

# Enable service
echo "Enabling service..."
systemctl enable starkpad-webui

# Start service
echo "Starting service..."
systemctl start starkpad-webui

# Check status
echo ""
echo "Service installed and started!"
echo "Checking status..."
systemctl status starkpad-webui --no-pager

echo ""
echo "Installation complete!"
echo "Web UI should be accessible at: http://starkpad-uno-q.local"
echo ""
echo "Useful commands:"
echo "  sudo systemctl status starkpad-webui   - Check service status"
echo "  sudo systemctl restart starkpad-webui  - Restart service"
echo "  sudo systemctl stop starkpad-webui     - Stop service"
echo "  sudo journalctl -u starkpad-webui -f   - View logs"
