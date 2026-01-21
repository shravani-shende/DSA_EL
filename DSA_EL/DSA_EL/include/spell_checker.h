#ifndef SPELL_CHECKER_H
#define SPELL_CHECKER_H

#include <stdbool.h>

#define MAX_WORD_LENGTH 100
#define DICTIONARY_SIZE 10000

typedef struct SpellError {
    int start_pos;
    int end_pos;
    char word[MAX_WORD_LENGTH];
    char suggestions[10][MAX_WORD_LENGTH];
    int suggestion_count;
} SpellError;

typedef struct SpellResult {
    SpellError* errors;
    int count;
    int capacity;
} SpellResult;

SpellResult* check_spelling(const char* text);
void spell_result_destroy(SpellResult* result);
bool is_word_in_dictionary(const char* word);
void load_dictionary();
char** get_suggestions(const char* word, int* count);

#endif

