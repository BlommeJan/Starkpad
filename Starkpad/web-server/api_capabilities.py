"""
Capabilities schema generator for StarkPad
Parses starkpad_action.c to extract valid keycodes, modifiers, and action types
"""

import os
import json
from typing import Dict, List, Any

def get_capabilities() -> Dict[str, Any]:
    """Generate capabilities schema from firmware source"""
    
    # Parse keycodes from starkpad_action.c
    keycodes = []
    modifiers = ["CTRL", "LCTRL", "RCTRL", "SHIFT", "LSHIFT", "RSHIFT", 
                 "ALT", "LALT", "RALT", "ALTGR", "GUI", "LGUI", "RGUI",
                 "WIN", "LWIN", "RWIN", "CMD", "LCMD", "RCMD", "META", "SUPER"]
    
    # Standard keycodes from HID Usage Tables
    # Letters
    keycodes.extend([chr(i) for i in range(ord('A'), ord('Z')+1)])
    keycodes.extend([chr(i) for i in range(ord('a'), ord('z')+1)])
    
    # Numbers
    keycodes.extend([str(i) for i in range(10)])
    
    # Function keys
    keycodes.extend([f"F{i}" for i in range(1, 25)])
    
    # Special keys
    special_keys = [
        "ENTER", "RETURN", "ESC", "ESCAPE", "BACKSPACE", "BKSP",
        "TAB", "SPACE", "MINUS", "-", "EQUAL", "=", "EQUALS", "PLUS",
        "LEFT_BRACKET", "[", "LBRACKET", "RIGHT_BRACKET", "]", "RBRACKET",
        "BACKSLASH", "\\", "SEMICOLON", ";", "APOSTROPHE", "'", "QUOTE",
        "GRAVE", "`", "BACKTICK", "COMMA", ",", "PERIOD", ".", "DOT",
        "SLASH", "/", "CAPS", "CAPSLOCK", "CAPS_LOCK",
        "PRINTSCREEN", "PRTSC", "PRINT_SCREEN", "SCROLLLOCK", "SCROLL_LOCK",
        "PAUSE", "BREAK", "INSERT", "INS", "HOME", "PAGE_UP", "PAGEUP", "PGUP",
        "DELETE", "DEL", "END", "PAGE_DOWN", "PAGEDOWN", "PGDN",
        "RIGHT", "ARROW_RIGHT", "LEFT", "ARROW_LEFT", "DOWN", "ARROW_DOWN",
        "UP", "ARROW_UP", "NUMLOCK", "NUM_LOCK",
        "NUMPAD_DIVIDE", "KP_DIVIDE", "NUMPAD_MULTIPLY", "KP_MULTIPLY",
        "NUMPAD_MINUS", "KP_MINUS", "NUMPAD_PLUS", "KP_PLUS",
        "NUMPAD_ENTER", "KP_ENTER",
        "NUMPAD_1", "KP_1", "NUMPAD_2", "KP_2", "NUMPAD_3", "KP_3",
        "NUMPAD_4", "KP_4", "NUMPAD_5", "KP_5", "NUMPAD_6", "KP_6",
        "NUMPAD_7", "KP_7", "NUMPAD_8", "KP_8", "NUMPAD_9", "KP_9",
        "NUMPAD_0", "KP_0", "NUMPAD_PERIOD", "NUMPAD_DOT", "KP_DOT",
        "APP", "APPLICATION", "MENU", "POWER",
        "!", "@", "#", "$", "%", "^", "&", "*", "(", ")", "_", "+",
        "{", "}", "|", ":", "\"", "~", "<", ">", "?",
        "LCTRL", "LSHIFT", "LALT", "LGUI", "RCTRL", "RSHIFT", "RALT", "RGUI"
    ]
    keycodes.extend(special_keys)
    
    # Media keys
    media_keys = [
        "MEDIA_PLAY_PAUSE", "MEDIA_STOP", "MEDIA_NEXT_TRACK", "MEDIA_PREV_TRACK",
        "AUDIO_VOL_UP", "AUDIO_VOL_DOWN", "AUDIO_MUTE",
        "VOL_UP", "VOL_DOWN", "MUTE", "PLAY", "PAUSE", "STOP", "NEXT", "PREV",
        "CALC", "CALCULATOR", "BROWSER", "MAIL", "EMAIL"
    ]
    keycodes.extend(media_keys)
    
    # Get available keyboard layouts
    kb_layouts_dir = "/home/arduino/Starkpad/lv_port_linux/ui-config/kb-layouts"
    keyboard_languages = []
    if os.path.exists(kb_layouts_dir):
        for filename in os.listdir(kb_layouts_dir):
            if filename.endswith('.json'):
                keyboard_languages.append(filename[:-5])  # Remove .json extension
    
    capabilities = {
        "version": "1.0",
        "actionTypes": [
            {
                "type": "key",
                "label": "Key Press",
                "description": "Send a keyboard key press with optional modifiers",
                "schema": {
                    "k": {
                        "type": "string",
                        "label": "Key",
                        "required": True,
                        "enum": keycodes
                    },
                    "m": {
                        "type": "array",
                        "label": "Modifiers",
                        "required": False,
                        "items": {
                            "enum": modifiers
                        }
                    }
                }
            },
            {
                "type": "text",
                "label": "Type Text",
                "description": "Type a string of text characters",
                "schema": {
                    "k": {
                        "type": "string",
                        "label": "Text",
                        "required": True
                    }
                }
            },
            {
                "type": "layer",
                "label": "Switch Layer/Page",
                "description": "Switch to a different keyboard layer or page",
                "schema": {
                    "k": {
                        "type": "string",
                        "label": "Layer",
                        "required": True,
                        "enum": ["0", "1", "page1", "page2"]
                    }
                }
            },
            {
                "type": "mouse",
                "label": "Mouse Click",
                "description": "Send a mouse button click",
                "schema": {
                    "button": {
                        "type": "integer",
                        "label": "Button",
                        "required": True,
                        "enum": [1, 2, 3, 4, 5]  # LEFT, RIGHT, MIDDLE, BACK, FORWARD
                    }
                }
            }
        ],
        "modifiers": modifiers,
        "keycodes": sorted(list(set(keycodes))),
        "mediaKeys": media_keys,
        "keyboardLanguages": keyboard_languages,
        "themeFields": {
            "bg": {
                "type": "color",
                "label": "Background",
                "default": "#141831"
            },
            "text_color": {
                "type": "color",
                "label": "Text Color",
                "default": "#C9CBDA"
            },
            "icon_color": {
                "type": "color",
                "label": "Icon Color",
                "default": "#6AF0F7"
            },
            "env_color": {
                "type": "color",
                "label": "Environment Color",
                "default": "#182242"
            },
            "accent_color": {
                "type": "color",
                "label": "Accent Color",
                "default": "#FF4E8B"
            }
        }
    }
    
    return capabilities
