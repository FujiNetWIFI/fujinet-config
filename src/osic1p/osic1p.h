/**
 * @file osic1p.h
 * @brief What the C1P screens, input and mounting share among themselves.
 */

#ifndef OSIC1P_OSIC1P_H
#define OSIC1P_OSIC1P_H

#include <stdint.h>
#include <stdbool.h>

/* A drive's state while mounting, in its line's right end */
#define MOUNT_BUSY 0
#define MOUNT_OK   1
#define MOUNT_FAIL 2

/** Slot 1 is mounted: the ROM can boot from drive A */
extern bool boot_ready;

/** Draw drive slot drive on line row */
void screen_drive_row(uint8_t row, uint8_t drive);

/** Show the state of a drive while Mount & Boot mounts it */
void screen_mount_and_boot_slot(uint8_t drive, uint8_t state);

/** Mount & Boot is done: say what comes next */
void screen_mount_and_boot_done(uint8_t failed);

/** Show the selected drive's full path on the info line */
void screen_drive_path(void);

/** The hints for editing a line of text */
void screen_edit_hints(void);

/** Draw the hosts and drives screen again, after a screen of our own */
void screen_hosts_and_devices_again(void);

/** Ask the card for its settings and set the screen's layout from them, once
    at start. Without a card's answer: 24x24, no color. */
void card_start(void);

/** The card's settings screen, until ESC */
void card_settings(void);

#endif /* OSIC1P_OSIC1P_H */
