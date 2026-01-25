"""
StarkPad Web Configuration UI - FastAPI Server
"""

import os
import json
from datetime import datetime, timedelta
from typing import Dict, Any, Optional
from pathlib import Path

from fastapi import FastAPI, HTTPException, Request, Depends, status
from fastapi.staticfiles import StaticFiles
from fastapi.responses import JSONResponse, FileResponse, RedirectResponse
from fastapi.middleware.cors import CORSMiddleware
from fastapi.security import HTTPBasic, HTTPBasicCredentials
from pydantic import BaseModel
import secrets

from api_capabilities import get_capabilities
from config_validator import validate_config, save_config_atomic, save_keyboard_layout_atomic
from icon_manager import list_icons, ICONS_DIR

# Paths
BASE_DIR = Path(__file__).parent
CONFIG_DIR = Path("/home/arduino/Starkpad/lv_port_linux/ui-config")
KB_LAYOUTS_DIR = CONFIG_DIR / "kb-layouts"
ICONS_DIR_PATH = Path(ICONS_DIR)
STATIC_DIR = BASE_DIR / "static"

# Global state for apply status
apply_status = {
    "config_applied": True,
    "needs_reboot": False,
    "last_apply_time": None,
    "apply_in_progress": False
}

# Authentication - Read from .env file
security = HTTPBasic()

def load_credentials():
    """Load credentials from .env file"""
    env_path = Path(__file__).parent / ".env"
    username = "admin"
    password = "starkpad123"
    
    if env_path.exists():
        try:
            with open(env_path, 'r') as f:
                for line in f:
                    line = line.strip()
                    if line.startswith('WEB_UI_USERNAME='):
                        username = line.split('=', 1)[1].strip()
                    elif line.startswith('WEB_UI_PASSWORD='):
                        password = line.split('=', 1)[1].strip()
        except Exception as e:
            print(f"Warning: Could not read .env file: {e}")
    
    return username, password

WEB_UI_USERNAME, WEB_UI_PASSWORD = load_credentials()
print(f"Authentication enabled: User={WEB_UI_USERNAME}")

def verify_credentials(credentials: HTTPBasicCredentials = Depends(security)):
    """Verify HTTP Basic Auth credentials"""
    correct_username = secrets.compare_digest(credentials.username, WEB_UI_USERNAME)
    correct_password = secrets.compare_digest(credentials.password, WEB_UI_PASSWORD)
    
    if not (correct_username and correct_password):
        raise HTTPException(
            status_code=status.HTTP_401_UNAUTHORIZED,
            detail="Incorrect username or password",
            headers={"WWW-Authenticate": "Basic"},
        )
    return credentials.username

# FastAPI app
app = FastAPI(
    title="StarkPad Configuration API",
    description="Web API for configuring StarkPad keyboard/touchpad",
    version="1.0.0"
)

# CORS middleware for development
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# Models for request/response
class ConfigUpdate(BaseModel):
    """Config update request"""
    config: Dict[str, Any]

class LayoutUpdate(BaseModel):
    """Keyboard layout update request"""
    layout: Dict[str, Any]
    language: str

class ApplyRequest(BaseModel):
    """Apply config request"""
    reload: bool = True

class RebootRequest(BaseModel):
    """Reboot request"""
    confirm: bool = False


# API Endpoints

@app.get("/")
async def root(username: str = Depends(verify_credentials)):
    """Serve main HTML page (requires authentication)"""
    return FileResponse(str(STATIC_DIR / "index.html"))

@app.get("/login")
async def login_page():
    """Redirect to main page (will trigger browser auth)"""
    return RedirectResponse(url="/")


