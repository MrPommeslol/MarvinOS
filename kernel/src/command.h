#pragma once
#include <stddef.h>
#include <stdint.h>

#define MAX_ARGS 16 //Geratener Wert sollte aber reichen

struct CommandArg
{
    const char *name;
    const char *description;
    bool required;
};

typedef int (*CommandHandler)(int argc, char **argv);

struct Command
{
    const char       *name;            // was man tippt
    const char       *description;     // für help
    int               required_level;  // Rechte Stufe (255 Jeder kann ausführen/0 Nur Root)
    const CommandArg *args;            // Liste der Argumente (oder nullptr)
    size_t            arg_count;       // wie viele Einträge in args
    bool              variadic;        // darf das letzte Argument beliebig oft kommen?
    CommandHandler    handler;         // Funktion, die den Befehl ausführt
};

extern const Command command_table[];
extern const size_t  command_count;

void command_execute(const char *line);
void command_print_help(void);