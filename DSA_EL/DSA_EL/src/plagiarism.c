#include "../include/plagiarism.h"
#include <ctype.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdbool.h>

// Common stop words to ignore (improves accuracy)
static const char* stop_words[] = {
    "the", "a", "an", "and", "or", "but", "in", "on", "at", "to", "for",
    "of", "with", "by", "from", "as", "is", "was", "are", "were", "been",
    "be", "have", "has", "had", "do", "does", "did", "will", "would", "could",
    "should", "may", "might", "can", "this", "that", "these", "those", "it",
    "its", "they", "them", "their", "we", "our", "you", "your", "he", "she", "his", "her"
};
static const int stop_words_count = sizeof(stop_words) / sizeof(stop_words[0]);

// Check if word is a stop word
bool is_stop_word(const char* word) {
    for (int i = 0; i < stop_words_count; i++) {
        if (strcmp(word, stop_words[i]) == 0) {
            return true;
        }
    }
    return false;
}

// Advanced text normalization - remove punctuation, convert to lowercase, handle whitespace
void normalize_text(const char* text, char* output, int max_len) {
    int j = 0;
    bool last_was_space = false;
    
    for (int i = 0; text[i] && j < max_len - 1; i++) {
        char c = text[i];
        
        // Convert to lowercase
        if (c >= 'A' && c <= 'Z') {
            c = c - 'A' + 'a';
        }
        
        // Keep alphanumeric and spaces
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
            output[j++] = c;
            last_was_space = false;
        } else if ((c == ' ' || c == '\t' || c == '\n' || c == '\r') && !last_was_space) {
            output[j++] = ' ';
            last_was_space = true;
        }
        // Skip punctuation and other characters
    }
    
    // Remove trailing space
    while (j > 0 && output[j-1] == ' ') j--;
    output[j] = '\0';
}

// Calculate word count (excluding stop words)
int get_significant_word_count(const char* text) {
    char normalized[5000];
    normalize_text(text, normalized, 5000);
    
    char words[1000][50];
    int count = 0;
    
    char* token = strtok(normalized, " ");
    while (token && count < 999) {
        if (!is_stop_word(token) && strlen(token) > 2) {
            strncpy(words[count++], token, 49);
        }
        token = strtok(NULL, " ");
    }
    
    return count;
}

// N-gram similarity (sequence matching)
double ngram_similarity(const char* text1, const char* text2, int n) {
    if (!text1 || !text2 || strlen(text1) < n || strlen(text2) < n) return 0.0;
    
    char norm1[5000], norm2[5000];
    normalize_text(text1, norm1, 5000);
    normalize_text(text2, norm2, 5000);
    
    int len1 = strlen(norm1);
    int len2 = strlen(norm2);
    
    if (len1 < n || len2 < n) return 0.0;
    
    // Extract n-grams
    char ngrams1[1000][10], ngrams2[1000][10];
    int count1 = 0, count2 = 0;
    
    for (int i = 0; i <= len1 - n && count1 < 999; i++) {
        strncpy(ngrams1[count1], norm1 + i, n);
        ngrams1[count1][n] = '\0';
        count1++;
    }
    
    for (int i = 0; i <= len2 - n && count2 < 999; i++) {
        strncpy(ngrams2[count2], norm2 + i, n);
        ngrams2[count2][n] = '\0';
        count2++;
    }
    
    // Count matching n-grams
    int matches = 0;
    bool used2[1000] = {false};
    
    for (int i = 0; i < count1; i++) {
        for (int j = 0; j < count2; j++) {
            if (!used2[j] && strcmp(ngrams1[i], ngrams2[j]) == 0) {
                matches++;
                used2[j] = true;
                break;
            }
        }
    }
    
    if (count1 == 0 && count2 == 0) return 1.0;
    if (count1 == 0 || count2 == 0) return 0.0;
    
    return (double)matches / (count1 > count2 ? count1 : count2);
}

