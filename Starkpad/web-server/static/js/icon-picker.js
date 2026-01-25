// Icon Picker - Handles icon selection with search and lazy loading

let selectedIconName = null;

// Open icon picker
function openIconPicker() {
    const modal = document.getElementById('iconPickerModal');
    modal.classList.add('active');
    
    const searchInput = document.getElementById('iconSearch');
    searchInput.value = '';
    searchInput.focus();
    
    renderIconGrid();
    setupIconPickerListeners();
}

// Setup icon picker listeners
function setupIconPickerListeners() {
    const modal = document.getElementById('iconPickerModal');
    const searchInput = document.getElementById('iconSearch');
    const closeBtn = document.getElementById('closeIconPicker');
    
    // Search
    searchInput.removeEventListener('input', handleIconSearch);
    searchInput.addEventListener('input', handleIconSearch);
    
    // Close button
    closeBtn.onclick = closeIconPicker;
    
    // Close on background click
    modal.onclick = (e) => {
        if (e.target === modal) {
            closeIconPicker();
        }
    };
}

// Handle icon search
function handleIconSearch(e) {
    const query = e.target.value.toLowerCase();
    renderIconGrid(query);
}

// Render icon grid
function renderIconGrid(searchQuery = '') {
    const grid = document.getElementById('iconGrid');
    grid.innerHTML = '';
    
    const filteredIcons = state.icons.filter(icon => 
        icon.name.toLowerCase().includes(searchQuery)
    );
    
    if (filteredIcons.length === 0) {
        grid.innerHTML = '<p style="text-align: center; color: var(--text-secondary); padding: var(--spacing-lg);">No icons found</p>';
        return;
    }
    
    // Limit to first 200 for performance
    const iconsToShow = filteredIcons.slice(0, 200);
    
    iconsToShow.forEach(icon => {
        const item = document.createElement('div');
        item.className = 'icon-grid-item';
        item.title = icon.name;
        item.innerHTML = `<img src="/icons/${icon.filename}" alt="${icon.name}" loading="lazy">`;
        
        item.addEventListener('click', () => {
            selectIcon(icon.name);
        });
        
        grid.appendChild(item);
    });
    
    if (filteredIcons.length > 200) {
        const message = document.createElement('p');
        message.style.cssText = 'text-align: center; color: var(--text-secondary); padding: var(--spacing-md); grid-column: 1 / -1;';
        message.textContent = `Showing first 200 of ${filteredIcons.length} icons. Use search to narrow results.`;
        grid.appendChild(message);
    }
}

// Select icon
function selectIcon(iconName) {
    selectedIconName = iconName;
    
    // Update key editor preview
    const iconPreview = document.getElementById('iconPreview');
    const iconNameEl = document.getElementById('iconName');
    
    if (iconPreview && iconNameEl) {
        iconPreview.innerHTML = `<img src="/icons/${iconName}.png" alt="${iconName}">`;
        iconNameEl.textContent = iconName;
    }
    
    // Update key object
    if (state.selectedKey) {
        state.selectedKey.key.icon = iconName;
    }
    
    closeIconPicker();
}

// Close icon picker
function closeIconPicker() {
    const modal = document.getElementById('iconPickerModal');
    modal.classList.remove('active');
}

// Make functions globally accessible
window.openIconPicker = openIconPicker;
window.selectIcon = selectIcon;
window.closeIconPicker = closeIconPicker;
