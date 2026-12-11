#pragma once
#include <cstddef>

#define SHELL_PATH_MAX 256

//Aktuelles Verzeichnis als absoluter Pfad
extern char g_cwd[SHELL_PATH_MAX];

//Gibt den Prompt aus "/DOCS> "
void shell_print_prompt();

//Macht aus einer Eingabe einen absoluten Pfad
bool shell_resolve(const char *input, char *out, size_t out_size);

//true, wenn 'path' gleich 'dir' ist oder darunter liegt
bool shell_path_is_inside(const char *path, const char *dir);