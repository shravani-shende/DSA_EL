#include <stdlib.h>
#include <string.h>

// Windows-compatible strndup implementation
char* strndup(const char* str, size_t n) {
    if (str == NULL) {
        return NULL;
    }
    
    size_t len = strlen(str);
    size_t copy_len = (len < n) ? len : n;
    
    char* dup = (char*)malloc(copy_len + 1);
    if (dup == NULL) {
        return NULL;
    }
    
    strncpy(dup, str, copy_len);
    dup[copy_len] = '\0';
    
    return dup;
}

// Windows-compatible strdup implementation (fallback)
char* strdup(const char* str) {
    if (str == NULL) {
        return NULL;
    }
    
    size_t len = strlen(str);
    char* dup = (char*)malloc(len + 1);
    if (dup == NULL) {
        return NULL;
    }
    
    strcpy(dup, str);
    return dup;
}
