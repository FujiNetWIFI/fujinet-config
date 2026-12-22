/**
 * @file ui.h
 * @brief The title line, dividers, hints and info line - Challenger 1P.
 */

#ifndef OSIC1P_UI_H
#define OSIC1P_UI_H

#include <stdint.h>
#include <stdbool.h>

/** Take a layout and the 630's color, and work out the lines for it */
void ui_layout(uint8_t layout, bool color);

/** Start a screen: the title line with the WiFi status, and the divider over
    the info line. The pane's divider is left to the screen. */
void ui_frame(void);

/** A divider across line row */
void ui_divider(uint8_t row);

/** A title at the right end of line row */
void ui_title_right(uint8_t row, const char *text);

/** The pane's divider on its line, with its title */
void ui_pane(const char *title);

/** Show that a file list continues before (<) and after (>) this page */
void ui_page_marks(bool above, bool below);

/** A prompt on the info line; its field starts at ui_field_x */
void ui_prompt(const char *label);
extern uint8_t ui_field_x;

/** Text centered on line row */
void ui_center(uint8_t row, const char *text);

/** The two hint lines */
void ui_hints(const char *line1, const char *line2);

/** The info line */
void ui_info(const char *text);

/** A message on the info line, written at once */
void ui_message(const char *text);

/** Text at col,row, the rest of the line cleared */
void ui_line(uint8_t col, uint8_t row, const char *text);

/** A label and its value on line row, from col: "label value", the label
    ending at col + 5 and the value running at most width cells */
void ui_item(uint8_t col, uint8_t row, const char *label, const char *value, uint8_t width);

/** ui_item across the whole line */
void ui_labelled(uint8_t row, const char *label, const char *value);

/** The WiFi status in the title line, read fresh from the FujiNet when
    refresh is set */
void ui_status(bool refresh);

/** The WiFi status as the title line shows it */
const char *ui_status_text(void);

/** Decimal digits of num into buf, which must hold 11 bytes; returns buf */
char *ui_num(uint32_t num, char *buf);

#endif /* OSIC1P_UI_H */