// Sliding window comparison for better sequence matching
double sliding_window_similarity(const char* text1, const char* text2, int window_size) {
    if (!text1 || !text2) return 0.0;
    
    char norm1[5000], norm2[5000];
    normalize_text(text1, norm1, 5000);
    normalize_text(text2, norm2, 5000);
    
    int len1 = strlen(norm1);
    int len2 = strlen(norm2);
    
    if (len1 < window_size || len2 < window_size) {
        return calculate_similarity(text1, text2);
    }
    
    double max_sim = 0.0;
    
    // Slide window through both texts
    for (int i = 0; i <= len1 - window_size; i++) {
        char window1[100];
        strncpy(window1, norm1 + i, window_size);
        window1[window_size] = '\0';
        
        for (int j = 0; j <= len2 - window_size; j++) {
            char window2[100];
            strncpy(window2, norm2 + j, window_size);
            window2[window_size] = '\0';
            
            // Simple character-level comparison
            int match = 0;
            for (int k = 0; k < window_size; k++) {
                if (window1[k] == window2[k]) match++;
            }
            double sim = (double)match / window_size;
            if (sim > max_sim) max_sim = sim;
        }
    }
    
    return max_sim;
}

// Enhanced similarity calculation using multiple algorithms
// 1. Jaccard Similarity (word-based)
// 2. Cosine Similarity (TF-IDF like)
// 3. Longest Common Subsequence (LCS)
// 4. Character-level n-gram similarity

// Jaccard Similarity
double jaccard_similarity(const char* text1, const char* text2) {
    if (!text1 || !text2) return 0.0;
    
    // Normalize strings (lowercase, remove punctuation)
    char norm1[5000], norm2[5000];
    int i1 = 0, i2 = 0;
    
    for (int i = 0; text1[i] && i1 < 4999; i++) {
        if (isalnum(text1[i]) || text1[i] == ' ') {
            norm1[i1++] = tolower(text1[i]);
        }
    }
    norm1[i1] = '\0';
    
    for (int i = 0; text2[i] && i2 < 4999; i++) {
        if (isalnum(text2[i]) || text2[i] == ' ') {
            norm2[i2++] = tolower(text2[i]);
        }
    }
    norm2[i2] = '\0';
    
    // Tokenize
    char words1[1000][50], words2[1000][50];
    int count1 = 0, count2 = 0;
    bool used1[1000] = {false};
    bool used2[1000] = {false};
    
    char* token = strtok(norm1, " ");
    while (token && count1 < 999) {
        strncpy(words1[count1++], token, 49);
        token = strtok(NULL, " ");
    }
    
    char norm2_copy[5000];
    strncpy(norm2_copy, norm2, 4999);
    norm2_copy[4999] = '\0';
    token = strtok(norm2_copy, " ");
    while (token && count2 < 999) {
        strncpy(words2[count2++], token, 49);
        token = strtok(NULL, " ");
    }
    
    // Calculate intersection
    int intersection = 0;
    for (int i = 0; i < count1; i++) {
        for (int j = 0; j < count2; j++) {
            if (!used2[j] && strcmp(words1[i], words2[j]) == 0) {
                intersection++;
                used1[i] = true;
                used2[j] = true;
                break;
            }
        }
    }
    
    int union_size = count1 + count2 - intersection;
    if (union_size == 0) return 0.0;
    return (double)intersection / union_size;
}

