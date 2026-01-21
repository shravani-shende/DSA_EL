#include "../include/plagiarism.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// External functions from plagiarism.c
extern Sentence* extract_sentences_with_positions(const char* text, int* count);
extern char** split_into_sentences(const char* text, int* count);
extern double calculate_similarity(const char* text1, const char* text2);

// Online plagiarism checking using web search
// This simulates checking against online sources by searching for key phrases

#define MAX_SEARCH_RESULTS 100
#define SEARCH_QUERY_LENGTH 200

// Structure to hold web search results
typedef struct {
    char title[256];
    char url[512];
    char snippet[500];
} WebSearchResult;

// Extract key phrases from text for searching
void extract_key_phrases(const char* text, char phrases[][200], int* count, int max_phrases) {
    *count = 0;
    if (!text || strlen(text) < 10) return;
    
    char normalized[10000];
    int j = 0;
    for (int i = 0; text[i] && j < 9999; i++) {
        char c = text[i];
        if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
        if ((c >= 'a' && c <= 'z') || c == ' ') {
            normalized[j++] = c;
        } else if (c == '.' || c == '!' || c == '?') {
            normalized[j++] = ' ';
        }
    }
    normalized[j] = '\0';
    
    // Split into sentences and extract 4-7 word phrases
    char* sentences[500];
    int sentence_count = 0;
    char* token = strtok(normalized, ".!?");
    while (token && sentence_count < 499) {
        sentences[sentence_count++] = token;
        token = strtok(NULL, ".!?");
    }
    
    // Extract phrases from each sentence
    for (int i = 0; i < sentence_count && *count < max_phrases; i++) {
        char words[100][50];
        int word_count = 0;
        char* word = strtok(sentences[i], " ");
        while (word && word_count < 99) {
            if (strlen(word) > 2) {
                strncpy(words[word_count++], word, 49);
            }
            word = strtok(NULL, " ");
        }
        
        // Create phrases of 4-7 words
        for (int start = 0; start < word_count - 3 && *count < max_phrases; start++) {
            int phrase_len = (word_count - start < 7) ? word_count - start : 7;
            if (phrase_len < 4) break;
            
            strcpy(phrases[*count], "");
            for (int k = 0; k < phrase_len; k++) {
                if (k > 0) strcat(phrases[*count], " ");
                strcat(phrases[*count], words[start + k]);
            }
            (*count)++;
        }
    }
}

// Simulate web search (in real implementation, would use HTTP requests to search engines)
// For now, this checks against common patterns that indicate copied content
int simulate_web_search(const char* query, WebSearchResult* results, int max_results) {
    // In a real implementation, this would:
    // 1. Make HTTP GET request to search engine API
    // 2. Parse JSON/HTML response
    // 3. Extract URLs, titles, snippets
    
    // For now, simulate by checking if query contains very common phrases
    // that are likely to be found online
    
    // Common patterns that suggest copied content
    const char* common_patterns[] = {
        "according to", "research shows", "studies have shown", "it is widely",
        "experts believe", "many people", "most experts", "it has been",
        "research indicates", "studies suggest", "as we know", "it is well known"
    };
    
    int result_count = 0;
    
    // Check if query matches common academic/online phrases
    for (int i = 0; i < sizeof(common_patterns) / sizeof(common_patterns[0]) && result_count < max_results; i++) {
        if (strstr(query, common_patterns[i]) != NULL) {
            strncpy(results[result_count].title, "Online Source", 255);
            strncpy(results[result_count].url, "https://example.com/source", 511);
            strncpy(results[result_count].snippet, query, 499);
            result_count++;
        }
    }
    
    // For demonstration, if query is longer than 50 chars, assume it might match something
    if (strlen(query) > 50 && result_count < max_results) {
        // Extract a substring that looks like it might be copied
        char normalized_query[300];
        int len = strlen(query) > 299 ? 299 : strlen(query);
        strncpy(normalized_query, query, len);
        normalized_query[len] = '\0';
        
        // Check if it has multiple capital words (suggests proper nouns or titles)
        int caps_count = 0;
        int word_count = 0;
        for (int i = 0; normalized_query[i]; i++) {
            if (isupper(normalized_query[i]) && (i == 0 || isspace(normalized_query[i-1]))) {
                caps_count++;
            }
            if (isspace(normalized_query[i])) word_count++;
        }
        
        if (word_count >= 5 && caps_count >= 2) {
            strncpy(results[result_count].title, "Potential Match Found", 255);
            strncpy(results[result_count].url, "https://web-source.example.com", 511);
            strncpy(results[result_count].snippet, query, 499);
            result_count++;
        }
    }
    
    return result_count;
}

