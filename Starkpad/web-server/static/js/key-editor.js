// Key Editor - Handles key editing with action configuration and macro support

// Render key editor
function renderKeyEditor(container, key) {
    if (!state.selectedKey) return;
    
    container.innerHTML = `
        <form class="editor-form" onsubmit="event.preventDefault(); saveKey();">
            <div class="form-group">
                <label>Key Label</label>
                <input type="text" id="keyName" value="${key.name || ''}" placeholder="e.g., Copy, Esc, F1">
            </div>
            
            <div class="form-group">
                <label>Icon</label>
                <div class="icon-select-button" onclick="openIconPicker()">
                    <div class="icon-preview" id="iconPreview">
                        ${key.icon ? `<img src="/icons/${key.icon}.png" alt="${key.icon}">` : '<span>?</span>'}
                    </div>
                    <span id="iconName">${key.icon || 'Choose icon...'}</span>
                </div>
            </div>
            
            <div class="form-group">
                <label>Actions</label>
                <div id="actionList" class="action-list">
                    <!-- Actions will be rendered here -->
                </div>
                <div style="display: flex; gap: var(--spacing-sm);">
                    <button type="button" class="btn-add-action" onclick="addAction()" style="flex: 2;">
                        + Add Action
                    </button>
                    <button type="button" class="btn btn-success" onclick="recordKey()" style="flex: 1;">
                        🎙️ Record Key
                    </button>
                </div>
            </div>
            
            <div class="editor-actions">
                <button type="submit" class="btn btn-primary">Save</button>
                <button type="button" class="btn btn-secondary" onclick="cancelEdit()">Cancel</button>
                <button type="button" class="btn btn-danger" onclick="deleteKey()" style="margin-left: auto;">Delete Key</button>
            </div>
        </form>
    `;
    
    renderActions(key);
}

// Render actions list
function renderActions(key) {
    const actionList = document.getElementById('actionList');
    if (!actionList) return;
    
    const actions = key.actions || (key.shortcut ? [key.shortcut] : []);
    
    if (actions.length === 0) {
        actionList.innerHTML = '<p style="text-align: center; color: var(--text-secondary); padding: var(--spacing-md);">No actions configured</p>';
        return;
    }
    
    actionList.innerHTML = '';
    actions.forEach((action, index) => {
        const actionEl = createActionElement(action, index);
        actionList.appendChild(actionEl);
    });
}

// Create action element
function createActionElement(action, index) {
    const actionEl = document.createElement('div');
    actionEl.className = 'action-item';
    
    const details = formatActionDetails(action);
    
    actionEl.innerHTML = `
        <div class="action-item-content">
            <div class="action-type">${action.t}</div>
            <div class="action-details">${details}</div>
        </div>
        <button type="button" class="btn-remove" onclick="removeAction(${index})">✕</button>
    `;
    
    // Make action editable on click
    actionEl.querySelector('.action-item-content').addEventListener('click', () => {
        editAction(index);
    });
    
    return actionEl;
}

// Format action details for display
function formatActionDetails(action) {
    switch (action.t) {
        case 'key':
            const mods = action.m ? action.m.join('+') + '+' : '';
            return `${mods}${action.k}`;
        case 'text':
            return `"${action.k}"`;
        case 'layer':
            return `Switch to ${action.k}`;
        case 'mouse':
            return `Button ${action.button}`;
        default:
            return 'Unknown action';
    }
}

