#include "../include/vague_checker.h"
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

// Common vague words/phrases
static const char* vague_words[] = {
    "thing", "stuff", "things", "something", "anything", "everything", "nothing",
    "some", "many", "few", "several", "various", "certain", "sort of", "kind of",
    "probably", "maybe", "perhaps", "possibly", "might", "could", "maybe",
    "very", "really", "quite", "rather", "pretty", "fairly", "extremely",
    "good", "bad", "nice", "big", "small", "large", "huge", "tiny",
    "important", "significant", "interesting", "great", "awesome", "terrible",
    "a lot", "lots", "a bit", "a little", "much", "more", "most",
    "etc", "and so on", "and the like", "or something", "or whatever",
    "basically", "essentially", "generally", "usually", "normally", "typically"
};

static const int vague_words_count = sizeof(vague_words) / sizeof(vague_words[0]);

bool is_vague_word(const char* word) {
    if (!word) return false;
    
    char lower_word[100];
    int i = 0;
    while (word[i] && i < 99) {
        lower_word[i] = tolower(word[i]);
        i++;
    }
    lower_word[i] = '\0';
    
    for (int j = 0; j < vague_words_count; j++) {
        if (strcmp(lower_word, vague_words[j]) == 0) {
            return true;
        }
    }
    
    return false;
}

float calculate_vagueness(const char* sentence) {
    if (!sentence || strlen(sentence) == 0) return 0.0f;
    
    char sentence_copy[MAX_SENTENCE_LENGTH];
    strncpy(sentence_copy, sentence, MAX_SENTENCE_LENGTH - 1);
    sentence_copy[MAX_SENTENCE_LENGTH - 1] = '\0';
    
    // Tokenize sentence
    int vague_count = 0;
    int word_count = 0;
    
    char* token = strtok(sentence_copy, " \t\n\r.,;:!?()[]{}\"'-");
    while (token) {
        word_count++;
        if (is_vague_word(token)) {
            vague_count++;
        }
        token = strtok(NULL, " \t\n\r.,;:!?()[]{}\"'-");
    }
    
    if (word_count == 0) return 0.0f;
    return (float)vague_count / word_count;
}

VagueResult* check_vague_sentences(const char* text) {
    if (!text) return NULL;
    
    VagueResult* result = (VagueResult*)malloc(sizeof(VagueResult));
    result->matches = (VagueMatch*)malloc(100 * sizeof(VagueMatch));
    result->count = 0;
    result->capacity = 100;
    
    int len = strlen(text);
    int start = 0;
    float threshold = 0.15f;  // Consider sentence vague if 15% of words are vague
    
    for (int i = 0; i < len && result->count < result->capacity - 1; i++) {
        // Sentence end detection
        if (text[i] == '.' || text[i] == '!' || text[i] == '?' || i == len - 1) {
            int end = i + 1;
            if (i == len - 1 && text[i] != '.' && text[i] != '!' && text[i] != '?') {
                end = i + 1;
            }
            
            int sentence_len = end - start;
            if (sentence_len > 0 && sentence_len < MAX_SENTENCE_LENGTH) {
                char sentence[MAX_SENTENCE_LENGTH];
                strncpy(sentence, text + start, sentence_len);
                sentence[sentence_len] = '\0';
                
                float vagueness = calculate_vagueness(sentence);
                if (vagueness >= threshold) {
                    VagueMatch* match = &result->matches[result->count++];
                    match->start_pos = start;
                    match->end_pos = end;
                    strncpy(match->sentence, sentence, MAX_SENTENCE_LENGTH - 1);
                    match->sentence[MAX_SENTENCE_LENGTH - 1] = '\0';
                    match->vagueness_score = vagueness;
                }
            }
            
            start = i + 1;
            while (start < len && isspace(text[start])) start++;
        }
    }
    
    return result;
}

void vague_result_destroy(VagueResult* result) {
    if (!result) return;
    if (result->matches) free(result->matches);
    free(result);
}