// Cosine Similarity (simplified)
double cosine_similarity(const char* text1, const char* text2) {
    if (!text1 || !text2) return 0.0;
    
    char norm1[5000], norm2[5000];
    int i1 = 0, i2 = 0;
    
    for (int i = 0; text1[i] && i1 < 4999; i++) {
        if (isalnum(text1[i]) || text1[i] == ' ') {
            norm1[i1++] = tolower(text1[i]);
        }
    }
    norm1[i1] = '\0';
    
    for (int i = 0; text2[i] && i2 < 4999; i++) {
        if (isalnum(text2[i]) || text2[i] == ' ') {
            norm2[i2++] = tolower(text2[i]);
        }
    }
    norm2[i2] = '\0';
    
    // Word frequency vectors
    char words1[1000][50], words2[1000][50];
    int count1 = 0, count2 = 0;
    int freq1[1000] = {0};
    int freq2[1000] = {0};
    
    // Count word frequencies
    char* token = strtok(norm1, " ");
    while (token && count1 < 999) {
        int found = 0;
        for (int i = 0; i < count1; i++) {
            if (strcmp(words1[i], token) == 0) {
                freq1[i]++;
                found = 1;
                break;
            }
        }
        if (!found) {
            strncpy(words1[count1], token, 49);
            freq1[count1++] = 1;
        }
        token = strtok(NULL, " ");
    }
    
    char norm2_copy[5000];
    strncpy(norm2_copy, norm2, 4999);
    norm2_copy[4999] = '\0';
    token = strtok(norm2_copy, " ");
    while (token && count2 < 999) {
        int found = 0;
        for (int i = 0; i < count2; i++) {
            if (strcmp(words2[i], token) == 0) {
                freq2[i]++;
                found = 1;
                break;
            }
        }
        if (!found) {
            strncpy(words2[count2], token, 49);
            freq2[count2++] = 1;
        }
        token = strtok(NULL, " ");
    }
    
    // Calculate dot product and magnitudes
    double dot_product = 0.0;
    double mag1 = 0.0, mag2 = 0.0;
    
    for (int i = 0; i < count1; i++) {
        mag1 += freq1[i] * freq1[i];
        for (int j = 0; j < count2; j++) {
            if (strcmp(words1[i], words2[j]) == 0) {
                dot_product += freq1[i] * freq2[j];
            }
        }
    }
    
    for (int i = 0; i < count2; i++) {
        mag2 += freq2[i] * freq2[i];
    }
    
    if (mag1 == 0.0 || mag2 == 0.0) return 0.0;
    return dot_product / (sqrt(mag1) * sqrt(mag2));
}

// LCS-based similarity
int lcs_length(const char* s1, const char* s2) {
    int len1 = strlen(s1);
    int len2 = strlen(s2);
    
    if (len1 == 0 || len2 == 0) return 0;
    
    // Simplified LCS calculation
    int dp[500][500] = {0};
    int max_len = len1 < len2 ? len1 : len2;
    if (max_len > 499) max_len = 499;
    
    for (int i = 1; i <= len1 && i <= 500; i++) {
        for (int j = 1; j <= len2 && j <= 500; j++) {
            if (tolower(s1[i-1]) == tolower(s2[j-1])) {
                dp[i][j] = dp[i-1][j-1] + 1;
            } else {
                dp[i][j] = dp[i-1][j] > dp[i][j-1] ? dp[i-1][j] : dp[i][j-1];
            }
        }
    }
    
    return dp[len1 > 500 ? 500 : len1][len2 > 500 ? 500 : len2];
}

double lcs_similarity(const char* text1, const char* text2) {
    if (!text1 || !text2) return 0.0;
    int lcs = lcs_length(text1, text2);
    int max_len = strlen(text1) > strlen(text2) ? strlen(text1) : strlen(text2);
    if (max_len == 0) return 0.0;
    return (double)lcs / max_len;
}