// Add action
function addAction() {
    const actionModal = document.createElement('div');
    actionModal.className = 'modal active';
    actionModal.innerHTML = `
        <div class="modal-content" style="max-width: 500px;">
            <div class="modal-header">
                <h3>Add Action</h3>
                <button class="btn-close" onclick="closeActionModal()">&times;</button>
            </div>
            <div class="modal-body">
                <form id="actionForm" onsubmit="event.preventDefault(); saveAction();">
                    <div class="form-group">
                        <label>Action Type</label>
                        <select id="actionType" onchange="updateActionForm()">
                            <option value="key">Key Press</option>
                            <option value="text">Type Text</option>
                            <option value="layer">Switch Layer</option>
                            <option value="mouse">Mouse Click</option>
                        </select>
                    </div>
                    
                    <div id="actionFormContent"></div>
                    
                    <div style="display: flex; gap: var(--spacing-sm); margin-top: var(--spacing-lg);">
                        <button type="submit" class="btn btn-primary" style="flex: 1;">Add</button>
                        <button type="button" class="btn btn-secondary" onclick="closeActionModal()" style="flex: 1;">Cancel</button>
                    </div>
                </form>
            </div>
        </div>
    `;
    
    document.body.appendChild(actionModal);
    actionModal.dataset.editIndex = '-1'; // New action
    updateActionForm();
    
    // Close on background click
    actionModal.addEventListener('click', (e) => {
        if (e.target === actionModal) {
            closeActionModal();
        }
    });
}

// Edit action
function editAction(index) {
    const key = state.selectedKey.key;
    const actions = key.actions || (key.shortcut ? [key.shortcut] : []);
    const action = actions[index];
    
    const actionModal = document.createElement('div');
    actionModal.className = 'modal active';
    actionModal.innerHTML = `
        <div class="modal-content" style="max-width: 500px;">
            <div class="modal-header">
                <h3>Edit Action</h3>
                <button class="btn-close" onclick="closeActionModal()">&times;</button>
            </div>
            <div class="modal-body">
                <form id="actionForm" onsubmit="event.preventDefault(); saveAction();">
                    <div class="form-group">
                        <label>Action Type</label>
                        <select id="actionType" onchange="updateActionForm()">
                            <option value="key" ${action.t === 'key' ? 'selected' : ''}>Key Press</option>
                            <option value="text" ${action.t === 'text' ? 'selected' : ''}>Type Text</option>
                            <option value="layer" ${action.t === 'layer' ? 'selected' : ''}>Switch Layer</option>
                            <option value="mouse" ${action.t === 'mouse' ? 'selected' : ''}>Mouse Click</option>
                        </select>
                    </div>
                    
                    <div id="actionFormContent"></div>
                    
                    <div style="display: flex; gap: var(--spacing-sm); margin-top: var(--spacing-lg);">
                        <button type="submit" class="btn btn-primary" style="flex: 1;">Save</button>
                        <button type="button" class="btn btn-secondary" onclick="closeActionModal()" style="flex: 1;">Cancel</button>
                    </div>
                </form>
            </div>
        </div>
    `;
    
    document.body.appendChild(actionModal);
    actionModal.dataset.editIndex = index;
    actionModal.dataset.editAction = JSON.stringify(action);
    updateActionForm();
}

// Update action form based on type
function updateActionForm() {
    const type = document.getElementById('actionType').value;
    const content = document.getElementById('actionFormContent');
    const modal = document.querySelector('.modal.active');
    const editAction = modal?.dataset?.editAction ? JSON.parse(modal.dataset.editAction) : null;
    
    switch (type) {
        case 'key':
            content.innerHTML = `
                <div class="form-group">
                    <label>Key</label>
                    <input type="text" id="actionKey" value="${editAction?.k || ''}" placeholder="e.g., A, ESC, F1" required>
                </div>
                <div class="form-group">
                    <label>Modifiers</label>
                    <div class="modifier-checkboxes">
                        <label class="checkbox-label">
                            <input type="checkbox" value="CTRL" ${editAction?.m?.includes('CTRL') ? 'checked' : ''}>
                            <span>Ctrl</span>
                        </label>
                        <label class="checkbox-label">
                            <input type="checkbox" value="SHIFT" ${editAction?.m?.includes('SHIFT') ? 'checked' : ''}>
                            <span>Shift</span>
                        </label>
                        <label class="checkbox-label">
                            <input type="checkbox" value="ALT" ${editAction?.m?.includes('ALT') ? 'checked' : ''}>
                            <span>Alt</span>
                        </label>
                        <label class="checkbox-label">
                            <input type="checkbox" value="GUI" ${editAction?.m?.includes('GUI') ? 'checked' : ''}>
                            <span>GUI</span>
                        </label>
                    </div>
                </div>
            `;
            break;
        case 'text':
            content.innerHTML = `
                <div class="form-group">
                    <label>Text to Type</label>
                    <textarea id="actionText" rows="3" placeholder="Enter text..." required>${editAction?.k || ''}</textarea>
                </div>
            `;
            break;
        case 'layer':
            content.innerHTML = `
                <div class="form-group">
                    <label>Layer/Page</label>
                    <select id="actionLayer" required>
                        <option value="0" ${editAction?.k === '0' ? 'selected' : ''}>Layer 0 (page1)</option>
                        <option value="1" ${editAction?.k === '1' ? 'selected' : ''}>Layer 1 (page2)</option>
                    </select>
                </div>
            `;
            break;
        case 'mouse':
            content.innerHTML = `
                <div class="form-group">
                    <label>Mouse Button</label>
                    <select id="actionButton" required>
                        <option value="1" ${editAction?.button === 1 ? 'selected' : ''}>Left Click</option>
                        <option value="2" ${editAction?.button === 2 ? 'selected' : ''}>Right Click</option>
                        <option value="3" ${editAction?.button === 3 ? 'selected' : ''}>Middle Click</option>
                        <option value="4" ${editAction?.button === 4 ? 'selected' : ''}>Back</option>
                        <option value="5" ${editAction?.button === 5 ? 'selected' : ''}>Forward</option>
                    </select>
                </div>
            `;
            break;
    }
}

