/**
 * @file layout.h
 * @brief Where things go on the Spectrum's 32x24 screen.
 *
 * Line 0 carries the title, line 1 names the pane, a divider closes the list
 * and under it come an info line and three lines of key hints; the WiFi
 * status takes the last line. Hosts and slots share the list area, one pane
 * at a time.
 */

#ifndef ZXSPECTRUM_LAYOUT_H
#define ZXSPECTRUM_LAYOUT_H

#define TITLE_Y         0
#define PANE_Y          1   /* divider naming the pane */
#define LIST_Y          2   /* first line of the list */
#define LIST_ROWS       16  /* lines 2-17 */
#define FOOT_Y          18  /* divider above the info and hint lines */
#define INFO_Y          19
#define HINT1_Y         20
#define HINT2_Y         21
#define HINT3_Y         22
#define STATUS_Y        23  /* the WiFi status */

#define HOSTS_Y         2
#define DRIVES_Y        2
#define PICK_DRIVES_Y   5   /* the slot list under a chosen file */

#define BAR_X0          0   /* the bar's first column */
#define SLOT_X          1   /* slot number */
#define NAME_X          3   /* host name */
#define MODE_X          3   /* R/O, R/W */
#define FILE_X          7   /* slot's image */
#define FILE_W          25
#define STATE_X         27  /* slot 1's state while it is fetched */
#define ENTRY_X         1   /* directory entries */
#define ENTRY_W         31
#define TEXT_X          1   /* info and other text */
#define TEXT_W          31

#endif /* ZXSPECTRUM_LAYOUT_H */
