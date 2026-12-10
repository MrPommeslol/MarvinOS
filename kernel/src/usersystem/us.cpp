#include <cstdint>
#include "us.h"
#include "../fs/fat32.h"
#include "../string.h"
#include "../memory.hpp"
#include "../memory_management/memory_management.h"
#include "rights.h"

struct us_record
{
    int uuid;
    char name[US_NAME_MAX];
    int permission;
    char password[US_PASSWORD_MAX];
};

struct us_file
{
    char *text;
    uint32_t len;
};

static bool us_load(us_file *file)
{
    file->text = nullptr;
    file->len  = 0;
    if (!g_root_fs) return false;
    file->text = fat32_read_text(g_root_fs, US_FILE, &file->len);
    return file->text != nullptr;
}

static void us_unload(us_file *file)
{
    fat32_free_text(file->text, file->len);
    file->text = nullptr;
}

static const char *line_end(const char *p)
{
    while (*p != '\0' && *p != '\n') p++;
    return p;
}

static const char *next_line(const char *end)
{
    return (*end == '\n') ? end + 1 : end;
}

static bool parse_int(const char *start, const char *end, int *out)
{
    while (end > start && (end[-1] == '\r' || end[-1] == ' ')) end--;
    if (start >= end) return false;
    int value = 0;
    for (const char *p = start; p < end; p++)
    {
        if (*p < '0' || *p > '9') return false;
        value = value * 10 + (*p - '0');
        if (value > 1000000000) return false;
    }
    *out = value;
    return true;
}

static bool copy_field(const char *start, const char *end, char *out, int max)
{
    while (end > start && end[-1] == '\r') end--;
    int n = (int)(end - start);
    if (n <= 0 || n >= max) return false;
    memcpy(out, start, n);
    out[n] = '\0';
    return true;
}

static bool parse_record(const char *start, const char *end, us_record *record)
{
    const char *fields[4];
    const char *fields_end[4];
    int count = 0;
    const char *p = start;
    fields[0] = start;
    while (p < end)
    {
        if (*p == ';')
        {
            if (count >= 3) return false;
            fields_end[count] = p;
            count++;
            fields[count] = p + 1;
        }
        p++;
    }
    if (count != 3) return false;
    fields_end[3] = end;

    if (!parse_int(fields[0], fields_end[0], &record->uuid)) return false;
    if (!copy_field(fields[1], fields_end[1], record->name, US_NAME_MAX)) return false;
    if (!parse_int(fields[2], fields_end[2], &record->permission)) return false;
    if (!copy_field(fields[3], fields_end[3], record->password, US_PASSWORD_MAX)) return false;
    return record->uuid > 0;
}

static int lookup(int uuid, const char *name, us_record *out)
{
    us_file file;
    if (!us_load(&file)) return 0;

    int line_number = 1;
    const char *p = next_line(line_end(file.text));
    int result = 0;

    while (*p != '\0')
    {
        line_number++;
        const char *end = line_end(p);
        us_record record;
        if (parse_record(p, end, &record))
        {
            bool match = (uuid > 0) ? (record.uuid == uuid) : (name != nullptr && strcmp(record.name, name) == 0);
            if (match)
            {
                if (out) *out = record;
                result = line_number;
                break;
            }
        }
        p = next_line(end);
    }

    us_unload(&file);
    return result;
}

static int read_id_count(void)
{
    us_file file;
    if (!us_load(&file)) return -1;
    int count = 0;
    bool ok = parse_int(file.text, line_end(file.text), &count);
    us_unload(&file);
    return ok ? count : -1;
}

static char *append_text(char *out, const char *text)
{
    while (*text != '\0') *out++ = *text++;
    return out;
}

static char *append_number(char *out, int value)
{
    char digits[12];
    int n = 0;
    if (value < 0) value = 0;
    do
    {
        digits[n++] = (char)('0' + value % 10);
        value /= 10;
    } while (value > 0);
    while (n > 0) *out++ = digits[--n];
    return out;
}

static char *append_record(char *out, const us_record *record)
{
    out = append_number(out, record->uuid);
    *out++ = ';';
    out = append_text(out, record->name);
    *out++ = ';';
    out = append_number(out, record->permission);
    *out++ = ';';
    out = append_text(out, record->password);
    *out++ = '\n';
    return out;
}

