#ifndef VAGUE_CHECKER_H
#define VAGUE_CHECKER_H

#include <stdbool.h>

#define MAX_VAGUE_WORDS 50
#define MAX_SENTENCE_LENGTH 1000

typedef struct VagueWord {
    char word[50];
    float vagueness_score;
} VagueWord;

typedef struct VagueMatch {
    int start_pos;
    int end_pos;
    char sentence[MAX_SENTENCE_LENGTH];
    float vagueness_score;
} VagueMatch;

typedef struct VagueResult {
    VagueMatch* matches;
    int count;
    int capacity;
} VagueResult;

VagueResult* check_vague_sentences(const char* text);
void vague_result_destroy(VagueResult* result);
bool is_vague_word(const char* word);
float calculate_vagueness(const char* sentence);

#endif

