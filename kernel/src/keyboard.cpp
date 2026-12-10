#include <stdint.h>

#include "keyboard.h"
#include "io.h"

#define KBD_DATA   0x60
#define KBD_STATUS 0x64
#define SC_LSHIFT  0x2A
#define SC_RSHIFT  0x36

//Sonderzeichen für den Editor
#define SC_ESC     0x01 //Schließen des Editor
#define SC_F1      0x3B //Speichern des Editors

#define SC_ALTGR   0x38   // nach 0xE0: rechte Alt-Taste (AltGr)
#define SC_SZ      0x0C   // Taste ß
#define SC_UP      0x48   // Pfeiltasten
#define SC_DOWN    0x50
#define SC_LEFT    0x4B
#define SC_RIGHT   0x4D

static int shift_pressed = 0; // 1 = Shift wird gerade gehalten
static int extended      = 0; // 1 = vorheriges Byte war 0xE0
static int altgr_pressed = 0; // 1 = AltGr wird gerade gehalten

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
    ';', ':', '_',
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

char keyboard_poll(void)
{
    while (inb(KBD_STATUS) & 0x01)
    {
        uint8_t scancode = inb(KBD_DATA);

        if (scancode == 0xE0) { extended = 1; continue; }
        if (extended)
        {
            extended = 0;
            if ((scancode & 0x7F) == SC_ALTGR) altgr_pressed = !(scancode & 0x80);
            if (scancode & 0x80) continue;
            if (scancode == SC_UP) return KEY_UP;
            if (scancode == SC_DOWN) return KEY_DOWN;
            if (scancode == SC_LEFT) return KEY_LEFT;
            if (scancode == SC_RIGHT) return KEY_RIGHT;
            continue;
        }

        int released = scancode & 0x80;
        uint8_t key = scancode & 0x7F;

        if (key == SC_LSHIFT || key == SC_RSHIFT) { shift_pressed = !released; continue; }
        if (released) continue;

        if (key == SC_ESC) return KEY_ESC; //Escape
        if (key == SC_F1)  return KEY_F1; //F1
        if (altgr_pressed && key == SC_SZ) return '\\'; //AltGr + ß = Backslash

        char c = shift_pressed ? keymap_shift[key] : keymap_normal[key];
        if (c != 0) return c;
    }

    return 0;
}
