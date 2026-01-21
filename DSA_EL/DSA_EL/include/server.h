#ifndef SERVER_H
#define SERVER_H

#include "document.h"
#include "plagiarism.h"
#include "vague_checker.h"
#include "spell_checker.h"

#define PORT 8080
#define BUFFER_SIZE 4096
#define MAX_CLIENTS 10

// HTTP Response codes
#define HTTP_OK 200
#define HTTP_BAD_REQUEST 400
#define HTTP_NOT_FOUND 404
#define HTTP_INTERNAL_ERROR 500

// JSON response builders
char* create_json_response(const char* status, const char* data);
char* create_error_response(const char* message);
char* create_success_response(const char* message, const char* data);

// Request handlers
void handle_request(int client_socket, DocumentManager* dm);
void handle_create_document(int client_socket, DocumentManager* dm, const char* doc_id);
void handle_get_document(int client_socket, DocumentManager* dm, const char* doc_id);
void handle_insert_text(int client_socket, DocumentManager* dm, const char* doc_id, int position, const char* text);
void handle_delete_text(int client_socket, DocumentManager* dm, const char* doc_id, int start, int end);
void handle_plagiarism_check(int client_socket, DocumentManager* dm, const char* doc_id);
void handle_plagiarism_check_online(int client_socket, DocumentManager* dm, const char* doc_id, const char* text);
void handle_vague_check(int client_socket, DocumentManager* dm, const char* doc_id);
void handle_spell_check(int client_socket, DocumentManager* dm, const char* doc_id);
void handle_save_file(int client_socket, DocumentManager* dm, const char* doc_id, const char* file_path);
void handle_load_file(int client_socket, DocumentManager* dm, const char* doc_id, const char* file_path);

// Server functions
int start_server(int port);
void parse_json_request(const char* buffer, char* method, char* doc_id, int* int_param1, int* int_param2, char* text_param);

#endif

