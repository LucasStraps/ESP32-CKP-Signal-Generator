/*
 * Menu index: moving the highlighted entry of the trigger pattern menu.
 * Up and down wrap around at the ends.
 *
 * Plain C, no ESP-IDF dependency, so it can be tested on a PC.
 */
#ifndef MENU_INDEX_H
#define MENU_INDEX_H

/* Previous entry; from the first entry, the last. count must be >= 1. */
int menu_index_up(int index, int count);

/* Next entry; from the last entry, the first. count must be >= 1. */
int menu_index_down(int index, int count);

#endif /* MENU_INDEX_H */