// Word order similarity (considers sequence, not just word presence)
double word_order_similarity(const char* text1, const char* text2) {
    if (!text1 || !text2) return 0.0;
    
    char norm1[5000], norm2[5000];
    normalize_text(text1, norm1, 5000);
    normalize_text(text2, norm2, 5000);
    
    char words1[500][50], words2[500][50];
    int count1 = 0, count2 = 0;
    
    // Extract significant words only (exclude stop words)
    char* token = strtok(norm1, " ");
    while (token && count1 < 499) {
        if (!is_stop_word(token) && strlen(token) > 2) {
            strncpy(words1[count1++], token, 49);
        }
        token = strtok(NULL, " ");
    }
    
    char norm2_copy[5000];
    strncpy(norm2_copy, norm2, 4999);
    norm2_copy[4999] = '\0';
    token = strtok(norm2_copy, " ");
    while (token && count2 < 499) {
        if (!is_stop_word(token) && strlen(token) > 2) {
            strncpy(words2[count2++], token, 49);
        }
        token = strtok(NULL, " ");
    }
    
    if (count1 == 0 || count2 == 0) return 0.0;
    
    // Calculate how many words are in the same relative position
    int max_len = count1 > count2 ? count1 : count2;
    int min_len = count1 < count2 ? count1 : count2;
    
    int matches = 0;
    bool used2[500] = {false};
    
    // Match words considering order (within a small window)
    for (int i = 0; i < count1; i++) {
        int start = (i - 2 >= 0) ? i - 2 : 0;
        int end = (i + 2 < count2) ? i + 2 : count2;
        
        for (int j = start; j < end; j++) {
            if (!used2[j] && strcmp(words1[i], words2[j]) == 0) {
                matches++;
                used2[j] = true;
                break;
            }
        }
    }
    
    return (double)matches / max_len;
}

// Enhanced Jaccard with stop word filtering
double enhanced_jaccard_similarity(const char* text1, const char* text2) {
    if (!text1 || !text2) return 0.0;
    
    char norm1[5000], norm2[5000];
    normalize_text(text1, norm1, 5000);
    normalize_text(text2, norm2, 5000);
    
    char words1[1000][50], words2[1000][50];
    int count1 = 0, count2 = 0;
    bool used1[1000] = {false};
    bool used2[1000] = {false};
    
    // Extract words excluding stop words
    char* token = strtok(norm1, " ");
    while (token && count1 < 999) {
        if (!is_stop_word(token) && strlen(token) > 2) {
            strncpy(words1[count1++], token, 49);
        }
        token = strtok(NULL, " ");
    }
    
    char norm2_copy[5000];
    strncpy(norm2_copy, norm2, 4999);
    norm2_copy[4999] = '\0';
    token = strtok(norm2_copy, " ");
    while (token && count2 < 999) {
        if (!is_stop_word(token) && strlen(token) > 2) {
            strncpy(words2[count2++], token, 49);
        }
        token = strtok(NULL, " ");
    }
    
    if (count1 == 0 || count2 == 0) return 0.0;
    
    // Calculate intersection
    int intersection = 0;
    for (int i = 0; i < count1; i++) {
        for (int j = 0; j < count2; j++) {
            if (!used2[j] && strcmp(words1[i], words2[j]) == 0) {
                intersection++;
                used1[i] = true;
                used2[j] = true;
                break;
            }
        }
    }
    
    int union_size = count1 + count2 - intersection;
    if (union_size == 0) return 0.0;
    return (double)intersection / union_size;
}

