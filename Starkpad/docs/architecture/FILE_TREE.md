# Starkpad File Tree (Detailed)

Generated: 2026-01-18

## Complete Project Structure

```
/home/arduino/Starkpad/
│
├── 📄 docs/architecture/CODEBASE_INDEX.md  # Codebase index document
├── 📄 docs/architecture/FILE_TREE.md       # This detailed file tree
├── 📄 docs/architecture/FIXES_APPLIED.md   # Architecture documentation
├── 🔧 build.sh                          # Build script
├── 🐍 send_shidp.py                     # Python SHIDP testing utility
├── 🔧 test-shidp-bridge.sh              # Shell testing script
│
├── 📁 lv_port_linux/                    # Main LVGL application (420 MB)
│   │
│   ├── 📄 CMakeLists.txt                # Build configuration
│   ├── 📄 LICENSE                       # License file
│   ├── 📄 README.md                     # LVGL port documentation
│   ├── 📄 manifest.json                 # Project manifest
│   ├── 📄 lv_conf.defaults              # LVGL config defaults
│   ├── 📄 lv_conf.defconfig             # LVGL default config
│   ├── 📄 user_cross_compile_setup.cmake # Cross-compilation setup
│   │
│   ├── 📁 src/                          # Application source code
│   │   │
│   │   ├── 📄 main.c                    # Entry point (initializes LVGL, loads config)
│   │   │
│   │   ├── 📁 starkpad/                 # Starkpad application modules
│   │   │   ├── 📄 starkpad_ui.c         # Root UI container
│   │   │   ├── 📄 starkpad_ui.h         # UI header
│   │   │   │
│   │   │   ├── 📄 starkpad_keyboard.c   # Virtual keyboard widget
│   │   │   ├── 📄 starkpad_keyboard.h   # Keyboard header
│   │   │   │
│   │   │   ├── 📄 starkpad_touchpad.c   # Touchpad/mouse widget
│   │   │   ├── 📄 starkpad_touchpad.h   # Touchpad header
│   │   │   │
│   │   │   ├── 📄 starkpad_grid.c       # Customizable button grid
│   │   │   ├── 📄 starkpad_grid.h       # Grid header
│   │   │   │
│   │   │   ├── 📄 starkpad_topbar.c     # Status bar with tabs
│   │   │   ├── 📄 starkpad_topbar.h     # Topbar header
│   │   │   │
│   │   │   ├── 📄 starkpad_sidebar.c    # Navigation sidebar
│   │   │   ├── 📄 starkpad_sidebar.h    # Sidebar header
│   │   │   │
│   │   │   ├── 📄 starkpad_action.c     # Action handlers (key press, macros)
│   │   │   ├── 📄 starkpad_action.h     # Action header
│   │   │   │
│   │   │   ├── 📄 starkpad_config.c     # JSON config loader
│   │   │   ├── 📄 starkpad_config.h     # Config header
│   │   │   │
│   │   │   ├── 📄 starkpad_theme.c      # Custom dark theme
│   │   │   ├── 📄 starkpad_theme.h      # Theme header
│   │   │   │
│   │   │   ├── 📄 starkpad_app.c        # Application lifecycle management
│   │   │   ├── 📄 starkpad_app.h        # App header
│   │   │   │
│   │   │   ├── 📄 shidp.c               # Serial HID Protocol driver
│   │   │   ├── 📄 shidp.h               # SHIDP header
│   │   │   │
│   │   │   ├── 📄 hid_keycodes.c        # USB HID keycode mappings
│   │   │   ├── 📄 hid_keycodes.h        # HID keycodes header
│   │   │   │
│   │   │   ├── 📄 util.c                # Utility functions
│   │   │   └── 📄 util.h                # Utilities header
│   │   │
│   │   └── 📁 lib/                      # Platform libraries
│   │       ├── 📄 backends.h            # Backend interface
│   │       ├── 📄 driver_backends.c     # Driver backends
│   │       ├── 📄 driver_backends.h     # Driver backends header
│   │       ├── 📄 simulator_settings.h  # Simulator settings
│   │       ├── 📄 simulator_util.c      # Simulator utilities
│   │       ├── 📄 simulator_util.h      # Simulator utilities header
│   │       ├── 📄 mouse_cursor_icon.c   # Mouse cursor graphics
│   │       ├── 📄 cJSON.c               # Embedded JSON parser
│   │       ├── 📄 cJSON.h               # cJSON header
│   │       │
│   │       ├── 📁 display_backends/     # Display driver backends
│   │       │   ├── 📄 drm.c             # DRM/KMS backend
│   │       │   ├── 📄 fbdev.c           # Framebuffer backend
│   │       │   ├── 📄 sdl.c             # SDL2 backend
│   │       │   ├── 📄 wayland.c         # Wayland backend
│   │       │   ├── 📄 x11.c             # X11 backend
│   │       │   └── 📄 glfw3.c           # GLFW3 backend
│   │       │
│   │       └── 📁 indev_backends/       # Input driver backends
│   │           └── 📄 evdev.c           # evdev input backend
│   │
│   ├── 📁 ui-config/                    # UI Configuration
│   │   ├── 📄 config.json               # Main config (230 lines)
│   │   │                                # - Grid button layouts
│   │   │                                # - Action mappings
│   │   │                                # - Key combinations
│   │   │
│   │   └── 📁 kb-layouts/               # Keyboard layout definitions
│   │       ├── 📄 en-US.json            # US English QWERTY
│   │       ├── 📄 colemak.json          # Colemak layout
│   │       └── 📄 nl-BE.json            # Belgian Dutch
│   │
│   ├── 📁 assets/                       # Image assets
│   │   └── [1042+ PNG files]            # Icons, graphics, etc.
│   │
│   ├── 📁 configs/                      # Driver configuration presets
│   │   ├── 📄 drm.defaults              # DRM config
│   │   ├── 📄 fbdev.defaults            # Framebuffer config
│   │   ├── 📄 sdl.defaults              # SDL config
│   │   ├── 📄 wayland.defaults          # Wayland config
│   │   └── 📄 x11.defaults              # X11 config
│   │
│   ├── 📁 boards/                       # Board-specific configs
│   │   ├── 📁 f-and-s_picocoremx93/     # F&S PicoCoreMX93
│   │   ├── 📁 nxp_imx93/                # NXP i.MX93
│   │   ├── 📁 renesas_rz-g3e-evkit/     # Renesas RZ/G3E
│   │   ├── 📁 texas-instruments_sk-am62b-p1/
│   │   ├── 📁 texas-instruments_sk-am62l/
│   │   ├── 📁 texas-instruments_sk-am62p-lp/
│   │   ├── 📁 toradex-verdin_am62/
│   │   └── 📁 toradex-verdin_imx8m-mini/
│   │       └── (each contains manifest.json, README.md)
│   │
│   ├── 📁 example/                      # Example application
│   │   └── 📄 main.c                    # Example main.c
│   │
│   ├── 📁 docker/                       # Docker build environments
│   │   └── (Dockerfiles for various distros)
│   │
│   ├── 📁 lvgl/                         # LVGL library (submodule)
│   │   ├── 📄 README.md                 # LVGL documentation
│   │   ├── 📄 library.json              # PlatformIO library manifest
│   │   ├── 📄 CMakeLists.txt            # LVGL build config
│   │   ├── 📄 CMakePresets.json         # CMake presets
│   │   │
│   │   ├── 📁 src/                      # LVGL source code
│   │   │   ├── 📁 core/                 # Core LVGL functionality
│   │   │   ├── 📁 widgets/              # Widget implementations
│   │   │   ├── 📁 draw/                 # Drawing engines
│   │   │   ├── 📁 drivers/              # Hardware drivers
│   │   │   ├── 📁 libs/                 # Third-party libraries
│   │   │   ├── 📁 misc/                 # Miscellaneous utilities
│   │   │   └── 📁 layouts/              # Layout engines
│   │   │
│   │   ├── 📁 examples/                 # LVGL examples
│   │   │   ├── 📄 README.md
│   │   │   ├── 📁 widgets/              # Widget examples
│   │   │   ├── 📁 layouts/              # Layout examples
│   │   │   ├── 📁 styles/               # Style examples
│   │   │   └── 📁 arduino/              # Arduino-specific examples
│   │   │       └── 📄 LVGL_Arduino.ino
│   │   │
│   │   ├── 📁 demos/                    # LVGL demos
│   │   │   ├── 📁 widgets/              # Widgets demo
│   │   │   ├── 📁 music/                # Music player demo
│   │   │   ├── 📁 benchmark/            # Performance benchmark
│   │   │   ├── 📁 stress/               # Stress test
│   │   │   └── 📁 keypad_encoder/       # Keypad demo
│   │   │
│   │   ├── 📁 tests/                    # LVGL unit tests
│   │   ├── 📁 scripts/                  # Build/utility scripts
│   │   ├── 📁 docs/                     # Documentation source
│   │   └── 📁 env_support/              # Environment support
│   │       ├── 📁 arduino/
│   │       ├── 📁 cmsis-pack/
│   │       ├── 📁 pikascript/
│   │       └── 📁 rt-thread/
│   │
│   ├── 📁 build/                        # Production build directory
│   │   ├── 📁 bin/
│   │   │   └── 📄 lvglsim               # Executable
│   │   ├── 📄 compile_commands.json     # Compilation database
│   │   └── [build artifacts]
│   │
│   ├── 📁 build-check/                  # Debug build directory
│   │   └── [build artifacts]
│   │
│   └── 📁 build-sdl/                    # SDL build directory
│       └── [build artifacts]
│
├── 📁 shidp_receiver/                   # RP2040 USB HID Receiver
│   ├── 📄 shidp_receiver.ino            # Arduino sketch (~300 lines)
│   │                                    # - SHIDP frame parser
│   │                                    # - USB HID keyboard
│   │                                    # - USB HID mouse
│   │                                    # - USB consumer control
│   │                                    # - Watchdog timer
│   │
│   └── 📄 README.md                     # Firmware documentation
│                                        # - Wiring instructions
│                                        # - Protocol spec
│                                        # - Setup guide
│
└── 📁 uno-q-echo/                       # UNO Q MCU Passthrough
    ├── 📄 echobridgetoserial.ino        # Arduino sketch (~50 lines)
    │                                    # - Serial1 → Serial bridge
    │                                    # - Simple passthrough
    │
    └── 📄 README.md                     # MCU documentation
```

