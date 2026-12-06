/*
 * Fitting text to a field of an HD44780 display.
 *
 * Plain C, no ESP-IDF dependency, so it can be tested on a PC.
 */
#ifndef HD44780_TEXT_H
#define HD44780_TEXT_H

/*
 * Writes exactly `width` characters plus a terminating NUL to `field`
 * (which must hold width + 1 bytes): `text` truncated to `width`, padded
 * with spaces. Characters outside printable ASCII become '?' (one per
 * byte). NULL text gives a blank field.
 */
void hd44780_text_fit(char *field, const char *text, int width);

#endif /* HD44780_TEXT_H */
