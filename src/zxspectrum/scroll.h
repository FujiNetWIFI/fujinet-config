/**
 * @file scroll.h
 * @brief A name too long for its place, scrolled through it - ZX Spectrum.
 */

#ifndef ZXSPECTRUM_SCROLL_H
#define ZXSPECTRUM_SCROLL_H

#include <stdint.h>

/** Show text in width cells from col,row in pen; while it is longer, it
    scrolls through them as input() waits for keys */
void scroll_start(uint8_t col, uint8_t row, uint8_t width, const char *text, uint8_t pen);

/** Stop scrolling and put back what the cells showed before */
void scroll_stop(void);

/** Stop scrolling on line row, or on any line for VID_NONE, leaving the
    cells to whatever is drawn there next */
void scroll_forget(uint8_t row);

/** One of input()'s polls that found no key */
void scroll_tick(void);

#endif /* ZXSPECTRUM_SCROLL_H */
