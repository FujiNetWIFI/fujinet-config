/**
 * @file key_codes.h
 * @brief C1P key codes, as cc65's cgetc() returns them.
 *
 * There are no arrow keys: the screens use letters (kbd_cmd turns a letter
 * to upper case). RUB OUT comes as 5Fh from the keyboard routine and 7Fh
 * from some others, so both delete.
 */

#ifndef OSIC1P_KEY_CODES_H
#define OSIC1P_KEY_CODES_H

#define KEY_LINEFEED      0x0A
#define KEY_RETURN        0x0D
#define KEY_ESCAPE        0x1B
#define KEY_SPACE         0x20
#define KEY_RUBOUT        0x7F
#define KEY_RUBOUT_ALT    0x5F

#define KEY_ABORT         KEY_ESCAPE

#endif /* OSIC1P_KEY_CODES_H */
