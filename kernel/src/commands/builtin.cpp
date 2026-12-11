#include "../command.h"
#include "../kprintf.h"
#include "../errors.h"
#include "../console.h"
#include "../io.h"
#include "../fs/fat32.h"
#include "../shell/shell.h"
#include "../editor/editor.h"
#include "../string.h"
#include "../memory.hpp"
#include "../usersystem/us.h"
#include "../usersystem/login.h"
#include "../usersystem/rights.h"

// ---------- Handler ----------

static int cmd_help(int, char **)
{
    command_print_help();
    return 0;
}

static int cmd_clear(int, char **)
{
    console_clear();
    return 0;
}

static int cmd_whoami(int, char **)
{
    int uuid = get_current_user();
    if (uuid == US_NO_USER)
    {
        tprintf("Nobody is logged in (level %u)\n", (unsigned int)get_permission());
        return 0;
    }
    tprintf("%s (uuid %u, level %u)\n", get_username(uuid), (unsigned int)uuid, (unsigned int)get_permission());
    return 0;
}

static int cmd_shutdown(int, char **)
{
    tprintf("Shutting down...\n");

    outw(0x604, 0x2000); //QEMU (q35)
    outw(0xB004, 0x2000); //Bochs und aeltere QEMU-Versionen
    outw(0x4004, 0x3400); //VirtualBox

    eprintf(ERR_SHUTDOWN, "Error: Shutdown failed! (only supported in QEMU, Bochs and VirtualBox)\n");
    return 1;
}

// ---------- Dateisystem: Hilfsfunktionen ----------

// Prüft, ob ein Laufwerk gemountet ist, und macht aus der Eingabe einen absoluten Pfad
static bool fs_prepare(const char *input, char *path)
{
    if (!g_root_fs)
    {
        eprintf(ERR_NO_DRIVE, "Error: No FAT32 drive mounted!\n");
        return false;
    }
    if (!shell_resolve(input, path, SHELL_PATH_MAX))
    {
        eprintf(ERR_PATH_TOO_LONG, "Error: Path too long!\n");
        return false;
    }
    return true;
}

static bool print_dir_entry(fat32_dirent *entry, void *)
{
    char name[13];
    fat32_format_83(entry->name, name);                  // "HELLO   TXT" -> "HELLO.TXT"
    if (entry->attr & ATTR_DIRECTORY) tprintf("  [DIR]  %s\n", name);
    else                              tprintf("  %s  (%u Byte)\n", name, entry->size);
    return false;
}

// ---------- Dateisystem: Befehle ----------

static int cmd_ls(int argc, char **argv)
{
    char path[SHELL_PATH_MAX];
    if (!fs_prepare(argc > 0 ? argv[0] : ".", path)) return 1;

    uint32_t dir;
    if (!fat32_find_dir(g_root_fs, path, &dir))
    {
        eprintf(ERR_DIR_NOT_FOUND, "Error: Directory '%s' not found!\n", path);
        return 1;
    }
    fat32_walk_dir(g_root_fs, dir, print_dir_entry, nullptr);
    return 0;
}

static int cmd_cd(int argc, char **argv)
{
    char path[SHELL_PATH_MAX];
    if (!fs_prepare(argc > 0 ? argv[0] : "/", path)) return 1;

    uint32_t dir;
    if (!fat32_find_dir(g_root_fs, path, &dir))
    {
        eprintf(ERR_DIR_NOT_FOUND, "Error: Directory '%s' not found!\n", path);
        return 1;
    }
    memcpy(g_cwd, path, strlen(path) + 1);
    return 0;
}

static int cmd_cat(int, char **argv)
{
    char path[SHELL_PATH_MAX];
    if (!fs_prepare(argv[0], path)) return 1;
    return editor_run(path);
}

static int cmd_mk(int, char **argv)
{
    char path[SHELL_PATH_MAX];
    if (!fs_prepare(argv[0], path)) return 1;

    fat32_result r = fat32_create(g_root_fs, path, false);
    if (r != FAT32_OK)
    {
        eprintf(error_area(r, ERR_DIR_NOT_FOUND), "Error: Cannot create '%s': %s\n", path, fat32_strerror(r));
        return 1;
    }
    return 0;
}

