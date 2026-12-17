#ifdef BUILD_ZXSPECTRUM

/**
 * @file card.c
 * @brief The card's settings screen - ZX Spectrum.
 *
 * The card keeps four settings in its flash. A DIP switch can force one off
 * whatever is saved. A change takes at once, except SpectraNet, which the card
 * starts at the next power on.
 */

#include "key_codes.h"
#include "vid.h"
#include "kbd.h"
#include "layout.h"
#include "ui.h"
#include "zxspectrum.h"
#include "../screen.h"

#define SETTINGS 4
#define STATE_COL 21

static const char *const names[SETTINGS] = {
  "% statements",
  "ZX Printer port",
  "Kempston joystick",
  "SpectraNet",
};

static const uint8_t bits[SETTINGS] = {
  SET_STATEMENTS,
  SET_ZXPRINTER,
  SET_KEMPSTON,
  SET_SPECTRANET,
};

static void draw(uint8_t settings, uint8_t forced)
{
  static uint8_t idx, row;

  ui_frame();
  ui_pane(PANE_Y, "Card Settings");
  for (idx = 0; idx < SETTINGS; idx++)
  {
    row = LIST_Y + idx;
    ui_line(TEXT_X, row, names[idx]);
    if (forced & bits[idx])
    {
      vid_pen = PEN_FORCED;
      vid_text(STATE_COL, row, "Forced off", 10, false);
    }
    else
    {
      vid_pen = (settings & bits[idx]) ? PEN_GOOD : PEN_OFF;
      vid_text(STATE_COL, row, (settings & bits[idx]) ? "On" : "Off", 3, false);
    }
  }
  ui_info("SpectraNet starts at power on.");
  ui_hints("ENTER Turn on or off", "UP DOWN Choose", "BREAK Back");
}

void card_settings(void)
{
  static uint8_t idx, key, settings, forced;

  idx = 0;
  for (;;)
  {
    settings = mailbox_peek(MB_SETTINGS);
    forced = mailbox_peek(MB_FORCED);
    draw(settings, forced);
    bar_set(LIST_Y, BAR_X0, SETTINGS, idx);
    key = kbd_wait();
    idx = bar_get();
    switch (key)
    {
    case KEY_UP_ARROW:
      if (idx)
        idx--;
      break;
    case KEY_DOWN_ARROW:
      if (idx < SETTINGS - 1)
        idx++;
      break;
    case KEY_RETURN:
    case KEY_SPACE:
      if (forced & bits[idx])
        ui_error("A DIP switch holds it off.");
      else if (settings & bits[idx])
        card_command(CARD_SETTINGS, 0, bits[idx]);
      else
        card_command(CARD_SETTINGS, bits[idx], 0);
      break;
    case KEY_ESCAPE:
      screen_hosts_and_devices_again();
      return;
    }
  }
}

#endif /* BUILD_ZXSPECTRUM */
