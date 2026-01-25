#!/bin/bash
#
# Starkpad - Dependency Installation Script
# Installs all system and Python dependencies needed to run the entire project
#

set -e  # Exit on error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

# Progress indicators
CHECKMARK="${GREEN}✓${NC}"
CROSS="${RED}✗${NC}"
ARROW="${CYAN}→${NC}"

# Script info
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

print_header() {
    echo -e "\n${CYAN}╔════════════════════════════════════════════════════════╗${NC}"
    echo -e "${CYAN}║${NC}  ${BLUE}Starkpad Dependency Installation${NC}                 ${CYAN}║${NC}"
    echo -e "${CYAN}╚════════════════════════════════════════════════════════╝${NC}\n"
}

print_section() {
    echo -e "\n${BLUE}▶ $1${NC}"
    echo -e "${BLUE}──────────────────────────────────────────────────${NC}"
}

print_success() {
    echo -e "  ${CHECKMARK} $1"
}

print_error() {
    echo -e "  ${CROSS} $1"
}

print_info() {
    echo -e "  ${ARROW} $1"
}

# Check if running as root
if [ "$EUID" -eq 0 ]; then
    echo -e "${RED}Error: Do not run this script as root (sudo).${NC}"
    echo -e "The script will prompt for sudo when needed."
    exit 1
fi

# Detect OS
detect_os() {
    if [ -f /etc/os-release ]; then
        . /etc/os-release
        OS=$NAME
        VER=$VERSION_ID
    else
        OS=$(uname -s)
        VER=$(uname -r)
    fi
}

print_header

print_section "System Information"
detect_os
print_info "Operating System: $OS"
print_info "Version: $VER"
print_info "Project Root: $PROJECT_ROOT"

# Check for supported OS
if [[ ! "$OS" =~ (Ubuntu|Debian|Linux) ]]; then
    print_error "This script is optimized for Debian/Ubuntu-based systems."
    echo -e "  ${YELLOW}You may need to manually install dependencies.${NC}"
    read -p "Continue anyway? (y/N) " -n 1 -r
    echo
    if [[ ! $REPLY =~ ^[Yy]$ ]]; then
        exit 1
    fi
fi

# Update package list
print_section "Updating Package Lists"
print_info "Running apt update..."
sudo apt update -qq
print_success "Package lists updated"

# Install system dependencies
print_section "Installing System Dependencies"

SYSTEM_PACKAGES=(
    # Build essentials
    "build-essential"
    "cmake"
    "pkg-config"
    "git"
    
    # SDL2 (for LVGL Linux port)
    "libsdl2-dev"
    "libsdl2-image-dev"
    "libsdl2-ttf-dev"
    
    # Python
    "python3"
    "python3-pip"
    "python3-venv"
    "python3-dev"
    
    # Serial communication
    "python3-serial"
    
    # mDNS (Avahi) for network discovery
    "avahi-daemon"
    "avahi-utils"
    
    # Additional utilities
    "curl"
    "wget"
    "screen"  # For serial monitoring
	"vim"
)

print_info "Installing ${#SYSTEM_PACKAGES[@]} system packages..."
echo

for pkg in "${SYSTEM_PACKAGES[@]}"; do
    if dpkg -l | grep -q "^ii  $pkg "; then
        echo -e "  ${GREEN}✓${NC} $pkg ${YELLOW}(already installed)${NC}"
    else
        echo -e "  ${ARROW} Installing $pkg..."
        if sudo apt install -y "$pkg" > /dev/null 2>&1; then
            echo -e "  ${CHECKMARK} $pkg ${GREEN}installed${NC}"
        else
            echo -e "  ${CROSS} $pkg ${RED}failed${NC}"
        fi
    fi
done

print_success "System packages installed"

# Install Python dependencies
print_section "Installing Python Dependencies"

if [ -f "$PROJECT_ROOT/web-server/requirements.txt" ]; then
    print_info "Installing Python packages from requirements.txt..."
    
    # Upgrade pip first
    print_info "Upgrading pip..."
    python3 -m pip install --upgrade pip --quiet
    
    # Install requirements
    if python3 -m pip install -r "$PROJECT_ROOT/web-server/requirements.txt" --quiet; then
        print_success "Python dependencies installed"
        
        # Show installed versions
        echo
        print_info "Installed versions:"
        python3 -m pip list | grep -E "(fastapi|uvicorn|python-multipart)" | while read line; do
            echo "    $line"
        done
    else
        print_error "Failed to install Python dependencies"
        exit 1
    fi
