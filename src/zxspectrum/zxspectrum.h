/**
 * @file zxspectrum.h
 * @brief What the Spectrum screens, input and mounting share among themselves,
 * and the card's mailbox.
 */

#ifndef ZXSPECTRUM_ZXSPECTRUM_H
#define ZXSPECTRUM_ZXSPECTRUM_H

#include <stdint.h>
#include <stdbool.h>

/* The card's mailbox as it shows at 2000h (the firmware's
   pico/zxspectrum/firmware/include/fuji_mailbox.h): its settings */
enum {
  MB_SETTINGS = 0x430,
  MB_FORCED = 0x431,                /* settings a DIP switch holds off */
};

/* The card's own commands, their arguments, and its settings bits */
enum { CARD_RESET = 1, CARD_SETTINGS = 2 };
enum { RESET_BASIC = 0 };
enum {
  SET_STATEMENTS = 0x01,
  SET_ZXPRINTER = 0x02,
  SET_KEMPSTON = 0x04,
  SET_SPECTRANET = 0x08,
};

/** One byte of the mailbox */
uint8_t mailbox_peek(uint16_t offset);
/** A card command; waits until the card has taken it */
void card_command(uint8_t cmd, uint8_t arg0, uint8_t arg1);

/* Slot 1's state while the card fetches it, in its line's right end */
enum { MOUNT_BUSY, MOUNT_OK, MOUNT_FAIL };

/** Draw device slot drive on line row */
void screen_drive_row(uint8_t row, uint8_t drive);

/** Show slot 1's state while the card fetches it */
void screen_mount_and_boot_slot(uint8_t drive, uint8_t state);

/** Mount & Boot failed: say why */
void screen_mount_and_boot_done(const char *why);

/** Show the selected slot's full path on the info line */
void screen_drive_path(void);

/** The hints for editing a line of text */
void screen_edit_hints(void);

/** The card's settings screen, until BREAK */
void card_settings(void);

/** Draw the hosts and slots screen again, after a screen of our own */
void screen_hosts_and_devices_again(void);

#endif /* ZXSPECTRUM_ZXSPECTRUM_H */
