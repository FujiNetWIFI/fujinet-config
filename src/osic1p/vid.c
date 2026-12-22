#ifdef BUILD_OSIC1P

/**
 * @file vid.c
 * @brief The C1P's text screen, in three layouts.
 *
 * $D800 can't be read back, so the layout bits are kept here. The bar is
 * always in column 0 and the cursor always lands on a blank, so taking
 * either away writes a space.
 */

#include <string.h>
#include "vid.h"

#define VRAM      ((volatile uint8_t *)0xD000)
#define COLORRAM  ((volatile uint8_t *)0xD400)
#define VCTRL     (*(volatile uint8_t *)0xD800)
#define VCTRL_48  0x01
#define VCTRL_CLR 0x02

uint8_t vid_cols = 24, vid_rows = 24;

static uint8_t row_color[VID_ROWS_MAX];
static uint16_t row_cell[VID_ROWS_MAX]; /* where a row starts in video RAM */
static bool color_on;

static uint8_t bar_row = VID_NONE;
static uint8_t cursor_x = VID_NONE, cursor_y;

void vid_layout(uint8_t layout, bool color)
{
  static uint8_t row, stride, ctrl;
  static uint16_t first;

  color_on = color;
  first = 0x85;
  stride = 32;
  vid_cols = 24;
  vid_rows = 24;
  ctrl = color ? VCTRL_CLR : 0;
  if (layout == LAYOUT_48X12)
  {
    first = 0x8B;
    stride = 64;
    vid_cols = 48;
    vid_rows = 12;
    ctrl |= VCTRL_48;
  }
  else if (layout == LAYOUT_32X28)
  {
    first = 0x80;
    vid_cols = 32;
    vid_rows = 28;
  }

  VCTRL = ctrl;
  for (row = 0; row < vid_rows; row++)
    row_cell[row] = first + (uint16_t)row * stride;
  vid_begin();
}

void vid_begin(void)
{
  memset((void *)VRAM, ' ', 0x400);
  memset(row_color, COLOR_TEXT, sizeof(row_color));
  if (color_on)
    memset((void *)COLORRAM, COLOR_TEXT, 0x400);
  bar_row = cursor_x = VID_NONE;
}

void vid_put(uint8_t col, uint8_t row, uint8_t code)
{
  if (col < vid_cols && row < vid_rows)
    VRAM[row_cell[row] + col] = code;
}

void vid_fill(uint8_t col, uint8_t row, uint8_t width, uint8_t code)
{
  if (row >= vid_rows || col >= vid_cols)
    return;
  if (width > vid_cols - col)
    width = vid_cols - col;
  memset((void *)&VRAM[row_cell[row] + col], code, width);
}

static void show_color(uint8_t row)
{
  if (color_on)
    memset((void *)&COLORRAM[row_cell[row]], row_color[row] ^ (row == bar_row), vid_cols);
}

void vid_color(uint8_t row, uint8_t color)
{
  if (row < vid_rows)
  {
    row_color[row] = color;
    show_color(row);
  }
}

/* The character set has no lower case, and a few ASCII codes it draws as
   something else: letters go up and those are swapped for a lookalike.
   Those are numbers: cc65's osic1p target moves '|', '}' and '~' literals. */
static uint8_t to_cell(uint8_t code)
{
  if (code >= 'a' && code <= 'z')
    return code - 0x20;
  switch (code)
  {
  case 0x7B: /* { */
    return '(';
  case 0x7D: /* } */
    return ')';
  case 0x7E: /* ~ */
    return '-';
  case 0x60: /* ` */
    return '\'';
  case 0x7C: /* | */
    return '!';
  }
  if (code < 0x20)
    return ' ';
  return code > 0x7E ? '?' : code;
}

uint8_t vid_text(uint8_t col, uint8_t row, const char *text, uint8_t width)
{
  if (row >= vid_rows || col >= vid_cols)
    return col;
  if (width > vid_cols - col)
    width = vid_cols - col;

  while (width && *text)
  {
    VRAM[row_cell[row] + col] = to_cell((uint8_t)*text++);
    col++;
    width--;
  }
  return col;
}

void vid_bar(uint8_t row)
{
  static uint8_t old;

  old = bar_row;
  bar_row = row;
  if (old < vid_rows)
  {
    VRAM[row_cell[old]] = ' ';
    show_color(old);
  }
  if (row < vid_rows)
  {
    VRAM[row_cell[row]] = '>';
    show_color(row);
  }
}

void vid_cursor(uint8_t col, uint8_t row)
{
  if (cursor_x != VID_NONE)
    vid_put(cursor_x, cursor_y, ' ');
  cursor_x = col;
  cursor_y = row;
  if (col != VID_NONE)
    vid_put(col, row, G_BLOCK);
}

#endif /* BUILD_OSIC1P */
