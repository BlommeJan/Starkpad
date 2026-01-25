// StarkPad Configuration UI - Main Application Logic

// Global application state
const state = {
    config: null,
    layouts: {},
    icons: [],
    capabilities: null,
    selectedKey: null,
    currentView: 'keyboard', // 'keyboard' or 'categories'
    currentPage: 'page1',
    currentCategory: null,
    currentApp: null
};

// Initialize application
async function init() {
    console.log('Initializing StarkPad Configuration UI...');
    
    try {
        // Show loading state
        updateStatus('Loading...', 'loading');
        
        // Load data in parallel
        await Promise.all([
            loadConfig(),
            loadIcons(),
            loadCapabilities()
        ]);
        
        // Setup event listeners
        setupEventListeners();
        
        // Render initial view
        renderCurrentView();
        
        // Update status
        updateStatus('Ready', 'ready');
        
        console.log('Initialization complete');
    } catch (error) {
        console.error('Initialization failed:', error);
        showToast('Failed to load configuration', 'error');
        updateStatus('Error', 'error');
    }
}

// Load configuration
async function loadConfig() {
    try {
        const response = await fetch('/api/config');
        if (!response.ok) throw new Error('Failed to load config');
        
        const data = await response.json();
        state.config = data.config;
        state.layouts = data.layouts;
        
        console.log('Config loaded:', state.config);
        console.log('Layouts loaded:', Object.keys(state.layouts));
    } catch (error) {
        console.error('Error loading config:', error);
        throw error;
    }
}

// Load icons
async function loadIcons() {
    try {
        const response = await fetch('/api/icons');
        if (!response.ok) throw new Error('Failed to load icons');
        
        const data = await response.json();
        state.icons = data.icons;
        
        console.log(`Loaded ${state.icons.length} icons`);
    } catch (error) {
        console.error('Error loading icons:', error);
        throw error;
    }
}

// Load capabilities
async function loadCapabilities() {
    try {
        const response = await fetch('/api/capabilities');
        if (!response.ok) throw new Error('Failed to load capabilities');
        
        state.capabilities = await response.json();
        console.log('Capabilities loaded');
    } catch (error) {
        console.error('Error loading capabilities:', error);
        throw error;
    }
}

// Setup event listeners
function setupEventListeners() {
    // Main tabs
    document.querySelectorAll('.tab-button').forEach(btn => {
        btn.addEventListener('click', () => switchMode(btn.dataset.mode));
    });
    
    // Sub-tabs (Keys mode)
    document.querySelectorAll('.sub-tab-button').forEach(btn => {
        btn.addEventListener('click', () => switchSection(btn.dataset.section));
    });
    
    // Keyboard page selector
    const pageSelect = document.getElementById('keyboardPageSelect');
    if (pageSelect) {
        pageSelect.addEventListener('change', (e) => {
            state.currentPage = e.target.value;
            renderKeyboardLayout();
        });
    }
    
    // Close editor buttons
    document.getElementById('closeEditor')?.addEventListener('click', closeEditor);
    document.getElementById('closeSheet')?.addEventListener('click', () => {
        document.getElementById('keyEditorSheet').classList.remove('active');
    });
    
    // Settings: Color pickers
    setupColorPickers();
    
    // Settings: Save and Apply buttons
    document.getElementById('saveSettings')?.addEventListener('click', saveSettings);
    document.getElementById('applyConfig')?.addEventListener('click', applyConfig);
}

// Setup color pickers with live preview
function setupColorPickers() {
    const colorFields = ['bg', 'text', 'icon', 'env', 'accent'];
    
    colorFields.forEach(field => {
        const colorInput = document.getElementById(`${field}Color`);
        const textInput = document.getElementById(`${field}ColorText`);
        
        if (!colorInput || !textInput) return;
        
        // Sync color picker with text input
        colorInput.addEventListener('input', (e) => {
            textInput.value = e.target.value;
            updateThemePreview();
        });
        
        // Sync text input with color picker
        textInput.addEventListener('input', (e) => {
            const value = e.target.value;
            if (/^#[0-9A-F]{6}$/i.test(value)) {
                colorInput.value = value;
                updateThemePreview();
            }
        });
    });
}

// Update theme preview
function updateThemePreview() {
    const preview = document.getElementById('themePreview');
    if (!preview) return;
    
    const bg = document.getElementById('bgColor').value;
    const text = document.getElementById('textColor').value;
    const icon = document.getElementById('iconColor').value;
    const env = document.getElementById('envColor').value;
    const accent = document.getElementById('accentColor').value;
    
    preview.style.background = bg;
    preview.querySelectorAll('.preview-key').forEach(key => {
        key.style.background = env;
        key.style.color = text;
    });
    preview.querySelector('.preview-key.active').style.borderColor = accent;
}

