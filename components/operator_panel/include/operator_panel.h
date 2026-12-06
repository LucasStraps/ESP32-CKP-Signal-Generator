/*
 * Operator panel module: owns the 16x2 LCD and the up, down and confirm
 * buttons of the Operator panel. The Operator panel's RPM knob is in
 * components/rpm_knob.
 *
 * Owns the screen layouts and the buttons. Buttons are wired to ground with
 * the internal pull-ups enabled, read every 10 ms and debounced (a press
 * counts after three stable reads, once per press). The debounced state is
 * kept across screens, so the press that leaves one screen is never seen
 * again by the next.
 *
 * Call from one task only; not thread-safe.
 */
#ifndef OPERATOR_PANEL_H
#define OPERATOR_PANEL_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "hd44780.h"

/* How often operator_panel_button_pressed() must be called. */
#define OPERATOR_PANEL_BUTTON_PERIOD_MS 10

typedef struct {
    int up_gpio;
    int down_gpio;
    int confirm_gpio;
    hd44780_config_t lcd;
} operator_panel_config_t;

/* Sets up the buttons and the LCD. Call once at boot. */
esp_err_t operator_panel_init(const operator_panel_config_t *config);

/*
 * Shows the trigger pattern menu over `names` (count >= 1): up and down move
 * the highlight with wrap-around, confirm selects. Blocks until confirm,
 * shows the confirmation screen for a moment and returns the chosen index.
 */
int operator_panel_choose_trigger_pattern(const char *const names[], int count);

/* Shows the running screen: trigger pattern name and RPM (0 is Stopped).
 * Rewrites the screen in place, so it can be called repeatedly. */
void operator_panel_show_running_screen(const char *name, uint32_t rpm);

/* Reads the buttons once; true if any button was newly pressed.
 * Call every OPERATOR_PANEL_BUTTON_PERIOD_MS while generating. */
bool operator_panel_button_pressed(void);

/* Shows a two-line message, each line truncated to the LCD width. */
void operator_panel_show_message(const char *line1, const char *line2);

#endif /* OPERATOR_PANEL_H */