static int cmd_mkdir(int, char **argv)
{
    char path[SHELL_PATH_MAX];
    if (!fs_prepare(argv[0], path)) return 1;

    fat32_result r = fat32_create(g_root_fs, path, true);
    if (r != FAT32_OK)
    {
        eprintf(error_area(r, ERR_DIR_NOT_FOUND), "Error: Cannot create '%s': %s\n", path, fat32_strerror(r));
        return 1;
    }
    return 0;
}

static int cmd_rm(int, char **argv)
{
    char path[SHELL_PATH_MAX];
    if (!fs_prepare(argv[0], path)) return 1;

    fat32_result r = fat32_remove_file(g_root_fs, path);
    if (r != FAT32_OK)
    {
        eprintf(error_area(r, ERR_FILE_NOT_FOUND), "Error: Cannot remove '%s': %s\n", path, fat32_strerror(r));
        return 1;
    }
    return 0;
}

static int cmd_rmdir(int, char **argv)
{
    char path[SHELL_PATH_MAX];
    if (!fs_prepare(argv[0], path)) return 1;

    if (shell_path_is_inside(g_cwd, path))
    {
        eprintf(ERR_DIR_IN_USE, "Error: Cannot remove '%s': you are inside it! Use cd first.\n", path);
        return 1;
    }

    fat32_result r = fat32_remove_dir(g_root_fs, path);
    if (r != FAT32_OK)
    {
        eprintf(error_area(r, ERR_DIR_NOT_FOUND), "Error: Cannot remove '%s': %s\n", path, fat32_strerror(r));
        return 1;
    }
    return 0;
}

// Farben, die man beim Namen nennen kann (Werte im Format 0xRRGGBB)
struct NamedColor
{
    const char *name;
    uint32_t    value;
};

static const NamedColor color_names[] = {
    { "black",   0x000000 },
    { "white",   0xFFFFFF },
    { "gray",    0x808080 },
    { "red",     0xFF4040 },
    { "green",   0x40FF40 },
    { "blue",    0x4060FF },
    { "yellow",  0xFFFF40 },
    { "orange",  0xFFA500 },
    { "cyan",    0x40FFFF },
    { "magenta", 0xFF40FF },
};

static bool parse_color(const char *text, uint32_t *out)
{
    // 1. Ist es ein bekannter Name?
    for (size_t i = 0; i < sizeof(color_names) / sizeof(color_names[0]); i++)
    {
        if (strcmp(text, color_names[i].name) == 0)
        {
            *out = color_names[i].value;
            return true;
        }
    }

    const char *p = text;
    if (*p == '#') p++;
    uint32_t value = 0;
    int digits = 0;
    for (; *p != '\0'; p++)
    {
        int d;
        if      (*p >= '0' && *p <= '9') d = *p - '0';
        else if (*p >= 'a' && *p <= 'f') d = *p - 'a' + 10;
        else if (*p >= 'A' && *p <= 'F') d = *p - 'A' + 10;
        else return false;                       // kein Hex-Zeichen
        if (++digits > 6) return false;          // zu lang
        value = value * 16 + (uint32_t)d;
    }
    if (digits != 6) return false;
    *out = value;
    return true;
}

static int cmd_color(int, char **argv)
{
    uint32_t background, font;

    if (!parse_color(argv[0], &background) || !parse_color(argv[1], &font))
    {
        eprintf(ERR_INVALID_VALUE, "Error: Unknown color! Use a name or a hex value like #FF8800.\n");
        tprintf("Names:");
        for (size_t i = 0; i < sizeof(color_names) / sizeof(color_names[0]); i++)
            tprintf(" %s", color_names[i].name);
        tprintf("\n");
        return 1;
    }

    if (background == font)
    {
        eprintf(ERR_INVALID_VALUE, "Error: Background and font color are the same, text would be invisible!\n");
        return 1;
    }

    console_set_colors(font, background);
    return 0;
}

