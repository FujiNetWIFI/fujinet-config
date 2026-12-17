#ifdef BUILD_ZXSPECTRUM

/**
 * @file ui.c
 * @brief The title line, WiFi status, hints and info line - ZX Spectrum.
 */

#include <string.h>
#include "../globals.h"
#include "vid.h"
#include "layout.h"
#include "ui.h"
#include "scroll.h"

#define LABEL_END 10 /* where ui_labelled's labels end */

/* The WiFi status on the last line: the network and the IP address, once read */
static bool status_read;
static char status_ssid[16], status_ip[16];

static void title_line(void)
{
  static uint8_t col;

  vid_pen = PEN_BAR;
  vid_fill(0, TITLE_Y, VID_COLS, ' ');
  col = vid_text(TEXT_X, TITLE_Y, "FujiNet ", 8, false);
  vid_pen = PEN_BAR_NAME;
  vid_text(col, TITLE_Y, "CONFIG", 6, false);

  vid_pen = status_read && !status_ssid[0] ? PEN_ALARM : PEN_BAR;
  vid_fill(0, STATUS_Y, VID_COLS, ' ');
  if (status_ssid[0])
  {
    vid_pen = PEN_BAR_NAME;
    col = vid_text(TEXT_X, STATUS_Y, status_ssid, 15, false);
    vid_pen = PEN_BAR;
    vid_text(col + 1, STATUS_Y, status_ip, 15, false);
  }
  else if (status_read)
    vid_text(TEXT_X, STATUS_Y, "WiFi not connected", 18, false);
}

void ui_frame(void)
{
  scroll_forget(VID_NONE);
  vid_begin();
  title_line();
  ui_divider(FOOT_Y, NULL, NULL);
}

void ui_title_right(uint8_t row, const char *text)
{
  static uint8_t len;

  if (!text || !*text)
    return;
  len = (uint8_t)strlen(text);
  if (len > VID_COLS - 2)
    len = VID_COLS - 2;
  vid_text(VID_COLS - 1 - len, row, text, len, false);
}

void ui_divider(uint8_t row, const char *left, const char *right)
{
  static uint8_t col;

  vid_pen = PEN_RULE;
  vid_fill(0, row, VID_COLS, G_RULE);

  vid_pen = PEN_MORE;
  if (left && *left)
  {
    col = vid_text(TEXT_X, row, " ", 1, false);
    col = vid_text(col, row, left, VID_COLS - 4, false);
    vid_put(col, row, ' ');
  }

  if (right && *right)
  {
    vid_put(VID_COLS - 2 - (uint8_t)strlen(right) - 1, row, ' ');
    vid_text(VID_COLS - 2 - (uint8_t)strlen(right), row, right, VID_COLS - 4, false);
    vid_put(VID_COLS - 2, row, ' ');
  }
}

void ui_pane(uint8_t row, const char *title)
{
  static uint8_t col;

  vid_pen = PEN_RULE;
  vid_fill(0, row, VID_COLS, G_RULE);
  vid_put(TEXT_X, row, ' ');
  vid_pen = PEN_PANE;
  col = vid_text(TEXT_X + 1, row, title, VID_COLS - 6, false);
  vid_put(col, row, ' ');
}

uint8_t ui_field_x;

void ui_prompt(const char *label)
{
  ui_info(NULL);
  vid_pen = PEN_LABEL;
  vid_text(TEXT_X, INFO_Y, label, TEXT_W, false);
  ui_field_x = TEXT_X + (uint8_t)strlen(label) + 1;
}

void ui_center(uint8_t row, const char *text)
{
  static uint8_t len, pen;

  pen = vid_pen;
  len = (uint8_t)strlen(text);
  if (len > VID_COLS)
    len = VID_COLS;
  ui_line(TEXT_X, row, NULL);
  vid_pen = pen;
  vid_text((VID_COLS - len) / 2, row, text, len, false);
}

/** A hint line, keys' names in one color and what they do in another. A
    word is a key's name while it has no lower case, from the line's start or
    a gap of two spaces until a word that has some. */
static void hint_line(uint8_t row, const char *text)
{
  static uint8_t col;
  static bool key;
  static const char *end;

  ui_line(TEXT_X, row, NULL);
  if (!text)
    return;
  col = TEXT_X;
  key = true;
  while (*text && col < VID_COLS)
  {
    if (*text == ' ')
    {
      if (text[1] == ' ')
        key = true;
      text++;
      col++;
      continue;
    }
    for (end = text; *end && *end != ' '; end++)
      if (*end >= 'a' && *end <= 'z')
        key = false;
    vid_pen = key ? PEN_KEY : PEN_HINT;
    col = vid_text(col, row, text, (uint8_t)(end - text), false);
    text = end;
  }
}

void ui_hints(const char *line1, const char *line2, const char *line3)
{
  hint_line(HINT1_Y, line1);
  hint_line(HINT2_Y, line2);
  hint_line(HINT3_Y, line3);
}

void ui_line(uint8_t col, uint8_t row, const char *text)
{
  scroll_forget(row);
  vid_pen = PEN_TEXT;
  vid_fill(0, row, VID_COLS, ' ');
  if (text)
    vid_text(col, row, text, VID_COLS - col, false);
}

void ui_info(const char *text)
{
  ui_line(TEXT_X, INFO_Y, text);
}

static void message(const char *text, uint8_t pen)
{
  ui_info(NULL);
  if (text)
  {
    while (*text == ' ')
      text++;
    vid_pen = pen;
    vid_text(TEXT_X, INFO_Y, text, TEXT_W, false);
  }
  vid_flush();
}

void ui_message(const char *text)
{
  message(text, PEN_TEXT);
}

void ui_error(const char *text)
{
  message(text, PEN_BAD);
}

uint8_t ui_labelled(uint8_t row, const char *label, const char *value)
{
  static uint8_t col;

  ui_line(TEXT_X, row, NULL);
  vid_pen = PEN_LABEL;
  col = vid_text(LABEL_END - (uint8_t)strlen(label), row, label, LABEL_END, false);
  col = vid_text(col, row, ": ", 2, false);
  vid_pen = PEN_TEXT;
  vid_text(col, row, value, VID_COLS - col, false);
  return col;
}

void ui_status(bool refresh)
{
  if (refresh)
    fuji_get_adapter_config_extended(&adapterConfigExt);

  status_read = true;
  status_ssid[0] = 0;
  if (wifiEnabled && adapterConfigExt.ssid[0])
  {
    strncpy(status_ssid, adapterConfigExt.ssid, sizeof(status_ssid) - 1);
    strncpy(status_ip, adapterConfigExt.sLocalIP, sizeof(status_ip) - 1);
  }
  title_line();
}

char *ui_num(uint32_t len, char *buf)
{
  static char digits[11];
  static uint8_t idx;

  idx = sizeof(digits) - 1;
  digits[idx] = 0;
  do
  {
    digits[--idx] = '0' + (uint8_t)(len % 10);
    len /= 10;
  } while (len && idx);
  strcpy(buf, &digits[idx]);
  return buf;
}

#endif /* BUILD_ZXSPECTRUM */
