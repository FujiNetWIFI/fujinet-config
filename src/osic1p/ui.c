#ifdef BUILD_OSIC1P

/**
 * @file ui.c
 * @brief The title line, WiFi status, hints and info line - Challenger 1P.
 */

#include <string.h>
#include "../globals.h"
#include "vid.h"
#include "layout.h"
#include "ui.h"

#define LABEL_END 6 /* where ui_item's labels end, from its column */
#define COMPACT_ROWS 16

unsigned char entries_per_page;
uint8_t lay_pane_y, lay_list_y, lay_list_rows, lay_foot_y, lay_info_y, lay_hint1_y;

/* The WiFi status, shown at the right of the title line */
static char status[50];

void ui_layout(uint8_t layout, bool color)
{
  vid_layout(layout, color);
  lay_hint1_y = vid_rows - 2;
  lay_info_y = vid_rows - 3;
  if (vid_rows < COMPACT_ROWS)
  {
    lay_pane_y = 0;
    lay_list_y = 1;
    lay_foot_y = VID_NONE;
    lay_list_rows = vid_rows - 4;
  }
  else
  {
    lay_pane_y = 1;
    lay_list_y = 2;
    lay_foot_y = vid_rows - 4;
    lay_list_rows = vid_rows - 6;
  }
  entries_per_page = lay_list_rows;
}

static void title_line(void)
{
  if (PANE_Y == TITLE_Y)
    return;
  vid_fill(0, TITLE_Y, vid_cols, ' ');
  vid_text(TEXT_X, TITLE_Y, "FUJINET CONFIG", 14);
  vid_color(TITLE_Y, COLOR_TITLE);
  ui_title_right(TITLE_Y, status);
}

void ui_frame(void)
{
  vid_begin();
  title_line();
  ui_divider(FOOT_Y);
  vid_color(INFO_Y, COLOR_INFO);
  vid_color(HINT1_Y, COLOR_HINT);
  vid_color(HINT2_Y, COLOR_HINT);
}

void ui_title_right(uint8_t row, const char *text)
{
  static uint8_t len, room;

  if (!text || !*text)
    return;
  len = (uint8_t)strlen(text);
  room = vid_cols - (row == TITLE_Y && PANE_Y != TITLE_Y ? 17 : 6);
  if (len > room)
    len = room;
  vid_text(vid_cols - 1 - len, row, text, len);
}

void ui_divider(uint8_t row)
{
  if (row >= vid_rows)
    return;
  vid_fill(0, row, vid_cols, G_RULE);
  vid_color(row, COLOR_TITLE);
}

void ui_pane(const char *title)
{
  static uint8_t col;

  vid_fill(0, PANE_Y, vid_cols, G_RULE);
  vid_color(PANE_Y, COLOR_TITLE);
  vid_put(TEXT_X, PANE_Y, ' ');
  col = vid_text(TEXT_X + 1, PANE_Y, title, vid_cols - 6);
  vid_put(col, PANE_Y, ' ');
}

void ui_page_marks(bool above, bool below)
{
  static uint8_t row, left, right;

  /* On the divider over the info line, or on the pane's line at its right end */
  row = FOOT_Y != VID_NONE ? FOOT_Y : PANE_Y;
  left = FOOT_Y != VID_NONE ? 2 : vid_cols - 4;
  right = FOOT_Y != VID_NONE ? vid_cols - 3 : vid_cols - 2;
  vid_put(left, row, above ? '<' : G_RULE);
  vid_put(right, row, below ? '>' : G_RULE);
}

uint8_t ui_field_x;

void ui_prompt(const char *label)
{
  ui_info(label);
  ui_field_x = TEXT_X + (uint8_t)strlen(label) + 1;
}

void ui_center(uint8_t row, const char *text)
{
  static uint8_t len;

  len = (uint8_t)strlen(text);
  if (len > vid_cols)
    len = vid_cols;
  ui_line(TEXT_X, row, NULL);
  vid_text((vid_cols - len) / 2, row, text, len);
}

void ui_hints(const char *line1, const char *line2)
{
  ui_line(TEXT_X, HINT1_Y, line1);
  ui_line(TEXT_X, HINT2_Y, line2);
}

void ui_line(uint8_t col, uint8_t row, const char *text)
{
  vid_fill(0, row, vid_cols, ' ');
  if (text)
    vid_text(col, row, text, vid_cols - col);
}

void ui_info(const char *text)
{
  ui_line(TEXT_X, INFO_Y, text);
}

void ui_message(const char *text)
{
  if (text)
    while (*text == ' ')
      text++;
  ui_info(text);
}

void ui_item(uint8_t col, uint8_t row, const char *label, const char *value, uint8_t width)
{
  static uint8_t pos;

  pos = col + LABEL_END - (uint8_t)strlen(label);
  vid_text(pos, row, label, LABEL_END);
  vid_text(col + LABEL_END + 1, row, value, width);
}

void ui_labelled(uint8_t row, const char *label, const char *value)
{
  ui_line(TEXT_X, row, NULL);
  ui_item(0, row, label, value, vid_cols - LABEL_END - 1);
}

const char *ui_status_text(void)
{
  return status;
}

void ui_status(bool refresh)
{
  if (refresh)
    fuji_get_adapter_config_extended(&adapterConfigExt);

  if (wifiEnabled && adapterConfigExt.ssid[0])
  {
    strncpy(status, adapterConfigExt.ssid, 32);
    status[32] = 0;
    strcat(status, " ");
    strncat(status, adapterConfigExt.sLocalIP, 15);
  }
  else
    strcpy(status, "NO WIFI");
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

#endif /* BUILD_OSIC1P */
