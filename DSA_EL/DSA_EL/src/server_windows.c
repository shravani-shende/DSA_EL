// Windows-compatible server implementation
// This file can be used on Windows by renaming it to server.c
// and linking with ws2_32 library

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#define close closesocket
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

#include "../include/server.h"
#include "../include/plagiarism.h"

// External function from plagiarism_online.c
extern PlagiarismResult* plagiarism_check_online(const char* text);
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

// Simple JSON parser (no external dependencies)
typedef struct {
    char key[256];
    char value[4096];
} JsonPair;

int parse_json_simple(const char* json_str, JsonPair* pairs, int max_pairs) {
    int pair_count = 0;
    const char* p = json_str;
    
    while (*p && pair_count < max_pairs) {
        // Skip whitespace and find key
        while (*p && (isspace(*p) || *p == '{' || *p == ',')) p++;
        if (*p == '}') break;
        
        // Find key
        if (*p == '"') {
            p++;
            int key_len = 0;
            while (*p && *p != '"' && key_len < 255) {
                pairs[pair_count].key[key_len++] = *p++;
            }
            pairs[pair_count].key[key_len] = '\0';
            if (*p == '"') p++;
        }
        
        // Skip colon
        while (*p && (*p == ':' || isspace(*p))) p++;
        
        // Find value
        int value_len = 0;
        if (*p == '"') {
            p++;
            while (*p && *p != '"' && value_len < 4095) {
                if (*p == '\\' && *(p+1)) {
                    p++;
                    if (*p == 'n') pairs[pair_count].value[value_len++] = '\n';
                    else if (*p == 'r') pairs[pair_count].value[value_len++] = '\r';
                    else if (*p == 't') pairs[pair_count].value[value_len++] = '\t';
                    else pairs[pair_count].value[value_len++] = *p;
                    p++;
                } else {
                    pairs[pair_count].value[value_len++] = *p++;
                }
            }
            if (*p == '"') p++;
        } else {
            // Number or boolean
            while (*p && *p != ',' && *p != '}' && !isspace(*p) && value_len < 4095) {
                pairs[pair_count].value[value_len++] = *p++;
            }
        }
        pairs[pair_count].value[value_len] = '\0';
        pair_count++;
    }
    
    return pair_count;
}

// JSON response builders
char* create_json_response(const char* status, const char* data) {
    char* response = (char*)malloc(2048);
    snprintf(response, 2048, "{\"status\":\"%s\",\"data\":%s}", status, data ? data : "null");
    return response;
}

char* create_error_response(const char* message) {
    char* response = (char*)malloc(1024);
    snprintf(response, 1024, "{\"status\":\"error\",\"message\":\"%s\"}", message);
    return response;
}

char* create_success_response(const char* message, const char* data) {
    char* response = (char*)malloc(2048);
    if (data) {
        snprintf(response, 2048, "{\"status\":\"success\",\"message\":\"%s\",\"data\":%s}", message, data);
    } else {
        snprintf(response, 2048, "{\"status\":\"success\",\"message\":\"%s\"}", message);
    }
    return response;
}

// Send HTTP response
void send_http_response(int client_socket, int status_code, const char* content_type, const char* body) {
    char response[4096];
    const char* status_text = "OK";
    if (status_code == 400) status_text = "Bad Request";
    else if (status_code == 404) status_text = "Not Found";
    else if (status_code == 500) status_text = "Internal Server Error";
    
    snprintf(response, sizeof(response),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "\r\n"
        "%s",
        status_code, status_text, content_type, strlen(body), body);
    
    send(client_socket, response, (int)strlen(response), 0);
}

