#include "../command.h"
#include "../user.h"
#include "../kprintf.h"
#include "../console.h"
#include "../io.h"
#include "../fs/fat32.h"
#include "../shell/shell.h"
#include "../editor/editor.h"
#include "../string.h"
#include "../memory.hpp"

// ---------- Handler ----------

static int cmd_help(int, char **)
{
    command_print_help();
    return 0;
}

static int cmd_echo(int argc, char **argv)
{
    for (int i = 0; i < argc; i++)
    {
        if (i > 0) tprintf(" ");
        tprintf("%s", argv[i]);
    }
    tprintf("\n");
    return 0;
}

static int cmd_clear(int, char **)
{
    console_clear();
    return 0;
}

static int cmd_whoami(int, char **)
{
    tprintf("%s (level %u)\n", current_user->name, (unsigned int)current_user->level);
    return 0;
}

static int cmd_shutdown(int, char **)
{
    tprintf("Shutting down...\n");

    outw(0x604, 0x2000);

    tprintf("Error: Shutdown failed! (only supported in QEMU q35)\n");
    return 1;
}

// ---------- Dateisystem: Hilfsfunktionen ----------

// Prüft, ob ein Laufwerk gemountet ist, und macht aus der Eingabe einen absoluten Pfad
static bool fs_prepare(const char *input, char *path)
{
    if (!g_root_fs)
    {
        tprintf("Error: No FAT32 drive mounted!\n");
        return false;
    }
    if (!shell_resolve(input, path, SHELL_PATH_MAX))
    {
        tprintf("Error: Path too long!\n");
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
        tprintf("Error: Directory '%s' not found!\n", path);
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
        tprintf("Error: Directory '%s' not found!\n", path);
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
        tprintf("Error: Cannot create '%s': %s\n", path, fat32_strerror(r));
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
        tprintf("Error: Cannot create '%s': %s\n", path, fat32_strerror(r));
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
        tprintf("Error: Cannot remove '%s': %s\n", path, fat32_strerror(r));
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
        tprintf("Error: Cannot remove '%s': you are inside it! Use cd first.\n", path);
        return 1;
    }

    fat32_result r = fat32_remove_dir(g_root_fs, path);
    if (r != FAT32_OK)
    {
        tprintf("Error: Cannot remove '%s': %s\n", path, fat32_strerror(r));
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
        tprintf("Error: Unknown color! Use a name or a hex value like #FF8800.\n");
        tprintf("Names:");
        for (size_t i = 0; i < sizeof(color_names) / sizeof(color_names[0]); i++)
            tprintf(" %s", color_names[i].name);
        tprintf("\n");
        return 1;
    }

    if (background == font)
    {
        tprintf("Error: Background and font color are the same, text would be invisible!\n");
        return 1;
    }

    console_set_colors(font, background);
    return 0;
}

// ---------- Argument-Beschreibungen ----------

static int cmd_read(int, char **argv)
{
    char path[SHELL_PATH_MAX];
    if (!fs_prepare(argv[0], path)) return 1;

    uint32_t len = 0;
    char *text = fat32_read_text(g_root_fs, path, &len);
    if (!text)
    {
        tprintf("Error: Cannot read '%s'!\n", path);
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
        tprintf("Error: Cannot write '%s': %s\n", path, fat32_strerror(r));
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
            tprintf("Error: '%s' is not a valid number!\n", argv[0]);
            return 1;
        }
        size = size * 10 + (uint64_t)(*p - '0');
    }

    if (!console_set_scale(size))
    {
        tprintf("Error: Font size must be between 1 and %u!\n", (unsigned int)console_max_scale());
        return 1;
    }
    return 0;
}

static const CommandArg echo_args[] = {
    { .name = "text", .description = "Text to print", .required = true },
};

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

// ---------- Die Tabelle ----------

const Command command_table[] = {
    { .name = "help",   .description = "Shows all commands",
      .required_level = PERM_GUEST, .args = nullptr, .arg_count = 0,
      .variadic = false, .handler = cmd_help },

    { .name = "echo",   .description = "Prints text to the terminal",
      .required_level = PERM_GUEST, .args = echo_args, .arg_count = 1,
      .variadic = true, .handler = cmd_echo },

    { .name = "clear",  .description = "Clears the screen",
      .required_level = PERM_USER, .args = nullptr, .arg_count = 0,
      .variadic = false, .handler = cmd_clear },

    { .name = "whoami", .description = "Shows the current user",
      .required_level = PERM_GUEST, .args = nullptr, .arg_count = 0,
      .variadic = false, .handler = cmd_whoami },

    { .name = "ls",     .description = "Lists a directory",
      .required_level = PERM_GUEST, .args = ls_args, .arg_count = 1,
      .variadic = false, .handler = cmd_ls },

    { .name = "cd",     .description = "Changes the current directory",
      .required_level = PERM_GUEST, .args = cd_args, .arg_count = 1,
      .variadic = false, .handler = cmd_cd },

    { .name = "cat",    .description = "Opens a file in the editor",
      .required_level = PERM_GUEST, .args = file_args, .arg_count = 1,
      .variadic = false, .handler = cmd_cat },

    { .name = "mk",     .description = "Creates an empty file",
      .required_level = PERM_USER, .args = file_args, .arg_count = 1,
      .variadic = false, .handler = cmd_mk },

    { .name = "mkdir",  .description = "Creates a directory",
      .required_level = PERM_USER, .args = dir_args, .arg_count = 1,
      .variadic = false, .handler = cmd_mkdir },

    { .name = "rm",     .description = "Deletes a file",
      .required_level = PERM_USER, .args = file_args, .arg_count = 1,
      .variadic = false, .handler = cmd_rm },

    { .name = "rmdir",  .description = "Deletes a directory and everything in it",
      .required_level = PERM_USER, .args = dir_args, .arg_count = 1,
      .variadic = false, .handler = cmd_rmdir },

    { .name = "read",   .description = "Prints the content of a file",
      .required_level = PERM_GUEST, .args = file_args, .arg_count = 1,
      .variadic = false, .handler = cmd_read },

    { .name = "write",  .description = "Writes text into a file (creates it if needed)",
      .required_level = PERM_USER, .args = write_args, .arg_count = 2,
      .variadic = true, .handler = cmd_write },

    { .name = "fontsize", .description = "Shows or changes the font size",
      .required_level = PERM_GUEST, .args = fontsize_args, .arg_count = 1,
      .variadic = false, .handler = cmd_fontsize },

    { .name = "color",  .description = "Changes background and font color",
      .required_level = PERM_GUEST, .args = color_args, .arg_count = 2,
      .variadic = false, .handler = cmd_color },

    { .name = "shutdown", .description = "Turns off the computer",
      .required_level = PERM_ROOT, .args = nullptr, .arg_count = 0,
      .variadic = false, .handler = cmd_shutdown,
    },
};

const size_t command_count = sizeof(command_table) / sizeof(command_table[0]);