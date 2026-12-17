/**
 * @file ui.h
 * @brief The title line, dividers, hints and info line - ZX Spectrum.
 */

#ifndef ZXSPECTRUM_UI_H
#define ZXSPECTRUM_UI_H

#include <stdint.h>
#include <stdbool.h>

/** Start a screen: the title line with the WiFi status, and the divider over
    the info line. The pane's divider is left to the screen. */
void ui_frame(void);

/** A divider across line row, with optional titles left and right */
void ui_divider(uint8_t row, const char *left, const char *right);

/** A title at the right end of line row, in vid_pen */
void ui_title_right(uint8_t row, const char *text);

/** The pane's divider on line row, with its title */
void ui_pane(uint8_t row, const char *title);

/** A prompt on the info line; its field starts at ui_field_x */
void ui_prompt(const char *label);
extern uint8_t ui_field_x;

/** Text centered on line row, in vid_pen */
void ui_center(uint8_t row, const char *text);

/** The three hint lines: keys' names in one color, what they do in another */
void ui_hints(const char *line1, const char *line2, const char *line3);

/** The info line */
void ui_info(const char *text);

/** A message on the info line, written at once */
void ui_message(const char *text);

/** What went wrong, on the info line in red, written at once */
void ui_error(const char *text);

/** Text at col,row in PEN_TEXT, the rest of the line cleared */
void ui_line(uint8_t col, uint8_t row, const char *text);

/** A label and its value on line row: "label: value". Returns the value's column. */
uint8_t ui_labelled(uint8_t row, const char *label, const char *value);

/** The WiFi status on the last line, read fresh from the FujiNet when
    refresh is set */
void ui_status(bool refresh);

/** Decimal digits of num into buf, which must hold 11 bytes; returns buf */
char *ui_num(uint32_t num, char *buf);

#endif /* ZXSPECTRUM_UI_H */