## Build Artifacts (Excluded from version control)

```
📁 build*/                               # CMake build directories
  ├── 📁 bin/                            # Executables
  ├── 📁 CMakeFiles/                     # CMake metadata
  ├── 📁 lvgl/                           # LVGL build outputs
  │   ├── 📁 .venv/                      # Python virtual environment
  │   │   └── [Python packages]
  │   ├── *.o                            # Object files (381+)
  │   ├── *.d                            # Dependency files (384+)
  │   └── *.a                            # Static libraries
  ├── 📄 compile_commands.json           # Compilation database
  ├── 📄 CMakeCache.txt                  # CMake cache
  └── 📄 Makefile                        # Generated Makefile
```

## File Count Summary

| Category | Count | Notes |
|----------|-------|-------|
| **Source Files** | | |
| C source (.c) | 44+ | Main application + LVGL |
| C headers (.h) | 44+ | Matching headers |
| Arduino sketches (.ino) | 3 | 2 custom + 1 LVGL example |
| Python scripts (.py) | 1 | Testing utility |
| Shell scripts (.sh) | 23+ | Build and test scripts |
| **Configuration** | | |
| JSON configs (.json) | 32+ | UI configs, layouts, manifests |
| CMake files | 50+ | Build configuration |
| Defaults files | 6 | Driver configurations |
| **Documentation** | | |
| Markdown (.md) | 37+ | READMEs and docs |
| **Assets** | | |
| PNG images (.png) | 1042+ | Icons, graphics, resources |
| **Build Artifacts** | | |
| Object files (.o) | 381+ | Compiled objects |
| Dependency files (.d) | 384+ | Build dependencies |
| Libraries (.a, .so) | 10+ | Static/shared libraries |