else
    print_error "requirements.txt not found at $PROJECT_ROOT/web-server/requirements.txt"
fi

# Check for Arduino CLI (optional)
print_section "Arduino Development (Optional)"

if command -v arduino-cli &> /dev/null; then
    print_success "Arduino CLI is installed"
    ARDUINO_CLI_VERSION=$(arduino-cli version | head -n1)
    print_info "Version: $ARDUINO_CLI_VERSION"
else
    print_info "Arduino CLI not found"
    echo
    echo -e "  ${YELLOW}To flash firmware to the RP2040 and MCU, you can either:${NC}"
    echo -e "    1. Use Arduino IDE (https://www.arduino.cc/en/software)"
    echo -e "    2. Install Arduino CLI:"
    echo -e "       ${CYAN}curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh${NC}"
    echo
fi

# Check serial port permissions
print_section "Serial Port Permissions"

if groups | grep -q dialout; then
    print_success "User '$USER' is in 'dialout' group"
else
    print_error "User '$USER' is NOT in 'dialout' group"
    echo
    print_info "Adding user to dialout group for serial port access..."
    sudo usermod -aG dialout "$USER"
    print_success "User added to dialout group"
    echo -e "  ${YELLOW}⚠ You must log out and back in for this to take effect!${NC}"
fi

# Check Avahi status
print_section "Network Services"

if systemctl is-active --quiet avahi-daemon; then
    print_success "Avahi mDNS service is running"
    print_info "Web UI accessible at: http://starkpad-uno-q.local"
else
    print_info "Starting Avahi mDNS service..."
    sudo systemctl start avahi-daemon
    sudo systemctl enable avahi-daemon
    print_success "Avahi mDNS service started"
fi

# Verify LVGL build dependencies
print_section "Verifying Build Environment"

# Check for CMake
if command -v cmake &> /dev/null; then
    CMAKE_VERSION=$(cmake --version | head -n1 | cut -d' ' -f3)
    print_success "CMake $CMAKE_VERSION"
else
    print_error "CMake not found"
fi

# Check for GCC
if command -v gcc &> /dev/null; then
    GCC_VERSION=$(gcc --version | head -n1 | awk '{print $NF}')
    print_success "GCC $GCC_VERSION"
else
    print_error "GCC not found"
fi

# Check for SDL2
if pkg-config --exists sdl2; then
    SDL2_VERSION=$(pkg-config --modversion sdl2)
    print_success "SDL2 $SDL2_VERSION"
else
    print_error "SDL2 not found"
fi

# Check for Python
if command -v python3 &> /dev/null; then
    PYTHON_VERSION=$(python3 --version | cut -d' ' -f2)
    print_success "Python $PYTHON_VERSION"
else
    print_error "Python3 not found"
fi

# Summary
print_section "Installation Summary"

echo
echo -e "${GREEN}✓ Installation complete!${NC}"
echo
echo -e "Next steps:"
echo -e "  ${ARROW} Build LVGL application:"
echo -e "      ${CYAN}cd $PROJECT_ROOT${NC}"
echo -e "      ${CYAN}./build.sh${NC}"
echo
echo -e "  ${ARROW} Start web server:"
echo -e "      ${CYAN}cd $PROJECT_ROOT/web-server${NC}"
echo -e "      ${CYAN}python3 server.py${NC}"
echo
echo -e "  ${ARROW} Run main application:"
echo -e "      ${CYAN}cd $PROJECT_ROOT/lv_port_linux${NC}"
echo -e "      ${CYAN}./build-sdl/bin/lvglsim${NC}"
echo
echo -e "  ${ARROW} Flash Arduino firmware:"
echo -e "      • Open ${CYAN}shidp_receiver/shidp_receiver.ino${NC} in Arduino IDE"
echo -e "      • Open ${CYAN}uno-q-echo/echobridgetoserial.ino${NC} in Arduino IDE"
echo
echo -e "${YELLOW}Documentation:${NC}"
echo -e "  ${ARROW} Quick Start: ${CYAN}$PROJECT_ROOT/docs/setup/QUICK_START.md${NC}"
echo -e "  ${ARROW} Troubleshooting: ${CYAN}$PROJECT_ROOT/docs/troubleshooting/${NC}"
echo

if ! groups | grep -q dialout; then
    echo -e "${YELLOW}⚠ Important: Log out and back in to apply dialout group membership!${NC}"
    echo
fi

print_success "All dependencies installed successfully!"
