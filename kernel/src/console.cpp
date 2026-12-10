#include <stdint.h>
#include <stddef.h>
#include "console.h"
#include "fb.h"
#include "input.h"
#include "memory_management/memory_management.h"

#define FONT_SIZE 8

static uint64_t scale    = 1;
static uint64_t char_px  = 8;   // Größe einer Zelle in Pixeln (FONT_SIZE * scale)
static uint64_t line_spacing = 4; // Abstand zwischen zwei Zeilen

static uint64_t line_px = 0; // Höhe einer Zeile (char_px + line_spacing)

static uint64_t margin   = 0;   // Rand in Pixeln
static uint64_t cols     = 0;   // Zeichen pro Zeile
static uint64_t rows     = 0;   // Zeilen auf dem Bildschirm

static uint64_t cursor_col = 0;
static uint64_t cursor_row = 0;

static uint32_t fg_color = 0xFFFFFF;
static uint32_t bg_color = 0x000000;

// ---------- Hilfsfunktionen ----------

static void draw_cell(char c, uint64_t col, uint64_t row)
{
    fb_draw_char(c, margin + col * char_px, margin + row * line_px, fg_color, bg_color, scale);
}

static void draw_cursor(uint32_t color)
{
    uint64_t thickness = 2 * scale;
    uint64_t x = margin + cursor_col * char_px;
    uint64_t y = margin + cursor_row * line_px + char_px - thickness;
    fb_fill_rect(x, y, char_px, thickness, color);
}

static void cursor_show(void) { draw_cursor(fg_color); }
static void cursor_hide(void) { draw_cursor(bg_color); }

static void new_line(void)
{
    cursor_col = 0;
    cursor_row++;

    if (cursor_row >= rows)
    {
        fb_scroll_up(line_px, bg_color);
        fb_fill_rect(0, 0, fb_width(), margin, bg_color);                                // oberer Rand
        fb_fill_rect(0, margin + (rows - 1) * line_px, fb_width(), line_px, bg_color);   // letzte Zeile
        cursor_row = rows - 1;
    }
}

static void backspace(void)
{
    if (cursor_col > 0)
    {
        cursor_col--;
    }
    else if (cursor_row > 0)
    {
        cursor_row--;
        cursor_col = cols - 1;
    }
    else
    {
        return;
    }

    draw_cell(' ', cursor_col, cursor_row);
}

// ---------- Öffentliche Funktionen ----------

static void update_layout(void)
{
    char_px      = FONT_SIZE * scale;
    line_spacing = 2 * scale;
    line_px      = char_px + line_spacing;
    cols = (fb_width()  - 2 * margin) / char_px;
    rows = (fb_height() - 2 * margin) / line_px;
}

void console_init(uint32_t fg, uint32_t bg, uint64_t s, uint64_t m)
{
    fg_color = fg;
    bg_color = bg;
    scale    = s;
    margin   = m;

    if (2 * margin >= fb_width() || 2 * margin >= fb_height())
    {
        margin = 0;
    }

    update_layout();
    console_clear();
}

#define CONSOLE_MIN_COLS 20
#define CONSOLE_MIN_ROWS 5

uint64_t console_max_scale(void)
{
    uint64_t s = 1;
    while ((fb_width()  - 2 * margin) / (FONT_SIZE * (s + 1)) >= CONSOLE_MIN_COLS &&
           (fb_height() - 2 * margin) / (FONT_SIZE * (s + 1) + 2 * (s + 1)) >= CONSOLE_MIN_ROWS)
    {
        s++;
    }
    return s;
}

uint64_t console_get_scale(void)
{
    return scale;
}

bool console_set_scale(uint64_t s)
{
    if (s < 1 || s > console_max_scale()) return false;
    scale = s;
    update_layout();
    console_clear();
    return true;
}

void console_clear(void)
{
    fb_clear(bg_color);
    cursor_row = 0;
    cursor_col = 0;
    cursor_show();
}

void console_putc(char c)
{
    cursor_hide();

    if (c == '\n')
    {
        new_line();
    }
    else if (c == '\b')
    {
        backspace();
    }
    else
    {
        draw_cell(c, cursor_col, cursor_row);
        cursor_col++;
        if (cursor_col >= cols)
        {
            new_line();
        }
    }

    cursor_show();
}

void console_puts(const char *s)
{
    while (*s != '\0')
    {
        console_putc(*s);
        s++;
    }
}


// ---------- Bildschirm sichern und wiederherstellen ----------

static uint32_t *saved_screen = nullptr;
static uint64_t  saved_col = 0;
static uint64_t  saved_row = 0;

bool console_save(void)
{
    if (!saved_screen)
    {
        saved_screen = (uint32_t *)mem_management::malloc(fb_buffer_size());
        if (!saved_screen) return false;
    }
    cursor_hide();
    fb_save(saved_screen);
    cursor_show();
    saved_col = cursor_col;
    saved_row = cursor_row;
    return true;
}

void console_restore(void)
{
    if (!saved_screen)
    {
        console_clear();
        return;
    }
    fb_restore(saved_screen);
    cursor_col = saved_col;
    cursor_row = saved_row;
    cursor_show();
}

void console_set_colors(uint32_t fg, uint32_t bg)
{
    fg_color = fg;
    bg_color = bg;
    console_clear();
}

static char shown[INPUT_MAX];
static size_t shown_len = 0;
static uint32_t shown_version = 0;

void tupdate(const InputLine& line)
{
    if (line.version == shown_version) return;
    shown_version = line.version;

    // Gemeinsamen Anfang suchen
    size_t same = 0;
    while (same < shown_len && same < line.len && shown[same] == line.text[same]) same++;

    // Rest löschen und oder neuschreiben
    for (size_t i = shown_len; i > same; i--) console_putc('\b');
    for (size_t i = same; i < line.len; i++)  console_putc(line.text[i]);

    if (input_is_finished(line))
    {
        shown_len = 0;
    }
    else
    {
        for (size_t i = 0; i < line.len; i++) shown[i] = line.text[i];
        shown_len = line.len;
    }
}