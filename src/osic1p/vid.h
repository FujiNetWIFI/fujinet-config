/**
 * @file vid.h
 * @brief The C1P's text screen, in three layouts.
 *
 * 24x24 and 32x28 (the Briel Superboard III) use the 32-byte-per-row video
 * RAM, and 48x12 the C1P Series 2's 64-byte rows. A cell is one byte of video
 * RAM: upper-case ASCII or a graphics code (vid_text converts). Everything
 * is written straight to video RAM, which is all the RAM there is room for.
 * There is no inverse video, so the selection bar is a > in its first cell
 * and the cursor is a solid block. With a 630 board and color on, each row
 * also has a color, and the bar's row is inverted.
 */

#ifndef OSIC1P_VID_H
#define OSIC1P_VID_H

#include <stdint.h>
#include <stdbool.h>

#define LAYOUT_24X24 0
#define LAYOUT_48X12 1
#define LAYOUT_32X28 2
#define LAYOUTS      3

#define VID_ROWS_MAX 28

#define VID_NONE 0xFF

#define G_RULE   '-'
#define G_BLOCK  0xA1 /* a solid square */

/* A row's color: bits 3-1 of a 630 board's color nibble */
#define COLOR_TEXT  0x0E
#define COLOR_TITLE 0x06
#define COLOR_HINT  0x08
#define COLOR_INFO  0x0A

/** The screen's size in cells, as the layout last passed to vid_layout */
extern uint8_t vid_cols, vid_rows;

/** Switch to a layout and turn the 630's color on or off, and clear the screen */
void vid_layout(uint8_t layout, bool color);

/** Clear the screen and drop the bar and the cursor */
void vid_begin(void);

/** Set one cell */
void vid_put(uint8_t col, uint8_t row, uint8_t code);

/** Set width cells from col to one code */
void vid_fill(uint8_t col, uint8_t row, uint8_t width, uint8_t code);

/** Write text from col, at most width cells, in upper case. Returns the
    column after the text. */
uint8_t vid_text(uint8_t col, uint8_t row, const char *text, uint8_t width);

/** The color of line row, when color is on */
void vid_color(uint8_t row, uint8_t color);

/** Mark line row with a > in column 0; row = VID_NONE takes the bar away */
void vid_bar(uint8_t row);

/** Show the block cursor at col,row; col = VID_NONE hides it, leaving a blank */
void vid_cursor(uint8_t col, uint8_t row);

#endif /* OSIC1P_VID_H */
