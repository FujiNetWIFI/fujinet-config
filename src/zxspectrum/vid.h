/**
 * @file vid.h
 * @brief The Spectrum's screen as 32x24 cells, drawn by cells and sent by difference.
 *
 * A cell is an ASCII character from CONFIG's own font (the Spectrum's ROM is
 * hidden behind the card while CONFIG runs) or one of the graphics below.
 * Screens draw into a buffer (vid_put and friends), each cell in the colors
 * of vid_pen; vid_flush() draws the cells that differ from what the screen
 * shows. The selection bar is a line in the bar's colors, the cursor an
 * inverse cell.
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

/* Colors: a cell's attribute, BRIGHT 40h + paper * 8 + ink. Paper is black
   but for the title and status bars and the field being edited. */
enum {
  PEN_TEXT = 0x47,      /* bright white: names, values, messages */
  PEN_HINT = 0x07,      /* white: what a key does */
  PEN_LABEL = 0x05,     /* cyan: labels, slot numbers, prompts */
  PEN_KEY = 0x46,       /* bright yellow: a key's name */
  PEN_RULE = 0x41,      /* bright blue: dividers */
  PEN_EMPTY = 0x41,     /* bright blue: nothing there */
  PEN_PANE = 0x44,      /* bright green: a pane's title */
  PEN_MORE = 0x45,      /* bright cyan: more of the list */
  PEN_FOLDER = 0x45,    /* bright cyan */
  PEN_LINK = 0x43,      /* bright magenta, and the filter */
  PEN_GOOD = 0x44,      /* bright green: read only, on, OK */
  PEN_BUSY = 0x46,      /* bright yellow */
  PEN_BAD = 0x42,       /* bright red: read/write, FAIL, errors */
  PEN_OFF = 0x02,       /* red */
  PEN_FORCED = 0x03,    /* magenta */
  PEN_BAR = 0x4F,       /* bright white on blue: the title and status bars */
  PEN_BAR_NAME = 0x4E,  /* bright yellow on blue */
  PEN_ALARM = 0x57,     /* bright white on red: the status bar with no WiFi */
  PEN_FIELD = 0x4F,     /* bright white on blue: the field being edited */
};

/** The colors vid_put, vid_fill and vid_text give the cells they set;
    vid_begin() makes it PEN_TEXT */
extern uint8_t vid_pen;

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
