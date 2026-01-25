#!/bin/bash
# StarkPad Web UI Verification Script

echo "═══════════════════════════════════════════════════════════"
echo "  StarkPad Web Config UI - Verification Script"
echo "═══════════════════════════════════════════════════════════"
echo ""

AUTH="admin:starkpad123"
BASE_URL="http://localhost"

# Colors
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

check_service() {
    echo -n "Checking service status... "
    if systemctl is-active --quiet starkpad-webui.service; then
        echo -e "${GREEN}✓ Running${NC}"
        return 0
    else
        echo -e "${RED}✗ Not running${NC}"
        return 1
    fi
}

check_endpoint() {
    local name=$1
    local endpoint=$2
    local expected=$3
    
    echo -n "Testing $name... "
    response=$(curl -s -u "$AUTH" "$BASE_URL$endpoint" -w "\n%{http_code}")
    http_code=$(echo "$response" | tail -n1)
    body=$(echo "$response" | head -n-1)
    
    if [ "$http_code" = "200" ]; then
        if [ -n "$expected" ]; then
            if echo "$body" | grep -q "$expected"; then
                echo -e "${GREEN}✓ OK${NC} (HTTP $http_code)"
                return 0
            else
                echo -e "${YELLOW}⚠ Response missing expected content${NC}"
                return 1
            fi
        else
            echo -e "${GREEN}✓ OK${NC} (HTTP $http_code)"
            return 0
        fi
    else
        echo -e "${RED}✗ Failed${NC} (HTTP $http_code)"
        return 1
    fi
}

check_file() {
    local name=$1
    local path=$2
    local expected=$3
    
    echo -n "Checking $name... "
    
    if [ ! -f "$path" ]; then
        echo -e "${RED}✗ File not found${NC}"
        return 1
    fi
    
    if [ -n "$expected" ]; then
        if grep -q "$expected" "$path"; then
            echo -e "${GREEN}✓ OK${NC}"
            return 0
        else
            echo -e "${YELLOW}⚠ Expected content not found${NC}"
            return 1
        fi
    else
        echo -e "${GREEN}✓ Exists${NC}"
        return 0
    fi
}

# Run checks
echo "1. SERVICE HEALTH"
echo "─────────────────────────────────────────────────────────"
check_service
echo ""

echo "2. BACKEND FILES"
echo "─────────────────────────────────────────────────────────"
check_file "server.py" "/home/arduino/Starkpad/web-server/server.py" "FastAPI"
check_file "config.json" "/home/arduino/Starkpad/lv_port_linux/ui-config/config.json" "settings"
check_file "en-US layout" "/home/arduino/Starkpad/lv_port_linux/ui-config/kb-layouts/en-US.json" "page1"
echo ""

echo "3. FRONTEND FILES"
echo "─────────────────────────────────────────────────────────"
check_file "index.html" "/home/arduino/Starkpad/web-server/static/index.html" "StarkPad Configuration"
check_file "app.js" "/home/arduino/Starkpad/web-server/static/js/app.js" "Global application state"
check_file "key-editor.js" "/home/arduino/Starkpad/web-server/static/js/key-editor.js" "renderKeyEditor"
check_file "icon-picker.js" "/home/arduino/Starkpad/web-server/static/js/icon-picker.js" "openIconPicker"
check_file "styles.css" "/home/arduino/Starkpad/web-server/static/css/styles.css" "StarkPad Dark Theme"
echo ""

echo "4. API ENDPOINTS"
echo "─────────────────────────────────────────────────────────"
check_endpoint "Main page" "/" "<!DOCTYPE html>"
check_endpoint "Capabilities API" "/api/capabilities" "actionTypes"
check_endpoint "Icons API" "/api/icons" "total"
check_endpoint "Config API" "/api/config" "settings"
check_endpoint "Status API" "/api/status" "config_applied"
echo ""

echo "5. STATIC FILES"
echo "─────────────────────────────────────────────────────────"
check_endpoint "app.js" "/static/js/app.js" "Global application state"
check_endpoint "styles.css" "/static/css/styles.css" "StarkPad Dark Theme"
echo ""

echo "6. FILE SIZES"
echo "─────────────────────────────────────────────────────────"
app_js_size=$(wc -c < /home/arduino/Starkpad/web-server/static/js/app.js)
echo -n "app.js size: "
if [ "$app_js_size" -gt 10000 ]; then
    echo -e "${GREEN}✓ $app_js_size bytes${NC} (>10KB = good)"
else
    echo -e "${RED}✗ $app_js_size bytes${NC} (too small!)"
fi

icon_count=$(ls /home/arduino/Starkpad/lv_port_linux/assets/icons/*.png 2>/dev/null | wc -l)
echo -n "Icon count: "
if [ "$icon_count" -gt 2000 ]; then
    echo -e "${GREEN}✓ $icon_count icons${NC}"
else
    echo -e "${YELLOW}⚠ $icon_count icons${NC} (expected >2000)"
fi
echo ""

echo "═══════════════════════════════════════════════════════════"
echo "  Verification Complete!"
echo "═══════════════════════════════════════════════════════════"
echo ""
echo "Access the UI at:"
echo "  → http://starkpad-uno-q.local/"
echo "  → http://localhost/"
echo ""
echo "Login credentials:"
echo "  Username: admin"
echo "  Password: starkpad123"
echo ""