// ---------- Benutzerverwaltung ----------

static bool ask_permission(const char *prompt, int *out, bool allow_empty)
{
    char text[8];
    tprintf("%s", prompt);
    login_read_line(text, sizeof(text), false);

    if (text[0] == '\0')
    {
        *out = -1;
        return allow_empty;
    }

    int value = 0;
    for (const char *p = text; *p != '\0'; p++)
    {
        if (*p < '0' || *p > '9') return false;
        value = value * 10 + (*p - '0');
        if (value > 255) return false;
    }
    *out = value;
    return true;
}

static bool ask_password(const char *prompt, char *out, size_t max)
{
    char repeat[US_PASSWORD_MAX];

    tprintf("%s", prompt);
    login_read_line(out, max, true);
    if (out[0] == '\0')
    {
        eprintf(ERR_PASSWORD, "Error: Password must not be empty!\n");
        return false;
    }

    tprintf("Repeat password: ");
    login_read_line(repeat, sizeof(repeat), true);
    if (strcmp(out, repeat) != 0)
    {
        eprintf(ERR_PASSWORD, "Error: Passwords do not match!\n");
        return false;
    }
    return true;
}

static int cmd_chuser(int, char **)
{
    if (!print_login())
    {
        tprintf("Error: User switch not possible!\n");
        return 1;
    }
    return 0;
}

static int cmd_mkuser(int, char **argv)
{
    const char *name = argv[0];

    if (get_uuid(name) != 0)
    {
        eprintf(ERR_USER_EXISTS, "Error: User '%s' already exists!\n", name);
        return 1;
    }

    int permission;
    if (!ask_permission("Permission (0-255, 0 = highest): ", &permission, false))
    {
        eprintf(ERR_INVALID_VALUE, "Error: Permission must be a number from 0 to 255!\n");
        return 1;
    }

    char password[US_PASSWORD_MAX];
    if (!ask_password("Password: ", password, sizeof(password)))
    {
        tprintf("Error: User not created!\n");
        return 1;
    }

    if (!create_user(name, permission, password))
    {
        eprintf(ERR_BAD_USERNAME, "Error: Could not create '%s' (1-31 characters, no ';')!\n", name);
        return 1;
    }
    tprintf("User '%s' created (uuid %u).\n", name, (unsigned int)get_uuid(name));
    return 0;
}

static int cmd_rmuser(int, char **argv)
{
    const char *name = argv[0];

    int uuid = get_uuid(name);
    if (uuid == 0)
    {
        eprintf(ERR_USER_NOT_FOUND, "Error: User '%s' not found!\n", name);
        return 1;
    }
    if (uuid == get_current_user())
    {
        eprintf(ERR_REMOVE_SELF, "Error: You cannot remove yourself! Use chuser first.\n");
        return 1;
    }

    if (!delete_user(uuid))
    {
        eprintf(ERR_USER, "Error: Could not remove '%s'!\n", name);
        return 1;
    }
    tprintf("User '%s' removed.\n", name);
    return 0;
}

static int cmd_uduser(int, char **argv)
{
    int uuid = get_uuid(argv[0]);
    if (uuid == 0)
    {
        eprintf(ERR_USER_NOT_FOUND, "Error: User '%s' not found!\n", argv[0]);
        return 1;
    }

    tprintf("Editing '%s' (uuid %u, permission %u). Leave name or permission empty to keep it.\n", argv[0], (unsigned int)uuid, (unsigned int)get_user_permission(uuid));

    char name[US_NAME_MAX];
    tprintf("New name: ");
    login_read_line(name, sizeof(name), false);
    if (name[0] != '\0' && get_uuid(name) != 0 && get_uuid(name) != uuid)
    {
        eprintf(ERR_USER_EXISTS, "Error: User '%s' already exists!\n", name);
        return 1;
    }

    int permission;
    if (!ask_permission("New permission (0-255): ", &permission, true))
    {
        eprintf(ERR_INVALID_VALUE, "Error: Permission must be a number from 0 to 255!\n");
        return 1;
    }

    char password[US_PASSWORD_MAX];
    if (!ask_password("New password: ", password, sizeof(password)))
    {
        tprintf("Error: User not changed!\n");
        return 1;
    }

    if (!update_user(uuid, name, permission, password))
    {
        eprintf(ERR_BAD_USERNAME, "Error: Could not change '%s' (1-31 characters, no ';')!\n", argv[0]);
        return 1;
    }
    tprintf("User '%s' updated.\n", get_username(uuid));
    return 0;
}

