#ifdef BUILD_OSIC1P

/**
 * @file kbd.c
 * @brief Keyboard - Challenger 1P.
 *
 * Only kbhit() and cgetc() are used, with the cursor off, so conio never
 * touches the screen (it has no constructor on this target: until a
 * clrscr() its screen pointer is 0, which is the C stack's own page).
 */

#include <conio.h>
#include "key_codes.h"
#include "vid.h"
#include "kbd.h"

uint8_t kbd_get(void)
{
  if (kbhit())
    return (uint8_t)cgetc();
  return 0;
}

uint8_t kbd_wait(void)
{
  static uint8_t key;

  while (!(key = kbd_get()))
    ;
  return key;
}

uint8_t kbd_cmd(uint8_t key)
{
  if (key >= 'a' && key <= 'z')
    return key - 0x20;
  return key;
}

#endif /* BUILD_OSIC1P */
