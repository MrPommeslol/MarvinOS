#pragma once
#include <stdint.h>
#include <input.h>

#include "input.h"

void console_init(uint32_t fg, uint32_t bg, uint64_t scale, uint64_t margin);
void console_clear(void);
void console_putc(char c);
void console_puts(const char *s);

bool console_save(void);
void console_restore(void);

bool console_set_scale(uint64_t scale);
uint64_t console_get_scale(void);
uint64_t console_max_scale(void);

void console_set_colors(uint32_t fg, uint32_t bg);

void console_scroll_up(void);
void console_scroll_down(void);

void tupdate(const InputLine& line);