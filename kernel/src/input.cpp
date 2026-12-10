#include "input.h"
#include "keyboard.h"
#include "console.h"

static char buffer[INPUT_MAX];
static size_t len = 0;
static uint32_t version = 0;
static bool finished = false;

// ---------- Verlauf ----------
static char   history[HISTORY_MAX][INPUT_MAX];
static size_t history_count = 0;
static int    history_pos   = -1;
static char   draft[INPUT_MAX];
static size_t draft_len = 0;

static void set_buffer(const char *text, size_t n)
{
    for (size_t i = 0; i < n; i++) buffer[i] = text[i];
    len = n;
    buffer[len] = '\0';
}

static void history_add(const char *text, size_t n)
{
    if (n == 0) return;

    if (history_count > 0)
    {
        size_t i = 0;
        while (i < n && history[0][i] == text[i]) i++;
        if (i == n && history[0][n] == '\0') return;
    }

    if (history_count < HISTORY_MAX) history_count++;
    for (size_t e = history_count - 1; e > 0; e--)
    {
        for (size_t i = 0; i < INPUT_MAX; i++) history[e][i] = history[e - 1][i];
    }

    for (size_t i = 0; i < n; i++) history[0][i] = text[i];
    history[0][n] = '\0';
}

static bool history_older(void)
{
    if (history_pos + 1 >= (int)history_count) return false;

    if (history_pos == -1)
    {
        for (size_t i = 0; i < len; i++) draft[i] = buffer[i];
        draft_len = len;
    }
    history_pos++;

    size_t n = 0;
    while (history[history_pos][n] != '\0') n++;
    set_buffer(history[history_pos], n);
    return true;
}

static bool history_newer(void)
{
    if (history_pos == -1) return false;
    history_pos--;

    if (history_pos == -1)
    {
        set_buffer(draft, draft_len);
        return true;
    }

    size_t n = 0;
    while (history[history_pos][n] != '\0') n++;
    set_buffer(history[history_pos], n);
    return true;
}

// ---------- Eingabe ----------

void input_init(void)
{
    keyboard_init();
    len = 0;
    buffer[0] = '\0';
    version = 0;
    finished = false;
    history_count = 0;
    history_pos = -1;
}

InputLine input_get(bool use_history)
{
    if (finished)
    {
        len = 0;
        buffer[0] = '\0';
        finished = false;
        history_pos = -1;
        version++;
    }

    char c;
    while (!finished && (c = keyboard_poll()) != 0)
    {
        if (c == '\n')
        {
            if (use_history) history_add(buffer, len);
            history_pos = -1;
            buffer[len++] = '\n';
            finished = true;
        }
        else if (c == '\b')
        {
            if (len == 0) continue;
            len --;
        }
        else if (c == KEY_UP)
        {
            if (!use_history || !history_older()) continue;
        }
        else if (c == KEY_DOWN)
        {
            if (!use_history || !history_newer()) continue;
        }
        else if (c == KEY_LEFT)
        {
            console_scroll_up();
            continue;
        }
        else if (c == KEY_RIGHT)
        {
            console_scroll_down();
            continue;
        }
        else if (c == '\t')
        {
            continue;
        }
        else if ((unsigned char)c < 32)
        {
            continue;
        }
        else
        {
            if (len >= INPUT_MAX - 2) continue;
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