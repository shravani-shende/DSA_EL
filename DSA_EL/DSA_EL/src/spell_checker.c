#include "../include/spell_checker.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

// Basic dictionary of common words (in a real implementation, this would be loaded from a file)
static char dictionary[DICTIONARY_SIZE][MAX_WORD_LENGTH];
static int dictionary_count = 0;
static bool dictionary_loaded = false;

void load_dictionary() {
    if (dictionary_loaded) return;
    
    // Common English words
    const char* common_words[] = {
        "the", "be", "to", "of", "and", "a", "in", "that", "have", "i",
        "it", "for", "not", "on", "with", "he", "as", "you", "do", "at",
        "this", "but", "his", "by", "from", "they", "we", "say", "her", "she",
        "or", "an", "will", "my", "one", "all", "would", "there", "their", "what",
        "so", "up", "out", "if", "about", "who", "get", "which", "go", "me",
        "when", "make", "can", "like", "time", "no", "just", "him", "know", "take",
        "people", "into", "year", "your", "good", "some", "could", "them", "see", "other",
        "than", "then", "now", "look", "only", "come", "its", "over", "think", "also",
        "back", "after", "use", "two", "how", "our", "work", "first", "well", "way",
        "even", "new", "want", "because", "any", "these", "give", "day", "most", "us",
        "is", "are", "was", "were", "been", "being", "has", "had", "having", "does",
        "did", "doing", "said", "says", "made", "makes", "making", "went", "goes", "going",
        "came", "comes", "coming", "took", "takes", "taking", "got", "gets", "getting",
        "saw", "sees", "seeing", "gave", "gives", "giving", "found", "finds", "finding",
        "told", "tells", "telling", "asked", "asks", "asking", "thought", "think", "thinking",
        "tried", "tries", "trying", "helped", "helps", "helping", "showed", "shows", "showing",
        "seemed", "seems", "seeming", "left", "leave", "leaving", "turned", "turns", "turning",
        "started", "starts", "starting", "stopped", "stops", "stopping", "continued", "continue", "continuing"
    };
    
    int word_count = sizeof(common_words) / sizeof(common_words[0]);
    for (int i = 0; i < word_count && i < DICTIONARY_SIZE; i++) {
        strncpy(dictionary[i], common_words[i], MAX_WORD_LENGTH - 1);
        dictionary[i][MAX_WORD_LENGTH - 1] = '\0';
        dictionary_count++;
    }
    
    dictionary_loaded = true;
}

bool is_word_in_dictionary(const char* word) {
    if (!word || strlen(word) == 0) return true;  // Empty is valid
    
    load_dictionary();
    
    char lower_word[MAX_WORD_LENGTH];
    int i = 0;
    while (word[i] && i < MAX_WORD_LENGTH - 1) {
        lower_word[i] = tolower(word[i]);
        i++;
    }
    lower_word[i] = '\0';
    
    // Remove trailing punctuation
    while (i > 0 && !isalnum(lower_word[i - 1])) {
        i--;
        lower_word[i] = '\0';
    }
    
    // Check dictionary
    for (int j = 0; j < dictionary_count; j++) {
        if (strcmp(lower_word, dictionary[j]) == 0) {
            return true;
        }
    }
    
    // Check if it's a number
    bool is_number = true;
    for (int k = 0; lower_word[k]; k++) {
        if (!isdigit(lower_word[k]) && lower_word[k] != '.' && lower_word[k] != ',') {
            is_number = false;
            break;
        }
    }
    if (is_number) return true;
    
    return false;
}

char** get_suggestions(const char* word, int* count) {
    *count = 0;
    char** suggestions = (char**)malloc(10 * sizeof(char*));
    
    if (!word || strlen(word) == 0) return suggestions;
    
    load_dictionary();
    
    char lower_word[MAX_WORD_LENGTH];
    int i = 0;
    while (word[i] && i < MAX_WORD_LENGTH - 1) {
        lower_word[i] = tolower(word[i]);
        i++;
    }
    lower_word[i] = '\0';
    
    // Simple suggestion algorithm: find words with similar length and starting letter
    for (int j = 0; j < dictionary_count && *count < 10; j++) {
        if (strlen(dictionary[j]) >= strlen(lower_word) - 2 && 
            strlen(dictionary[j]) <= strlen(lower_word) + 2 &&
            dictionary[j][0] == lower_word[0]) {
            // Simple edit distance check (Levenshtein-like)
            int diff = 0;
            int min_len = strlen(lower_word) < strlen(dictionary[j]) ? 
                         strlen(lower_word) : strlen(dictionary[j]);
            for (int k = 0; k < min_len; k++) {
                if (lower_word[k] != dictionary[j][k]) diff++;
            }
            if (diff <= 2) {
                suggestions[*count] = (char*)malloc(MAX_WORD_LENGTH);
                strncpy(suggestions[*count], dictionary[j], MAX_WORD_LENGTH - 1);
                suggestions[*count][MAX_WORD_LENGTH - 1] = '\0';
                (*count)++;
            }
        }
    }
    
    return suggestions;
}

SpellResult* check_spelling(const char* text) {
    if (!text) return NULL;
    
    SpellResult* result = (SpellResult*)malloc(sizeof(SpellResult));
    result->errors = (SpellError*)malloc(100 * sizeof(SpellError));
    result->count = 0;
    result->capacity = 100;
    
    load_dictionary();
    
    int len = strlen(text);
    int word_start = -1;
    
    for (int i = 0; i <= len && result->count < result->capacity - 1; i++) {
        bool is_word_char = (i < len && (isalnum(text[i]) || text[i] == '\'' || text[i] == '-'));
        
        if (is_word_char && word_start == -1) {
            word_start = i;
        } else if (!is_word_char && word_start != -1) {
            // Extract word
            int word_len = i - word_start;
            if (word_len > 0 && word_len < MAX_WORD_LENGTH) {
                char word[MAX_WORD_LENGTH];
                strncpy(word, text + word_start, word_len);
                word[word_len] = '\0';
                
                if (!is_word_in_dictionary(word)) {
                    SpellError* error = &result->errors[result->count++];
                    error->start_pos = word_start;
                    error->end_pos = i;
                    strncpy(error->word, word, MAX_WORD_LENGTH - 1);
                    error->word[MAX_WORD_LENGTH - 1] = '\0';
                    
                    // Get suggestions
                    char** suggestions = get_suggestions(word, &error->suggestion_count);
                    error->suggestion_count = error->suggestion_count < 10 ? error->suggestion_count : 10;
                    for (int j = 0; j < error->suggestion_count; j++) {
                        strncpy(error->suggestions[j], suggestions[j], MAX_WORD_LENGTH - 1);
                        error->suggestions[j][MAX_WORD_LENGTH - 1] = '\0';
                        free(suggestions[j]);
                    }
                    free(suggestions);
                }
            }
            word_start = -1;
        }
    }
    
    return result;
}

void spell_result_destroy(SpellResult* result) {
    if (!result) return;
    if (result->errors) free(result->errors);
    free(result);
}

