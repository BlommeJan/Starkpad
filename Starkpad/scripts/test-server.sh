#!/bin/bash
# Test StarkPad Web UI locally

echo "═══════════════════════════════════════════════════════════════════════════════"
echo "  Testing StarkPad Web UI"
echo "═══════════════════════════════════════════════════════════════════════════════"
echo ""

# Check dependencies
echo "Checking Python dependencies..."
if ! python3 -c "import fastapi, uvicorn, pydantic" 2>/dev/null; then
    echo "❌ Dependencies not installed"
    echo "Run: pip3 install --break-system-packages -r requirements.txt"
    exit 1
fi
echo "✓ Dependencies OK"

# Check .env file
echo "Checking .env configuration..."
if [ ! -f .env ]; then
    echo "⚠️  .env file not found, using defaults"
    echo "   Username: admin"
    echo "   Password: starkpad123"
else
    echo "✓ .env file found"
    chmod 600 .env
    source .env 2>/dev/null || true
    echo "   Username: ${WEB_UI_USERNAME:-admin}"
    echo "   Password: ${WEB_UI_PASSWORD:-starkpad123}"
fi

# Check config files
echo ""
echo "Checking configuration files..."
if [ ! -f "/home/arduino/Starkpad/lv_port_linux/ui-config/config.json" ]; then
    echo "❌ config.json not found"
    exit 1
fi
echo "✓ Config files OK"

# Check icons
echo ""
echo "Checking icons..."
ICON_COUNT=$(ls /home/arduino/Starkpad/lv_port_linux/assets/icons/*.png 2>/dev/null | wc -l)
echo "✓ Found $ICON_COUNT icons"

# Start server
echo ""
echo "═══════════════════════════════════════════════════════════════════════════════"
echo "Starting test server on port 8000..."
echo "═══════════════════════════════════════════════════════════════════════════════"
echo ""
echo "Access at: http://starkpad-uno-q.local:8000"
echo "           http://localhost:8000"
echo ""
echo "Login with:"
echo "  Username: ${WEB_UI_USERNAME:-admin}"
echo "  Password: ${WEB_UI_PASSWORD:-starkpad123}"
echo ""
echo "Press Ctrl+C to stop"
echo ""

cd /home/arduino/Starkpad/web-server
python3 -m uvicorn server:app --host 0.0.0.0 --port 8000 --reload