// Switch mode (Keys / Settings)
function switchMode(mode) {
    // Update tab buttons
    document.querySelectorAll('.tab-button').forEach(btn => {
        btn.classList.toggle('active', btn.dataset.mode === mode);
    });
    
    // Update mode panels
    document.querySelectorAll('.mode-panel').forEach(panel => {
        panel.classList.remove('active');
    });
    
    if (mode === 'keys') {
        document.getElementById('keysMode').classList.add('active');
    } else if (mode === 'settings') {
        document.getElementById('settingsMode').classList.add('active');
        loadSettingsValues();
    }
}

// Switch section (Keyboard / Categories)
function switchSection(section) {
    state.currentView = section;
    
    // Update sub-tab buttons
    document.querySelectorAll('.sub-tab-button').forEach(btn => {
        btn.classList.toggle('active', btn.dataset.section === section);
    });
    
    // Update sections
    document.querySelectorAll('.keys-section').forEach(sec => {
        sec.classList.remove('active');
    });
    
    if (section === 'keyboard') {
        document.getElementById('keyboardSection').classList.add('active');
        renderKeyboardLayout();
    } else if (section === 'categories') {
        document.getElementById('categoriesSection').classList.add('active');
        renderCategories();
    }
    
    // Close editor
    closeEditor();
}

// Render current view
function renderCurrentView() {
    if (state.currentView === 'keyboard') {
        renderKeyboardLayout();
    } else if (state.currentView === 'categories') {
        if (state.currentCategory && state.currentApp) {
            renderAppKeys();
        } else if (state.currentCategory) {
            renderApps();
        } else {
            renderCategories();
        }
    }
}

// Render keyboard layout
function renderKeyboardLayout() {
    const grid = document.getElementById('keyboardGrid');
    if (!grid) return;
    
    grid.innerHTML = '';
    
    const language = state.config?.settings?.keyboard?.language || 'en-US';
    const layout = state.layouts[language];
    
    if (!layout) {
        grid.innerHTML = '<p style="padding: var(--spacing-lg); text-align: center; color: var(--text-secondary);">No layout found</p>';
        return;
    }
    
    const pageData = layout[state.currentPage];
    if (!pageData) {
        grid.innerHTML = '<p style="padding: var(--spacing-lg); text-align: center; color: var(--text-secondary);">No data for this page</p>';
        return;
    }
    
    // Render keys (5 rows × 12 columns = 60 keys)
    pageData.forEach((key, index) => {
        const keyEl = createKeyElement(key, index, 'keyboard', state.currentPage);
        grid.appendChild(keyEl);
    });
}

// Render categories
function renderCategories() {
    // #region agent log
    fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'app.js:267',message:'renderCategories called',data:{categoriesCount:state.config.categories.length,firstCategoryIcon:state.config.categories[0]?.icon},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H1'})}).catch(()=>{});
    // #endregion
    const categoryNav = document.getElementById('categoryNav');
    const appNav = document.getElementById('appNav');
    const grid = document.getElementById('categoriesGrid');
    const breadcrumb = document.getElementById('breadcrumb');
    
    categoryNav.style.display = 'grid';
    appNav.style.display = 'none';
    grid.style.display = 'none';
    
    categoryNav.innerHTML = '';
    breadcrumb.innerHTML = '<span class="breadcrumb-item">Select Category</span>';
    
    // Add "New Category" card
    const addCard = document.createElement('div');
    addCard.className = 'add-item-card';
    addCard.innerHTML = `
        <div class="add-item-icon">+</div>
        <div class="add-item-label">New Category</div>
    `;
    addCard.addEventListener('click', () => addCategory());
    categoryNav.appendChild(addCard);
    
    // Render categories
    state.config.categories.forEach(category => {
        // #region agent log
        fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'app.js:291',message:'Rendering category card',data:{id:category.id,icon:category.icon,label:category.label,iconType:typeof category.icon},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H1'})}).catch(()=>{});
        // #endregion
        const card = document.createElement('div');
        card.className = 'nav-card';
        
        // Check if icon is emoji (short string) or filename
        const isEmoji = category.icon && category.icon.length <= 2;
        const iconHtml = category.icon 
            ? (isEmoji 
                ? category.icon 
                : `<img src="/icons/${category.icon}.png" alt="${category.icon}" style="width: 2rem; height: 2rem; object-fit: contain;">`)
            : '📁';
        
        card.innerHTML = `
            <div class="nav-card-icon">${iconHtml}</div>
            <div class="nav-card-label">${category.label || category.name}</div>
        `;
        card.addEventListener('click', () => selectCategory(category.id));
        categoryNav.appendChild(card);
    });
}

