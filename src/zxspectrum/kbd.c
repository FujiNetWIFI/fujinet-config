#ifdef BUILD_ZXSPECTRUM

/**
 * @file kbd.c
 * @brief Keyboard - ZX Spectrum.
 *
 * The eight half-rows of five keys, scanned straight from the ULA. CAPS SHIFT
 * gives capitals and the arrows, DELETE and BREAK; SYMBOL SHIFT the symbols
 * printed in red, and for the keywords among them the brackets and marks a
 * URL or a password may want. A key is taken once, then ignored until it has
 * been let go.
 */

#include "key_codes.h"
#include "con.h"
#include "vid.h"
#include "kbd.h"

/* Row by row (FEFE first), bit 0 up: unshifted, CAPS SHIFT and SYMBOL SHIFT.
   0 is the shift key itself, or no key. */
static const char plain[41] =
  "\0zxcv" "asdfg" "qwert" "12345" "09876" "poiuy" "\rlkjh" " \0mnb";
static const char caps[41] =
  "\0ZXCV" "ASDFG" "QWERT" "\a\0\0\0\b" "\f\0\t\v\n" "POIUY" "\rLKJH" "\x01\0MNB";
static const char symbol[41] =
  "\0:`?/" "~|\\{}" "<>><>" "!@#$%" "_)('&" "\";`][" "\r=+-^" " \0.,*";

uint8_t kbd_get(void)
{
  static uint8_t key, last, row, bits, col, caps_down, sym_down, idx;

  key = 0;
  caps_down = !(con_row(0xFE) & 0x01);
  sym_down = !(con_row(0x7F) & 0x02);
  for (row = 0, idx = 0; row < 8; row++)
  {
    bits = con_row((uint8_t)~(1 << row));
    for (col = 0; col < 5; col++, idx++, bits >>= 1)
      if (!(bits & 1) && plain[idx])
        key = (uint8_t)(sym_down ? symbol[idx] : caps_down ? caps[idx] : plain[idx]);
  }
  if (key == last)
    return 0;
  last = key;
  if (key == KEY_EDIT)
    return KEY_ESCAPE;
  return key;
}

uint8_t kbd_wait(void)
{
  static uint8_t key;

  vid_flush();
  while (!(key = kbd_get()))
    ;
  return key;
}

#endif /* BUILD_ZXSPECTRUM */