// Save action
function saveAction() {
    const modal = document.querySelector('.modal.active');
    const editIndex = parseInt(modal.dataset.editIndex);
    const type = document.getElementById('actionType').value;
    
    let action = { t: type };
    
    switch (type) {
        case 'key':
            action.k = document.getElementById('actionKey').value;
            const mods = [];
            document.querySelectorAll('.modifier-checkboxes input:checked').forEach(cb => {
                mods.push(cb.value);
            });
            if (mods.length > 0) {
                action.m = mods;
            }
            break;
        case 'text':
            action.k = document.getElementById('actionText').value;
            break;
        case 'layer':
            action.k = document.getElementById('actionLayer').value;
            break;
        case 'mouse':
            action.button = parseInt(document.getElementById('actionButton').value);
            break;
    }
    
    const key = state.selectedKey.key;
    if (!key.actions) {
        key.actions = key.shortcut ? [key.shortcut] : [];
        delete key.shortcut;
    }
    
    if (editIndex === -1) {
        // New action
        key.actions.push(action);
    } else {
        // Edit existing
        key.actions[editIndex] = action;
    }
    
    renderActions(key);
    closeActionModal();
}

// Remove action
function removeAction(index) {
    const key = state.selectedKey.key;
    const actions = key.actions || (key.shortcut ? [key.shortcut] : []);
    
    if (!key.actions) {
        key.actions = [...actions];
        delete key.shortcut;
    }
    
    key.actions.splice(index, 1);
    renderActions(key);
}

// Close action modal
function closeActionModal() {
    const modal = document.querySelector('.modal.active');
    if (modal && modal.id !== 'iconPickerModal') {
        modal.remove();
    }
}

