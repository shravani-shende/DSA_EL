#ifndef ROPE_H
#define ROPE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Windows compatibility: declare strndup and strdup if not available
#if defined(_WIN32) || defined(__MINGW32__)
char* strndup(const char* str, size_t n);
char* strdup(const char* str);
#else
#define _GNU_SOURCE
#endif

#define MAX_LEAF_SIZE 10
#define MIN(a, b) ((a) < (b) ? (a) : (b))

// Rope Node Structure
typedef struct RopeNode {
    char* text;                    // Text for leaf nodes
    int length;                    // Length of the substring
    int weight;                    // Weight (left subtree length)
    struct RopeNode* left;         // Left child
    struct RopeNode* right;        // Right child
    struct RopeNode* parent;       // Parent node (for linking between documents)
    int is_shared;                 // Flag if node is shared between documents
    struct RopeNode* original;     // Pointer to original node if shared
} RopeNode;

// Rope Tree Structure (Document)
typedef struct Rope {
    RopeNode* root;
    char* doc_id;                  // Document identifier
    int total_length;
} Rope;

// Function declarations
RopeNode* create_leaf_node(const char* text, int len);
RopeNode* create_internal_node(RopeNode* left, RopeNode* right);
Rope* rope_create(const char* text);
Rope* rope_create_empty();
void rope_destroy(Rope* rope);
void rope_node_destroy(RopeNode* node);
char* rope_to_string(Rope* rope);
void rope_to_string_helper(RopeNode* node, char* buffer, int* index);
Rope* rope_concat(Rope* rope1, Rope* rope2);
Rope* rope_split(Rope* rope, int index);
Rope* rope_insert(Rope* rope, int index, const char* text);
Rope* rope_delete(Rope* rope, int start, int end);
Rope* rope_substring(Rope* rope, int start, int end);
char rope_char_at(Rope* rope, int index);
void rope_print(RopeNode* node, int depth);
int rope_length(Rope* rope);
RopeNode* rope_node_at_index(RopeNode* node, int index, int* offset);
void rope_recalculate_weight(RopeNode* node);
Rope* rope_copy_branch(RopeNode* node, const char* new_doc_id);
RopeNode* rope_attach_branch(Rope* target_rope, RopeNode* branch, int position);

#endif

