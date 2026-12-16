#ifdef BUILD_ZXSPECTRUM

/**
 * @file con.c
 * @brief The reset to BASIC - ZX Spectrum.
 *
 * con_di(), con_row() and the way back to a program are in con_io.asm.
 */

#include "con.h"
#include "zxspectrum.h"

void con_basic(void)
{
  card_command(CARD_RESET, RESET_BASIC, 0);
}

#endif /* BUILD_ZXSPECTRUM */