// Parse JSON request
void parse_json_request(const char* buffer, char* method, char* doc_id, int* int_param1, int* int_param2, char* text_param) {
    JsonPair pairs[20];
    int count = parse_json_simple(buffer, pairs, 20);
    
    for (int i = 0; i < count; i++) {
        if (strcmp(pairs[i].key, "method") == 0) {
            strncpy(method, pairs[i].value, 50);
        } else if (strcmp(pairs[i].key, "doc_id") == 0) {
            strncpy(doc_id, pairs[i].value, MAX_DOC_ID);
        } else if (strcmp(pairs[i].key, "position") == 0) {
            *int_param1 = atoi(pairs[i].value);
        } else if (strcmp(pairs[i].key, "start") == 0) {
            *int_param1 = atoi(pairs[i].value);
        } else if (strcmp(pairs[i].key, "end") == 0) {
            *int_param2 = atoi(pairs[i].value);
        } else if (strcmp(pairs[i].key, "text") == 0) {
            strncpy(text_param, pairs[i].value, 4096);
        }
    }
}

// Request handlers (same as Unix version)
void handle_create_document(int client_socket, DocumentManager* dm, const char* doc_id) {
    Document* doc = doc_create(dm, doc_id);
    if (doc) {
        char* response = create_success_response("Document created", NULL);
        send_http_response(client_socket, HTTP_OK, "application/json", response);
        free(response);
    } else {
        char* response = create_error_response("Failed to create document");
        send_http_response(client_socket, HTTP_BAD_REQUEST, "application/json", response);
        free(response);
    }
}

void handle_get_document(int client_socket, DocumentManager* dm, const char* doc_id) {
    Document* doc = doc_get(dm, doc_id);
    if (doc) {
        char* content = doc_get_content(doc);
        char json_data[8192];
        
        // Escape JSON string
        char escaped[16384];
        int j = 0;
        for (int i = 0; content && content[i] && j < 16383; i++) {
            if (content[i] == '"') {
                escaped[j++] = '\\';
                escaped[j++] = '"';
            } else if (content[i] == '\\') {
                escaped[j++] = '\\';
                escaped[j++] = '\\';
            } else if (content[i] == '\n') {
                escaped[j++] = '\\';
                escaped[j++] = 'n';
            } else if (content[i] == '\r') {
                escaped[j++] = '\\';
                escaped[j++] = 'r';
            } else {
                escaped[j++] = content[i];
            }
        }
        escaped[j] = '\0';
        
        snprintf(json_data, sizeof(json_data), "{\"doc_id\":\"%s\",\"content\":\"%s\",\"length\":%d,\"cursor\":%d}",
                 doc_id, escaped, doc_get_length(doc), doc_get_cursor(doc));
        
        char* response = create_success_response("Document retrieved", json_data);
        send_http_response(client_socket, HTTP_OK, "application/json", response);
        free(response);
        if (content) free(content);
    } else {
        char* response = create_error_response("Document not found");
        send_http_response(client_socket, HTTP_NOT_FOUND, "application/json", response);
        free(response);
    }
}

void handle_insert_text(int client_socket, DocumentManager* dm, const char* doc_id, int position, const char* text) {
    Document* doc = doc_get(dm, doc_id);
    if (!doc) {
        char* response = create_error_response("Document not found");
        send_http_response(client_socket, HTTP_NOT_FOUND, "application/json", response);
        free(response);
        return;
    }
    
    doc_insert(doc, position, text);
    char* response = create_success_response("Text inserted", NULL);
    send_http_response(client_socket, HTTP_OK, "application/json", response);
    free(response);
}

void handle_delete_text(int client_socket, DocumentManager* dm, const char* doc_id, int start, int end) {
    Document* doc = doc_get(dm, doc_id);
    if (!doc) {
        char* response = create_error_response("Document not found");
        send_http_response(client_socket, HTTP_NOT_FOUND, "application/json", response);
        free(response);
        return;
    }
    
    doc_delete(doc, start, end);
    char* response = create_success_response("Text deleted", NULL);
    send_http_response(client_socket, HTTP_OK, "application/json", response);
    free(response);
}