// Save key
async function saveKey() {
    if (!state.selectedKey) return;
    
    const { key, index, context, identifier } = state.selectedKey;
    
    // Update key data
    key.name = document.getElementById('keyName').value;
    // #region agent log
    fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'key-editor.js:347',message:'saveKey called',data:{context:context,identifier:identifier,keyName:key.name,keyIcon:key.icon,actionsCount:key.actions?.length},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H6,H9'})}).catch(()=>{});
    // #endregion
    
    // Determine where to save
    if (context === 'keyboard') {
        const layout = state.layouts[state.config.settings.keyboard.language];
        layout[identifier][index] = key;
        
        // Save keyboard layout
        try {
            const response = await fetch('/api/config/layout', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({
                    layout: layout,
                    language: state.config.settings.keyboard.language
                })
            });
            // #region agent log
            const responseClone = response.clone();
            const responseText = await responseClone.text();
            fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'key-editor.js:363',message:'Layout save response',data:{ok:response.ok,status:response.status,statusText:response.statusText,responseText:responseText},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H6,H7'})}).catch(()=>{});
            // #endregion
            
            if (response.ok) {
                showToast('Key saved successfully', 'success');
                renderCurrentView();
                closeEditor();
            } else {
                showToast('Failed to save key', 'error');
            }
        } catch (error) {
            // #region agent log
            fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'key-editor.js:372',message:'Layout save error',data:{errorMessage:error.message,errorStack:error.stack},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H6,H8'})}).catch(()=>{});
            // #endregion
            showToast('Failed to save key', 'error');
            console.error(error);
        }
    } else if (context === 'app') {
        // Save to config
        try {
            // #region agent log
            fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'key-editor.js:378',message:'Before app config save',data:{configCategoriesCount:state.config.categories.length,configSize:JSON.stringify(state.config).length},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H7'})}).catch(()=>{});
            // #endregion
            const response = await fetch('/api/config', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ config: state.config })
            });
            // #region agent log
            const responseClone = response.clone();
            const responseText = await responseClone.text();
            fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'key-editor.js:384',message:'App config save response',data:{ok:response.ok,status:response.status,statusText:response.statusText,responseText:responseText},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H6,H7'})}).catch(()=>{});
            // #endregion
            
            if (response.ok) {
                showToast('Key saved successfully', 'success');
                renderCurrentView();
                closeEditor();
            } else {
                showToast('Failed to save key', 'error');
            }
        } catch (error) {
            // #region agent log
            fetch('http://localhost:7243/ingest/e5deab1d-2451-4095-97ad-ab01963c5a14',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({location:'key-editor.js:392',message:'App config save error',data:{errorMessage:error.message,errorStack:error.stack},timestamp:Date.now(),sessionId:'debug-session',hypothesisId:'H6,H8'})}).catch(()=>{});
            // #endregion
            showToast('Failed to save key', 'error');
            console.error(error);
        }
    }
}

// Cancel edit
function cancelEdit() {
    closeEditor();
    const sheet = document.getElementById('keyEditorSheet');
    sheet.classList.remove('active');
}

// Delete key
function deleteKey() {
    if (!state.selectedKey) return;
    
    if (!confirm('Are you sure you want to delete this key?')) {
        return;
    }
    
    const { index, context, identifier } = state.selectedKey;
    
    if (context === 'keyboard') {
        const layout = state.layouts[state.config.settings.keyboard.language];
        layout[identifier][index] = null;
    } else if (context === 'app') {
        const category = state.config.categories.find(c => c.id === state.currentCategory);
        const app = category.apps.find(a => a.id === state.currentApp);
        app.keys[index] = null;
    }
    
    showToast('Key deleted', 'success');
    renderCurrentView();
    closeEditor();
}

