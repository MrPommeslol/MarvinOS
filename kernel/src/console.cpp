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

#define SB_LINES 300
#define SB_COLS  256

static char     sb[SB_LINES][SB_COLS];
static uint64_t top_line    = 0;
static uint64_t view_offset = 0;

static char *sb_row(uint64_t line) { return sb[line % SB_LINES]; }

static void sb_clear_row(uint64_t line)
{
    char *r = sb_row(line);
    for (uint64_t i = 0; i < SB_COLS; i++) r[i] = ' ';
}

// ---------- Hilfsfunktionen ----------

static void draw_cell(char c, uint64_t col, uint64_t row)
{
    fb_draw_char(c, margin + col * char_px, margin + row * line_px, fg_color, bg_color, scale);
}

static void put_cell(char c, uint64_t col, uint64_t row)
{
    draw_cell(c, col, row);
    if (col < SB_COLS) sb_row(top_line + row)[col] = c;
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
        top_line++;
    }
    sb_clear_row(top_line + cursor_row);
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

    put_cell(' ', cursor_col, cursor_row);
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
    cursor_row  = 0;
    cursor_col  = 0;
    top_line    = 0;
    view_offset = 0;
    for (uint64_t i = 0; i < SB_LINES; i++) sb_clear_row(i);
    cursor_show();
}

static void redraw_view(void)
{
    fb_clear(bg_color);
    uint64_t first = top_line - view_offset;
    uint64_t width = cols < SB_COLS ? cols : SB_COLS;
    for (uint64_t r = 0; r < rows; r++)
    {
        const char *line = sb_row(first + r);
        for (uint64_t c = 0; c < width; c++)
        {
            if (line[c] != ' ') draw_cell(line[c], c, r);
        }
    }
    if (view_offset == 0) cursor_show();
}

static uint64_t max_offset(void)
{
    uint64_t limit = SB_LINES - rows;
    return top_line < limit ? top_line : limit;
}

void console_scroll_up(void)
{
    if (view_offset >= max_offset()) return;
    view_offset++;
    redraw_view();
}

void console_scroll_down(void)
{
    if (view_offset == 0) return;
    view_offset--;
    redraw_view();
}

void console_putc(char c)
{
    if (view_offset != 0)
    {
        view_offset = 0;
        redraw_view();
    }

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
        put_cell(c, cursor_col, cursor_row);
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
static char     *saved_sb  = nullptr;
static uint64_t  saved_top = 0;

bool console_save(void)
{
    if (!saved_screen)
    {
        saved_screen = (uint32_t *)mem_management::malloc(fb_buffer_size());
        if (!saved_screen) return false;
    }
    if (!saved_sb)
    {
        saved_sb = (char *)mem_management::malloc(sizeof(sb));
        if (!saved_sb) return false;
    }
    if (view_offset != 0)
    {
        view_offset = 0;
        redraw_view();
    }
    const char *src = &sb[0][0];
    for (uint64_t i = 0; i < sizeof(sb); i++) saved_sb[i] = src[i];
    saved_top = top_line;
    cursor_hide();
    fb_save(saved_screen);
    cursor_show();
    saved_col = cursor_col;
    saved_row = cursor_row;
    return true;
}

void console_restore(void)
{
    if (!saved_screen || !saved_sb)
    {
        console_clear();
        return;
    }
    fb_restore(saved_screen);
    char *dst = &sb[0][0];
    for (uint64_t i = 0; i < sizeof(sb); i++) dst[i] = saved_sb[i];
    top_line    = saved_top;
    view_offset = 0;
    cursor_col  = saved_col;
    cursor_row  = saved_row;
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