// Combined similarity score with enhanced algorithms
double calculate_similarity(const char* text1, const char* text2) {
    if (!text1 || !text2 || strlen(text1) == 0 || strlen(text2) == 0) return 0.0;
    
    // Skip very short texts
    int word_count1 = get_significant_word_count(text1);
    int word_count2 = get_significant_word_count(text2);
    
    if (word_count1 < MIN_WORD_COUNT || word_count2 < MIN_WORD_COUNT) {
        // For very short texts, use character-level similarity
        if (strlen(text1) < 10 || strlen(text2) < 10) {
            return lcs_similarity(text1, text2);
        }
    }
    
    // Use multiple algorithms
    double enhanced_jaccard = enhanced_jaccard_similarity(text1, text2);
    double cosine = cosine_similarity(text1, text2);
    double lcs = lcs_similarity(text1, text2);
    double word_order = word_order_similarity(text1, text2);
    double ngram = ngram_similarity(text1, text2, NGRAM_SIZE);
    
    // Weighted combination - prioritizing methods that catch different types of plagiarism
    // Enhanced Jaccard (stop-word filtered): 0.25 - catches word-level similarity
    // Cosine: 0.25 - catches frequency-based similarity
    // LCS: 0.20 - catches character sequence similarity
    // Word Order: 0.15 - catches structural similarity (paraphrasing)
    // N-gram: 0.15 - catches sequence patterns
    double combined = (enhanced_jaccard * 0.25) + 
                      (cosine * 0.25) + 
                      (lcs * 0.20) + 
                      (word_order * 0.15) + 
                      (ngram * 0.15);
    
    // Apply boost for very high similarity in any single metric
    double max_single = enhanced_jaccard;
    if (cosine > max_single) max_single = cosine;
    if (lcs > max_single) max_single = lcs;
    
    // If any metric shows very high similarity (>0.85), boost the combined score
    if (max_single > 0.85) {
        combined = combined * 0.7 + max_single * 0.3;
    }
    
    return combined;
}

char** split_into_sentences(const char* text, int* count) {
    if (!text) {
        *count = 0;
        return NULL;
    }
    
    char** sentences = (char**)malloc(1000 * sizeof(char*));
    *count = 0;
    int start = 0;
    int len = strlen(text);
    
    for (int i = 0; i < len && *count < 999; i++) {
        if (text[i] == '.' || text[i] == '!' || text[i] == '?') {
            int sentence_len = i - start + 1;
            if (sentence_len > 1) {
                sentences[*count] = (char*)malloc(sentence_len + 1);
                strncpy(sentences[*count], text + start, sentence_len);
                sentences[*count][sentence_len] = '\0';
                (*count)++;
            }
            start = i + 1;
            // Skip whitespace
            while (start < len && isspace(text[start])) start++;
        }
    }
    
    // Last sentence if no punctuation at end
    if (start < len && *count < 999) {
        int sentence_len = len - start;
        if (sentence_len > 0) {
            sentences[*count] = (char*)malloc(sentence_len + 1);
            strncpy(sentences[*count], text + start, sentence_len);
            sentences[*count][sentence_len] = '\0';
            (*count)++;
        }
    }
    
    return sentences;
}

char** split_into_paragraphs(const char* text, int* count) {
    if (!text) {
        *count = 0;
        return NULL;
    }
    
    char** paragraphs = (char**)malloc(1000 * sizeof(char*));
    *count = 0;
    int start = 0;
    int len = strlen(text);
    
    for (int i = 0; i < len && *count < 999; i++) {
        if (text[i] == '\n' || (text[i] == '\r' && i + 1 < len && text[i + 1] == '\n')) {
            int para_len = i - start;
            if (para_len > 0) {
                paragraphs[*count] = (char*)malloc(para_len + 1);
                strncpy(paragraphs[*count], text + start, para_len);
                paragraphs[*count][para_len] = '\0';
                (*count)++;
            }
            start = i + 1;
            if (text[i] == '\r') {
                i++;  // Skip \n after \r
                start++;
            }
        }
    }
    
    // Last paragraph
    if (start < len && *count < 999) {
        int para_len = len - start;
        if (para_len > 0) {
            paragraphs[*count] = (char*)malloc(para_len + 1);
            strncpy(paragraphs[*count], text + start, para_len);
            paragraphs[*count][para_len] = '\0';
            (*count)++;
        }
    }
    
    if (*count == 0) {
        paragraphs[*count] = (char*)malloc(len + 1);
        strcpy(paragraphs[*count], text);
        (*count)++;
    }
    
    return paragraphs;
}

Sentence* extract_sentences(const char* text, int* count) {
    // Implementation similar to split_into_sentences but with position info
    *count = 0;
    return NULL;  // Simplified for now
}

Paragraph* extract_paragraphs(const char* text, int* count) {
    // Implementation similar to split_into_paragraphs but with position info
    *count = 0;
    return NULL;  // Simplified for now
}

