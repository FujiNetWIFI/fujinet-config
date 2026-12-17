#ifdef BUILD_ZXSPECTRUM

/**
 * @file vid.c
 * @brief The Spectrum's screen as 32x24 cells, drawn by cells and sent by difference.
 *
 * Two copies of the screen's characters: WANT, which the screens draw into,
 * and HAVE, what the bitmap shows, with the cell drawn inverted at
 * inverse_x, _y. TINTS holds each wanted cell's colors; the attributes
 * themselves are the shown copy. A character's eight rows are 256 bytes
 * apart in the bitmap; the screen's thirds put the line's top bits above the
 * row bits. The cursor is drawn inverted; the bar is its line's attributes.
 */

#include <string.h>
#include "vid.h"
#include "zxspectrum.h"

#define BITMAP ((uint8_t *)0x4000)
#define ATTRS  ((uint8_t *)0x5800)
#define WANT   RAM_WANT
#define TINTS  RAM_TINTS
#define HAVE   RAM_HAVE

#define ATTR_BAR 0x30  /* black ink on yellow paper */
#define CELLS (VID_COLS * VID_ROWS)

extern const uint8_t font[96 * 8];

static const uint8_t glyph_rule[8] = {0, 0, 0, 0xFF, 0, 0, 0, 0};
static const uint8_t glyph_block[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static uint8_t dirty[VID_ROWS];

static uint8_t bar_row = VID_NONE, bar_x0;
static uint8_t cursor_x = VID_NONE, cursor_y;
static uint8_t inverse_x = VID_NONE, inverse_y;

uint8_t vid_pen = PEN_TEXT;

static void draw_cell(uint8_t col, uint8_t row, uint8_t code, bool inverse)
{
  static const uint8_t *glyph;
  static uint8_t *dest;
  static uint8_t line, flip;

  if (code == G_RULE)
    glyph = glyph_rule;
  else if (code == G_BLOCK)
    glyph = glyph_block;
  else
  {
    if (code < 0x20 || code > 0x7F)
      code = '?';
    glyph = &font[(uint16_t)(code - 0x20) * 8];
  }
  flip = inverse ? 0xFF : 0;
  dest = BITMAP + ((uint16_t)(row & 0x18) << 8) + ((row & 7) << 5) + col;
  for (line = 0; line < 8; line++)
  {
    *dest = glyph[line] ^ flip;
    dest += 256;
  }
}

void vid_init(void)
{
  memset(BITMAP, 0, 0x1800);
  memset(ATTRS, PEN_TEXT, CELLS);
  memset(WANT, ' ', CELLS);
  memset(TINTS, PEN_TEXT, CELLS);
  memset(HAVE, ' ', CELLS);
  memset(dirty, 0, sizeof(dirty));
  bar_row = cursor_x = inverse_x = VID_NONE;
  vid_pen = PEN_TEXT;
}

void vid_begin(void)
{
  memset(WANT, ' ', CELLS);
  memset(TINTS, PEN_TEXT, CELLS);
  memset(dirty, 1, sizeof(dirty));
  vid_pen = PEN_TEXT;
  vid_bar(VID_NONE, 0);
  vid_cursor(VID_NONE, 0);
}

void vid_put(uint8_t col, uint8_t row, uint8_t code)
{
  if (col >= VID_COLS || row >= VID_ROWS)
    return;
  WANT[(uint16_t)row * VID_COLS + col] = code;
  TINTS[(uint16_t)row * VID_COLS + col] = vid_pen;
  dirty[row] = 1;
}

void vid_fill(uint8_t col, uint8_t row, uint8_t width, uint8_t code)
{
  if (row >= VID_ROWS || col >= VID_COLS)
    return;
  if (width > VID_COLS - col)
    width = VID_COLS - col;
  memset(&WANT[(uint16_t)row * VID_COLS + col], code, width);
  memset(&TINTS[(uint16_t)row * VID_COLS + col], vid_pen, width);
  dirty[row] = 1;
}

uint8_t vid_text(uint8_t col, uint8_t row, const char *text, uint8_t width, bool pad)
{
  static uint8_t *dest, *tint;

  if (row >= VID_ROWS || col >= VID_COLS)
    return col;
  if (width > VID_COLS - col)
    width = VID_COLS - col;

  dest = &WANT[(uint16_t)row * VID_COLS + col];
  tint = &TINTS[(uint16_t)row * VID_COLS + col];
  dirty[row] = 1;

  while (width && *text)
  {
    *dest++ = (uint8_t)*text++;
    *tint++ = vid_pen;
    col++;
    width--;
  }

  if (pad)
    while (width--)
    {
      *dest++ = ' ';
      *tint++ = vid_pen;
      col++;
    }

  return col;
}

void vid_bar(uint8_t row, uint8_t col_first)
{
  if (bar_row < VID_ROWS)
    dirty[bar_row] = 1;
  bar_row = row;
  bar_x0 = col_first;
  if (bar_row < VID_ROWS)
    dirty[bar_row] = 1;
}

void vid_cursor(uint8_t col, uint8_t row)
{
  if (cursor_x != VID_NONE)
    dirty[cursor_y] = 1;
  cursor_x = col;
  cursor_y = row;
  if (cursor_x != VID_NONE)
    dirty[cursor_y] = 1;
}

void vid_flush_rows(uint8_t row_first, uint8_t row_last)
{
  static uint8_t row, col, code, attr;
  static uint16_t idx;
  static bool cursor, was_inverse;

  for (row = row_first; row <= row_last && row < VID_ROWS; row++)
  {
    if (!dirty[row])
      continue;
    dirty[row] = 0;
    idx = (uint16_t)row * VID_COLS;
    for (col = 0; col < VID_COLS; col++, idx++)
    {
      attr = row == bar_row && col >= bar_x0 ? ATTR_BAR : TINTS[idx];
      if (ATTRS[idx] != attr)
        ATTRS[idx] = attr;
      code = WANT[idx];
      cursor = row == cursor_y && col == cursor_x;
      was_inverse = row == inverse_y && col == inverse_x;
      if (HAVE[idx] == code && cursor == was_inverse)
        continue;
      if (cursor && inverse_x != VID_NONE && !was_inverse)  /* one inverted cell at a time */
        draw_cell(inverse_x, inverse_y, HAVE[(uint16_t)inverse_y * VID_COLS + inverse_x], false);
      HAVE[idx] = code;
      draw_cell(col, row, code, cursor);
      if (cursor)
      {
        inverse_x = col;
        inverse_y = row;
      }
      else if (was_inverse)
        inverse_x = VID_NONE;
    }
  }
}

void vid_flush(void)
{
  vid_flush_rows(0, VID_ROWS - 1);
}

#endif /* BUILD_ZXSPECTRUM */
