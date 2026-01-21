#include "../include/server.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char* argv[]) {
    int port = PORT;
    
    if (argc > 1) {
        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            fprintf(stderr, "Invalid port number. Using default port %d\n", PORT);
            port = PORT;
        }
    }
    
    printf("Starting Rope Tree Text Editor Server on port %d...\n", port);
    printf("Open http://localhost:%d in your browser\n", port);
    
    return start_server(port);
}

