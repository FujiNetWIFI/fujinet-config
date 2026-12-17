#ifdef BUILD_ZXSPECTRUM

/**
 * @file screen.c
 * @brief Screens - ZX Spectrum.
 *
 * Every screen is drawn whole into vid.c's buffer, which draws only what
 * differs from what is already on the screen. Lists are 32 columns by 16
 * lines, so hosts and slots take turns in the same place.
 */

#include <stdlib.h>
#include <string.h>
#include "../screen.h"
#include "../globals.h"
#include "../constants.h"
#include "../hosts_and_devices.h"
#include "../select_file.h"
#include "vid.h"
#include "zxspectrum.h"
#include "con.h"
#include "layout.h"
#include "ui.h"
#include "scroll.h"
#include "kbd.h"

extern char source_filename[];

char _visibleEntries;

static bool status_stale = true;
static bool drives_shown;
static bool more_above, more_below;
#define BUF RAM_TEXT

static const char hints_hosts1[] = "ENTER Browse  E Edit  1-8 Slot";
static const char hints_hosts2[] = "RIGHT Slots  C Info  K Card";
static const char hints_hosts3[] = "BREAK Boot slot 1  L Lobby";
static const char hints_hosts3_back[] = "B Boot  BREAK Back  L Lobby";
static const char hints_drives1[] = "E Eject  X Eject all  L Lobby";
static const char hints_drives2[] = "R Read only  W Read/write";
static const char hints_drives3[] = "LEFT Hosts  C Info  BREAK Boot";
static const char hints_drives3_back[] = "LEFT Hosts  B Boot  BREAK Back";
static const char hints_files1[] = "ENTER Open  LEFT Up  < > Page";
static const char hints_files2[] = "F Filter  C Copy";
static const char hints_files3[] = "BREAK Back to the hosts";
static const char hints_copy1[] = "ENTER Open  LEFT Up  < > Page";
static const char hints_copy2[] = "F Filter  C Copy here";
static const char hints_copy3[] = "BREAK Cancel the copy";
static const char hints_edit1[] = "ENTER Done  BREAK Cancel";
static const char hints_edit2[] = "DELETE Rub out";

/** "host:path", shortened from the left to fit w */
static const char *host_path(const char *host, const char *name, uint8_t width)
{
  static uint16_t len;

  strcpy(BUF, host);
  strcat(BUF, ":");
  strncat(BUF, name, RAM_TEXT_SIZE - strlen(BUF) - 1);
  len = strlen(BUF);
  if (len <= width)
    return BUF;
  BUF[len - width] = '.';
  BUF[len - width + 1] = '.';
  BUF[len - width + 2] = '.';
  return &BUF[len - width];
}

void screen_init(void)
{
  con_di();
  vid_init();

  ui_frame();
  ui_pane(PANE_Y, "FujiNet");
  vid_pen = PEN_TEXT;
  ui_center(10, "Contacting FujiNet...");
  vid_flush();
}

void screen_end(void)
{
}

void screen_error(const char *message)
{
  ui_error(message);
}

/** Line row cleared but for the number of slot, 1-8 */
static void slot_number(uint8_t row, uint8_t slot)
{
  ui_line(SLOT_X, row, NULL);
  vid_pen = PEN_LABEL;
  vid_put(SLOT_X, row, '1' + slot);
}

/*
 * Hosts and devices
 */

static void host_row(uint8_t slot)
{
  static uint8_t row;

  row = HOSTS_Y + slot;
  slot_number(row, slot);
  vid_pen = hostSlots[slot][0] ? PEN_TEXT : PEN_EMPTY;
  vid_text(NAME_X, row, hostSlots[slot][0] ? (const char *)hostSlots[slot] : "Empty", VID_COLS - NAME_X, false);
}

void screen_drive_row(uint8_t row, uint8_t drive)
{
  static DeviceSlot *dev;
  static bool writable;

  dev = &deviceSlots[drive];
  slot_number(row, drive);
  if (dev->hostSlot >= FUJI_MAX_HOSTS || !dev->file[0])
  {
    vid_pen = PEN_EMPTY;
    vid_text(MODE_X, row, "Empty", 5, false);
    return;
  }
  writable = (dev->mode & (FUJI_DISK_MODE_READ | FUJI_DISK_MODE_WRITE)) == FUJI_DISK_MODE_WRITE;
  vid_pen = writable ? PEN_BAD : PEN_GOOD;
  vid_text(MODE_X, row, writable ? "R/W" : "R/O", 3, false);
  vid_pen = PEN_TEXT;
  vid_text(FILE_X, row, (const char *)dev->file, FILE_W, false);
}