// Select category and show apps
function selectCategory(categoryId) {
    // #region agent log
    fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'app.js:304',message:'selectCategory called',data:{categoryId:categoryId},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H5'})}).catch(()=>{});
    // #endregion
    state.currentCategory = categoryId;
    state.currentApp = null;
    renderApps();
}

// Render apps for selected category
function renderApps() {
    const category = state.config.categories.find(c => c.id === state.currentCategory);
    // #region agent log
    fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'app.js:311',message:'renderApps called',data:{currentCategory:state.currentCategory,categoryFound:!!category,appsCount:category?.apps?.length},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H4'})}).catch(()=>{});
    // #endregion
    if (!category) return;
    
    const categoryNav = document.getElementById('categoryNav');
    const appNav = document.getElementById('appNav');
    const grid = document.getElementById('categoriesGrid');
    const breadcrumb = document.getElementById('breadcrumb');
    
    categoryNav.style.display = 'none';
    appNav.style.display = 'grid';
    grid.style.display = 'none';
    // #region agent log
    fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'app.js:322',message:'Display states set for apps',data:{categoryNavDisplay:categoryNav.style.display,appNavDisplay:appNav.style.display,gridDisplay:grid.style.display},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H3'})}).catch(()=>{});
    // #endregion
    
    appNav.innerHTML = '';
    breadcrumb.innerHTML = `
        <span class="breadcrumb-item" onclick="renderCategories()">Categories</span>
        <span> / </span>
        <span class="breadcrumb-item">${category.label || category.name}</span>
    `;
    
    // Add "New App" card
    const addCard = document.createElement('div');
    addCard.className = 'add-item-card';
    addCard.innerHTML = `
        <div class="add-item-icon">+</div>
        <div class="add-item-label">New App</div>
    `;
    addCard.addEventListener('click', () => addApp(category.id));
    appNav.appendChild(addCard);
    
    // Render apps
    category.apps.forEach(app => {
        // #region agent log
        fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'app.js:342',message:'Rendering app card',data:{id:app.id,icon:app.icon,label:app.label,iconType:typeof app.icon},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H1'})}).catch(()=>{});
        // #endregion
        const card = document.createElement('div');
        card.className = 'nav-card';
        
        // Check if icon is emoji (short string) or filename
        const isEmoji = app.icon && app.icon.length <= 2;
        const iconHtml = app.icon 
            ? (isEmoji 
                ? app.icon 
                : `<img src="/icons/${app.icon}.png" alt="${app.icon}" style="width: 2rem; height: 2rem; object-fit: contain;">`)
            : '📱';
        
        card.innerHTML = `
            <div class="nav-card-icon">${iconHtml}</div>
            <div class="nav-card-label">${app.label || app.name}</div>
        `;
        card.addEventListener('click', () => selectApp(category.id, app.id));
        appNav.appendChild(card);
    });
}

// Select app and show keys
function selectApp(categoryId, appId) {
    // #region agent log
    fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'app.js:355',message:'selectApp called',data:{categoryId:categoryId,appId:appId},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H5'})}).catch(()=>{});
    // #endregion
    state.currentCategory = categoryId;
    state.currentApp = appId;
    renderAppKeys();
}

