/**
 * @file con.h
 * @brief Interrupts, the keyboard's rows and the reset to BASIC - ZX Spectrum.
 */

#ifndef ZXSPECTRUM_CON_H
#define ZXSPECTRUM_CON_H

#include <stdint.h>
#include <stdbool.h>

/** Interrupts off for good: CONFIG never needs the ROM's frame interrupt */
void con_di(void);

/** One keyboard row, the half-row address's high byte in row: bits 0-4 low while a key is down */
uint8_t con_row(uint8_t row) __z88dk_fastcall;

/** The card resets the Spectrum to its own BASIC */
void con_basic(void);

/** True when the card's NMI menu runs CONFIG over a program, which con_resume() goes back to */
bool con_resumable(void);

/** Back to the program the NMI menu stopped, as it was */
void con_resume(void);

#endif /* ZXSPECTRUM_CON_H */