void screen_hosts_and_devices_host_slots(HostSlot *hosts)
{
  static uint8_t slot;

  (void)hosts;
  for (slot = 0; slot < FUJI_MAX_HOSTS; slot++)
    host_row(slot);
}

void screen_hosts_and_devices_device_slots(uint8_t row, DeviceSlot *devs, const bool *enabled)
{
  static uint8_t slot;

  (void)devs;
  (void)enabled;
  for (slot = 0; slot < FUJI_MAX_DISKS; slot++)
    screen_drive_row(row + slot, slot);
}

void screen_hosts_and_devices(HostSlot *hosts, DeviceSlot *devs, bool *enabled)
{
  (void)hosts;
  (void)devs;
  (void)enabled;
  if (status_stale)
  {
    ui_status(true);
    status_stale = false;
  }

  ui_frame();
}

void screen_hosts_and_devices_hosts(void)
{
  drives_shown = false;
  ui_pane(PANE_Y, "Host Slots");
  screen_hosts_and_devices_host_slots(hostSlots);
  ui_info(NULL);
  ui_hints(hints_hosts1, hints_hosts2,
           con_resumable() ? hints_hosts3_back : hints_hosts3);
  bar_set(HOSTS_Y, BAR_X0, FUJI_MAX_HOSTS, selected_host_slot);
}

void screen_hosts_and_devices_devices(void)
{
  drives_shown = true;
  ui_pane(PANE_Y, "Device Slots");
  screen_hosts_and_devices_device_slots(DRIVES_Y, deviceSlots, deviceEnabled);
  ui_info(NULL);
  ui_hints(hints_drives1, hints_drives2,
           con_resumable() ? hints_drives3_back : hints_drives3);
  bar_set(DRIVES_Y, BAR_X0, FUJI_MAX_DISKS, selected_device_slot);
}

void screen_hosts_and_devices_again(void)
{
  screen_hosts_and_devices(hostSlots, deviceSlots, deviceEnabled);
  if (drives_shown)
  {
    screen_hosts_and_devices_devices();
    screen_drive_path();
  }
  else
    screen_hosts_and_devices_hosts();
}

void screen_hosts_and_devices_clear_host_slot(uint_fast8_t slot)
{
  slot_number(HOSTS_Y + slot, slot);
}

void screen_edit_hints(void)
{
  ui_hints(hints_edit1, hints_edit2, NULL);
}

void screen_hosts_and_devices_edit_host_slot(uint_fast8_t slot)
{
  (void)slot;
  bar_clear(false);
  ui_info("Host name, or SD:");
  screen_edit_hints();
}

void screen_hosts_and_devices_host_slot_empty(uint_fast8_t slot)
{
  host_row(slot);
}

void screen_hosts_and_devices_eject(uint8_t drive)
{
  screen_drive_row(DRIVES_Y + drive, drive);
}

void screen_hosts_and_devices_long_filename(const char *name)
{
  static DeviceSlot *dev;

  dev = &deviceSlots[selected_device_slot];
  if (dev->hostSlot >= FUJI_MAX_HOSTS || !dev->file[0])
  {
    ui_info(NULL);
    return;
  }
  ui_info(NULL);
  scroll_start(TEXT_X, INFO_Y, TEXT_W, host_path((const char *)hostSlots[dev->hostSlot], name, 255), PEN_TEXT);
}

void screen_drive_path(void)
{
  static DeviceSlot *dev;

  dev = &deviceSlots[selected_device_slot];
  if (dev->hostSlot >= FUJI_MAX_HOSTS || !dev->file[0])
    ui_info(NULL);
  else
    hosts_and_devices_long_filename();
}

void screen_hosts_and_devices_devices_clear_all(void)
{
  ui_hints("Please wait.", NULL, NULL);
  ui_message("Ejecting every slot...");
}

/*
 * Mount & Boot
 */

void screen_mount_and_boot(void)
{
  ui_frame();
  ui_pane(PANE_Y, "Booting Slot 1");
  screen_drive_row(DRIVES_Y, 0);
  ui_info("The card is fetching it...");
  ui_hints(NULL, NULL, NULL);
  vid_flush();
}

