CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g
LDFLAGS = -lpthread

# Directories
SRC_DIR = src
INCLUDE_DIR = include
OBJ_DIR = obj
BIN_DIR = bin

# Source files
SOURCES = $(wildcard $(SRC_DIR)/*.c)
# Explicitly include plagiarism_online.c
SOURCES += src/plagiarism_online.c
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
OBJECTS += $(OBJ_DIR)/plagiarism_online.o
TARGET = $(BIN_DIR)/editor_server

# Default target
all: $(TARGET)

# Create directories
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# Build target
$(TARGET): $(OBJECTS) | $(BIN_DIR)
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS) -lm
	@echo "Build complete! Run $(TARGET) to start the server."

# Compile source files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) -c $< -o $@

# Special rule for plagiarism_online.c (it's in src/ but needs different path)
$(OBJ_DIR)/plagiarism_online.o: src/plagiarism_online.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) -c $< -o $@

# Clean build artifacts
clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)
	@echo "Clean complete."

# Run the server
run: $(TARGET)
	./$(TARGET)

# Install (copy to system path - optional)
install: $(TARGET)
	cp $(TARGET) /usr/local/bin/rope-editor-server
	@echo "Installed to /usr/local/bin/rope-editor-server"

# Uninstall
uninstall:
	rm -f /usr/local/bin/rope-editor-server
	@echo "Uninstalled."

.PHONY: all clean run install uninstall

