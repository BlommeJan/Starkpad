"""
Icon management and listing
"""

import os
from typing import List, Dict, Any

ICONS_DIR = "/home/arduino/Starkpad/lv_port_linux/assets/icons"

def list_icons() -> Dict[str, Any]:
    """List all PNG icons with metadata"""
    icons = []
    
    if not os.path.exists(ICONS_DIR):
        return {"icons": [], "total": 0}
    
    for filename in sorted(os.listdir(ICONS_DIR)):
        if filename.endswith('.png'):
            filepath = os.path.join(ICONS_DIR, filename)
            try:
                size = os.path.getsize(filepath)
                name = filename[:-4]  # Remove .png extension
                icons.append({
                    "filename": filename,
                    "name": name,
                    "size": size
                })
            except OSError:
                # Skip files we can't read
                continue
    
    return {
        "icons": icons,
        "total": len(icons)
    }


def icon_exists(filename: str) -> bool:
    """Check if an icon file exists"""
    if not filename.endswith('.png'):
        filename += '.png'
    filepath = os.path.join(ICONS_DIR, filename)
    return os.path.isfile(filepath)
