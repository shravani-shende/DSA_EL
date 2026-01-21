#include "../include/rope.h"

// Create a leaf node
RopeNode* create_leaf_node(const char* text, int len) {
    RopeNode* node = (RopeNode*)malloc(sizeof(RopeNode));
    node->text = (char*)malloc(len + 1);
    strncpy(node->text, text, len);
    node->text[len] = '\0';
    node->length = len;
    node->weight = len;
    node->left = NULL;
    node->right = NULL;
    node->parent = NULL;
    node->is_shared = 0;
    node->original = NULL;
    return node;
}

// Create an internal node
RopeNode* create_internal_node(RopeNode* left, RopeNode* right) {
    RopeNode* node = (RopeNode*)malloc(sizeof(RopeNode));
    node->text = NULL;
    node->left = left;
    node->right = right;
    node->weight = (left ? left->length : 0);
    node->length = (left ? left->length : 0) + (right ? right->length : 0);
    node->parent = NULL;
    node->is_shared = 0;
    node->original = NULL;
    if (left) left->parent = node;
    if (right) right->parent = node;
    return node;
}

// Recalculate weight and length of a node
void rope_recalculate_weight(RopeNode* node) {
    if (!node) return;
    if (node->left) {
        rope_recalculate_weight(node->left);
        node->weight = node->left->length;
    } else {
        node->weight = 0;
    }
    node->length = (node->left ? node->left->length : 0) + 
                   (node->right ? node->right->length : 0);
}

// Create a rope from text
Rope* rope_create(const char* text) {
    if (!text) return NULL;
    
    Rope* rope = (Rope*)malloc(sizeof(Rope));
    int len = strlen(text);
    
    if (len <= MAX_LEAF_SIZE) {
        rope->root = create_leaf_node(text, len);
    } else {
        int mid = len / 2;
        Rope* left_rope = rope_create(strndup(text, mid));
        Rope* right_rope = rope_create(text + mid);
        rope->root = create_internal_node(left_rope->root, right_rope->root);
        free(left_rope);
        free(right_rope);
    }
    
    rope->total_length = len;
    rope->doc_id = NULL;
    return rope;
}

// Create empty rope
Rope* rope_create_empty() {
    Rope* rope = (Rope*)malloc(sizeof(Rope));
    rope->root = NULL;
    rope->total_length = 0;
    rope->doc_id = NULL;
    return rope;
}

// Get rope length
int rope_length(Rope* rope) {
    if (!rope || !rope->root) return 0;
    return rope->root->length;
}

// Helper to get character at index
char rope_char_at(Rope* rope, int index) {
    if (!rope || !rope->root || index < 0 || index >= rope->root->length) {
        return '\0';
    }
    
    RopeNode* node = rope->root;
    while (node) {
        if (node->text) {  // Leaf node
            if (index < node->length) {
                return node->text[index];
            }
            return '\0';
        } else {  // Internal node
            if (index < node->weight) {
                node = node->left;
            } else {
                index -= node->weight;
                node = node->right;
            }
        }
    }
    return '\0';
}

// Get node at index
RopeNode* rope_node_at_index(RopeNode* node, int index, int* offset) {
    if (!node) return NULL;
    
    if (node->text) {  // Leaf node
        if (index < node->length) {
            *offset = index;
            return node;
        }
        return NULL;
    } else {  // Internal node
        if (index < node->weight) {
            return rope_node_at_index(node->left, index, offset);
        } else {
            return rope_node_at_index(node->right, index - node->weight, offset);
        }
    }
}

// Convert rope to string
void rope_to_string_helper(RopeNode* node, char* buffer, int* index) {
    if (!node) return;
    
    if (node->text) {  // Leaf node
        int len = strlen(node->text);
        memcpy(buffer + *index, node->text, len);
        *index += len;
    } else {
        rope_to_string_helper(node->left, buffer, index);
        rope_to_string_helper(node->right, buffer, index);
    }
}

char* rope_to_string(Rope* rope) {
    if (!rope || !rope->root) {
        char* empty = (char*)malloc(1);
        empty[0] = '\0';
        return empty;
    }
    
    int len = rope->root->length;
    char* result = (char*)malloc(len + 1);
    int index = 0;
    rope_to_string_helper(rope->root, result, &index);
    result[len] = '\0';
    return result;
}

// Concatenate two ropes
Rope* rope_concat(Rope* rope1, Rope* rope2) {
    if (!rope1 || !rope1->root) return rope2;
    if (!rope2 || !rope2->root) return rope1;
    
    Rope* result = (Rope*)malloc(sizeof(Rope));
    result->root = create_internal_node(rope1->root, rope2->root);
    result->total_length = rope1->total_length + rope2->total_length;
    result->doc_id = rope1->doc_id;
    
    // Don't free input ropes as they might be in use
    return result;
}