void screen_mount_and_boot_slot(uint8_t drive, uint8_t state)
{
  static uint8_t row;

  row = DRIVES_Y + drive;
  vid_fill(STATE_X - 1, row, VID_COLS - STATE_X + 1, ' ');
  if (state == MOUNT_BUSY)
  {
    vid_pen = PEN_BUSY;
    vid_text(STATE_X, row, "...", 3, false);
  }
  else if (state == MOUNT_OK)
  {
    vid_pen = PEN_GOOD;
    vid_text(STATE_X, row, "OK", 2, false);
  }
  else
  {
    vid_pen = PEN_BAD;
    vid_text(STATE_X, row, "FAIL", 4, false);
  }
  vid_flush_rows(row, row);
}

void screen_mount_and_boot_done(const char *why)
{
  ui_error(why);
  ui_hints("Press any key to go back.", NULL, NULL);
}

/** L: Y boots the game lobby, any other key goes back */
bool screen_mount_and_boot_lobby(void)
{
  static uint8_t key;

  ui_message("Boot the game lobby?");
  ui_hints("Y Yes  N No", NULL, NULL);
  key = kbd_wait();
  return key == 'y' || key == 'Y';
}

/*
 * Select file
 */

void screen_select_file(void)
{
  ui_frame();
  ui_pane(PANE_Y, selected_host_name);
  ui_hints(copy_mode ? hints_copy1 : hints_files1, copy_mode ? hints_copy2 : hints_files2,
           copy_mode ? hints_copy3 : hints_files3);
  ui_message("Opening the host...");
}

void screen_select_file_display(char *dir, char *filter_text)
{
  static uint8_t row;

  /* The path is shortened to leave the filter room */
  ui_pane(PANE_Y, host_path(selected_host_name, dir, (filter_text && filter_text[0]) ? 14 : 26));
  if (filter_text && filter_text[0])
  {
    strcpy(BUF, "F:");
    strncat(BUF, filter_text, 10);
    vid_pen = PEN_LINK;
    ui_title_right(PANE_Y, BUF);
  }
  ui_divider(FOOT_Y, NULL, NULL);

  for (row = LIST_Y; row < LIST_Y + LIST_ROWS; row++)
    ui_line(ENTRY_X, row, NULL);

  more_above = more_below = false;
  bar_clear(false);
  vid_cursor(VID_NONE, 0);

  if (copy_mode)
  {
    strcpy(BUF, "Copy ");
    strncat(BUF, source_filename, 12);
    strcat(BUF, ": find, press C");
    ui_info(BUF);
  }
  else
    ui_info(NULL);
  ui_hints(copy_mode ? hints_copy1 : hints_files1, copy_mode ? hints_copy2 : hints_files2,
           copy_mode ? hints_copy3 : hints_files3);

  vid_flush();
}

/** A directory entry's color: folders end in a slash, links start with a plus */
static uint8_t entry_pen(const char *entry)
{
  if (entry[0] && entry[strlen(entry) - 1] == '/')
    return PEN_FOLDER;
  if (entry[0] == '+')
    return PEN_LINK;
  return PEN_TEXT;
}

void screen_select_file_display_entry(uint8_t line, const char *entry, uint16_t entryType)
{
  static char shown[ENTRY_W + 1];

  (void)entryType;
  vid_pen = entry_pen(entry);
  if (strlen(entry) > ENTRY_W)
  {
    /* Longer than the column: keep the start and the end, which has the extension */
    memcpy(shown, entry, ENTRY_W - 11);
    memcpy(&shown[ENTRY_W - 11], "...", 3);
    strcpy(&shown[ENTRY_W - 8], &entry[strlen(entry) - 8]);
    entry = shown;
  }
  vid_text(ENTRY_X, LIST_Y + line, entry, ENTRY_W, true);
  /* Each entry is a FujiNet round trip, so show them as they come */
  vid_flush_rows(0, LIST_Y + line);
}

void screen_select_file_next(void)
{
  more_below = true;
}

void screen_select_file_prev(void)
{
  more_above = true;
}

void screen_select_file_choose(char visibleEntries)
{
  _visibleEntries = visibleEntries;

  ui_divider(FOOT_Y, more_above ? "< back" : NULL, more_below ? "more >" : NULL);

  if (visibleEntries == 0)
  {
    vid_pen = PEN_EMPTY;
    vid_text(ENTRY_X, LIST_Y, "Nothing here.", ENTRY_W, true);
    bar_clear(false);
    return;
  }
  bar_set(LIST_Y, BAR_X0, visibleEntries, prev_page ? visibleEntries - 1 : 0);
}

