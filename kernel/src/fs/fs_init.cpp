#include "fs_init.h"
#include "fat32.h"
#include "../kprintf.h"

static bool ensure_dir(const char *path)
{
    fat32_dirent entry;
    if (fat32_find(g_root_fs, path, &entry))
    {
        if (entry.attr & ATTR_DIRECTORY) return true;
        kprintf("Fatal Error (fs_init): %s exists but is a file\n", path);
        return false;
    }

    fat32_result r = fat32_create(g_root_fs, path, true);
    if (r != FAT32_OK)
    {
        kprintf("Fatal Error (fs_init): cannot create %s: %s\n", path, fat32_strerror(r));
        return false;
    }
    return true;
}

static void ensure_file(const char *path, const char *content)
{
    fat32_dirent entry;
    if (fat32_find(g_root_fs, path, &entry)) return;

    fat32_result r = fat32_write_text(g_root_fs, path, content);
    if (r != FAT32_OK)
    {
        kprintf("Fatal Error (fs_init): cannot create %s: %s\n", path, fat32_strerror(r));
        return;
    }
}

void fs_init()
{
    if (!g_root_fs) return;

    if (!ensure_dir("/boot")) return;
    ensure_file("/boot/user.txt", "1\n1;DEEP_THOUGHT;0;6TIMES7=42\n");
    ensure_file("/boot/data.txt", "Das ist die Data Datei");
}