// Split rope at index
Rope* rope_split(Rope* rope, int index) {
    if (!rope || !rope->root || index < 0) {
        return rope_create_empty();
    }
    
    if (index >= rope->root->length) {
        return rope_create_empty();
    }
    
    // Simplified split - for full implementation, more complex logic needed
    char* text = rope_to_string(rope);
    if (index >= strlen(text)) {
        free(text);
        return rope_create_empty();
    }
    
    Rope* left = rope_create(strndup(text, index));
    Rope* right = rope_create(text + index);
    free(text);
    
    rope->root = left->root;
    rope->total_length = left->total_length;
    
    return right;
}

// Insert text at index
Rope* rope_insert(Rope* rope, int index, const char* text) {
    if (!rope) rope = rope_create_empty();
    if (!text) return rope;
    
    Rope* left = rope;
    Rope* right = rope_split(rope, index);
    Rope* new_rope = rope_create(text);
    
    Rope* temp1 = rope_concat(left, new_rope);
    Rope* result = rope_concat(temp1, right);
    
    free(new_rope);
    if (right && right->root) rope_destroy(right);
    
    rope->root = result->root;
    rope->total_length = result->total_length;
    
    free(result);
    return rope;
}

// Delete text from start to end
Rope* rope_delete(Rope* rope, int start, int end) {
    if (!rope || start < 0 || end < start) return rope;
    
    char* text = rope_to_string(rope);
    int len = strlen(text);
    
    if (start >= len) {
        free(text);
        return rope;
    }
    
    end = MIN(end, len);
    
    char* new_text = (char*)malloc(start + (len - end) + 1);
    memcpy(new_text, text, start);
    memcpy(new_text + start, text + end, len - end);
    new_text[start + (len - end)] = '\0';
    
    free(text);
    rope_node_destroy(rope->root);
    rope->root = rope_create(new_text)->root;
    rope->total_length = strlen(new_text);
    free(new_text);
    
    return rope;
}

// Get substring
Rope* rope_substring(Rope* rope, int start, int end) {
    if (!rope) return rope_create_empty();
    
    char* text = rope_to_string(rope);
    int len = strlen(text);
    
    if (start >= len) {
        free(text);
        return rope_create_empty();
    }
    
    end = MIN(end, len);
    Rope* result = rope_create(strndup(text + start, end - start));
    free(text);
    return result;
}

// Copy a branch (node) for sharing
Rope* rope_copy_branch(RopeNode* node, const char* new_doc_id) {
    if (!node) return rope_create_empty();
    
    Rope* branch = (Rope*)malloc(sizeof(Rope));
    branch->root = node;
    branch->doc_id = new_doc_id ? strdup(new_doc_id) : NULL;
    branch->total_length = node->length;
    
    // Mark as shared
    node->is_shared = 1;
    node->original = node;
    
    return branch;
}

// Attach a branch to another rope at position
RopeNode* rope_attach_branch(Rope* target_rope, RopeNode* branch, int position) {
    if (!target_rope || !branch) return NULL;
    
    // Mark branch as shared
    branch->is_shared = 1;
    branch->original = branch;
    
    // Split target at position
    Rope* left = target_rope;
    Rope* right = rope_split(target_rope, position);
    
    // Create new rope with branch inserted
    Rope* branch_rope = (Rope*)malloc(sizeof(Rope));
    branch_rope->root = branch;
    branch_rope->total_length = branch->length;
    
    Rope* temp = rope_concat(left, branch_rope);
    Rope* result = rope_concat(temp, right);
    
    target_rope->root = result->root;
    target_rope->total_length = result->total_length;
    
    free(branch_rope);
    if (right && right->root) rope_destroy(right);
    free(result);
    
    return branch;
}

// Destroy rope node
void rope_node_destroy(RopeNode* node) {
    if (!node) return;
    
    // Only destroy if not shared or if we're destroying the original
    if (node->is_shared && node->original != node) {
        return;  // Don't destroy shared nodes
    }
    
    if (node->left) rope_node_destroy(node->left);
    if (node->right) rope_node_destroy(node->right);
    if (node->text) free(node->text);
    free(node);
}

// Destroy rope
void rope_destroy(Rope* rope) {
    if (!rope) return;
    rope_node_destroy(rope->root);
    if (rope->doc_id) free(rope->doc_id);
    free(rope);
}

// Print rope (for debugging)
void rope_print(RopeNode* node, int depth) {
    if (!node) return;
    
    for (int i = 0; i < depth; i++) printf("  ");
    
    if (node->text) {
        printf("Leaf [len=%d, shared=%d]: \"%.20s\"\n", 
               node->length, node->is_shared, node->text);
    } else {
        printf("Internal [len=%d, weight=%d]\n", node->length, node->weight);
        rope_print(node->left, depth + 1);
        rope_print(node->right, depth + 1);
    }
}