void screen_select_file_display_long_filename(const char *entry)
{
  /* select_display_long_filename() reads 64 bytes: a name that fills them was cut short */
  if (strlen(entry) >= 64 - 2)
  {
    select_get_filename(255);
    entry = response;
  }
  scroll_start(ENTRY_X, LIST_Y + bar_get(), ENTRY_W, entry, entry_pen(entry));
}

void screen_select_file_clear_long_filename(void)
{
  scroll_stop();
}

void screen_select_file_filter(void)
{
  bar_clear(false);
  ui_prompt("Only:");
  screen_edit_hints();
}

void screen_select_file_new_type(void)
{
}

void screen_select_file_new_size(uint8_t size_key)
{
  (void)size_key;
  bar_clear(false);
}

void screen_select_file_new_custom(void)
{
}

void screen_select_file_new_name(void)
{
  ui_prompt("Name:");
  screen_edit_hints();
}

void screen_select_file_new_creating(void)
{
  ui_message("Creating it...");
}

/*
 * Select slot
 */

static char *two(uint8_t num, char *out)
{
  *out++ = '0' + num / 10;
  *out++ = '0' + num % 10;
  return out;
}

void screen_select_slot(const char *entry_data)
{
  static const FujiDirEntry *entry;
  static char *out;
  static char num[12];
  static uint8_t col;

  ui_frame();
  ui_pane(PANE_Y, host_path(selected_host_name, path, 26));

  if (create)
  {
    ui_labelled(LIST_Y, "New", path);
    ui_line(TEXT_X, LIST_Y + 1, NULL);
  }
  else
  {
    entry = (const FujiDirEntry *)entry_data;
    col = ui_labelled(LIST_Y, "File", entry->filename);

    if (entry->size >= 10240UL)
    {
      strcpy(BUF, ui_num((entry->size + 1023) >> 10, num));
      strcat(BUF, "K");
    }
    else
    {
      strcpy(BUF, ui_num(entry->size, num));
      strcat(BUF, " bytes");
    }
    strcat(BUF, "  ");

    /* Years from 1970 */
    out = ui_num(1970 + entry->modified.year, num);
    strcat(BUF, out);
    out = &BUF[strlen(BUF)];
    *out++ = '-';
    out = two(entry->modified.month, out);
    *out++ = '-';
    out = two(entry->modified.day, out);
    *out = 0;
    ui_labelled(LIST_Y + 1, "Size", BUF);
  }

  screen_hosts_and_devices_device_slots(PICK_DRIVES_Y, deviceSlots, deviceEnabled);
  if (!create && strlen(entry->filename) > VID_COLS - col)
  {
    /* The name came cut short to leave room for its size and date: read it whole
       (the directory is still open) */
    fuji_set_directory_position(pos);
    fuji_read_directory(255, 0, response);
    scroll_start(col, LIST_Y, VID_COLS - col, response, PEN_TEXT);
  }
  ui_info("Put it in which slot?");
  ui_hints(create ? "ENTER Create here" : "ENTER Read only  W Read/write",
           "E Eject  1-8 Slot", "BREAK Cancel");
  bar_set(PICK_DRIVES_Y, BAR_X0, FUJI_MAX_DISKS, selected_device_slot);
}

void screen_select_slot_choose(void)
{
}

void screen_select_slot_eject(uint8_t drive)
{
  screen_drive_row(PICK_DRIVES_Y + drive, drive);
}

/*
 * Copy
 */

void screen_destination_host_slot(char *host, char *name)
{
  ui_frame();
  ui_pane(PANE_Y, "Copy to which host?");
  screen_hosts_and_devices_host_slots(hostSlots);
  ui_info(host_path(host, name, TEXT_W));
  ui_hints("ENTER Choose  1-8 Slot", "BREAK Cancel the copy", NULL);
}

void screen_destination_host_slot_choose(void)
{
  bar_set(HOSTS_Y, BAR_X0, FUJI_MAX_HOSTS, selected_host_slot);
}

void screen_perform_copy(char *src_host, char *src_path, char *dest_host, char *dest_path)
{
  ui_frame();
  ui_pane(PANE_Y, "Copying a File");
  ui_labelled(LIST_Y + 2, "From", host_path(src_host, src_path, 18));
  ui_labelled(LIST_Y + 4, "To", host_path(dest_host, dest_path, 18));
  ui_hints(NULL, NULL, NULL);
  ui_message("Copying... it may take a while.");
}

