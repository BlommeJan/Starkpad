#!/bin/bash
# Setup mDNS (Avahi) for starkpad-uno-q.local

echo "Setting up mDNS for StarkPad Web UI..."

# Install Avahi
echo "Installing Avahi daemon..."
sudo apt-get update
sudo apt-get install -y avahi-daemon avahi-utils

# Set hostname
echo "Setting hostname to starkpad-uno-q..."
echo "starkpad-uno-q" | sudo tee /etc/hostname
sudo hostnamectl set-hostname starkpad-uno-q

# Create Avahi service file
echo "Creating Avahi service file..."
sudo tee /etc/avahi/services/starkpad-web.service > /dev/null << 'EOF'
<?xml version="1.0" standalone='no'?>
<!DOCTYPE service-group SYSTEM "avahi-service.dtd">
<service-group>
  <name>StarkPad Configuration</name>
  <service>
    <type>_http._tcp</type>
    <port>80</port>
  </service>
</service-group>
EOF

# Restart Avahi
echo "Restarting Avahi daemon..."
sudo systemctl restart avahi-daemon
sudo systemctl enable avahi-daemon

# Verify
echo ""
echo "mDNS setup complete!"
echo "Device should be accessible at: http://starkpad-uno-q.local"
echo ""
echo "Testing mDNS resolution..."
avahi-browse -a -t -r | grep starkpad || echo "Note: May need to wait a few seconds for mDNS to propagate"
