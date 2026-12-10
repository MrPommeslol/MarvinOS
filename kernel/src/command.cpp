#include "command.h"
#include "string.h"
#include "usersystem/us.h"
#include "kprintf.h"
#include "errors.h"
#include "input.h"

static bool is_space(char c) { return c == ' ' || c == '\n'; }

static bool has_permission(const Command *cmd)
{
    return get_permission() <= cmd->required_level;
}

// Zerlegt die Zeile an Leerzeichen. Arbeitet direkt im Puffer:
// Leerzeichen werden zu '\0', argv zeigt auf die Wortanfänge.
static int tokenize(char *line, char **argv, int max_args)
{
    int argc = 0;
    char *p = line;
    while (*p != '\0')
    {
        while (is_space(*p)) { *p = '\0'; p++; }   // Leerzeichen überspringen
        if (*p == '\0') break;                     // Zeilenende
        if (argc >= max_args) break;               // zu viele Wörter
        argv[argc++] = p;                          // Wortanfang merken
        while (!is_space(*p) && *p != '\0') p++;   // bis Wortende laufen
    }
    return argc;
}

static const Command *find_command(const char *name)
{
    for (size_t i = 0; i < command_count; i++)
        if (strcmp(command_table[i].name, name) == 0)
            return &command_table[i];
    return nullptr;
}

// Gibt z.B. "echo <text>..." aus
static void print_usage(const Command *cmd)
{
    tprintf("  - %s", cmd->name);
    for (size_t i = 0; i < cmd->arg_count; i++)
    {
        const CommandArg *a = &cmd->args[i];
        if (a->required) tprintf(" <%s>", a->name);
        else             tprintf(" [%s]", a->name);
    }
    if (cmd->variadic) tprintf("...");
}

static bool check_arg_count(const Command *cmd, int given)
{
    size_t min = 0;
    for (size_t i = 0; i < cmd->arg_count; i++)
        if (cmd->args[i].required) min++;

    if ((size_t)given < min) return false;
    if (cmd->variadic)       return true;
    return (size_t)given <= cmd->arg_count;
}

void command_execute(const char *line)
{
    char copy[INPUT_MAX];
    size_t i = 0;
    for (; line[i] != '\0' && i < sizeof(copy) - 1; i++) copy[i] = line[i];
    copy[i] = '\0';

    char *argv[MAX_ARGS];
    int argc = tokenize(copy, argv, MAX_ARGS);
    if (argc == 0) return;

    const Command *cmd = find_command(argv[0]);
    if (cmd == nullptr)
    {
        eprintf(ERR_UNKNOWN_COMMAND, "Error: Unknown command! Use help for command information\n");
        return;
    }

    if (!has_permission(cmd))
    {
        eprintf(ERR_PERMISSION_DENIED, "Error: Permission denied! '%s' requires level %u or lower (yours: %u)\n", cmd->name, (unsigned int)cmd->required_level, (unsigned int)get_permission());
        return;
    }

    if (!check_arg_count(cmd, argc - 1))
    {
        eprintf(ERR_WRONG_ARGUMENTS, "Error: Wrong arguments! Usage: ");
        print_usage(cmd);
        tprintf("\n");
        return;
    }

    cmd->handler(argc - 1, argv + 1);
}

void command_print_help(void)
{
    tprintf("[ ---------- Available commands ---------- ]\n");
    for (size_t i = 0; i < command_count; i++)
    {
        const Command *cmd = &command_table[i];
        print_usage(cmd);
        tprintf("  -  %s", cmd->description);
        if (!has_permission(cmd))
            tprintf("  (no permission)");
        tprintf("\n");

        for (size_t j = 0; j < cmd->arg_count; j++)
        {
            const CommandArg *a = &cmd->args[j];
            tprintf("    -> %s: %s%s\n", a->name, a->description,
                    a->required ? "" : " (optional)");
        }
    }
}