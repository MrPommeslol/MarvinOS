#include <cstdint>
#include "editor.h"
#include "../fs/fat32.h"
#include "../console.h"
#include "../keyboard.h"
#include "../kprintf.h"
#include "../memory_management/memory_management.h"

#define EDITOR_MAX 16384 //größte Datei, die der Editor öffnet (16 KiB)

static uint8_t  *text = nullptr;
static uint32_t  text_len = 0;

//Bildschirm leeren, Kopfzeile und gesamten Text neu ausgeben
static void editor_redraw(const char *path) {
    console_clear();
    tprintf("--- %s ---   F1 = save and exit   ESC = exit without saving\n", path);
    for (uint32_t i = 0; i < text_len; i++) console_putc((char)text[i]);
}

int editor_run(const char *path) {
    if (!g_root_fs) { tprintf("Error: No FAT32 drive mounted!\n"); return 1; }

    fat32_dirent file;
    if (!fat32_find(g_root_fs, path, &file)) {
        tprintf("Error: File '%s' not found! Create it first with mk.\n", path);
        return 1;
    }
    if (file.attr & ATTR_DIRECTORY) { tprintf("Error: '%s' is a directory!\n", path); return 1; }
    if (file.size > EDITOR_MAX)     { tprintf("Error: File is too large for the editor!\n"); return 1; }

    if (!text) {
        text = (uint8_t *)mem_management::malloc(EDITOR_MAX);
        if (!text) { tprintf("Error: Not enough memory!\n"); return 1; }
    }
    text_len = fat32_read_file(g_root_fs, &file, text, EDITOR_MAX);

    console_save();
    editor_redraw(path);

    while (true) {
        char c = keyboard_poll();
        if (c == 0) continue;

        if (c == KEY_ESC) {
            console_restore();
            tprintf("Not saved: %s\n", path);
            return 0;
        }

        if (c == KEY_F1) {
            fat32_result r = fat32_write_file(g_root_fs, path, text, text_len);
            console_restore();
            if (r == FAT32_OK) {
                tprintf("Saved %s (%u bytes)\n", path, text_len);
                return 0;
            }
            tprintf("Error: Could not save '%s': %s\n", path, fat32_strerror(r));
            return 1;
        }

        if (c == '\b') {
            if (text_len == 0) continue;
            text_len--;
            if (text[text_len] == '\n') editor_redraw(path);
            else console_putc('\b');
            continue;
        }

        if (c == '\t') c = ' ';
        if ((unsigned char)c < 32 && c != '\n') continue;
        if (text_len >= EDITOR_MAX) continue;         // Puffer voll

        text[text_len++] = (uint8_t)c;
        console_putc(c);
    }
}