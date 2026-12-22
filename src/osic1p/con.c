#ifdef BUILD_OSIC1P

/**
 * @file con.c
 * @brief Starting the ROM again - Challenger 1P.
 *
 * $D800 can only be written, and OS-65D and the ROM expect it clear: the
 * 24x24 layout with no color.
 */

#include <stdint.h>
#include "con.h"

#define VCTRL (*(volatile uint8_t *)0xD800)

void con_boot(void)
{
  VCTRL = 0;
  __asm__("jmp $FC00");
}

void con_restart(void)
{
  VCTRL = 0;
  __asm__("jmp $FF00");
}

#endif /* BUILD_OSIC1P */
