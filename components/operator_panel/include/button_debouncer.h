/*
 * Button debouncer: turns raw reads of one button, taken every 10 ms, into
 * press events. A change counts only after three stable reads in a row, and
 * a press is reported once, however long the button is held.
 *
 * Plain C, no ESP-IDF dependency, so it can be tested on a PC.
 */
#ifndef BUTTON_DEBOUNCER_H
#define BUTTON_DEBOUNCER_H

#include <stdbool.h>
#include <stdint.h>

/* Stable reads needed before a change counts. */
#define BUTTON_DEBOUNCER_STABLE_READS 3

typedef struct {
    bool pressed;         /* debounced state */
    bool last_read;       /* most recent raw read */
    uint8_t stable_reads; /* reads in a row equal to last_read */
} button_debouncer_t;

/* Starts released. */
void button_debouncer_init(button_debouncer_t *button);

/* Feeds one raw read; returns true exactly once per debounced press. */
bool button_debouncer_update(button_debouncer_t *button, bool read_pressed);

#endif /* BUTTON_DEBOUNCER_H */