// Enhanced sentence extraction with position tracking
Sentence* extract_sentences_with_positions(const char* text, int* count) {
    if (!text) {
        *count = 0;
        return NULL;
    }
    
    Sentence* sentences = (Sentence*)malloc(1000 * sizeof(Sentence));
    *count = 0;
    int start = 0;
    int len = strlen(text);
    
    for (int i = 0; i < len && *count < 999; i++) {
        if (text[i] == '.' || text[i] == '!' || text[i] == '?') {
            int sentence_len = i - start + 1;
            if (sentence_len > 1) {
                strncpy(sentences[*count].text, text + start, 
                       sentence_len < MAX_SENTENCE_LENGTH ? sentence_len : MAX_SENTENCE_LENGTH - 1);
                sentences[*count].text[sentence_len < MAX_SENTENCE_LENGTH ? sentence_len : MAX_SENTENCE_LENGTH - 1] = '\0';
                sentences[*count].start_pos = start;
                sentences[*count].end_pos = i + 1;
                sentences[*count].doc_index = -1;
                (*count)++;
            }
            start = i + 1;
            while (start < len && isspace(text[start])) start++;
        }
    }
    
    // Last sentence if no punctuation at end
    if (start < len && *count < 999) {
        int sentence_len = len - start;
        if (sentence_len > 0) {
            strncpy(sentences[*count].text, text + start, 
                   sentence_len < MAX_SENTENCE_LENGTH ? sentence_len : MAX_SENTENCE_LENGTH - 1);
            sentences[*count].text[sentence_len < MAX_SENTENCE_LENGTH ? sentence_len : MAX_SENTENCE_LENGTH - 1] = '\0';
            sentences[*count].start_pos = start;
            sentences[*count].end_pos = len;
            sentences[*count].doc_index = -1;
            (*count)++;
        }
    }
    
    return sentences;
}