static bool rewrite(int target_uuid, const us_record *replacement, const us_record *append)
{
    us_file file;
    if (!us_load(&file)) return false;

    uint32_t size = file.len + 2 * (US_NAME_MAX + US_PASSWORD_MAX + 32);
    char *buffer = (char *)mem_management::malloc(size);
    if (!buffer)
    {
        us_unload(&file);
        return false;
    }

    const char *end = line_end(file.text);
    int count = 0;
    if (!parse_int(file.text, end, &count))
    {
        us_unload(&file);
        mem_management::memory_management_unit->free(buffer, size);
        return false;
    }

    char *out = buffer;
    out = append_number(out, append ? append->uuid : count);
    *out++ = '\n';

    const char *p = next_line(end);
    while (*p != '\0')
    {
        end = line_end(p);
        us_record record;
        bool valid = parse_record(p, end, &record);
        if (valid && record.uuid == target_uuid)
        {
            if (replacement) out = append_record(out, replacement);
        }
        else if (valid)
        {
            out = append_record(out, &record);
        }
        p = next_line(end);
    }

    if (append) out = append_record(out, append);
    *out = '\0';

    fat32_result result = fat32_write_text(g_root_fs, US_FILE, buffer);

    us_unload(&file);
    mem_management::memory_management_unit->free(buffer, size);
    return result == FAT32_OK;
}

static bool valid_text(const char *text, int max)
{
    if (text == nullptr) return false;
    int n = 0;
    for (const char *p = text; *p != '\0'; p++)
    {
        if (*p == ';' || *p == '\n' || *p == '\r') return false;
        n++;
    }
    return n > 0 && n < max;
}

static bool valid_permission(int permission)
{
    return permission >= 0 && permission <= 255;
}

static void fill_record(us_record *record, int uuid, const char *name, int permission, const char *password)
{
    record->uuid = uuid;
    record->permission = permission;
    strcpy(record->name, name);
    strcpy(record->password, password);
}

bool create_user(const char *name, int permission, const char *password)
{
    if (!valid_text(name, US_NAME_MAX)) return false;
    if (!valid_text(password, US_PASSWORD_MAX)) return false;
    if (!valid_permission(permission)) return false;
    if (lookup(0, name, nullptr) != 0) return false;

    int count = read_id_count();
    if (count < 0) return false;

    us_record record;
    fill_record(&record, count + 1, name, permission, password);
    return rewrite(0, nullptr, &record);
}

bool delete_user(int uuid)
{
    if (uuid <= 0 || find_user(uuid) == 0) return false;
    if (!rewrite(uuid, nullptr, nullptr)) return false;
    rights_remove_user(uuid);
    if (current_uuid == uuid) current_uuid = US_NO_USER;
    return true;
}

int get_current_user(void)
{
    return current_uuid;
}

int find_user(int uuid)
{
    if (uuid <= 0) return 0;
    return lookup(uuid, nullptr, nullptr);
}

int get_uuid(const char *name)
{
    if (name == nullptr) return 0;
    us_record record;
    if (lookup(0, name, &record) == 0) return 0;
    return record.uuid;
}

const char *get_username(int uuid)
{
    static char name[US_NAME_MAX];
    name[0] = '\0';
    us_record record;
    if (uuid > 0 && lookup(uuid, nullptr, &record) != 0) strcpy(name, record.name);
    return name;
}

bool login(const char *name, const char *password)
{
    if (name == nullptr || password == nullptr) return false;
    us_record record;
    if (lookup(0, name, &record) == 0) return false;
    if (strcmp(record.password, password) != 0) return false;
    current_uuid = record.uuid;
    return true;
}

bool change_user(int uuid, const char *name, const char *password, int permission)
{
    if (uuid <= 0) return false;
    if (!valid_text(name, US_NAME_MAX)) return false;
    if (!valid_text(password, US_PASSWORD_MAX)) return false;
    if (!valid_permission(permission)) return false;
    if (find_user(uuid) == 0) return false;

    int other = get_uuid(name);
    if (other != 0 && other != uuid) return false;

    us_record record;
    fill_record(&record, uuid, name, permission, password);
    return rewrite(uuid, &record, nullptr);
}

int get_permission(void)
{
    if (current_uuid == US_NO_USER) return US_LOWEST_PERMISSION;
    us_record record;
    if (lookup(current_uuid, nullptr, &record) == 0) return US_LOWEST_PERMISSION;
    return record.permission;
}

int get_user_permission(int uuid)
{
    us_record record;
    if (uuid <= 0 || lookup(uuid, nullptr, &record) == 0) return -1;
    return record.permission;
}

bool update_user(int uuid, const char *name, int permission, const char *password)
{
    us_record record;
    if (uuid <= 0 || lookup(uuid, nullptr, &record) == 0) return false;
    if (name != nullptr && name[0] != '\0') strcpy(record.name, name);
    if (permission >= 0) record.permission = permission;
    if (password != nullptr && password[0] != '\0') strcpy(record.password, password);
    return change_user(uuid, record.name, record.password, record.permission);
}