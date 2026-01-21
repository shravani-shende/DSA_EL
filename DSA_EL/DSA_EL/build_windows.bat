@echo off
echo Building Rope Tree Text Editor for Windows...

if not exist obj mkdir obj
if not exist bin mkdir bin

gcc -Wall -std=c11 -D_POSIX_C_SOURCE=200809L -Iinclude -c src/string_helpers.c -o obj/string_helpers.o
gcc -Wall -std=c11 -D_POSIX_C_SOURCE=200809L -Iinclude -c src/rope.c -o obj/rope.o
gcc -Wall -std=c11 -Iinclude -c src/document.c -o obj/document.o
gcc -Wall -std=c11 -Iinclude -c src/plagiarism.c -o obj/plagiarism.o
gcc -Wall -std=c11 -Iinclude -c src/plagiarism_online.c -o obj/plagiarism_online.o
gcc -Wall -std=c11 -Iinclude -c src/vague_checker.c -o obj/vague_checker.o
gcc -Wall -std=c11 -Iinclude -c src/spell_checker.c -o obj/spell_checker.o
gcc -Wall -std=c11 -Iinclude -c src/server_windows.c -o obj/server.o
gcc -Wall -std=c11 -Iinclude -c src/main.c -o obj/main.o

gcc obj/*.o -o bin/editor_server.exe -lws2_32

echo Build complete! Run bin\editor_server.exe to start the server.
pause

