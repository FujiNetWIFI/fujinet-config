/**
 * @file layout.h
 * @brief Where things go on the C1P's screen, whichever layout it has.
 *
 * With 16 or more lines (24x24, 32x28) line 0 carries the title and the WiFi
 * status, line 1 names the pane, a divider closes the list and under it come
 * an info line and two lines of key hints. The 12 lines of 48x12 don't leave
 * room for that, so the pane's line is also the title line, and there is no
 * divider under the list. Hosts and drives share the list area, one pane at
 * a time, and the list's lines are worked out by ui_layout().
 */

#ifndef OSIC1P_LAYOUT_H
#define OSIC1P_LAYOUT_H

#include "vid.h"

extern uint8_t lay_pane_y, lay_list_y, lay_list_rows, lay_foot_y, lay_info_y, lay_hint1_y;

#define TITLE_Y         0
#define PANE_Y          lay_pane_y   /* divider naming the pane */
#define LIST_Y          lay_list_y   /* first line of the list */
#define LIST_ROWS       lay_list_rows
#define FOOT_Y          lay_foot_y   /* divider above the info line, or VID_NONE */
#define INFO_Y          lay_info_y
#define HINT1_Y         lay_hint1_y
#define HINT2_Y         (lay_hint1_y + 1)

#define HOSTS_Y         LIST_Y
#define DRIVES_Y        LIST_Y
#define PICK_DRIVES_Y   LIST_Y       /* the drive list of the slot picker */

#define BAR_X0          0   /* the bar's > */
#define SLOT_X          2   /* slot number */
#define NAME_X          4   /* host name */
#define MODE_X          4   /* R/O, R/W */
#define FILE_X          8   /* drive's image */
#define FILE_W          (vid_cols - FILE_X)
#define STATE_X         (vid_cols - 5) /* a drive's state while mounting */
#define ENTRY_X         2   /* directory entries */
#define ENTRY_W         (vid_cols - ENTRY_X)
#define TEXT_X          1   /* info and other text */
#define TEXT_W          (vid_cols - TEXT_X)

#endif /* OSIC1P_LAYOUT_H */