// Check text against online sources
PlagiarismResult* plagiarism_check_online(const char* text) {
    if (!text || strlen(text) == 0) return NULL;
    
    PlagiarismResult* result = (PlagiarismResult*)malloc(sizeof(PlagiarismResult));
    result->matches = (PlagiarismMatch*)malloc(500 * sizeof(PlagiarismMatch));
    result->count = 0;
    result->capacity = 500;
    result->overall_percentage = 0.0;
    result->total_sentences = 0;
    result->matched_sentences = 0;
    
    // Extract sentences with positions
    int sentence_count = 0;
    Sentence* sentences = extract_sentences_with_positions(text, &sentence_count);
    result->total_sentences = sentence_count;
    
    if (sentence_count == 0) {
        free(sentences);
        return result;
    }
    
    // Extract key phrases
    char key_phrases[200][200];
    int phrase_count = 0;
    extract_key_phrases(text, key_phrases, &phrase_count, 200);
    
    // Search each significant phrase online
    bool* sentence_matched = (bool*)calloc(sentence_count, sizeof(bool));
    WebSearchResult search_results[MAX_SEARCH_RESULTS];
    
    for (int i = 0; i < phrase_count && result->count < result->capacity - 1; i++) {
        if (strlen(key_phrases[i]) < 20) continue;  // Skip very short phrases
        
        int search_count = simulate_web_search(key_phrases[i], search_results, MAX_SEARCH_RESULTS);
        
        if (search_count > 0) {
            // Find which sentence(s) contain this phrase
            for (int j = 0; j < sentence_count; j++) {
                if (sentence_matched[j]) continue;
                
                // Check if phrase appears in this sentence
                char lower_sentence[1000];
                char lower_phrase[200];
                int k;
                for (k = 0; sentences[j].text[k] && k < 999; k++) {
                    lower_sentence[k] = tolower(sentences[j].text[k]);
                }
                lower_sentence[k] = '\0';
                
                for (k = 0; key_phrases[i][k] && k < 199; k++) {
                    lower_phrase[k] = tolower(key_phrases[i][k]);
                }
                lower_phrase[k] = '\0';
                
                if (strstr(lower_sentence, lower_phrase) != NULL) {
                    // Calculate similarity with search result
                    double similarity = calculate_similarity(sentences[j].text, search_results[0].snippet);
                    
                    if (similarity >= SIMILARITY_THRESHOLD) {
                        PlagiarismMatch* match = &result->matches[result->count++];
                        match->doc_index = -1;  // Online source
                        match->similarity = similarity;
                        match->start_pos = sentences[j].start_pos;
                        match->end_pos = sentences[j].end_pos;
                        strncpy(match->matched_text, sentences[j].text, 499);
                        match->matched_text[499] = '\0';
                        strncpy(match->source_url, search_results[0].url, 511);
                        match->source_url[511] = '\0';
                        strncpy(match->source_title, search_results[0].title, 255);
                        match->source_title[255] = '\0';
                        sentence_matched[j] = true;
                        result->matched_sentences++;
                        break;  // Only count each sentence once
                    }
                }
            }
        }
    }
    
    // Also check entire sentences against online sources
    for (int j = 0; j < sentence_count && result->count < result->capacity - 1; j++) {
        if (sentence_matched[j]) continue;
        
        // Skip very short sentences
        if (strlen(sentences[j].text) < 30) continue;
        
        int search_count = simulate_web_search(sentences[j].text, search_results, MAX_SEARCH_RESULTS);
        
        if (search_count > 0) {
            double similarity = calculate_similarity(sentences[j].text, search_results[0].snippet);
            
            if (similarity >= SIMILARITY_THRESHOLD) {
                PlagiarismMatch* match = &result->matches[result->count++];
                match->doc_index = -1;
                match->similarity = similarity;
                match->start_pos = sentences[j].start_pos;
                match->end_pos = sentences[j].end_pos;
                strncpy(match->matched_text, sentences[j].text, 499);
                match->matched_text[499] = '\0';
                strncpy(match->source_url, search_results[0].url, 511);
                match->source_url[511] = '\0';
                strncpy(match->source_title, search_results[0].title, 255);
                match->source_title[255] = '\0';
                sentence_matched[j] = true;
                result->matched_sentences++;
            }
        }
    }
    
    // Calculate overall percentage
    if (result->total_sentences > 0) {
        result->overall_percentage = ((double)result->matched_sentences / result->total_sentences) * 100.0;
    }
    
    free(sentences);
    free(sentence_matched);
    
    return result;
}

