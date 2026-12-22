#ifdef BUILD_OSIC1P

/**
 * @file card.c
 * @brief The card's settings screen, and the layout it keeps - Challenger 1P.
 *
 * The card's RAM blocks and floppy are switched on and off by CONTROL
 * commands to the pipe, not by FujiNet calls. A block switched on answers at
 * once; one switched off goes quiet at the next reset, so CONFIG can't pull
 * its own memory out from under itself. A DIP switch forces a block off
 * whatever is saved. $D800 can't be read back, so the card also keeps the
 * screen layout and color for CONFIG: they are read before the first screen.
 */

#include <stdint.h>
#include "key_codes.h"
#include "vid.h"
#include "kbd.h"
#include "layout.h"
#include "ui.h"
#include "osic1p.h"
#include "../screen.h"

#define PIPE_CONTROL (*(volatile uint8_t *)0xC201)
#define CTL_FLUSH    0x08
#define CTL_ON       0x40
#define CTL_OFF      0x50
#define CTL_INFO     0x60
#define CTL_PREFS    0x68
#define INFO_LEN     6
#define INFO_WAIT_MS 300
#define KEEP_WAIT_MS 8000

#define PREF_48X12   0x01
#define PREF_COLOR   0x02
#define PREF_32X28   0x04

#define BLOCK_FLOPPY 0x08
#define BLOCKS       4  /* three RAM blocks and the floppy */
#define ITEM_LAYOUT  4
#define ITEM_COLOR   5
#define ITEMS        6

#define COLOR_RAM    ((volatile uint8_t *)0xD400)
#define PIA_DDRA     (*(volatile uint8_t *)0xC000)
#define PIA_CRA      (*(volatile uint8_t *)0xC001)
#define VALUE_X      (vid_cols - 5)

/* fujinet-lib's port layer */
extern int port_getc_timeout(uint16_t timeout);
extern uint16_t port_ticks(void);

static uint8_t saved, forced_off, in_force, prefs;
static uint8_t layout;
static bool color, board_630;
static const char *note;

static const char *const item_names[ITEMS] = {
  "RAM 2000-3FFF",
  "RAM 4000-5FFF",
  "RAM 6000-7FFF",
  "FLOPPY DRIVES",
  "LAYOUT",
  "COLOR",
};

static const char *const layout_names[LAYOUTS] = {"24X24", "48X12", "32X28"};
static const char *const boards_610[] = {"NONE SEEN", "RAM", "DISK", "RAM, DISK"};

/** Ask the card for its settings; false when no C1P card answers */
static bool card_info(void)
{
  static uint8_t info[INFO_LEN], idx;
  static int got;

  PIPE_CONTROL = CTL_FLUSH;
  PIPE_CONTROL = CTL_INFO;
  for (idx = 0; idx < INFO_LEN; idx++)
  {
    got = port_getc_timeout(INFO_WAIT_MS);
    if (got < 0)
      return false;
    info[idx] = (uint8_t)got;
  }
  if (info[0] != 'C' || info[1] != '1')
    return false;

  saved = info[2];
  forced_off = info[3];
  in_force = info[4];
  prefs = info[5];
  return true;
}

/* Color RAM keeps only 4 bits on a 630 board; nothing else is there */
static bool probe_630(void)
{
  static uint8_t old, low, high;

  old = COLOR_RAM[0];
  COLOR_RAM[0] = 0x05;
  low = COLOR_RAM[0] & 0x0F;
  COLOR_RAM[0] = 0x0A;
  high = COLOR_RAM[0] & 0x0F;
  COLOR_RAM[0] = old;
  return low == 0x05 && high == 0x0A;
}

/* Is there RAM that isn't the card's in this 8K block? Only ask of a block
   the card has off. */
static bool probe_ram(uint8_t block)
{
  static volatile uint8_t *cell;
  static uint8_t old, low, high;

  cell = (volatile uint8_t *)(0x2100 + ((uint16_t)block << 13));
  old = *cell;
  *cell = 0x55;
  low = *cell;
  *cell = 0xAA;
  high = *cell;
  *cell = old;
  return low == 0x55 && high == 0xAA;
}

/* Is there a 6820 at $C000? Only ask while the card's floppy is off. */
static bool probe_pia(void)
{
  static uint8_t old_ddr, old_cra, low, high;

  old_cra = PIA_CRA;
  PIA_CRA = 0;
  old_ddr = PIA_DDRA;
  PIA_DDRA = 0x5A;
  low = PIA_DDRA;
  PIA_DDRA = 0xA5;
  high = PIA_DDRA;
  PIA_DDRA = old_ddr;
  PIA_CRA = old_cra;
  return low == 0x5A && high == 0xA5;
}

static uint8_t prefs_for(uint8_t want_layout, bool want_color)
{
  static uint8_t value;

  value = want_color ? PREF_COLOR : 0;
  if (want_layout == LAYOUT_48X12)
    value |= PREF_48X12;
  else if (want_layout == LAYOUT_32X28)
    value |= PREF_32X28;
  return value;
}