void handle_plagiarism_check(int client_socket, DocumentManager* dm, const char* doc_id) {
    PlagiarismResult* result = plagiarism_check(dm, doc_id);
    if (!result) {
        char* response = create_error_response("Failed to check plagiarism");
        send_http_response(client_socket, HTTP_INTERNAL_ERROR, "application/json", response);
        free(response);
        return;
    }
    
    char json_data[8192];
    snprintf(json_data, sizeof(json_data), "{\"overall_percentage\":%.2f,\"total_sentences\":%d,\"matched_sentences\":%d,\"matches\":[",
             result->overall_percentage, result->total_sentences, result->matched_sentences);
    int written = strlen(json_data);
    
    for (int i = 0; i < result->count && written < 7500; i++) {
        char match_json[512];
        snprintf(match_json, sizeof(match_json),
                 "%s{\"doc_index\":%d,\"start_pos\":%d,\"end_pos\":%d,\"similarity\":%.2f,\"matched_text\":\"%s\"}",
                 i > 0 ? "," : "",
                 result->matches[i].doc_index,
                 result->matches[i].start_pos,
                 result->matches[i].end_pos,
                 result->matches[i].similarity,
                 result->matches[i].matched_text);
        strncat(json_data, match_json, sizeof(json_data) - written - 1);
        written += strlen(match_json);
    }
    strncat(json_data, "]}", sizeof(json_data) - written - 1);
    
    char* response = create_success_response("Plagiarism check completed", json_data);
    send_http_response(client_socket, HTTP_OK, "application/json", response);
    free(response);
    plagiarism_result_destroy(result);
}

void handle_plagiarism_check_online(int client_socket, DocumentManager* dm, const char* doc_id, const char* text) {
    PlagiarismResult* result = plagiarism_check_online(text);
    if (!result) {
        char* response = create_error_response("Failed to check plagiarism online");
        send_http_response(client_socket, HTTP_INTERNAL_ERROR, "application/json", response);
        free(response);
        return;
    }
    
    char json_data[16384];
    snprintf(json_data, sizeof(json_data), "{\"overall_percentage\":%.2f,\"total_sentences\":%d,\"matched_sentences\":%d,\"matches\":[",
             result->overall_percentage, result->total_sentences, result->matched_sentences);
    int written = strlen(json_data);
    
    for (int i = 0; i < result->count && written < 16000; i++) {
        char match_json[1024];
        snprintf(match_json, sizeof(match_json),
                 "%s{\"start_pos\":%d,\"end_pos\":%d,\"similarity\":%.2f,\"matched_text\":\"%s\",\"source_url\":\"%s\",\"source_title\":\"%s\"}",
                 i > 0 ? "," : "",
                 result->matches[i].start_pos,
                 result->matches[i].end_pos,
                 result->matches[i].similarity,
                 result->matches[i].matched_text,
                 result->matches[i].source_url,
                 result->matches[i].source_title);
        strncat(json_data, match_json, sizeof(json_data) - written - 1);
        written += strlen(match_json);
    }
    strncat(json_data, "]}", sizeof(json_data) - written - 1);
    
    char* response = create_success_response("Online plagiarism check completed", json_data);
    send_http_response(client_socket, HTTP_OK, "application/json", response);
    free(response);
    plagiarism_result_destroy(result);
}

