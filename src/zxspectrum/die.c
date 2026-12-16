#ifdef BUILD_ZXSPECTRUM

/**
 * @file die.c
 * @brief Giving up, and quitting - ZX Spectrum.
 */

#include "../die.h"
#include "../screen.h"
#include "con.h"
#include "kbd.h"
#include "ui.h"

/** After screen_error(): wait for a key, then the Spectrum's own BASIC */
void die(void)
{
  ui_hints("Press any key for BASIC.", NULL, NULL);
  kbd_wait();
  quit();
}

/** Quitting is the card resetting the Spectrum to its own BASIC */
void quit(void)
{
  con_basic();
}

#endif /* BUILD_ZXSPECTRUM */