void card_start(void)
{
  layout = LAYOUT_24X24;
  color = false;
  if (card_info())
  {
    if (prefs & PREF_48X12)
      layout = LAYOUT_48X12;
    else if (prefs & PREF_32X28)
      layout = LAYOUT_32X28;
    board_630 = probe_630();
    color = (prefs & PREF_COLOR) && board_630;
  }
  ui_layout(layout, color);
}

/* What one line of the settings shows */
static const char *value_text(uint8_t item)
{
  static uint8_t mask;

  if (item == ITEM_LAYOUT)
    return layout_names[layout];
  if (item == ITEM_COLOR)
    return board_630 ? (color ? "ON" : "OFF") : "NONE";
  mask = 1 << item;
  if (forced_off & mask)
    return "DIP";
  if (saved & mask)
    return "ON";
  return (in_force & mask) ? "OFF*" : "OFF";
}

static void draw(uint8_t selected)
{
  static uint8_t idx, row, found;
  static bool checked;

  ui_frame();
  ui_pane("CARD SETTINGS");

  for (idx = 0; idx < ITEMS; idx++)
  {
    row = LIST_Y + idx;
    vid_put(SLOT_X, row, '1' + idx);
    vid_text(NAME_X, row, item_names[idx], vid_cols - NAME_X);
    vid_text(VALUE_X, row, value_text(idx), 5);
  }

  /* The boards a real 610 would add, which the card's own parts hide */
  found = 0;
  checked = false;
  for (idx = 0; idx < 3; idx++)
    if (!(in_force & (1 << idx)))
    {
      checked = true;
      if (probe_ram(idx))
        found = 1;
    }
  if (!(in_force & BLOCK_FLOPPY))
  {
    checked = true;
    if (probe_pia())
      found |= 2;
  }
  ui_item(0, LIST_Y + ITEMS, "630", board_630 ? "COLOR BOARD" : "NOT SEEN", vid_cols - 7);
  ui_item(0, LIST_Y + ITEMS + 1, "610", checked ? boards_610[found] : "UNKNOWN", vid_cols - 7);
  bar_set(LIST_Y, BAR_X0, ITEMS, selected);

  ui_info(note);
  note = NULL;
  ui_hints("RET CHANGE U/D MOVE", "* ON TILL RESET ESC");
}

/** Switch a block on now and for every reset, or off from the next reset */
static void toggle_block(uint8_t block)
{
  static uint8_t mask;

  mask = 1 << block;
  if (forced_off & mask)
    note = "DIP SWITCH HOLDS IT OFF";
  else if (saved & mask)
  {
    PIPE_CONTROL = CTL_OFF | mask;
    note = "OFF FROM THE NEXT RESET";
  }
  else
  {
    PIPE_CONTROL = CTL_ON | mask;
    note = "ON NOW AND AT RESET";
  }
}

/* Show a new layout or color and keep it only on RET: a screen the display
   can't show would otherwise have no way back */
static void try_change(uint8_t new_layout, bool new_color)
{
  static uint8_t key;
  static uint16_t start;

  ui_layout(new_layout, new_color);
  ui_frame();
  ui_pane("KEEP THIS?");
  ui_center(LIST_Y + 1, layout_names[new_layout]);
  ui_hints("RET KEEPS IT", "ESC OR WAIT: UNDO");

  key = 0;
  start = port_ticks();
  while (key != KEY_RETURN && key != KEY_ESCAPE && (uint16_t)(port_ticks() - start) < KEEP_WAIT_MS)
    key = kbd_get();

  if (key == KEY_RETURN)
  {
    layout = new_layout;
    color = new_color;
    PIPE_CONTROL = CTL_PREFS | prefs_for(layout, color);
  }
  else
    ui_layout(layout, color);
}

static void activate(uint8_t item)
{
  if (item < BLOCKS)
    toggle_block(item);
  else if (item == ITEM_LAYOUT)
    try_change((layout + 1) % LAYOUTS, color);
  else if (board_630)
    try_change(layout, !color);
  else
    note = "NO 630 BOARD SEEN";
}

void card_settings(void)
{
  static uint8_t key, selected;

  selected = 0;
  if (!card_info())
  {
    ui_message("NO C1P CARD ANSWERED.");
    kbd_wait();
    return;
  }
  board_630 = probe_630();

  for (;;)
  {
    draw(selected);
    key = kbd_cmd(kbd_wait());
    switch (key)
    {
    case 'U':
      if (selected)
        selected--;
      break;
    case 'D':
    case KEY_LINEFEED:
      if (selected < ITEMS - 1)
        selected++;
      break;
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
      selected = key - '1';
      break;
    case KEY_RETURN:
    case KEY_SPACE:
      activate(selected);
      if (!card_info())
        return;
      break;
    case KEY_ESCAPE:
      return;
    }
  }
}

#endif /* BUILD_OSIC1P */
