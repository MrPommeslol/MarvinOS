#include <cstdint>
#include "rights.h"
#include "us.h"
#include "../string.h"
#include "../memory_management/memory_management.h"

#define MODE_FILE 0
#define MODE_DIR  1
#define MODE_USER 2
#define MODE_SET  3

static bool busy = false;

static char lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
}

static bool same(const char *a, const char *b, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++)
    {
        if (lower(a[i]) != lower(b[i])) return false;
    }
    return true;
}

static void normalize(const char *in, char *out)
{
    uint32_t n = 0;
    out[n++] = '/';
    for (const char *p = in; *p != '\0' && n < RIGHTS_PATH_MAX - 1; p++)
    {
        if (*p == '/')
        {
            if (out[n - 1] != '/') out[n++] = '/';
        }
        else
        {
            out[n++] = lower(*p);
        }
    }
    while (n > 1 && out[n - 1] == '/') n--;
    out[n] = '\0';
}

static bool is_rights_file(const char *path)
{
    return strlen(path) == strlen(RIGHTS_FILE) && same(path, RIGHTS_FILE, strlen(path));
}

static void put(char *out, uint32_t *n, const char *s, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++) out[(*n)++] = s[i];
}

static void put_entry(char *out, uint32_t *n, int uuid, bool read, bool write)
{
    char digits[12];
    int count = 0;
    do
    {
        digits[count++] = (char)('0' + uuid % 10);
        uuid /= 10;
    } while (uuid > 0);

    out[(*n)++] = ';';
    while (count > 0) out[(*n)++] = digits[--count];
    out[(*n)++] = ':';
    if (read)  out[(*n)++] = 'r';
    if (write) out[(*n)++] = 'w';
}

static bool parse_entry(const char *start, const char *end, rights_entry *entry)
{
    const char *p = start;
    int value = 0;
    int digits = 0;
    while (p < end && *p >= '0' && *p <= '9')
    {
        if (++digits > 9) return false;
        value = value * 10 + (*p - '0');
        p++;
    }
    if (digits == 0) return false;

    entry->uuid  = value;
    entry->read  = false;
    entry->write = false;
    if (p < end && *p == ':')
    {
        for (p++; p < end; p++)
        {
            if (*p == 'r') entry->read  = true;
            if (*p == 'w') entry->write = true;
        }
    }
    return true;
}

static bool find_line(const char *text, const char *path, const char **line_start, const char **line_end)
{
    uint32_t path_len = (uint32_t)strlen(path);
    const char *p = text;
    while (*p != '\0')
    {
        const char *start = p;
        while (*p != '\0' && *p != '\n') p++;
        const char *end = p;
        if (*p == '\n') p++;
        while (end > start && end[-1] == '\r') end--;

        const char *sep = start;
        while (sep < end && *sep != ';') sep++;
        if ((uint32_t)(sep - start) == path_len && same(start, path, path_len))
        {
            *line_start = sep;
            *line_end   = end;
            return true;
        }
    }
    return false;
}

