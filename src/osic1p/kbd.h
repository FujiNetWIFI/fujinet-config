/**
 * @file kbd.h
 * @brief Keyboard - Challenger 1P.
 */

#ifndef OSIC1P_KBD_H
#define OSIC1P_KBD_H

#include <stdint.h>

/** The next key (see key_codes.h), or 0 when none is down */
uint8_t kbd_get(void);

/** Wait for a key, sending the screen first */
uint8_t kbd_wait(void);

/** A key as a command: a letter in either case becomes upper case */
uint8_t kbd_cmd(uint8_t key);

#endif /* OSIC1P_KBD_H */