PlagiarismResult* plagiarism_check(DocumentManager* dm, const char* doc_id) {
    if (!dm || !doc_id) return NULL;
    
    Document* target_doc = doc_get(dm, doc_id);
    if (!target_doc) return NULL;
    
    char* target_content = doc_get_content(target_doc);
    if (!target_content) return NULL;
    
    PlagiarismResult* result = (PlagiarismResult*)malloc(sizeof(PlagiarismResult));
    result->matches = (PlagiarismMatch*)malloc(500 * sizeof(PlagiarismMatch));
    result->count = 0;
    result->capacity = 500;
    result->overall_percentage = 0.0;
    result->total_sentences = 0;
    result->matched_sentences = 0;
    
    // Extract sentences with positions
    int target_sentence_count = 0;
    Sentence* target_sentences = extract_sentences_with_positions(target_content, &target_sentence_count);
    result->total_sentences = target_sentence_count;
    
    // Also check paragraph-level matches
    int target_para_count = 0;
    char** target_paragraphs = split_into_paragraphs(target_content, &target_para_count);
    
    bool* sentence_matched = (bool*)calloc(target_sentence_count, sizeof(bool));
    
    // Check against all other documents
    for (int i = 0; i < dm->count; i++) {
        if (!dm->documents[i] || strcmp(dm->documents[i]->doc_id, doc_id) == 0) {
            continue;
        }
        
        char* other_content = doc_get_content(dm->documents[i]);
        if (!other_content) continue;
        
        // Extract sentences from other document
        int other_sentence_count = 0;
        Sentence* other_sentences = extract_sentences_with_positions(other_content, &other_sentence_count);
        
        // Check sentence-level matches
        for (int j = 0; j < target_sentence_count && result->count < result->capacity - 1; j++) {
            if (sentence_matched[j]) continue;  // Skip already matched sentences
            
            double best_similarity = 0.0;
            int best_match_idx = -1;
            
            // Find best matching sentence
            for (int k = 0; k < other_sentence_count; k++) {
                double similarity = calculate_similarity(target_sentences[j].text, other_sentences[k].text);
                if (similarity > best_similarity) {
                    best_similarity = similarity;
                    best_match_idx = k;
                }
            }
            
            // If similarity is above threshold, record match
            // Use adaptive threshold: higher threshold for very short sentences
            double adaptive_threshold = SIMILARITY_THRESHOLD;
            int word_count = get_significant_word_count(target_sentences[j].text);
            
            // For very short sentences, require higher similarity
            if (word_count <= 3) {
                adaptive_threshold = 0.80;
            } else if (word_count <= 5) {
                adaptive_threshold = 0.70;
            }
            
            if (best_similarity >= adaptive_threshold) {
                // Additional check: ensure significant content match
                double enhanced_j = enhanced_jaccard_similarity(target_sentences[j].text, 
                                                               other_sentences[best_match_idx].text);
                
                // Require at least 60% word overlap for significant matches
                if (enhanced_j >= 0.60 || best_similarity >= 0.75) {
                    PlagiarismMatch* match = &result->matches[result->count++];
                    match->doc_index = i;
                    match->similarity = best_similarity;
                    match->start_pos = target_sentences[j].start_pos;
                    match->end_pos = target_sentences[j].end_pos;
                    strncpy(match->matched_text, target_sentences[j].text, 499);
                    match->matched_text[499] = '\0';
                    sentence_matched[j] = true;
                    result->matched_sentences++;
                }
            }
        }
        
        // Check paragraph-level matches (longer sequences)
        int other_para_count = 0;
        char** other_paragraphs = split_into_paragraphs(other_content, &other_para_count);
        
        for (int p = 0; p < target_para_count && result->count < result->capacity - 1; p++) {
            for (int op = 0; op < other_para_count; op++) {
                double para_similarity = calculate_similarity(target_paragraphs[p], other_paragraphs[op]);
                if (para_similarity >= SIMILARITY_THRESHOLD && para_similarity > 0.8) {
                    // Check if we already have this as sentence matches
                    // If not, add as paragraph match
                    bool already_reported = false;
                    for (int m = 0; m < result->count; m++) {
                        if (result->matches[m].doc_index == i && 
                            result->matches[m].similarity >= para_similarity - 0.1) {
                            already_reported = true;
                            break;
                        }
                    }
                    
                    if (!already_reported) {
                        // Find position in target document
                        char* para_pos = strstr(target_content, target_paragraphs[p]);
                        int para_start = para_pos ? (para_pos - target_content) : 0;
                        int para_end = para_start + strlen(target_paragraphs[p]);
                        
                        PlagiarismMatch* match = &result->matches[result->count++];
                        match->doc_index = i;
                        match->similarity = para_similarity;
                        match->start_pos = para_start;
                        match->end_pos = para_end;
                        strncpy(match->matched_text, target_paragraphs[p], 
                               strlen(target_paragraphs[p]) > 499 ? 499 : strlen(target_paragraphs[p]));
                        match->matched_text[499] = '\0';
                    }
                }
            }
        }
        
        // Free other paragraphs
        for (int j = 0; j < other_para_count; j++) {
            free(other_paragraphs[j]);
        }
        free(other_paragraphs);
        
        // Free other sentences
        free(other_sentences);
        free(other_content);
    }
    
    // Calculate overall plagiarism percentage
    if (result->total_sentences > 0) {
        result->overall_percentage = ((double)result->matched_sentences / result->total_sentences) * 100.0;
    }
    
    // Free target sentences
    free(target_sentences);
    free(sentence_matched);
    
    // Free target paragraphs
    for (int i = 0; i < target_para_count; i++) {
        free(target_paragraphs[i]);
    }
    free(target_paragraphs);
    
    free(target_content);
    return result;
}

void plagiarism_result_destroy(PlagiarismResult* result) {
    if (!result) return;
    if (result->matches) free(result->matches);
    free(result);
}

