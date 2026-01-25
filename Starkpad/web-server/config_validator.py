"""
Config validation and atomic file operations
"""

import os
import json
import shutil
from datetime import datetime
from typing import Dict, Any, Optional, List
from pydantic import BaseModel, Field, validator, root_validator

# Pydantic models for config validation

class ActionShortcut(BaseModel):
    """Single action/shortcut definition"""
    t: str = Field(..., description="Action type: key, text, layer, mouse")
    k: Optional[str] = Field(None, description="Key code or text content")
    m: Optional[List[str]] = Field(None, description="Modifier keys")
    button: Optional[int] = Field(None, description="Mouse button number")
    
    @validator('t')
    def validate_action_type(cls, v):
        valid_types = ['key', 'text', 'layer', 'mouse']
        if v not in valid_types:
            raise ValueError(f"Action type must be one of {valid_types}")
        return v

class KeyDefinition(BaseModel):
    """Key definition with optional shortcut"""
    name: Optional[str] = None
    icon: Optional[str] = None
    shortcut: Optional[ActionShortcut] = None
    actions: Optional[List[ActionShortcut]] = None  # For macro support

class AppDefinition(BaseModel):
    """App with keys"""
    id: str
    label: str  # Note: config.json uses 'label', not 'name'
    icon: str
    keys: List[Optional[KeyDefinition]]

class CategoryDefinition(BaseModel):
    """Category containing apps"""
    id: str
    label: str  # Note: config.json uses 'label', not 'name'
    icon: str
    apps: List[AppDefinition]

class ThemeBackground(BaseModel):
    """Theme background definition"""
    type: str = "color"
    value: str

class Theme(BaseModel):
    """Theme colors"""
    bg: ThemeBackground
    text_color: str
    icon_color: str
    env_color: str
    accent_color: str

class KeyboardSettings(BaseModel):
    """Keyboard settings"""
    language: str
    touchpad_side_left: bool = False

class Settings(BaseModel):
    """Global settings"""
    theme: Theme
    keyboard: KeyboardSettings

class StarkPadConfig(BaseModel):
    """Complete StarkPad configuration"""
    settings: Settings
    categories: List[CategoryDefinition]


def validate_config(config_data: Dict[str, Any]) -> StarkPadConfig:
    """Validate configuration using Pydantic model"""
    return StarkPadConfig(**config_data)


def save_config_atomic(config_data: Dict[str, Any], config_path: str) -> None:
    """
    Save configuration with atomic write operations
    Uses os.replace() and fsync for durability
    """
    config_dir = os.path.dirname(config_path)
    tmp_path = os.path.join(config_dir, "config.json.tmp")
    timestamp = datetime.now().strftime("%Y-%m-%d-%H-%M-%S")
    backup_path = os.path.join(config_dir, f"config.json.backup-{timestamp}")
    
    # Validate first
    validate_config(config_data)
    
    # Write to temp file with fsync
    with open(tmp_path, 'w') as f:
        json.dump(config_data, f, indent=2)
        f.flush()
        os.fsync(f.fileno())  # Force write to disk
    
    # Create backup of current config if it exists
    if os.path.exists(config_path):
        shutil.copy2(config_path, backup_path)
    
    # Atomic replace (works even across filesystems)
    os.replace(tmp_path, config_path)
    
    # Fsync directory to ensure rename is durable
    dir_fd = os.open(config_dir, os.O_RDONLY)
    try:
        os.fsync(dir_fd)
    finally:
        os.close(dir_fd)


def save_keyboard_layout_atomic(layout_data: Dict[str, Any], layout_path: str) -> None:
    """Save keyboard layout with atomic write operations"""
    layout_dir = os.path.dirname(layout_path)
    tmp_path = layout_path + ".tmp"
    timestamp = datetime.now().strftime("%Y-%m-%d-%H-%M-%S")
    backup_path = layout_path + f".backup-{timestamp}"
    
    # Write to temp file with fsync
    with open(tmp_path, 'w') as f:
        json.dump(layout_data, f, indent=2)
        f.flush()
        os.fsync(f.fileno())
    
    # Create backup if exists
    if os.path.exists(layout_path):
        shutil.copy2(layout_path, backup_path)
    
    # Atomic replace
    os.replace(tmp_path, layout_path)
    
    # Fsync directory
    dir_fd = os.open(layout_dir, os.O_RDONLY)
    try:
        os.fsync(dir_fd)
    finally:
        os.close(dir_fd)
