#include <cstddef>
#include "shell.h"
#include "../kprintf.h"
#include "../string.h"
#include "../memory.hpp"

char g_cwd[SHELL_PATH_MAX] = "/";

void shell_print_prompt() {
    tprintf("%s> ", g_cwd);
}

static char to_upper(char c) {
    return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
}

bool shell_resolve(const char *input, char *out, size_t out_size) {
    size_t len;

    if (input[0] == '/') {
        out[0] = '/';
        len = 1;
    } else {
        len = strlen(g_cwd);
        if (len >= out_size) return false;
        memcpy(out, g_cwd, len);
    }
    out[len] = '\0';

    const char *p = input;
    while (*p != '\0') {
        while (*p == '/') p++;
        if (*p == '\0') break;

        char part[16];
        size_t n = 0;
        while (*p != '\0' && *p != '/') {
            if (n >= sizeof(part) - 1) return false;
            part[n++] = to_upper(*p);
            p++;
        }
        part[n] = '\0';

        if (strcmp(part, ".") == 0) continue;

        if (strcmp(part, "..") == 0) {
            while (len > 1 && out[len - 1] != '/') len--;
            if (len > 1) len--;
            out[len] = '\0';
            continue;
        }

        size_t needed = (len > 1 ? 1 : 0) + n;
        if (len + needed + 1 > out_size) return false;
        if (len > 1) out[len++] = '/';
        memcpy(out + len, part, n);
        len += n;
        out[len] = '\0';
    }
    return true;
}

bool shell_path_is_inside(const char *path, const char *dir) {
    if (dir[0] == '/' && dir[1] == '\0') return true;
    size_t i = 0;
    while (dir[i] != '\0') {
        if (path[i] != dir[i]) return false;
        i++;
    }
    return path[i] == '\0' || path[i] == '/';
}