// Record key from keyboard
function recordKey() {
    const modal = document.createElement('div');
    modal.className = 'modal active';
    modal.innerHTML = `
        <div class="modal-content" style="max-width: 600px;">
            <div class="modal-header">
                <h3>🎙️ Record Key Press</h3>
                <button class="btn-close" onclick="stopRecording()">&times;</button>
            </div>
            <div class="modal-body">
                <div style="text-align: center; padding: var(--spacing-xl);">
                    <div style="font-size: 3rem; margin-bottom: var(--spacing-lg);">⌨️</div>
                    <h3 style="color: var(--icon-color); margin-bottom: var(--spacing-md);">Press any key combination...</h3>
                    <p style="color: var(--text-secondary); margin-bottom: var(--spacing-lg);">
                        Press the key or key combination you want to record.
                        Modifiers (Ctrl, Shift, Alt, etc.) will be detected automatically.
                    </p>
                    <div id="recordedKey" style="
                        padding: var(--spacing-lg);
                        background: var(--bg-tertiary);
                        border-radius: var(--radius-md);
                        min-height: 60px;
                        display: flex;
                        align-items: center;
                        justify-content: center;
                        font-size: 1.5rem;
                        color: var(--accent-color);
                        font-weight: 600;
                        border: 2px dashed var(--border-color);
                    ">
                        Waiting for key press...
                    </div>
                    <p style="color: var(--text-secondary); margin-top: var(--spacing-md); font-size: 0.875rem;">
                        Press ESC to cancel
                    </p>
                </div>
            </div>
        </div>
    `;
    
    document.body.appendChild(modal);
    modal.dataset.recording = 'true';
    
    // Key mapping for special keys
    const keyMap = {
        'Control': 'CTRL',
        'Shift': 'SHIFT',
        'Alt': 'ALT',
        'Meta': 'GUI',
        ' ': 'SPACE',
        'Enter': 'ENTER',
        'Escape': 'ESC',
        'Backspace': 'BACKSPACE',
        'Tab': 'TAB',
        'CapsLock': 'CAPS',
        'ArrowUp': 'UP',
        'ArrowDown': 'DOWN',
        'ArrowLeft': 'LEFT',
        'ArrowRight': 'RIGHT',
        'Delete': 'DELETE',
        'Home': 'HOME',
        'End': 'END',
        'PageUp': 'PAGE_UP',
        'PageDown': 'PAGE_DOWN',
        'Insert': 'INSERT'
    };
    
    // Listen for keypress
    const handleKeyPress = (e) => {
        e.preventDefault();
        
        if (e.key === 'Escape') {
            stopRecording();
            return;
        }
        
        // Get modifiers
        const modifiers = [];
        if (e.ctrlKey) modifiers.push('CTRL');
        if (e.shiftKey) modifiers.push('SHIFT');
        if (e.altKey) modifiers.push('ALT');
        if (e.metaKey) modifiers.push('GUI');
        
        // Get key
        let key = e.key;
        if (keyMap[key]) {
            key = keyMap[key];
        } else if (key.length === 1) {
            key = key.toUpperCase();
        } else if (key.startsWith('F') && !isNaN(key.substring(1))) {
            // Function keys (F1-F12)
            key = key.toUpperCase();
        }
        
        // Don't record if it's only a modifier key
        if (['CTRL', 'SHIFT', 'ALT', 'GUI'].includes(key)) {
            return;
        }
        
        // Display recorded key
        const display = modifiers.length > 0 
            ? modifiers.join('+') + '+' + key
            : key;
        
        document.getElementById('recordedKey').textContent = display;
        document.getElementById('recordedKey').style.borderColor = 'var(--icon-color)';
        document.getElementById('recordedKey').style.background = 'var(--bg-primary)';
        
        // Wait a moment then create the action
        setTimeout(() => {
            const action = {
                t: 'key',
                k: key
            };
            
            if (modifiers.length > 0) {
                action.m = modifiers;
            }
            
            // Add to key's actions
            if (!state.selectedKey) {
                stopRecording();
                return;
            }
            
            const key_obj = state.selectedKey.key;
            if (!key_obj.actions) {
                key_obj.actions = key_obj.shortcut ? [key_obj.shortcut] : [];
                delete key_obj.shortcut;
            }
            
            key_obj.actions.push(action);
            renderActions(key_obj);
            
            showToast(`Recorded: ${display}`, 'success');
            stopRecording();
        }, 500);
    };
    
    window.addEventListener('keydown', handleKeyPress);
    modal.dataset.keyHandler = 'attached';
    
    // Close on background click
    modal.addEventListener('click', (e) => {
        if (e.target === modal) {
            stopRecording();
        }
    });
}

// Stop recording
function stopRecording() {
    const modal = document.querySelector('.modal[data-recording="true"]');
    if (modal) {
        // Remove event listener
        modal.remove();
    }
}

// Make functions globally accessible
window.renderKeyEditor = renderKeyEditor;
window.addAction = addAction;
window.editAction = editAction;
window.removeAction = removeAction;
window.updateActionForm = updateActionForm;
window.saveAction = saveAction;
window.closeActionModal = closeActionModal;
window.saveKey = saveKey;
window.cancelEdit = cancelEdit;
window.deleteKey = deleteKey;
window.recordKey = recordKey;
window.stopRecording = stopRecording;
