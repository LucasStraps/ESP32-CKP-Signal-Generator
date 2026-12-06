#include "hd44780_text.h"

#include <stddef.h>

void hd44780_text_fit(char *field, const char *text, int width)
{
    int i = 0;
    for (; text != NULL && text[i] != '\0' && i < width; i++) {
        const unsigned char c = (unsigned char)text[i];
        field[i] = (c >= 0x20 && c <= 0x7e) ? (char)c : '?';
    }
    for (; i < width; i++) {
        field[i] = ' ';
    }
    field[i < 0 ? 0 : i] = '\0';
}
