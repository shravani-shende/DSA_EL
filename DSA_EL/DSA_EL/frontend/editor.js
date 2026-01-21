const API_URL = 'http://localhost:8080/api';
let currentDocId = 'doc1';
let editor = null;
let spellErrors = [];
let isRealTimeSpellCheck = true;
let spellCheckTimeout = null;

// Initialize editor
document.addEventListener('DOMContentLoaded', () => {
    editor = document.getElementById('editor');
    
    // Create default document
    createDocument('doc1');
    
    // Event listeners
    document.getElementById('newDocBtn').addEventListener('click', createNewDocument);
    document.getElementById('saveFileBtn').addEventListener('click', () => showFileModal('save'));
    document.getElementById('vagueCheckBtn').addEventListener('click', checkVague);
    document.getElementById('plagiarismCheckBtn').addEventListener('click', checkPlagiarism);
    document.getElementById('executeFileBtn').addEventListener('click', executeFileOperation);
    document.getElementById('downloadFileBtn').addEventListener('click', downloadFile);
    document.querySelector('.close').addEventListener('click', closeModal);
    
    // Editor event listeners
    editor.addEventListener('input', debounce(handleTextChange, 300));
    editor.addEventListener('input', () => {
        if (isRealTimeSpellCheck) {
            clearTimeout(spellCheckTimeout);
            spellCheckTimeout = setTimeout(() => {
                checkSpellingRealTime();
            }, 1000);
        }
    });
    editor.addEventListener('keyup', updateCursorPosition);
    editor.addEventListener('click', updateCursorPosition);
});

function debounce(func, wait) {
    let timeout;
    return function executedFunction(...args) {
        const later = () => {
            clearTimeout(timeout);
            func(...args);
        };
        clearTimeout(timeout);
        timeout = setTimeout(later, wait);
    };
}

async function apiCall(method, data) {
    try {
        const response = await fetch(API_URL, {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json',
            },
            body: JSON.stringify({ method, ...data })
        });
        
        const result = await response.json();
        return result;
    } catch (error) {
        console.error('API Error:', error);
        updateStatus('Error: ' + error.message);
        return { status: 'error', message: error.message };
    }
}

function updateStatus(message) {
    document.getElementById('status').textContent = message;
    setTimeout(() => {
        document.getElementById('status').textContent = 'Ready';
    }, 3000);
}

function updateCursorPosition() {
    const pos = editor.selectionStart;
    document.getElementById('cursorPos').textContent = `Position: ${pos}`;
}

function updateCharCount() {
    const count = editor.value.length;
    document.getElementById('charCount').textContent = `${count} characters`;
}

async function createDocument(docId) {
    const result = await apiCall('create_document', { doc_id: docId });
    if (result.status === 'success') {
        currentDocId = docId;
        return true;
    }
    return false;
}

async function createNewDocument() {
    if (confirm('Create a new document? Current content will be cleared.')) {
        await createDocument('doc' + Date.now());
        editor.value = '';
        clearHighlights();
        updateCharCount();
        updateStatus('New document created');
    }
}

async function handleTextChange() {
    await saveDocument();
    updateCharCount();
}

async function saveDocument() {
    const text = editor.value;
    const len = text.length;
    
    // Delete all and insert new text
    await apiCall('delete_text', { 
        doc_id: currentDocId, 
        start: 0, 
        end: len 
    });
    
    if (text.length > 0) {
        await apiCall('insert_text', { 
            doc_id: currentDocId, 
            position: 0, 
            text: text 
        });
    }
}

async function checkSpellingRealTime() {
    await saveDocument();
    const result = await apiCall('spell_check', { doc_id: currentDocId });
    
    if (result.status === 'success' && result.data) {
        const data = typeof result.data === 'string' ? JSON.parse(result.data) : result.data;
        spellErrors = data.errors || [];
        displaySpellErrors(spellErrors);
        applySpellCheckHighlights();
    }
}

async function checkVague() {
    updateStatus('Checking for vague sentences...');
    
    await saveDocument();
    const result = await apiCall('vague_check', { doc_id: currentDocId });
    
    if (result.status === 'success' && result.data) {
        const data = typeof result.data === 'string' ? JSON.parse(result.data) : result.data;
        displayVagueSentences(data.matches || []);
        highlightVagueSentences(data.matches || []);
        updateStatus('Vague check completed');
    } else {
        updateStatus('Vague check failed');
    }
}

async function checkPlagiarism() {
    updateStatus('🔍 Checking online sources for plagiarism...');
    
    await saveDocument();
    const result = await apiCall('plagiarism_check_online', { 
        doc_id: currentDocId,
        text: editor.value 
    });
    
    if (result.status === 'success' && result.data) {
        const data = typeof result.data === 'string' ? JSON.parse(result.data) : result.data;
        
        // Display overall percentage
        const percentage = data.overall_percentage || 0;
        const percentageEl = document.getElementById('plagiarismPercentage');
        percentageEl.innerHTML = `
            <div class="percentage-display" style="
                font-size: 24px; 
                font-weight: bold; 
                color: ${percentage > 50 ? '#dc3545' : percentage > 25 ? '#ffc107' : '#28a745'};
                text-align: center;
                padding: 10px;
                background: ${percentage > 50 ? '#f8d7da' : percentage > 25 ? '#fff3cd' : '#d4edda'};
                border-radius: 5px;
                margin-bottom: 10px;
            ">
                ${percentage.toFixed(1)}% Plagiarized
            </div>
            <div style="font-size: 12px; color: #666; text-align: center;">
                ${data.matched_sentences || 0} of ${data.total_sentences || 0} sentences matched
            </div>
        `;
        
        displayPlagiarismMatches(data.matches || []);
        highlightPlagiarism(data.matches || []);
        updateStatus('✅ Online plagiarism check completed');
    } else {
        updateStatus('❌ Plagiarism check failed: ' + (result.message || 'Unknown error'));
    }
}