static bool allowed(const char *path, bool write)
{
    fat32_dirent entry;
    if (!fat32_find(g_root_fs, path, &entry) || (entry.attr & ATTR_DIRECTORY)) return true;

    int me = get_current_user();
    bool ok = write ? rights_can_write(path, me) : rights_can_read(path, me);
    if (!ok) eprintf(write ? ERR_NO_WRITE_RIGHT : ERR_NO_READ_RIGHT, "Error: You have no %s permission for '%s'!\n", write ? "write" : "read", path);
    return ok;
}

// ---------- Rechte ----------

static bool parse_rights(const char *text, bool *read, bool *write)
{
    *read  = false;
    *write = false;
    if (strcmp(text, "-") == 0) return true;
    if (text[0] == '\0') return false;
    for (const char *p = text; *p != '\0'; p++)
    {
        if      (*p == 'r' && !*read)  *read  = true;
        else if (*p == 'w' && !*write) *write = true;
        else return false;
    }
    return true;
}

static bool file_exists(const char *path)
{
    fat32_dirent entry;
    if (!fat32_find(g_root_fs, path, &entry) || (entry.attr & ATTR_DIRECTORY))
    {
        eprintf(ERR_FILE_NOT_FOUND, "Error: File '%s' not found!\n", path);
        return false;
    }
    return true;
}

static int cmd_rights(int, char **argv)
{
    char path[SHELL_PATH_MAX];
    if (!fs_prepare(argv[0], path)) return 1;
    if (!file_exists(path)) return 1;

    rights_entry list[RIGHTS_MAX_ENTRIES];
    int count = rights_get(path, list, RIGHTS_MAX_ENTRIES);
    if (count < 0)
    {
        eprintf(ERR_RIGHTS, "Error: '%s' has no entry in %s!\n", path, RIGHTS_FILE);
        return 1;
    }

    tprintf("Rights of %s:\n", path);
    if (count == 0) tprintf("  nobody\n");
    for (int i = 0; i < count; i++)
    {
        const char *name = get_username(list[i].uuid);
        if (name[0] == '\0') name = "(deleted user)";
        tprintf("  %s (uuid %u): %c%c\n", name, (unsigned int)list[i].uuid,
                list[i].read ? 'r' : '-', list[i].write ? 'w' : '-');
    }
    return 0;
}

static int cmd_chrights(int, char **argv)
{
    char path[SHELL_PATH_MAX];
    if (!fs_prepare(argv[0], path)) return 1;
    if (!file_exists(path)) return 1;

    int me = get_current_user();
    if (me == US_NO_USER || !rights_can_write(path, me))
    {
        eprintf(ERR_NO_WRITE_RIGHT, "Error: You have no write permission for '%s'!\n", path);
        return 1;
    }

    int uuid = get_uuid(argv[1]);
    if (uuid == 0)
    {
        eprintf(ERR_USER_NOT_FOUND, "Error: User '%s' not found!\n", argv[1]);
        return 1;
    }
    if (uuid == RIGHTS_ROOT)
    {
        eprintf(ERR_ROOT_PROTECTED, "Error: The rights of root can't be changed!\n");
        return 1;
    }

    bool read, write;
    if (!parse_rights(argv[2], &read, &write))
    {
        eprintf(ERR_INVALID_VALUE, "Error: Rights must be r, w, rw or - (none)!\n");
        return 1;
    }

    if (!rights_set(path, uuid, read, write))
    {
        eprintf(ERR_RIGHTS, "Error: Cannot change the rights of '%s'!\n", path);
        return 1;
    }
    tprintf("%s now has '%c%c' on %s\n", argv[1], read ? 'r' : '-', write ? 'w' : '-', path);
    return 0;
}

