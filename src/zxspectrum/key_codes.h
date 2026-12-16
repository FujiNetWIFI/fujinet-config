/**
 * @file key_codes.h
 * @brief ZX Spectrum key codes, as kbd.c makes them from the keyboard's rows.
 *
 * CAPS SHIFT with 5-8 are the arrows, with 0 DELETE, with SPACE BREAK and with 1
 * EDIT; BREAK and EDIT both come out as KEY_ESCAPE.
 */

#ifndef ZXSPECTRUM_KEY_CODES_H
#define ZXSPECTRUM_KEY_CODES_H

#define KEY_BREAK         0x01
#define KEY_EDIT          0x07
#define KEY_BACKSPACE     0x0C  /* DELETE */
#define KEY_LEFT_ARROW    0x08
#define KEY_RIGHT_ARROW   0x09
#define KEY_DOWN_ARROW    0x0A
#define KEY_UP_ARROW      0x0B
#define KEY_RETURN        0x0D
#define KEY_SPACE         0x20

#define KEY_ESCAPE        KEY_BREAK
#define KEY_ABORT         KEY_ESCAPE

#endif /* ZXSPECTRUM_KEY_CODES_H */