// Render app keys
function renderAppKeys() {
    const category = state.config.categories.find(c => c.id === state.currentCategory);
    // #region agent log
    fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'app.js:362',message:'renderAppKeys called',data:{currentCategory:state.currentCategory,currentApp:state.currentApp,categoryFound:!!category},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H2,H4'})}).catch(()=>{});
    // #endregion
    if (!category) return;
    
    const app = category.apps.find(a => a.id === state.currentApp);
    // #region agent log
    fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'app.js:366',message:'App lookup result',data:{appFound:!!app,keysCount:app?.keys?.length,hasKeysArray:Array.isArray(app?.keys)},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H2,H4'})}).catch(()=>{});
    // #endregion
    if (!app) return;
    
    const categoryNav = document.getElementById('categoryNav');
    const appNav = document.getElementById('appNav');
    const grid = document.getElementById('categoriesGrid');
    const breadcrumb = document.getElementById('breadcrumb');
    
    categoryNav.style.display = 'none';
    appNav.style.display = 'none';
    grid.style.display = 'grid';
    // #region agent log
    fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'app.js:376',message:'Display states set for keys',data:{categoryNavDisplay:categoryNav.style.display,appNavDisplay:appNav.style.display,gridDisplay:grid.style.display},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H3'})}).catch(()=>{});
    // #endregion
    
    grid.innerHTML = '';
    breadcrumb.innerHTML = `
        <span class="breadcrumb-item" onclick="renderCategories()">Categories</span>
        <span> / </span>
        <span class="breadcrumb-item" onclick="selectCategory('${category.id}')">${category.label || category.name}</span>
        <span> / </span>
        <span class="breadcrumb-item">${app.label || app.name}</span>
    `;
    
    // Render keys (60 keys)
    // #region agent log
    fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'app.js:388',message:'Before rendering keys loop',data:{keysToRender:app.keys.length},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H2'})}).catch(()=>{});
    // #endregion
    app.keys.forEach((key, index) => {
        const keyEl = createKeyElement(key, index, 'app', `${category.id}:${app.id}`);
        grid.appendChild(keyEl);
    });
}

// Create key element
function createKeyElement(key, index, context, identifier) {
    const keyEl = document.createElement('div');
    
    if (!key || !key.name) {
        keyEl.className = 'key-item empty';
        keyEl.addEventListener('click', () => editKey(null, index, context, identifier));
        return keyEl;
    }
    
    keyEl.className = 'key-item';
    
    const iconHtml = key.icon 
        ? `<img src="/icons/${key.icon}.png" alt="${key.icon}" class="key-icon">`
        : '<div class="key-icon">?</div>';
    
    keyEl.innerHTML = `
        ${iconHtml}
        <div class="key-label">${key.name}</div>
    `;
    
    keyEl.addEventListener('click', () => editKey(key, index, context, identifier));
    
    return keyEl;
}

// Edit key
function editKey(key, index, context, identifier) {
    // Create new key if null
    if (!key) {
        key = {
            name: '',
            icon: null,
            actions: []
        };
    }
    
    state.selectedKey = { key, index, context, identifier };
    
    // Show editor
    const isMobile = window.innerWidth <= 1024;
    
    if (isMobile) {
        // Show bottom sheet
        const sheet = document.getElementById('keyEditorSheet');
        const sheetContent = document.getElementById('sheetEditorContent');
        renderKeyEditor(sheetContent, key);
        sheet.classList.add('active');
    } else {
        // Show side panel
        const panel = document.getElementById('keyEditorPanel');
        const editorContent = document.getElementById('editorContent');
        renderKeyEditor(editorContent, key);
        panel.classList.add('active');
    }
}

// Close editor
function closeEditor() {
    const panel = document.getElementById('keyEditorPanel');
    panel.classList.remove('active');
    
    const sheet = document.getElementById('keyEditorSheet');
    sheet.classList.remove('active');
    
    state.selectedKey = null;
}

// Add category
async function addCategory() {
    const name = prompt('Enter category name:');
    if (!name) return;
    
    const newCategory = {
        id: `cat_${Date.now()}`,
        label: name,
        icon: '📁',
        apps: []
    };
    
    state.config.categories.push(newCategory);
    
    // Save to server immediately
    try {
        const response = await fetch('/api/config', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ config: state.config })
        });
        
        if (response.ok) {
            showToast('Category added successfully', 'success');
            renderCategories();
        } else {
            // Revert on error
            state.config.categories.pop();
            showToast('Failed to add category', 'error');
        }
    } catch (error) {
        // Revert on error
        state.config.categories.pop();
        showToast('Failed to add category', 'error');
        console.error(error);
    }
}

// Add app
async function addApp(categoryId) {
    const name = prompt('Enter app name:');
    if (!name) return;
    
    const category = state.config.categories.find(c => c.id === categoryId);
    if (!category) return;
    
    const newApp = {
        id: `app_${Date.now()}`,
        label: name,
        icon: '📱',
        keys: Array(60).fill(null)
    };
    
    category.apps.push(newApp);
    
    // Save to server immediately
    try {
        const response = await fetch('/api/config', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ config: state.config })
        });
        
        if (response.ok) {
            showToast('App added successfully', 'success');
            renderApps();
        } else {
            // Revert on error
            category.apps.pop();
            showToast('Failed to add app', 'error');
        }
    } catch (error) {
        // Revert on error
        category.apps.pop();
        showToast('Failed to add app', 'error');
        console.error(error);
    }
}