@app.get("/api/capabilities")
async def get_capabilities_endpoint(username: str = Depends(verify_credentials)):
    """Get system capabilities"""
    try:
        capabilities = get_capabilities()
        return JSONResponse(content=capabilities)
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/api/config")
async def get_config(username: str = Depends(verify_credentials)):
    """Get current configuration"""
    try:
        config_path = CONFIG_DIR / "config.json"
        
        if not config_path.exists():
            raise HTTPException(status_code=404, detail="Config file not found")
        
        with open(config_path, 'r') as f:
            config_data = json.load(f)
        
        # Also load keyboard layouts
        layouts = {}
        if KB_LAYOUTS_DIR.exists():
            for layout_file in KB_LAYOUTS_DIR.glob("*.json"):
                with open(layout_file, 'r') as f:
                    layouts[layout_file.stem] = json.load(f)
        
        return JSONResponse(content={
            "config": config_data,
            "layouts": layouts
        })
    except json.JSONDecodeError as e:
        raise HTTPException(status_code=500, detail=f"Invalid JSON: {str(e)}")
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/api/config")
async def update_config(update: ConfigUpdate, username: str = Depends(verify_credentials)):
    """Update configuration"""
    try:
        config_path = CONFIG_DIR / "config.json"
        
        # Validate config
        validate_config(update.config)
        
        # Save atomically
        save_config_atomic(update.config, str(config_path))
        
        # Mark as not applied
        apply_status["config_applied"] = False
        apply_status["needs_reboot"] = False
        
        return JSONResponse(content={
            "success": True,
            "message": "Configuration saved successfully"
        })
    except ValueError as e:
        raise HTTPException(status_code=400, detail=f"Validation error: {str(e)}")
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/api/config/layout")
async def update_keyboard_layout(update: LayoutUpdate, username: str = Depends(verify_credentials)):
    """Update keyboard layout"""
    try:
        layout_path = KB_LAYOUTS_DIR / f"{update.language}.json"
        
        # Save atomically
        save_keyboard_layout_atomic(update.layout, str(layout_path))
        
        # Mark as not applied
        apply_status["config_applied"] = False
        
        return JSONResponse(content={
            "success": True,
            "message": f"Keyboard layout '{update.language}' saved successfully"
        })
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/api/icons")
async def get_icons(username: str = Depends(verify_credentials)):
    """List all available icons"""
    try:
        icons_data = list_icons()
        return JSONResponse(content=icons_data)
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/api/icons/{filename}")
async def get_icon(filename: str, username: str = Depends(verify_credentials)):
    """Get specific icon file"""
    try:
        if not filename.endswith('.png'):
            filename += '.png'
        
        icon_path = ICONS_DIR_PATH / filename
        
        if not icon_path.exists():
            raise HTTPException(status_code=404, detail="Icon not found")
        
        return FileResponse(
            str(icon_path),
            media_type="image/png",
            headers={"Cache-Control": "public, max-age=86400"}  # 1 day
        )
    except HTTPException:
        raise
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


@app.post("/api/apply")
async def apply_config(request: ApplyRequest, username: str = Depends(verify_credentials)):
    """Apply configuration (trigger reload)"""
    try:
        apply_status["apply_in_progress"] = True
        apply_status["last_apply_time"] = datetime.now().isoformat()
        
        # Signal the LVGL app to reload by creating a signal file
        signal_file = Path("/tmp/starkpad_reload_signal")
        try:
            signal_file.touch()
            print(f"Created reload signal file: {signal_file}")
        except Exception as sig_error:
            print(f"Warning: Could not create reload signal file: {sig_error}")
        
        # Mark as applied
        apply_status["config_applied"] = True
        apply_status["apply_in_progress"] = False
        apply_status["needs_reboot"] = False
        
        return JSONResponse(content={
            "success": True,
            "message": "Configuration applied - LVGL app will reload automatically",
            "task_id": "apply-" + datetime.now().strftime("%Y%m%d%H%M%S")
        })
    except Exception as e:
        apply_status["apply_in_progress"] = False
        raise HTTPException(status_code=500, detail=str(e))


@app.get("/api/status")
async def get_status(username: str = Depends(verify_credentials)):
    """Get current application status"""
    return JSONResponse(content=apply_status)


@app.post("/api/reboot")
async def reboot_device(request: RebootRequest, username: str = Depends(verify_credentials)):
    """Reboot device (requires confirmation)"""
    if not request.confirm:
        raise HTTPException(status_code=400, detail="Reboot requires confirmation")
    
    try:
        # Trigger reboot (be careful with this!)
        # os.system("sudo systemctl reboot")
        
        return JSONResponse(content={
            "success": True,
            "message": "Reboot initiated (not actually implemented for safety)"
        })
    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))


# Mount static files
app.mount("/static", StaticFiles(directory=str(STATIC_DIR)), name="static")
app.mount("/icons", StaticFiles(directory=str(ICONS_DIR_PATH)), name="icons")


if __name__ == "__main__":
    import uvicorn
    uvicorn.run(app, host="0.0.0.0", port=80)