// ---------- Argument-Beschreibungen ----------

static int cmd_read(int, char **argv)
{
    char path[SHELL_PATH_MAX];
    if (!fs_prepare(argv[0], path)) return 1;
    if (!allowed(path, false)) return 1;

    uint32_t len = 0;
    char *text = fat32_read_text(g_root_fs, path, &len);
    if (!text)
    {
        eprintf(ERR_FILE_READ, "Error: Cannot read '%s'!\n", path);
        return 1;
    }

    tprintf("%s", text);
    if (len == 0 || text[len - 1] != '\n') tprintf("\n");   // Prompt in neue Zeile
    fat32_free_text(text, len);
    return 0;
}

static int cmd_write(int argc, char **argv)
{
    char path[SHELL_PATH_MAX];
    if (!fs_prepare(argv[0], path)) return 1;
    if (!allowed(path, true)) return 1;

    char content[INPUT_MAX];
    size_t n = 0;
    for (int i = 1; i < argc; i++)
    {
        if (i > 1 && n < sizeof(content) - 1) content[n++] = ' ';
        for (const char *p = argv[i]; *p != '\0' && n < sizeof(content) - 1; p++)
        {
            if (p[0] == '\\' && p[1] == 'n')
            {
                content[n++] = '\n';
                p++;
            }
            else
            {
                content[n++] = *p;
            }
        }
    }
    content[n] = '\0';

    fat32_result r = fat32_write_text(g_root_fs, path, content);
    if (r != FAT32_OK)
    {
        eprintf(error_area(r, ERR_DIR_NOT_FOUND), "Error: Cannot write '%s': %s\n", path, fat32_strerror(r));
        return 1;
    }
    return 0;
}

static int cmd_fontsize(int argc, char **argv)
{
    if (argc == 0)
    {
        tprintf("Font size: %u (allowed: 1 to %u)\n",
                (unsigned int)console_get_scale(), (unsigned int)console_max_scale());
        return 0;
    }

    uint64_t size = 0;
    for (const char *p = argv[0]; *p != '\0'; p++)
    {
        if (*p < '0' || *p > '9' || size > 1000)
        {
            eprintf(ERR_INVALID_VALUE, "Error: '%s' is not a valid number!\n", argv[0]);
            return 1;
        }
        size = size * 10 + (uint64_t)(*p - '0');
    }

    if (!console_set_scale(size))
    {
        eprintf(ERR_INVALID_VALUE, "Error: Font size must be between 1 and %u!\n", (unsigned int)console_max_scale());
        return 1;
    }
    return 0;
}

static const CommandArg ls_args[] = {
    { .name = "path", .description = "Directory to list", .required = false },
};

static const CommandArg cd_args[] = {
    { .name = "path", .description = "Directory to change to", .required = false },
};

static const CommandArg file_args[] = {
    { .name = "file", .description = "File name, e.g. TEST.TXT", .required = true },
};

static const CommandArg dir_args[] = {
    { .name = "dir", .description = "Directory name, e.g. DOCS", .required = true },
};

static const CommandArg write_args[] = {
    { .name = "file", .description = "File name, e.g. TEST.TXT", .required = true },
    { .name = "text", .description = "Content, \\n = new line", .required = true },
};

static const CommandArg fontsize_args[] = {
    { .name = "size", .description = "Font size, e.g. 2 (default)", .required = false },
};

static const CommandArg color_args[] = {
    { .name = "background", .description = "e.g. black or #000000", .required = true },
    { .name = "font",       .description = "e.g. green or #40FF40", .required = true },
};

static const CommandArg user_args[] = {
    { .name = "name", .description = "User name, e.g. Arthur", .required = true },
};

static const CommandArg chrights_args[] = {
    { .name = "file",   .description = "File name, e.g. test.txt", .required = true },
    { .name = "user",   .description = "User name, e.g. Arthur", .required = true },
    { .name = "rights", .description = "r, w, rw or - (no rights)", .required = true },
};

