/**
 * @file vid.h
 * @brief The Spectrum's screen as 32x24 cells, drawn by cells and sent by difference.
 *
 * A cell is an ASCII character from CONFIG's own font (the Spectrum's ROM is
 * hidden behind the card while CONFIG runs) or one of the graphics below.
 * Screens draw into a buffer (vid_put and friends); vid_flush() draws the
 * cells that differ from what the screen shows. The selection bar is a line
 * in inverse colors, the cursor an inverse cell.
 */

#ifndef ZXSPECTRUM_VID_H
#define ZXSPECTRUM_VID_H

#include <stdint.h>
#include <stdbool.h>

#define VID_COLS 32
#define VID_ROWS 24

#define VID_NONE 0xFF

#define G_RULE   0x80 /* a thin line across the cell's middle */
#define G_BLOCK  0x81

/** Clear the screen and start drawing */
void vid_init(void);

/** Blank the buffer and drop the bar and the cursor */
void vid_begin(void);

/** Set one cell */
void vid_put(uint8_t col, uint8_t row, uint8_t code);

/** Set width cells from col to one code */
void vid_fill(uint8_t col, uint8_t row, uint8_t width, uint8_t code);

/** Write text from col, at most width cells, padding with spaces to width
    when pad is set. Returns the column after the text. */
uint8_t vid_text(uint8_t col, uint8_t row, const char *text, uint8_t width, bool pad);

/** Show line row in inverse colors from col_first on; row = VID_NONE takes the bar away */
void vid_bar(uint8_t row, uint8_t col_first);

/** Show the cursor at col,row; col = VID_NONE hides it */
void vid_cursor(uint8_t col, uint8_t row);

/** Draw what changed in lines row_first-row_last */
void vid_flush_rows(uint8_t row_first, uint8_t row_last);

/** Draw everything that changed */
void vid_flush(void);

#endif /* ZXSPECTRUM_VID_H */
