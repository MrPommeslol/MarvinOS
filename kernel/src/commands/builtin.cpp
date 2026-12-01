#include "../command.h"
#include "../user.h"
#include "../kprintf.h"
#include "../console.h"
#include "../io.h"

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
    // ACPI S5 (Soft Off) auf QEMU q35:
    // PM1a_CNT liegt an Port 0x604, SLP_TYP = 0, SLP_EN = Bit 13
    outw(0x604, 0x2000);

    // Wenn es hier ankommnt, hat es nicht funktioniert
    // (z.B. echte Hardware oder andere Maschine)
    tprintf("Error: Shutdown failed! (only supported in QEMU q35)\n");
    return 1;
}

// ---------- Argument-Beschreibungen ----------

static const CommandArg echo_args[] = {
    { .name = "text", .description = "Text to print", .required = true },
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

    { .name = "shutdown", .description = "Turns off the computer",
      .required_level = PERM_ROOT, .args = nullptr, .arg_count = 0,
      .variadic = false, .handler = cmd_shutdown,
    },
};

const size_t command_count = sizeof(command_table) / sizeof(command_table[0]);