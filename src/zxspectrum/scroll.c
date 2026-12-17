#ifdef BUILD_ZXSPECTRUM

/**
 * @file scroll.c
 * @brief A name too long for its place, scrolled through it - ZX Spectrum.
 *
 * The text waits, steps left a character at a time until its end shows,
 * waits and steps back. Interrupts are off, so the time is counted in
 * input()'s polls.
 */

#include <string.h>
#include "vid.h"
#include "zxspectrum.h"
#include "scroll.h"

#define TEXT_MAX   255  /* RAM_SCROLL's 256 bytes, with the NUL */
#define HOLD_POLLS 120  /* at either end: about a second */
#define STEP_POLLS 16   /* between steps: about 7 characters a second */

static uint8_t scroll_row = VID_NONE, scroll_col, scroll_width, scroll_pen;
static uint8_t offset, last;
static int8_t step;
static uint16_t polls;
#define SAVED_CODES RAM_SAVED
#define SAVED_PENS  (RAM_SAVED + VID_COLS)

static void draw(void)
{
  vid_pen = scroll_pen;
  vid_text(scroll_col, scroll_row, RAM_SCROLL + offset, scroll_width, true);
}

void scroll_start(uint8_t col, uint8_t row, uint8_t width, const char *text, uint8_t pen)
{
  static uint16_t idx, len;

  scroll_stop();
  idx = (uint16_t)row * VID_COLS + col;
  memcpy(SAVED_CODES, RAM_WANT + idx, width);
  memcpy(SAVED_PENS, RAM_TINTS + idx, width);

  strncpy(RAM_SCROLL, text, TEXT_MAX);
  RAM_SCROLL[TEXT_MAX] = 0;
  len = strlen(RAM_SCROLL);
  scroll_col = col;
  scroll_row = row;
  scroll_width = width;
  scroll_pen = pen;
  offset = 0;
  draw();
  if (len <= width)
  {
    scroll_row = VID_NONE;
    return;
  }
  last = (uint8_t)(len - width);
  step = 1;
  polls = HOLD_POLLS;
}

void scroll_stop(void)
{
  static uint8_t idx;

  if (scroll_row == VID_NONE)
    return;
  for (idx = 0; idx < scroll_width; idx++)
  {
    vid_pen = SAVED_PENS[idx];
    vid_put(scroll_col + idx, scroll_row, SAVED_CODES[idx]);
  }
  scroll_row = VID_NONE;
}

void scroll_forget(uint8_t row)
{
  if (row == VID_NONE || row == scroll_row)
    scroll_row = VID_NONE;
}

void scroll_tick(void)
{
  if (scroll_row == VID_NONE || --polls)
    return;
  offset += step;
  draw();
  vid_flush_rows(scroll_row, scroll_row);
  if (offset == 0 || offset == last)
  {
    step = -step;
    polls = HOLD_POLLS;
  }
  else
    polls = STEP_POLLS;
}

#endif /* BUILD_ZXSPECTRUM */
