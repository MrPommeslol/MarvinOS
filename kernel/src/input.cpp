#include "input.h"
#include "keyboard.h"

static char buffer[INPUT_MAX];
static size_t len = 0;
static uint32_t version = 0;
static bool finished = false;

void input_init(void)
{
    keyboard_init();
    len = 0;
    buffer[0] = '\0';
    version = 0;
    finished = false;
}

InputLine input_get(void)
{
    if (finished)
    {
        len = 0;
        buffer[0] = '\0';
        finished = false;
        version++;
    }

    char c;
    while (!finished && (c = keyboard_poll()) != 0)
    {
        if (c == '\n')
        {
            buffer[len++] = '\n';
            finished = true;
        }
        else if (c == '\b')
        {
            if (len == 0) continue;
            len --;
        }
        else if (c == '\t') // Tabs werden ignoriert
        {
            continue;
        }
        else if ((unsigned char)c < 32) //Sonderzeichen (ESC und F1) ignorieren und nicht ins Terminal schreiben
        {
            continue;
        }
        else
        {
            if (len >= INPUT_MAX - 2) continue; // Platz für \n und \0 lassen
            buffer[len++] = c;
        }

        buffer[len] = '\0';
        version++;
    }

    return InputLine{ buffer, len, version };
}

bool input_is_finished(const InputLine& line)
{
    return line.len > 0 && line.text[line.len - 1] == '\n';
}