void handle_vague_check(int client_socket, DocumentManager* dm, const char* doc_id) {
    Document* doc = doc_get(dm, doc_id);
    if (!doc) {
        char* response = create_error_response("Document not found");
        send_http_response(client_socket, HTTP_NOT_FOUND, "application/json", response);
        free(response);
        return;
    }
    
    char* content = doc_get_content(doc);
    VagueResult* result = check_vague_sentences(content);
    
    char json_data[8192] = "{\"matches\":[";
    int written = strlen(json_data);
    
    for (int i = 0; i < result->count && written < 8000; i++) {
        char match_json[512];
        snprintf(match_json, sizeof(match_json),
                 "%s{\"start_pos\":%d,\"end_pos\":%d,\"vagueness_score\":%.2f,\"sentence\":\"%s\"}",
                 i > 0 ? "," : "",
                 result->matches[i].start_pos,
                 result->matches[i].end_pos,
                 result->matches[i].vagueness_score,
                 result->matches[i].sentence);
        strncat(json_data, match_json, sizeof(json_data) - written - 1);
        written += strlen(match_json);
    }
    strncat(json_data, "]}", sizeof(json_data) - written - 1);
    
    char* response = create_success_response("Vague check completed", json_data);
    send_http_response(client_socket, HTTP_OK, "application/json", response);
    free(response);
    vague_result_destroy(result);
    if (content) free(content);
}

void handle_spell_check(int client_socket, DocumentManager* dm, const char* doc_id) {
    Document* doc = doc_get(dm, doc_id);
    if (!doc) {
        char* response = create_error_response("Document not found");
        send_http_response(client_socket, HTTP_NOT_FOUND, "application/json", response);
        free(response);
        return;
    }
    
    char* content = doc_get_content(doc);
    SpellResult* result = check_spelling(content);
    
    char json_data[8192] = "{\"errors\":[";
    int written = strlen(json_data);
    
    for (int i = 0; i < result->count && written < 8000; i++) {
        char error_json[1024];
        char suggestions_str[512] = "[";
        for (int j = 0; j < result->errors[i].suggestion_count; j++) {
            char sug[64];
            snprintf(sug, sizeof(sug), "%s\"%s\"", j > 0 ? "," : "", result->errors[i].suggestions[j]);
            strncat(suggestions_str, sug, sizeof(suggestions_str) - strlen(suggestions_str) - 1);
        }
        strncat(suggestions_str, "]", sizeof(suggestions_str) - strlen(suggestions_str) - 1);
        
        snprintf(error_json, sizeof(error_json),
                 "%s{\"start_pos\":%d,\"end_pos\":%d,\"word\":\"%s\",\"suggestions\":%s}",
                 i > 0 ? "," : "",
                 result->errors[i].start_pos,
                 result->errors[i].end_pos,
                 result->errors[i].word,
                 suggestions_str);
        strncat(json_data, error_json, sizeof(json_data) - written - 1);
        written += strlen(error_json);
    }
    strncat(json_data, "]}", sizeof(json_data) - written - 1);
    
    char* response = create_success_response("Spell check completed", json_data);
    send_http_response(client_socket, HTTP_OK, "application/json", response);
    free(response);
    spell_result_destroy(result);
    if (content) free(content);
}

void handle_save_file(int client_socket, DocumentManager* dm, const char* doc_id, const char* file_path) {
    Document* doc = doc_get(dm, doc_id);
    if (!doc) {
        char* response = create_error_response("Document not found");
        send_http_response(client_socket, HTTP_NOT_FOUND, "application/json", response);
        free(response);
        return;
    }
    
    char* content = doc_get_content(doc);
    if (!content) {
        char* response = create_error_response("Failed to get document content");
        send_http_response(client_socket, HTTP_INTERNAL_ERROR, "application/json", response);
        free(response);
        return;
    }
    
    FILE* file = fopen(file_path, "w");
    if (file) {
        fprintf(file, "%s", content);
        fclose(file);
        char* response = create_success_response("File saved successfully", NULL);
        send_http_response(client_socket, HTTP_OK, "application/json", response);
        free(response);
    } else {
        char* response = create_error_response("Failed to save file");
        send_http_response(client_socket, HTTP_INTERNAL_ERROR, "application/json", response);
        free(response);
    }
    
    free(content);
}