/*
 * WiFi
 */

void screen_set_wifi_extended(AdapterConfigExtended *acx)
{
  ui_status(false);
  ui_frame();
  ui_pane(PANE_Y, "WiFi Networks");
  ui_info(acx->sMacAddress);
  ui_hints(NULL, NULL, NULL);
  ui_message("Looking for networks...");
}

void screen_set_wifi_display_ssid(char idx, SSIDInfo *ssid_info)
{
  static uint8_t row, level, idx;
  static char num[8];

  if ((uint8_t)idx >= LIST_ROWS - 1)
    return;
  row = LIST_Y + idx;

  ui_line(ENTRY_X, row, NULL);
  vid_text(ENTRY_X, row, ssid_info->ssid, 20, false);

  /* Signal strength as solid blocks, green to red, then the dBm */
  if (ssid_info->rssi > -55)
    level = 4;
  else if (ssid_info->rssi > -67)
    level = 3;
  else if (ssid_info->rssi > -78)
    level = 2;
  else
    level = 1;
  vid_pen = level > 2 ? PEN_GOOD : level == 2 ? PEN_BUSY : PEN_BAD;
  for (idx = 0; idx < 4; idx++)
    vid_put(22 + idx, row, idx < level ? G_BLOCK : ' ');
  num[0] = '-';
  ui_num(ssid_info->rssi < 0 ? -ssid_info->rssi : ssid_info->rssi, &num[1]);
  vid_pen = PEN_LABEL;
  vid_text(27, row, num, 4, false);

  vid_flush_rows(row, row);
}

void screen_set_wifi_select_network(uint8_t count)
{
  ui_line(ENTRY_X, LIST_Y + count, NULL);
  vid_pen = PEN_LABEL;
  vid_text(ENTRY_X, LIST_Y + count, "<Type a network name>", ENTRY_W, false);
  ui_info(count ? "Choose a network." : "No networks found.");
  ui_hints("ENTER Choose  R Look again", "BREAK Skip", NULL);
  bar_set(LIST_Y, BAR_X0, count + 1, 0);
}

void screen_set_wifi_custom(void)
{
  bar_clear(false);
  ui_prompt("Name:");
  screen_edit_hints();
}

void screen_set_wifi_password(void)
{
  bar_clear(false);
  ui_prompt("Password:");
  screen_edit_hints();
}

void screen_connect_wifi(NetConfig *net_config)
{
  status_stale = true;
  ui_frame();
  ui_pane(PANE_Y, "Connecting to WiFi");
  vid_pen = PEN_LABEL;
  ui_center(8, "Connecting to");
  vid_pen = PEN_TEXT;
  ui_center(10, net_config->ssid);
  ui_info(NULL);
  ui_hints("BREAK Stop", NULL, NULL);
  vid_flush();
}

void screen_show_info_extended(bool printerEnabled, AdapterConfigExtended *acx)
{
  (void)printerEnabled;

  ui_status(false);
  ui_frame();
  ui_pane(PANE_Y, "FujiNet");
  ui_labelled(LIST_Y, "SSID", acx->ssid);
  ui_labelled(LIST_Y + 1, "Hostname", acx->hostname);
  ui_labelled(LIST_Y + 2, "IP", acx->sLocalIP);
  ui_labelled(LIST_Y + 3, "Gateway", acx->sGateway);
  ui_labelled(LIST_Y + 4, "DNS", acx->sDnsIP);
  ui_labelled(LIST_Y + 5, "Netmask", acx->sNetmask);
  ui_labelled(LIST_Y + 6, "MAC", acx->sMacAddress);
  ui_labelled(LIST_Y + 7, "BSSID", acx->sBssid);
  ui_labelled(LIST_Y + 8, "Firmware", acx->fn_version);
  strcpy(BUF, GIT_VERSION);
#ifdef FNLIB_VERSION_FULL
  strcat(BUF, "  lib ");
  strcat(BUF, FNLIB_VERSION_FULL);
#endif
  ui_labelled(LIST_Y + 9, "CONFIG", BUF);
  ui_info(NULL);
  ui_hints("S Change WiFi  R Reconnect", "K Card settings",
           "Any other key: back");
}

#endif /* BUILD_ZXSPECTRUM */
