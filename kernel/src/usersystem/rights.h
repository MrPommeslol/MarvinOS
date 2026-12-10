#pragma once
#include "../fs/fat32.h"

#define RIGHTS_FILE        "/boot/data.txt"
#define RIGHTS_PATH_MAX    256
#define RIGHTS_ROOT        1
#define RIGHTS_MAX_ENTRIES 32

struct rights_entry
{
    int  uuid;
    bool read;
    bool write;
};

void rights_add_file(fat32_fs *fs, const char *path);
void rights_remove_file(fat32_fs *fs, const char *path);
void rights_remove_dir(fat32_fs *fs, const char *path);
void rights_remove_user(int uuid);

int  rights_get(const char *path, rights_entry *out, int max);
bool rights_can_read(const char *path, int uuid);
bool rights_can_write(const char *path, int uuid);
bool rights_set(const char *path, int uuid, bool read, bool write);