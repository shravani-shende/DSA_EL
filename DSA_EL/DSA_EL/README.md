# Rope Tree Text Editor

A sophisticated text editor implemented using the **Rope Tree** data structure with advanced features including plagiarism detection, vague sentence detection, spell checking, and cross-document branch linking.

## Features

### Core Features
- ✅ **Rope Tree Data Structure**: Efficient text manipulation using rope trees
- ✅ **Basic Text Editor**: Insert, delete, copy, paste operations
- ✅ **Cross-Document Branch Linking**: Copy branches from one document and attach to another while maintaining links
- ✅ **Fine-Grained Plagiarism Detection**: Checks at paragraph and sentence level
- ✅ **Vague Sentence Detection**: Highlights vague sentences for improvement
- ✅ **Spell Checker**: Real-time spelling error detection with suggestions
- ✅ **Modern Web UI**: Beautiful HTML/CSS/JavaScript frontend

## Architecture

- **Backend**: C language with rope tree data structure
- **Frontend**: HTML, CSS, JavaScript
- **Communication**: HTTP REST API
- **Server**: Custom HTTP server implementation

## Project Structure

```
DSA_EL/
├── include/          # Header files
│   ├── rope.h        # Rope tree data structure
│   ├── document.h    # Document management
│   ├── server.h      # HTTP server
│   ├── plagiarism.h  # Plagiarism detection
│   ├── vague_checker.h # Vague sentence detection
│   └── spell_checker.h # Spell checking
├── src/              # Source files
│   ├── rope.c        # Rope implementation
│   ├── document.c    # Document operations
│   ├── server.c      # HTTP server
│   ├── main.c        # Entry point
│   ├── plagiarism.c  # Plagiarism detection logic
│   ├── vague_checker.c # Vague detection logic
│   └── spell_checker.c # Spell checking logic
├── frontend/         # Web UI
│   ├── index.html    # Main HTML file
│   ├── style.css     # Styling
│   └── editor.js     # Frontend logic
└── Makefile          # Build configuration
```

## Building

### Linux/macOS

```bash
make
```

This will create `bin/editor_server` executable.

### Windows

For Windows, you have several options:

1. **Use the provided batch script** (requires MinGW or MSYS2):
   ```cmd
   build_windows.bat
   ```
   This will create `bin/editor_server.exe`

2. **Use WSL (Windows Subsystem for Linux)**:
   ```bash
   wsl
   make
   ```

3. **Use MinGW/MSYS2 manually**:
   ```bash
   gcc -Wall -std=c11 -Iinclude src/*.c -o bin/editor_server.exe -lws2_32
   ```

4. **Use Visual Studio**:
   - Create a new C project
   - Add all source files from `src/` directory
   - Add `include/` to include directories
   - Link with ws2_32 library for Windows sockets
   - Copy `src/server_windows.c` to `src/server.c` for Windows socket support

## Running

1. **Start the server**:
   ```bash
   ./bin/editor_server
   # Or specify a port:
   ./bin/editor_server 8080
   ```

2. **Open your browser**:
   Navigate to `http://localhost:8080`

## API Endpoints

All API calls are POST requests to `/api` with JSON body:

### Create Document
```json
{
  "method": "create_document",
  "doc_id": "doc1"
}
```

### Get Document
```json
{
  "method": "get_document",
  "doc_id": "doc1"
}
```

### Insert Text
```json
{
  "method": "insert_text",
  "doc_id": "doc1",
  "position": 0,
  "text": "Hello World"
}
```

### Delete Text
```json
{
  "method": "delete_text",
  "doc_id": "doc1",
  "start": 0,
  "end": 5
}
```

### Spell Check
```json
{
  "method": "spell_check",
  "doc_id": "doc1"
}
```

### Vague Check
```json
{
  "method": "vague_check",
  "doc_id": "doc1"
}
```

### Plagiarism Check
```json
{
  "method": "plagiarism_check",
  "doc_id": "doc1"
}
```

### Attach Branch (Cross-Document Linking)
```json
{
  "method": "attach_branch",
  "source_doc_id": "doc1",
  "target_doc_id": "doc2",
  "start": 0,
  "end": 100,
  "target_position": 0
}
```

## Rope Tree Data Structure

The rope tree is a binary tree where:
- **Leaf nodes** contain text strings (max 10 characters per leaf)
- **Internal nodes** store the weight (length of left subtree)
- Operations like insert, delete, split, and concatenate are O(log n) amortized

### Key Operations
- `rope_insert()`: Insert text at a position
- `rope_delete()`: Delete text from start to end
- `rope_split()`: Split rope at an index
- `rope_concat()`: Concatenate two ropes
- `rope_copy_branch()`: Copy a branch for cross-document linking
- `rope_attach_branch()`: Attach a branch to another document

## Advanced Features

### 1. Cross-Document Branch Linking
Copy a branch (node) from one document tree and attach it to another while keeping it linked to the original. This allows shared content between documents.

### 2. Fine-Grained Plagiarism Detection
- Checks similarity at sentence and paragraph levels
- Uses Jaccard similarity metric
- Threshold: 70% similarity
- Returns positions and similarity scores

### 3. Vague Sentence Detection
- Identifies sentences with vague words (thing, stuff, maybe, etc.)
- Calculates vagueness score based on vague word density
- Highlights sentences above 15% vagueness threshold

### 4. Spell Checker
- Dictionary-based spell checking
- Provides suggestions for misspelled words
- Highlights errors in the editor

## Dependencies

- **C Compiler**: GCC or Clang
- **Standard Libraries**: stdlib, stdio, string, ctype
- **Network**: POSIX sockets (or WinSock on Windows)

No external dependencies required! The project uses a simple built-in JSON parser.

## Troubleshooting

### Port Already in Use
```bash
# Find and kill process using port 8080
lsof -ti:8080 | xargs kill -9
# Or use a different port
./bin/editor_server 3000
```

### Compilation Errors
- Ensure all source files are in `src/` directory
- Check that `include/` directory exists
- Verify GCC/Clang is installed

### Windows Socket Issues
If using Windows, modify `server.c` to use WinSock API:
- Include `winsock2.h` instead of `sys/socket.h`
- Use `WSAStartup()` and `WSACleanup()`
- Use `closesocket()` instead of `close()`

## License

This project is open source and available for educational purposes.

## Contributing

Feel free to submit issues and enhancement requests!

