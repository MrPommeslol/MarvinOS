#pragma once
#include <stdint.h>

//Sonderzeichen für den Editor
#define KEY_ESC  '\x1B' //Schließen des Editor
#define KEY_F1   '\x01' //Speichern des Editors

//Pfeiltasten
#define KEY_UP    '\x11'
#define KEY_DOWN  '\x12'
#define KEY_LEFT  '\x13'
#define KEY_RIGHT '\x14'

void keyboard_init(void);
uint8_t keyboard_read_scancode(void);
char keyboard_poll(void);