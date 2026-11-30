#include <stdint.h>

#include "keyboard.h"
#include "io.h"

#define KBD_DATA   0x60
#define KBD_STATUS 0x64
#define SC_LSHIFT  0x2A
#define SC_RSHIFT  0x36

static int shift_pressed = 0; // 1 = Shift wird gerade gehalten
static int extended      = 0; // 1 = vorheriges Byte war 0xE0

// Ohne Shift
static const char keymap_normal[128] = {
    ' ', ' ', '1', '2', '3', '4', '5',
    '6', '7', '8', '9', '0', ' ', ' ',
    '\b',                       // Rücktaste
    '\t',                       // Tab
    'q', 'w', 'e', 'r', 't',
    'z', 'u', 'i', 'o', 'p', ' ',
    '+',
    '\n',                       // Enter
    ' ',
    'a', 's', 'd', 'f', 'g',
    'h', 'j', 'k', 'l',
    ' ', ' ',
    '^',
    ' ',
    '#',
    'y', 'x', 'c', 'v', 'b',
    'n', 'm',
    ',', '.', '-',
    ' ', ' ', ' ',
    ' ',
    ' ', ' ', ' ', ' ', ' ', ' ',
    ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ',
    ' ', ' ', ' ', ' ', ' ', '<',
};

// Mit Shift
static const char keymap_shift[128] = {
    ' ', ' ', '!', '"', ' ', '$', '%',
    '&', '/', '(', ')', '=',
    '?',
    '`',
    '\b',
    '\t',
    'Q', 'W', 'E', 'R', 'T',
    'Z', 'U', 'I', 'O', 'P', ' ',
    '*',
    '\n',
    ' ',
    'A', 'S', 'D', 'F', 'G',
    'H', 'J', 'K', 'L',
    ' ', ' ', ' ', ' ',
    '\'',
    'Y', 'X', 'C', 'V', 'B',
    'N', 'M',
    [0x33] = ';', [0x34] = ':', [0x35] = '_',
    ' ', ' ', ' ',
    ' ',
    ' ', ' ', ' ', ' ', ' ', ' ',
    ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ',
    ' ', ' ', ' ', ' ', ' ', '>',
};

void keyboard_init(void)
{
    // Alte Bytes wegwerfen, die noch im Controller liegen
    while (inb(KBD_STATUS) & 0x01)
    {
        inb(KBD_DATA);
    }
    shift_pressed = 0;
    extended      = 0;
}

uint8_t keyboard_read_scancode(void)
{
    // Warten, bis der Controller ein Byte hat (Status-Bit 0)
    while ((inb(KBD_STATUS) & 0x01) == 0)
    {
    }
    return inb(KBD_DATA);
}

char keyboard_getchar(void)
{
    while (1)
    {
        uint8_t scancode = keyboard_read_scancode();

        // Sondertasten (Pfeile, Entf, rechte Strg ...) beginnen mit 0xE0
        if (scancode == 0xE0)
        {
            extended = 1;
            continue;
        }
        if (extended)
        {
            extended = 0;
            continue;   // Sondertasten ertmal ignorieren
        }

        int released = scancode & 0x80;   // Bit 7 = losgelassen?
        uint8_t key = scancode & 0x7F;   // reine Tastennummer

        // Shift merken
        if (key == SC_LSHIFT || key == SC_RSHIFT)
        {
            shift_pressed = !released;
            continue;
        }

        // Loslassen interessiert uns bei normalen Tasten nicht
        if (released)
        {
            continue;
        }

        char c = shift_pressed ? keymap_shift[key] : keymap_normal[key];
        if (c != 0)
        {
            return c;
        }
        // c == 0 -> Taste ohne Zeichen (z. B. Strg) -> weiter warten
    }
}
