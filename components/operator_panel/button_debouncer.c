#include "button_debouncer.h"

void button_debouncer_init(button_debouncer_t *button)
{
    button->pressed = false;
    button->last_read = false;
    button->stable_reads = BUTTON_DEBOUNCER_STABLE_READS;
}

bool button_debouncer_update(button_debouncer_t *button, bool read_pressed)
{
    if (read_pressed != button->last_read) {
        button->last_read = read_pressed;
        button->stable_reads = 1;
    } else if (button->stable_reads < BUTTON_DEBOUNCER_STABLE_READS) {
        button->stable_reads++;
    }

    if (button->stable_reads < BUTTON_DEBOUNCER_STABLE_READS ||
        button->last_read == button->pressed) {
        return false;
    }
    button->pressed = button->last_read;
    return button->pressed;
}