## Important Paths Reference

### For Development

```bash
# Main source directory
/home/arduino/Starkpad/lv_port_linux/src/starkpad/

# Configuration files
/home/arduino/Starkpad/lv_port_linux/ui-config/config.json

# Build output
/home/arduino/Starkpad/lv_port_linux/build/bin/lvglsim

# Testing utility
/home/arduino/Starkpad/send_shidp.py

# Arduino firmware
/home/arduino/Starkpad/shidp_receiver/shidp_receiver.ino
/home/arduino/Starkpad/uno-q-echo/echobridgetoserial.ino
```

### For Debugging

```bash
# Serial port
/dev/ttyHS1

# LVGL config (generated during build)
/home/arduino/Starkpad/lv_port_linux/build/lv_conf.h

# Compilation database (for IDE integration)
/home/arduino/Starkpad/lv_port_linux/build/compile_commands.json
```

---

## Key File Descriptions

### `src/main.c`
Entry point that:
- Initializes LVGL
- Loads configuration from JSON
- Sets up display backends
- Creates Starkpad UI
- Starts main event loop

### `src/starkpad/starkpad_ui.c`
Root UI container that:
- Creates main screen layout
- Manages tab switching (keyboard/touchpad/grid)
- Handles screen transitions
- Coordinates sub-widgets

### `src/starkpad/shidp.c`
SHIDP protocol driver that:
- Opens `/dev/ttyHS1` serial port
- Configures termios (115200 8N1 raw)
- Sends 8-byte SHIDP frames
- Handles key/mouse/media events

### `ui-config/config.json`
Main configuration defining:
- Grid layouts (buttons, labels, actions)
- Key mappings
- Action sequences
- Default settings

### `shidp_receiver/shidp_receiver.ino`
RP2040 firmware that:
- Receives SHIDP frames on Serial1
- Validates checksums
- Converts to USB HID reports
- Manages keyboard/mouse state
- Implements watchdog timer

### `uno-q-echo/echobridgetoserial.ino`
MCU firmware that:
- Bridges Serial1 (from Linux) to Serial (to RP2040)
- Simple passthrough with no processing

---

*Generated automatically. For updates, regenerate from the codebase.*
