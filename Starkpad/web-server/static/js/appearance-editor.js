// Appearance Editor - Handles theme and settings configuration

// This file is currently integrated into app.js
// Theme preview and color sync logic is already implemented there

// Additional appearance-related functions can be added here
// For example:
// - Theme presets
// - Import/export themes
// - Advanced color picking

// Theme presets
const themePresets = {
    dark: {
        bg: '#141831',
        text_color: '#C9CBDA',
        icon_color: '#6AF0F7',
        env_color: '#182242',
        accent_color: '#FF4E8B'
    },
    light: {
        bg: '#F5F5F7',
        text_color: '#1D1D1F',
        icon_color: '#007AFF',
        env_color: '#FFFFFF',
        accent_color: '#FF3B30'
    },
    nord: {
        bg: '#2E3440',
        text_color: '#ECEFF4',
        icon_color: '#88C0D0',
        env_color: '#3B4252',
        accent_color: '#BF616A'
    },
    dracula: {
        bg: '#282A36',
        text_color: '#F8F8F2',
        icon_color: '#8BE9FD',
        env_color: '#44475A',
        accent_color: '#FF79C6'
    }
};

// Apply theme preset
function applyThemePreset(presetName) {
    const preset = themePresets[presetName];
    if (!preset) return;
    
    document.getElementById('bgColor').value = preset.bg;
    document.getElementById('bgColorText').value = preset.bg;
    document.getElementById('textColor').value = preset.text_color;
    document.getElementById('textColorText').value = preset.text_color;
    document.getElementById('iconColor').value = preset.icon_color;
    document.getElementById('iconColorText').value = preset.icon_color;
    document.getElementById('envColor').value = preset.env_color;
    document.getElementById('envColorText').value = preset.env_color;
    document.getElementById('accentColor').value = preset.accent_color;
    document.getElementById('accentColorText').value = preset.accent_color;
    
    updateThemePreview();
}

// Make functions globally accessible
window.applyThemePreset = applyThemePreset;
window.themePresets = themePresets;