// ---------- Die Tabelle ----------

const Command command_table[] = {
    { .name = "help",   .description = "Shows all commands",
      .required_level = 255, .args = nullptr, .arg_count = 0,
      .variadic = false, .handler = cmd_help },

    { .name = "clear",  .description = "Clears the screen",
      .required_level = 255, .args = nullptr, .arg_count = 0,
      .variadic = false, .handler = cmd_clear },

    { .name = "whoami", .description = "Shows the current user",
      .required_level = 255, .args = nullptr, .arg_count = 0,
      .variadic = false, .handler = cmd_whoami },

    { .name = "ls",     .description = "Lists a directory",
      .required_level = 255, .args = ls_args, .arg_count = 1,
      .variadic = false, .handler = cmd_ls },

    { .name = "cd",     .description = "Changes the current directory",
      .required_level = 255, .args = cd_args, .arg_count = 1,
      .variadic = false, .handler = cmd_cd },

    { .name = "cat",    .description = "Opens a file in the editor",
      .required_level = 255, .args = file_args, .arg_count = 1,
      .variadic = false, .handler = cmd_cat },

    { .name = "mk",     .description = "Creates an empty file",
      .required_level = 255, .args = file_args, .arg_count = 1,
      .variadic = false, .handler = cmd_mk },

    { .name = "mkdir",  .description = "Creates a directory",
      .required_level = 255, .args = dir_args, .arg_count = 1,
      .variadic = false, .handler = cmd_mkdir },

    { .name = "rm",     .description = "Deletes a file",
      .required_level = 0, .args = file_args, .arg_count = 1,
      .variadic = false, .handler = cmd_rm },

    { .name = "rmdir",  .description = "Deletes a directory and everything in it",
      .required_level = 0, .args = dir_args, .arg_count = 1,
      .variadic = false, .handler = cmd_rmdir },

    { .name = "read",   .description = "Prints the content of a file",
      .required_level = 255, .args = file_args, .arg_count = 1,
      .variadic = false, .handler = cmd_read },

    { .name = "write",  .description = "Writes text into a file (creates it if needed)",
      .required_level = 255, .args = write_args, .arg_count = 2,
      .variadic = true, .handler = cmd_write },

    { .name = "fontsize", .description = "Shows or changes the font size",
      .required_level = 255, .args = fontsize_args, .arg_count = 1,
      .variadic = false, .handler = cmd_fontsize },

    { .name = "color",  .description = "Changes background and font color",
      .required_level = 255, .args = color_args, .arg_count = 2,
      .variadic = false, .handler = cmd_color },

    { .name = "chuser", .description = "Logs in as another user",
      .required_level = 255, .args = nullptr, .arg_count = 0,
      .variadic = false, .handler = cmd_chuser },

    { .name = "mkuser", .description = "Creates a new user",
      .required_level = 0, .args = user_args, .arg_count = 1,
      .variadic = false, .handler = cmd_mkuser },

    { .name = "rmuser", .description = "Deletes a user",
      .required_level = 0, .args = user_args, .arg_count = 1,
      .variadic = false, .handler = cmd_rmuser },

    { .name = "uduser", .description = "Changes name, permission or password of a user",
      .required_level = 0, .args = user_args, .arg_count = 1,
      .variadic = false, .handler = cmd_uduser },

    { .name = "rights", .description = "Shows who can read or write a file",
      .required_level = 255, .args = file_args, .arg_count = 1,
      .variadic = false, .handler = cmd_rights },

    { .name = "chrights", .description = "Changes the rights of a file",
      .required_level = 255, .args = chrights_args, .arg_count = 3,
      .variadic = false, .handler = cmd_chrights },

    { .name = "shutdown", .description = "Turns off the computer",
      .required_level = 255, .args = nullptr, .arg_count = 0,
      .variadic = false, .handler = cmd_shutdown,
    },
};

const size_t command_count = sizeof(command_table) / sizeof(command_table[0]);