static bool update(fat32_fs *fs, int mode, const char *path, int uuid, bool add, bool read, bool write)
{
    if (fs == nullptr || busy) return false;

    uint32_t len = 0;
    char *text = fat32_read_text(fs, RIGHTS_FILE, &len);
    if (text == nullptr && !add) return false;

    busy = true;

    uint32_t path_len = (path != nullptr) ? (uint32_t)strlen(path) : 0;
    uint32_t cap = len + 32 + (add ? path_len + 32 + RIGHTS_PATH_MAX : 0);
    char *out = (char *)mem_management::malloc(cap);
    if (out == nullptr)
    {
        fat32_free_text(text, len);
        busy = false;
        return false;
    }

    uint32_t n = 0;
    bool found = false;
    if (text == nullptr)
    {
        put(out, &n, RIGHTS_FILE, (uint32_t)strlen(RIGHTS_FILE));
        put_entry(out, &n, RIGHTS_ROOT, true, true);
        out[n++] = '\n';
    }
    const char *p = (text != nullptr) ? text : "";
    while (*p != '\0')
    {
        const char *start = p;
        while (*p != '\0' && *p != '\n') p++;
        const char *end = p;
        if (*p == '\n') p++;
        while (end > start && end[-1] == '\r') end--;
        if (end == start) continue;

        const char *sep = start;
        while (sep < end && *sep != ';') sep++;
        uint32_t key_len = (uint32_t)(sep - start);
        bool match = (key_len == path_len && same(start, path, path_len));

        if (mode == MODE_FILE && match) continue;
        if (mode == MODE_DIR && key_len > path_len && start[path_len] == '/' && same(start, path, path_len)) continue;

        if (mode == MODE_USER || (mode == MODE_SET && match))
        {
            bool placed = false;
            put(out, &n, start, key_len);
            const char *e = sep;
            while (e < end)
            {
                const char *s = e + 1;
                const char *t = s;
                while (t < end && *t != ';') t++;
                rights_entry entry;
                if (t > s && parse_entry(s, t, &entry))
                {
                    if (entry.uuid != uuid)
                    {
                        out[n++] = ';';
                        put(out, &n, s, (uint32_t)(t - s));
                    }
                    else if (mode == MODE_SET && !placed && (read || write))
                    {
                        put_entry(out, &n, uuid, read, write);
                        placed = true;
                    }
                }
                e = t;
            }
            if (mode == MODE_SET)
            {
                if (!placed && (read || write)) put_entry(out, &n, uuid, read, write);
                found = true;
            }
        }
        else
        {
            put(out, &n, start, (uint32_t)(end - start));
        }
        out[n++] = '\n';
    }

    if (add)
    {
        put(out, &n, path, path_len);
        put_entry(out, &n, RIGHTS_ROOT, true, true);
        if (current_uuid != RIGHTS_ROOT && current_uuid != US_NO_USER) put_entry(out, &n, current_uuid, true, true);
        out[n++] = '\n';
    }
    out[n] = '\0';

    bool ok = true;
    if (mode != MODE_SET || found) ok = (fat32_write_text(fs, RIGHTS_FILE, out) == FAT32_OK);
    else                           ok = false;

    mem_management::memory_management_unit->free(out, cap);
    fat32_free_text(text, len);
    busy = false;
    return ok;
}

void rights_add_file(fat32_fs *fs, const char *path)
{
    char key[RIGHTS_PATH_MAX];
    normalize(path, key);
    if (is_rights_file(key)) return;
    update(fs, MODE_FILE, key, 0, true, true, true);
}

void rights_remove_file(fat32_fs *fs, const char *path)
{
    char key[RIGHTS_PATH_MAX];
    normalize(path, key);
    if (is_rights_file(key)) return;
    update(fs, MODE_FILE, key, 0, false, false, false);
}

void rights_remove_dir(fat32_fs *fs, const char *path)
{
    char key[RIGHTS_PATH_MAX];
    normalize(path, key);
    update(fs, MODE_DIR, key, 0, false, false, false);
}

void rights_remove_user(int uuid)
{
    if (uuid <= 0 || uuid == RIGHTS_ROOT) return;
    update(g_root_fs, MODE_USER, nullptr, uuid, false, false, false);
}

int rights_get(const char *path, rights_entry *out, int max)
{
    if (g_root_fs == nullptr) return -1;

    char key[RIGHTS_PATH_MAX];
    normalize(path, key);

    uint32_t len = 0;
    char *text = fat32_read_text(g_root_fs, RIGHTS_FILE, &len);
    if (text == nullptr) return -1;

    const char *start;
    const char *end;
    int count = -1;
    if (find_line(text, key, &start, &end))
    {
        count = 0;
        const char *e = start;
        while (e < end && count < max)
        {
            const char *s = e + 1;
            const char *t = s;
            while (t < end && *t != ';') t++;
            if (t > s && parse_entry(s, t, &out[count])) count++;
            e = t;
        }
    }

    fat32_free_text(text, len);
    return count;
}

bool rights_can_read(const char *path, int uuid)
{
    rights_entry list[RIGHTS_MAX_ENTRIES];
    int count = rights_get(path, list, RIGHTS_MAX_ENTRIES);
    for (int i = 0; i < count; i++)
    {
        if (list[i].uuid == uuid) return list[i].read;
    }
    return false;
}

bool rights_can_write(const char *path, int uuid)
{
    rights_entry list[RIGHTS_MAX_ENTRIES];
    int count = rights_get(path, list, RIGHTS_MAX_ENTRIES);
    for (int i = 0; i < count; i++)
    {
        if (list[i].uuid == uuid) return list[i].write;
    }
    return false;
}

bool rights_set(const char *path, int uuid, bool read, bool write)
{
    if (uuid <= 0) return false;
    char key[RIGHTS_PATH_MAX];
    normalize(path, key);
    return update(g_root_fs, MODE_SET, key, uuid, false, read, write);
}