function displaySpellErrors(errors) {
    const container = document.getElementById('spellErrors');
    container.innerHTML = '';
    
    if (errors.length === 0) {
        container.innerHTML = '<div class="error-item" style="color: #28a745;">✓ No spelling errors found!</div>';
        return;
    }
    
    errors.forEach(error => {
        const div = document.createElement('div');
        div.className = 'error-item spell-error';
        const suggestions = error.suggestions && error.suggestions.length > 0 
            ? `Suggestions: ${error.suggestions.join(', ')}` 
            : 'No suggestions';
        div.innerHTML = `<strong>${error.word}</strong><div class="suggestions">${suggestions}</div>`;
        div.onclick = () => {
            if (error.suggestions && error.suggestions.length > 0) {
                const text = editor.value;
                const before = text.substring(0, error.start_pos);
                const after = text.substring(error.end_pos);
                editor.value = before + error.suggestions[0] + after;
                handleTextChange();
                checkSpellingRealTime();
            }
        };
        container.appendChild(div);
    });
}

function displayVagueSentences(matches) {
    const container = document.getElementById('vagueSentences');
    container.innerHTML = '';
    
    if (matches.length === 0) {
        container.innerHTML = '<div class="error-item">No vague sentences found!</div>';
        return;
    }
    
    matches.forEach(match => {
        const div = document.createElement('div');
        div.className = 'error-item vague-error';
        div.innerHTML = `<strong>Vagueness: ${(match.vagueness_score * 100).toFixed(1)}%</strong><div>${match.sentence.substring(0, 100)}...</div>`;
        container.appendChild(div);
    });
}

function displayPlagiarismMatches(matches) {
    const container = document.getElementById('plagiarismMatches');
    container.innerHTML = '';
    
    if (matches.length === 0) {
        container.innerHTML = '<div class="error-item" style="color: #28a745;">✓ Original content! No plagiarism detected.</div>';
        return;
    }
    
    matches.forEach(match => {
        const div = document.createElement('div');
        div.className = 'error-item plagiarism-error';
        const source = match.source_url || match.source_title ? 
            `<div style="font-size: 11px; margin-top: 5px; color: #666;">Source: ${match.source_title || 'Online'}<br><a href="${match.source_url || '#'}" target="_blank" style="color: #007bff;">${match.source_url || 'View source'}</a></div>` : '';
        div.innerHTML = `
            <strong>${(match.similarity * 100).toFixed(1)}% Similar</strong>
            <div>${match.matched_text.substring(0, 100)}...</div>
            ${source}
        `;
        container.appendChild(div);
    });
}

function applySpellCheckHighlights() {
    // Visual highlighting handled in sidebar for now
}

function highlightVagueSentences(matches) {
    // Visual highlighting would require contenteditable div
}

function highlightPlagiarism(matches) {
    // Visual highlighting would require contenteditable div
}

function clearHighlights() {
    spellErrors = [];
    document.getElementById('spellErrors').innerHTML = '';
    document.getElementById('vagueSentences').innerHTML = '';
    document.getElementById('plagiarismMatches').innerHTML = '';
    document.getElementById('plagiarismPercentage').innerHTML = '';
}

function showFileModal(mode) {
    const modal = document.getElementById('fileModal');
    const title = document.getElementById('fileModalTitle');
    title.textContent = 'Save File';
    modal.style.display = 'block';
    
    // Set default filename with timestamp
    const timestamp = new Date().toISOString().slice(0, 10).replace(/-/g, '');
    document.getElementById('filePathInput').value = `document_${timestamp}.txt`;
}

function closeModal() {
    document.getElementById('fileModal').style.display = 'none';
}

async function executeFileOperation() {
    const fileName = document.getElementById('filePathInput').value || 'document.txt';
    
    if (!fileName) {
        alert('Please enter a file name');
        return;
    }
    
    await saveDocument();
    
    const result = await apiCall('save_file', {
        doc_id: currentDocId,
        file_path: fileName
    });
    
    if (result.status === 'success') {
        updateStatus('✅ File saved successfully: ' + fileName);
        closeModal();
    } else {
        updateStatus('❌ Failed to save file: ' + (result.message || 'Unknown error'));
    }
}

function downloadFile() {
    const fileName = document.getElementById('filePathInput').value || 'document.txt';
    const content = editor.value;
    
    // Create blob and download
    const blob = new Blob([content], { type: 'text/plain' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = fileName;
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    URL.revokeObjectURL(url);
    
    updateStatus('✅ File downloaded: ' + fileName);
    closeModal();
}

// Close modal when clicking outside
window.onclick = function(event) {
    const modal = document.getElementById('fileModal');
    if (event.target === modal) {
        closeModal();
    }
}
