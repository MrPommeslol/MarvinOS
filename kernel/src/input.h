#pragma once
#include <stddef.h>
#include <stdint.h>

#define INPUT_MAX 128
#define HISTORY_MAX   10

struct InputLine
{
    const char *text; //Text einer Zeile (Muss immer auf \0 oder \n enden)
    size_t len; //Länge der Zeile
    uint32_t version; //wird bei jeder Änderung erhöht
};

void input_init(void);
InputLine input_get(bool use_history = false);
bool input_is_finished(const InputLine& line);