void handle_load_file(int client_socket, DocumentManager* dm, const char* doc_id, const char* file_path) {
    FILE* file = fopen(file_path, "r");
    if (!file) {
        char* response = create_error_response("File not found");
        send_http_response(client_socket, HTTP_NOT_FOUND, "application/json", response);
        free(response);
        return;
    }
    
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char* content = (char*)malloc(size + 1);
    fread(content, 1, size, file);
    content[size] = '\0';
    fclose(file);
    
    Document* doc = doc_get(dm, doc_id);
    if (!doc) {
        doc = doc_create(dm, doc_id);
    }
    
    if (doc) {
        // Clear existing content
        int len = doc_get_length(doc);
        if (len > 0) {
            doc_delete(doc, 0, len);
        }
        // Insert file content
        if (size > 0) {
            doc_insert(doc, 0, content);
        }
        
        char* response = create_success_response("File loaded successfully", NULL);
        send_http_response(client_socket, HTTP_OK, "application/json", response);
        free(response);
    } else {
        char* response = create_error_response("Failed to create/load document");
        send_http_response(client_socket, HTTP_INTERNAL_ERROR, "application/json", response);
        free(response);
    }
    
    free(content);
}

// Handle HTTP request
void handle_request(int client_socket, DocumentManager* dm) {
    char buffer[BUFFER_SIZE];
    int bytes_received = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);
    
    if (bytes_received <= 0) {
        close(client_socket);
        return;
    }
    
    buffer[bytes_received] = '\0';
    
    // Handle OPTIONS request (CORS preflight)
    if (strstr(buffer, "OPTIONS") != NULL) {
        send_http_response(client_socket, HTTP_OK, "application/json", "");
        close(client_socket);
        return;
    }
    
    // Handle GET request for static files
    if (strstr(buffer, "GET /") != NULL && strstr(buffer, "HTTP") != NULL) {
        if (strstr(buffer, "GET / ") != NULL || strstr(buffer, "GET /index.html") != NULL) {
            FILE* file = fopen("frontend/index.html", "r");
            if (file) {
                fseek(file, 0, SEEK_END);
                long size = ftell(file);
                fseek(file, 0, SEEK_SET);
                char* content = (char*)malloc(size + 1);
                fread(content, 1, size, file);
                content[size] = '\0';
                fclose(file);
                send_http_response(client_socket, HTTP_OK, "text/html", content);
                free(content);
            } else {
                send_http_response(client_socket, HTTP_NOT_FOUND, "text/plain", "File not found");
            }
        } else if (strstr(buffer, ".css") != NULL) {
            FILE* file = fopen("frontend/style.css", "r");
            if (file) {
                fseek(file, 0, SEEK_END);
                long size = ftell(file);
                fseek(file, 0, SEEK_SET);
                char* content = (char*)malloc(size + 1);
                fread(content, 1, size, file);
                content[size] = '\0';
                fclose(file);
                send_http_response(client_socket, HTTP_OK, "text/css", content);
                free(content);
            }
        } else if (strstr(buffer, ".js") != NULL) {
            FILE* file = fopen("frontend/editor.js", "r");
            if (file) {
                fseek(file, 0, SEEK_END);
                long size = ftell(file);
                fseek(file, 0, SEEK_SET);
                char* content = (char*)malloc(size + 1);
                fread(content, 1, size, file);
                content[size] = '\0';
                fclose(file);
                send_http_response(client_socket, HTTP_OK, "application/javascript", content);
                free(content);
            }
        } else {
            send_http_response(client_socket, HTTP_NOT_FOUND, "text/plain", "Not found");
        }
        close(client_socket);
        return;
    }
    
    // Handle POST request (API calls)
    if (strstr(buffer, "POST /api") != NULL) {
        char* json_start = strstr(buffer, "\r\n\r\n");
        if (json_start) {
            json_start += 4;
            
            char method[64] = "";
            char doc_id[MAX_DOC_ID] = "";
            int int_param1 = 0, int_param2 = 0;
            char text_param[4096] = "";
            char source_doc_id[MAX_DOC_ID] = "";
            char target_doc_id[MAX_DOC_ID] = "";
            int target_position = 0;
            
            parse_json_request(json_start, method, doc_id, &int_param1, &int_param2, text_param);
            
            // Parse additional fields for attach_branch
            JsonPair pairs[20];
            int pair_count = parse_json_simple(json_start, pairs, 20);
            for (int i = 0; i < pair_count; i++) {
                if (strcmp(pairs[i].key, "source_doc_id") == 0) {
                    strncpy(source_doc_id, pairs[i].value, MAX_DOC_ID);
                } else if (strcmp(pairs[i].key, "target_doc_id") == 0) {
                    strncpy(target_doc_id, pairs[i].value, MAX_DOC_ID);
                } else if (strcmp(pairs[i].key, "target_position") == 0) {
                    target_position = atoi(pairs[i].value);
                }
            }
            
            if (strcmp(method, "create_document") == 0) {
                handle_create_document(client_socket, dm, doc_id);
            } else if (strcmp(method, "get_document") == 0) {
                handle_get_document(client_socket, dm, doc_id);
            } else if (strcmp(method, "insert_text") == 0) {
                handle_insert_text(client_socket, dm, doc_id, int_param1, text_param);
            } else if (strcmp(method, "delete_text") == 0) {
                handle_delete_text(client_socket, dm, doc_id, int_param1, int_param2);
            } else if (strcmp(method, "plagiarism_check") == 0) {
                handle_plagiarism_check(client_socket, dm, doc_id);
            } else if (strcmp(method, "plagiarism_check_online") == 0) {
                // Get text from request
                char request_text[50000] = "";
                for (int i = 0; i < pair_count; i++) {
                    if (strcmp(pairs[i].key, "text") == 0) {
                        strncpy(request_text, pairs[i].value, 49999);
                        break;
                    }
                }
                handle_plagiarism_check_online(client_socket, dm, doc_id, request_text);
            } else if (strcmp(method, "vague_check") == 0) {
                handle_vague_check(client_socket, dm, doc_id);
            } else if (strcmp(method, "spell_check") == 0) {
                handle_spell_check(client_socket, dm, doc_id);
            } else if (strcmp(method, "save_file") == 0) {
                char file_path[1024] = "";
                for (int i = 0; i < pair_count; i++) {
                    if (strcmp(pairs[i].key, "file_path") == 0) {
                        strncpy(file_path, pairs[i].value, 1023);
                        break;
                    }
                }
                handle_save_file(client_socket, dm, doc_id, file_path);
            } else if (strcmp(method, "load_file") == 0) {
                char file_path[1024] = "";
                for (int i = 0; i < pair_count; i++) {
                    if (strcmp(pairs[i].key, "file_path") == 0) {
                        strncpy(file_path, pairs[i].value, 1023);
                        break;
                    }
                }
                handle_load_file(client_socket, dm, doc_id, file_path);
            } else {
                char* response = create_error_response("Unknown method");
                send_http_response(client_socket, HTTP_BAD_REQUEST, "application/json", response);
                free(response);
            }
        }
    } else {
        send_http_response(client_socket, HTTP_BAD_REQUEST, "application/json", "{\"error\":\"Invalid request\"}");
    }
    
    close(client_socket);
}

// Start server
int start_server(int port) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup failed\n");
        return -1;
    }
#endif

    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket < 0) {
        perror("Socket creation failed");
#ifdef _WIN32
        WSACleanup();
#endif
        return -1;
    }
    
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
    
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(server_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return -1;
    }
    
    if (listen(server_socket, MAX_CLIENTS) < 0) {
        perror("Listen failed");
        close(server_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return -1;
    }
    
    printf("Server listening on port %d\n", port);
    
    DocumentManager* dm = doc_manager_create();
    
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &client_len);
        
        if (client_socket < 0) {
            perror("Accept failed");
            continue;
        }
        
        handle_request(client_socket, dm);
    }
    
    doc_manager_destroy(dm);
    close(server_socket);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

