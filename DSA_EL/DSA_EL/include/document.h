#ifndef DOCUMENT_H
#define DOCUMENT_H

#include "rope.h"

#define MAX_DOCUMENTS 100
#define MAX_DOC_ID 256

typedef struct Document {
    char doc_id[MAX_DOC_ID];
    Rope* content;
    int cursor_position;
    long last_modified;
} Document;

typedef struct DocumentManager {
    Document* documents[MAX_DOCUMENTS];
    int count;
} DocumentManager;

DocumentManager* doc_manager_create();
void doc_manager_destroy(DocumentManager* dm);
Document* doc_create(DocumentManager* dm, const char* doc_id);
Document* doc_get(DocumentManager* dm, const char* doc_id);
void doc_destroy(DocumentManager* dm, const char* doc_id);
void doc_insert(Document* doc, int position, const char* text);
void doc_delete(Document* doc, int start, int end);
char* doc_get_content(Document* doc);
int doc_get_length(Document* doc);
void doc_set_cursor(Document* doc, int position);
int doc_get_cursor(Document* doc);
RopeNode* doc_copy_branch(Document* doc, int start, int end);
void doc_attach_branch(Document* target, RopeNode* branch, int position);

#endif

