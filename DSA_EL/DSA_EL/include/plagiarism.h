#ifndef PLAGIARISM_H
#define PLAGIARISM_H

#include "document.h"
#include <stdbool.h>

#define MAX_SENTENCE_LENGTH 1000
#define MAX_PARAGRAPH_LENGTH 10000
#define SIMILARITY_THRESHOLD 0.65  // Lowered for better detection
#define MIN_WORD_COUNT 3  // Minimum words to consider for comparison
#define NGRAM_SIZE 3  // For n-gram analysis

typedef struct PlagiarismMatch {
    int doc_index;
    int start_pos;
    int end_pos;
    double similarity;
    char matched_text[500];
    char source_url[512];  // URL where match was found
    char source_title[256]; // Title of source
} PlagiarismMatch;

typedef struct PlagiarismResult {
    PlagiarismMatch* matches;
    int count;
    int capacity;
    double overall_percentage;  // Overall plagiarism percentage
    int total_sentences;        // Total sentences checked
    int matched_sentences;      // Sentences with matches
} PlagiarismResult;

// Sentence and paragraph extraction
typedef struct Sentence {
    char text[MAX_SENTENCE_LENGTH];
    int start_pos;
    int end_pos;
    int doc_index;
} Sentence;

typedef struct Paragraph {
    char text[MAX_PARAGRAPH_LENGTH];
    int start_pos;
    int end_pos;
    int doc_index;
} Paragraph;

PlagiarismResult* plagiarism_check(DocumentManager* dm, const char* doc_id);
PlagiarismResult* plagiarism_check_online(const char* text);  // Check against online sources
void plagiarism_result_destroy(PlagiarismResult* result);
double calculate_similarity(const char* text1, const char* text2);
Sentence* extract_sentences(const char* text, int* count);
Sentence* extract_sentences_with_positions(const char* text, int* count);  // With position info
Paragraph* extract_paragraphs(const char* text, int* count);
char** split_into_sentences(const char* text, int* count);
char** split_into_paragraphs(const char* text, int* count);

#endif