// Load settings values
function loadSettingsValues() {
    if (!state.config) return;
    
    const theme = state.config.settings?.theme || {};
    
    // Load colors
    document.getElementById('bgColor').value = theme.bg?.value || '#141831';
    document.getElementById('bgColorText').value = theme.bg?.value || '#141831';
    document.getElementById('textColor').value = theme.text_color || '#C9CBDA';
    document.getElementById('textColorText').value = theme.text_color || '#C9CBDA';
    document.getElementById('iconColor').value = theme.icon_color || '#6AF0F7';
    document.getElementById('iconColorText').value = theme.icon_color || '#6AF0F7';
    document.getElementById('envColor').value = theme.env_color || '#182242';
    document.getElementById('envColorText').value = theme.env_color || '#182242';
    document.getElementById('accentColor').value = theme.accent_color || '#FF4E8B';
    document.getElementById('accentColorText').value = theme.accent_color || '#FF4E8B';
    
    // Load keyboard settings
    const language = state.config.settings?.keyboard?.language || 'en-US';
    document.getElementById('keyboardLanguage').value = language;
    
    const touchpadLeft = state.config.settings?.touchpad_side_left || false;
    document.getElementById('touchpadLeft').checked = touchpadLeft;
    
    // Update preview
    updateThemePreview();
}

// Save settings
async function saveSettings() {
    if (!state.config) return;
    
    // Update theme
    if (!state.config.settings) state.config.settings = {};
    if (!state.config.settings.theme) state.config.settings.theme = {};
    
    state.config.settings.theme.bg = { value: document.getElementById('bgColor').value };
    state.config.settings.theme.text_color = document.getElementById('textColor').value;
    state.config.settings.theme.icon_color = document.getElementById('iconColor').value;
    state.config.settings.theme.env_color = document.getElementById('envColor').value;
    state.config.settings.theme.accent_color = document.getElementById('accentColor').value;
    
    // Update keyboard settings
    if (!state.config.settings.keyboard) state.config.settings.keyboard = {};
    state.config.settings.keyboard.language = document.getElementById('keyboardLanguage').value;
    state.config.settings.touchpad_side_left = document.getElementById('touchpadLeft').checked;
    
    // Save to server
    try {
        const response = await fetch('/api/config', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ config: state.config })
        });
        
        if (response.ok) {
            showToast('Settings saved successfully', 'success');
        } else {
            showToast('Failed to save settings', 'error');
        }
    } catch (error) {
        showToast('Failed to save settings', 'error');
        console.error(error);
    }
}

// Apply configuration
async function applyConfig() {
    try {
        updateStatus('Applying...', 'loading');
        
        const response = await fetch('/api/apply', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ reload: true })
        });
        
        if (response.ok) {
            showToast('Configuration applied!', 'success');
            updateStatus('Applied', 'ready');
        } else {
            showToast('Failed to apply configuration', 'error');
            updateStatus('Ready', 'ready');
        }
    } catch (error) {
        showToast('Failed to apply configuration', 'error');
        console.error(error);
        updateStatus('Ready', 'ready');
    }
}

// Update status indicator
function updateStatus(text, type) {
    const indicator = document.getElementById('statusIndicator');
    if (!indicator) return;
    
    const dot = indicator.querySelector('.status-dot');
    const statusText = indicator.querySelector('.status-text');
    
    statusText.textContent = text;
    
    // Update dot color
    if (type === 'ready') {
        dot.style.background = '#4ade80'; // green
    } else if (type === 'loading') {
        dot.style.background = '#facc15'; // yellow
    } else if (type === 'error') {
        dot.style.background = '#ef4444'; // red
    }
}

// Show toast notification
function showToast(message, type = 'info') {
    const container = document.getElementById('toastContainer');
    if (!container) return;
    
    const toast = document.createElement('div');
    toast.className = `toast ${type}`;
    toast.innerHTML = `<div class="toast-message">${message}</div>`;
    
    container.appendChild(toast);
    
    // Auto-remove after 3 seconds
    setTimeout(() => {
        toast.style.animation = 'slideIn 0.2s ease-out reverse';
        setTimeout(() => toast.remove(), 200);
    }, 3000);
}

// Make functions globally accessible
window.state = state;
window.renderCurrentView = renderCurrentView;
window.renderCategories = renderCategories;
window.selectCategory = selectCategory;
window.closeEditor = closeEditor;
window.updateThemePreview = updateThemePreview;
window.showToast = showToast;

// Initialize on load
document.addEventListener('DOMContentLoaded', init);