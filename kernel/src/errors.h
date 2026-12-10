#pragma once
#include <stdint.h>
#include "fs/fat32.h"
#include "kprintf.h"

enum ErrorArea
{
    // Eingabe und Befehle
    ERR_UNKNOWN_COMMAND,
    ERR_WRONG_ARGUMENTS,
    ERR_INVALID_VALUE,

    // Rechte
    ERR_PERMISSION_DENIED,
    ERR_NO_READ_RIGHT,
    ERR_NO_WRITE_RIGHT,
    ERR_ROOT_PROTECTED,
    ERR_RIGHTS,

    // Benutzer und Anmeldung
    ERR_LOGIN_FAILED,
    ERR_PASSWORD,
    ERR_USER_NOT_FOUND,
    ERR_USER_EXISTS,
    ERR_BAD_USERNAME,
    ERR_REMOVE_SELF,
    ERR_USER,
    ERR_NO_USER_FILE,

    // Festplatte
    ERR_NO_DRIVE,
    ERR_DISK,
    ERR_DISK_FULL,

    // Dateien und Ordner
    ERR_FILE_NOT_FOUND,
    ERR_DIR_NOT_FOUND,
    ERR_FILE_EXISTS,
    ERR_BAD_NAME,
    ERR_PATH_TOO_LONG,
    ERR_IS_DIRECTORY,
    ERR_NOT_DIRECTORY,
    ERR_DIR_IN_USE,
    ERR_FILE_TOO_LARGE,
    ERR_FILE_READ,
    ERR_FILE_WRITE,

    // System
    ERR_OUT_OF_MEMORY,
    ERR_SHUTDOWN,
    ERR_GENERAL,

    ERR_AREA_COUNT
};

struct ErrorMessageList
{
    const char *const *messages;
    uint32_t count;
};

extern const ErrorMessageList error_messages[ERR_AREA_COUNT];

// Gibt einen zufaelligen Marvin-Spruch aus 'area' aus
void error_print_message(ErrorArea area);

// eprintf(bereich, "text", ...): erst der Marvin-Spruch, darunter die eigentliche Meldung (wie tprintf)
#define eprintf(area, ...) do { error_print_message(area); tprintf(__VA_ARGS__); } while (0)

// Passenden Bereich zu einem FAT32-Fehler finden. 'not_found' wird fuer FAT32_NOT_FOUND und Unbekanntes genommen.
ErrorArea error_area(fat32_result result, ErrorArea not_found);
