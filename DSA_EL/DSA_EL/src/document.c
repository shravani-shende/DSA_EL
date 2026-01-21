#include "../include/document.h"
#include <time.h>
#include <stdlib.h>
#include <string.h>

DocumentManager* doc_manager_create() {
    DocumentManager* dm = (DocumentManager*)malloc(sizeof(DocumentManager));
    dm->count = 0;
    for (int i = 0; i < MAX_DOCUMENTS; i++) {
        dm->documents[i] = NULL;
    }
    return dm;
}

void doc_manager_destroy(DocumentManager* dm) {
    if (!dm) return;
    for (int i = 0; i < dm->count; i++) {
        if (dm->documents[i]) {
            rope_destroy(dm->documents[i]->content);
            free(dm->documents[i]);
        }
    }
    free(dm);
}

Document* doc_create(DocumentManager* dm, const char* doc_id) {
    if (!dm || !doc_id || dm->count >= MAX_DOCUMENTS) return NULL;
    
    Document* doc = (Document*)malloc(sizeof(Document));
    strncpy(doc->doc_id, doc_id, MAX_DOC_ID - 1);
    doc->doc_id[MAX_DOC_ID - 1] = '\0';
    doc->content = rope_create_empty();
    doc->content->doc_id = strdup(doc_id);
    doc->cursor_position = 0;
    doc->last_modified = time(NULL);
    
    dm->documents[dm->count++] = doc;
    return doc;
}

Document* doc_get(DocumentManager* dm, const char* doc_id) {
    if (!dm || !doc_id) return NULL;
    
    for (int i = 0; i < dm->count; i++) {
        if (dm->documents[i] && strcmp(dm->documents[i]->doc_id, doc_id) == 0) {
            return dm->documents[i];
        }
    }
    return NULL;
}

void doc_destroy(DocumentManager* dm, const char* doc_id) {
    if (!dm || !doc_id) return;
    
    for (int i = 0; i < dm->count; i++) {
        if (dm->documents[i] && strcmp(dm->documents[i]->doc_id, doc_id) == 0) {
            rope_destroy(dm->documents[i]->content);
            free(dm->documents[i]);
            dm->documents[i] = NULL;
            // Shift remaining documents
            for (int j = i; j < dm->count - 1; j++) {
                dm->documents[j] = dm->documents[j + 1];
            }
            dm->count--;
            break;
        }
    }
}

void doc_insert(Document* doc, int position, const char* text) {
    if (!doc || !text) return;
    doc->content = rope_insert(doc->content, position, text);
    doc->last_modified = time(NULL);
}

void doc_delete(Document* doc, int start, int end) {
    if (!doc) return;
    doc->content = rope_delete(doc->content, start, end);
    doc->last_modified = time(NULL);
}

char* doc_get_content(Document* doc) {
    if (!doc) return NULL;
    return rope_to_string(doc->content);
}

int doc_get_length(Document* doc) {
    if (!doc) return 0;
    return rope_length(doc->content);
}

void doc_set_cursor(Document* doc, int position) {
    if (!doc) return;
    int len = doc_get_length(doc);
    doc->cursor_position = (position < 0) ? 0 : (position > len ? len : position);
}

int doc_get_cursor(Document* doc) {
    if (!doc) return 0;
    return doc->cursor_position;
}

RopeNode* doc_copy_branch(Document* doc, int start, int end) {
    if (!doc) return NULL;
    Rope* substring = rope_substring(doc->content, start, end);
    if (!substring || !substring->root) return NULL;
    RopeNode* branch = substring->root;
    free(substring);  // Don't destroy the root, just free the rope wrapper
    return branch;
}

void doc_attach_branch(Document* target, RopeNode* branch, int position) {
    if (!target || !branch) return;
    rope_attach_branch(target->content, branch, position);
    target->last_modified = time(NULL);
}

