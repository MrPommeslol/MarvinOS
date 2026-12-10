#include <stddef.h>
#include "login.h"
#include "us.h"
#include "../input.h"
#include "../console.h"
#include "../kprintf.h"
#include "../errors.h"
#include "../fs/fat32.h"

void login_read_line(char *out, size_t max, bool hidden)
{
    static char mask[INPUT_MAX];

    while (true)
    {
        InputLine line = input_get();
        bool finished = input_is_finished(line);

        if (hidden)
        {
            size_t chars = finished ? line.len - 1 : line.len;
            for (size_t i = 0; i < chars; i++) mask[i] = '*';
            if (finished) mask[chars] = '\n';
            mask[line.len] = '\0';
            tupdate(InputLine{ mask, line.len, line.version });
        }
        else
        {
            tupdate(line);
        }

        if (finished)
        {
            size_t n = line.len - 1;
            if (n >= max) n = max - 1;
            for (size_t i = 0; i < n; i++) out[i] = line.text[i];
            out[n] = '\0';
            return;
        }
    }
}

static bool user_file_available(void)
{
    fat32_dirent entry;
    return g_root_fs != nullptr && fat32_find(g_root_fs, US_FILE, &entry);
}

bool print_login(void)
{
    if (!user_file_available())
    {
        eprintf(ERR_NO_USER_FILE, "Warning: %s not found, login skipped!\n", US_FILE);
        return false;
    }

    char name[US_NAME_MAX];
    char password[US_PASSWORD_MAX];

    while (true)
    {
        tprintf("Username: ");
        login_read_line(name, sizeof(name), false);

        tprintf("Password: ");
        login_read_line(password, sizeof(password), true);

        if (login(name, password))
        {
            tprintf("Welcome, %s!\n\n", get_username(get_current_user()));
            return true;
        }

        eprintf(ERR_LOGIN_FAILED, "Wrong username or password, please try again.\n\n");
    }
}