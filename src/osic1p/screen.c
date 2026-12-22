#ifdef BUILD_OSIC1P

/**
 * @file screen.c
 * @brief Screens - Challenger 1P.
 *
 * Every screen is drawn whole into vid.c's buffer, which writes only what
 * differs from what is already on the screen. The narrowest layout is 24
 * columns, so texts are short and the full names go on the info line.
 */

#include <stdlib.h>
#include <string.h>
#include "../screen.h"
#include "../globals.h"
#include "../constants.h"
#include "../hosts_and_devices.h"
#include "vid.h"
#include "osic1p.h"
#include "con.h"
#include "layout.h"
#include "ui.h"

/* fujinet-lib's port layer, to drop a reply nobody asked for (below) */
extern int port_getc_timeout(uint16_t timeout);

extern char source_filename[];
#include "../connect_wifi.h"   /* nc, the network config */

char _visibleEntries;

static bool status_stale = true;
static bool drives_shown;
static bool more_above, more_below;
static char buf[128];

static const char hints_hosts1[] = "RET OPEN E EDIT 1-8";
static const char hints_hosts2[] = "P DRIVES C WIFI K CARD";
static const char hints_drives1[] = "R R/O W R/W E EJECT";
static const char hints_drives2[] = "X ALL P HOSTS ESC BOOT";
static const char hints_files1[] = "RET OPEN B UP ,/. PAGE";
static const char hints_files2[] = "F FILTER N NEW C COPY";
static const char hints_copy1[] = "RET OPEN B UP ,/. PAGE";
static const char hints_copy2[] = "C COPY HERE ESC STOP";
static const char hints_edit1[] = "RET DONE ESC CANCEL";
static const char hints_edit2[] = "RUB OUT DELETES";

/** "host:path", shortened from the left to fit width */
static const char *host_path(const char *host, const char *name, uint8_t width)
{
  static uint16_t len;

  strcpy(buf, host);
  strcat(buf, ":");
  strncat(buf, name, sizeof(buf) - strlen(buf) - 1);
  len = strlen(buf);
  if (len <= width)
    return buf;
  buf[len - width] = '.';
  buf[len - width + 1] = '.';
  buf[len - width + 2] = '.';
  return &buf[len - width];
}

void screen_init(void)
{
  card_start();

  ui_frame();
  ui_pane("FUJINET");
  ui_center(LIST_Y + LIST_ROWS / 2, "CONTACTING FUJINET...");
}

void screen_end(void)
{
}

/* A message too long for the info line goes on to the first hint line */
void screen_error(const char *message)
{
  static uint8_t cut;

  while (*message == ' ')
    message++;
  cut = vid_cols - 1;
  if (strlen(message) > cut)
  {
    while (cut && message[cut] != ' ')
      cut--;
    if (!cut)
      cut = vid_cols - 1;
    ui_line(TEXT_X, HINT1_Y, message + cut + 1);
  }
  ui_line(TEXT_X, INFO_Y, NULL);
  vid_text(TEXT_X, INFO_Y, message, cut);
}

/*
 * Hosts and devices
 */

static void host_row(uint8_t slot)
{
  static uint8_t row;

  row = HOSTS_Y + slot;
  ui_line(SLOT_X, row, NULL);
  vid_put(SLOT_X, row, '1' + slot);
  vid_text(NAME_X, row, hostSlots[slot][0] ? (const char *)hostSlots[slot] : "Empty",
           vid_cols - NAME_X);
}

void screen_drive_row(uint8_t row, uint8_t drive)
{
  static DeviceSlot *dev;

  dev = &deviceSlots[drive];
  ui_line(SLOT_X, row, NULL);
  vid_put(SLOT_X, row, '1' + drive);
  if (dev->hostSlot >= FUJI_MAX_HOSTS || !dev->file[0])
  {
    vid_text(MODE_X, row, "Empty", 5);
    return;
  }
  vid_text(MODE_X, row, (dev->mode & (FUJI_DISK_MODE_READ | FUJI_DISK_MODE_WRITE)) == FUJI_DISK_MODE_WRITE ? "R/W" : "R/O", 3);
  vid_text(FILE_X, row, (const char *)dev->file, FILE_W);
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

/* With no title line, the WiFi status shares the pane's line */
static void pane_status(void)
{
  if (PANE_Y == TITLE_Y)
    ui_title_right(PANE_Y, ui_status_text());
}

void screen_hosts_and_devices_hosts(void)
{
  drives_shown = false;
  ui_pane("HOST SLOTS");
  pane_status();
  screen_hosts_and_devices_host_slots(hostSlots);
  ui_info("ESC MOUNTS AND BOOTS");
  ui_hints(hints_hosts1, hints_hosts2);
  bar_set(HOSTS_Y, BAR_X0, FUJI_MAX_HOSTS, selected_host_slot);
}

void screen_hosts_and_devices_devices(void)
{
  drives_shown = true;
  ui_pane("DRIVE SLOTS");
  pane_status();
  screen_hosts_and_devices_device_slots(DRIVES_Y, deviceSlots, deviceEnabled);
  ui_info(NULL);
  ui_hints(hints_drives1, hints_drives2);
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
  ui_line(SLOT_X, HOSTS_Y + slot, NULL);
  vid_put(SLOT_X, HOSTS_Y + slot, '1' + slot);
}

void screen_edit_hints(void)
{
  ui_hints(hints_edit1, hints_edit2);
}

void screen_hosts_and_devices_edit_host_slot(uint_fast8_t slot)
{
  (void)slot;
  bar_clear(false);
  ui_info("HOST NAME OR SD:");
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
  ui_info(host_path((const char *)hostSlots[dev->hostSlot], name, TEXT_W));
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
  ui_hints("PLEASE WAIT.", NULL);
  ui_message("EJECTING ALL DRIVES...");
}

/*
 * Mount & Boot
 */

void screen_mount_and_boot(void)
{
  ui_frame();
  ui_pane("MOUNTING DRIVES");
  screen_hosts_and_devices_device_slots(DRIVES_Y, deviceSlots, deviceEnabled);
  ui_info("MOUNTING THE DRIVES...");
  ui_hints(NULL, NULL);
}

void screen_mount_and_boot_slot(uint8_t drive, uint8_t state)
{
  static uint8_t row;

  row = DRIVES_Y + drive;
  vid_fill(STATE_X - 1, row, vid_cols - STATE_X + 1, ' ');
  if (state == MOUNT_BUSY)
    vid_text(STATE_X, row, "...", 3);
  else if (state == MOUNT_OK)
    vid_text(STATE_X, row, "OK", 2);
  else
    vid_text(STATE_X, row, "FAIL", 4);
}

void screen_mount_and_boot_done(uint8_t failed)
{
  if (failed)
  {
    ui_info(boot_ready ? "A DRIVE DID NOT MOUNT." : "SLOT 1 DID NOT MOUNT.");
    ui_hints(boot_ready ? "ANY KEY TO BOOT." : "ANY KEY TO GO BACK.", NULL);
    return;
  }
  ui_info("BOOTING FROM SLOT 1...");
}

/*
 * Select file
 */

void screen_select_file(void)
{
  ui_frame();
  ui_pane(selected_host_name);
  ui_hints(copy_mode ? hints_copy1 : hints_files1, copy_mode ? hints_copy2 : hints_files2);
  ui_message("OPENING THE HOST...");
}

void screen_select_file_display(char *dir, char *filter_text)
{
  static uint8_t row;
  static bool filtered;

  filtered = filter_text && filter_text[0];
  /* The path is shortened to leave the filter room */
  ui_pane(host_path(selected_host_name, dir, filtered ? vid_cols / 2 - 2 : vid_cols - 8));
  if (filtered)
  {
    strcpy(buf, "F:");
    strncat(buf, filter_text, vid_cols / 2 - 6);
    ui_title_right(PANE_Y, buf);
  }
  ui_divider(FOOT_Y);

  for (row = LIST_Y; row < LIST_Y + LIST_ROWS; row++)
    ui_line(ENTRY_X, row, NULL);

  more_above = more_below = false;
  bar_clear(false);
  vid_cursor(VID_NONE, 0);

  if (copy_mode)
  {
    strcpy(buf, "COPY: ");
    strncat(buf, source_filename, 100);
    ui_info(buf);
  }
  else
    ui_info("ESC BACK TO THE HOSTS");
  ui_hints(copy_mode ? hints_copy1 : hints_files1, copy_mode ? hints_copy2 : hints_files2);

}

void screen_select_file_display_entry(uint8_t line, const char *entry, uint16_t entryType)
{
  (void)entryType;
  ui_line(ENTRY_X, LIST_Y + line, entry);
  /* Each entry is a FujiNet round trip, so show them as they come */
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

  ui_page_marks(more_above, more_below);

  if (visibleEntries == 0)
  {
    ui_line(ENTRY_X, LIST_Y, "NOTHING HERE.");
    bar_clear(false);
    return;
  }
  bar_set(LIST_Y, BAR_X0, visibleEntries, prev_page ? visibleEntries - 1 : 0);
}

void screen_select_file_display_long_filename(const char *entry)
{
  (void)entry;
}

void screen_select_file_clear_long_filename(void)
{
}

void screen_select_file_filter(void)
{
  bar_clear(false);
  ui_prompt("FILTER:");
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
  ui_prompt("NEW NAME:");
  ui_hints("A .65D DISK IMAGE.", "RET DONE ESC CANCEL");
}

void screen_select_file_new_creating(void)
{
  ui_message("CREATING THE DISK...");
}

/*
 * Select slot
 */

void screen_select_slot(const char *entry_data)
{
  static const FujiDirEntry *entry;

  ui_frame();

  if (create)
  {
    ui_pane(path);
    ui_info("NEW DISK");
  }
  else
  {
    entry = (const FujiDirEntry *)entry_data;
    ui_pane(entry->filename);

    ui_info(strcat(ui_num((entry->size + 1023) >> 10, buf), "K"));
  }

  screen_hosts_and_devices_device_slots(PICK_DRIVES_Y, deviceSlots, deviceEnabled);
  ui_hints(create ? "RET CREATE E EJECT" : "RET R/O W R/W E EJECT",
           "1-8 SLOT ESC CANCEL");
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
  ui_pane("COPY TO HOST");
  screen_hosts_and_devices_host_slots(hostSlots);
  ui_info(host_path(host, name, TEXT_W));
  ui_hints("RET CHOOSE 1-8 SLOT", "ESC CANCEL THE COPY");
}

void screen_destination_host_slot_choose(void)
{
  bar_set(HOSTS_Y, BAR_X0, FUJI_MAX_HOSTS, selected_host_slot);
}

void screen_perform_copy(char *src_host, char *src_path, char *dest_host, char *dest_path)
{
  ui_frame();
  ui_pane("COPYING A FILE");
  ui_labelled(LIST_Y + 1, "FROM", host_path(src_host, src_path, vid_cols - 8));
  ui_labelled(LIST_Y + 3, "TO", host_path(dest_host, dest_path, vid_cols - 8));
  ui_hints(NULL, NULL);
  ui_message("COPYING... PLEASE WAIT.");
}

/*
 * WiFi
 */

void screen_set_wifi_extended(AdapterConfigExtended *acx)
{
  (void)acx;
  ui_status(false);
  ui_frame();
  ui_pane("WIFI NETWORKS");
  ui_hints(NULL, NULL);
  ui_message("LOOKING FOR NETWORKS...");
}

void screen_set_wifi_display_ssid(char net_idx, SSIDInfo *ssid_info)
{
  static uint8_t row, level, blk, blocks_x;

  if ((uint8_t)net_idx >= LIST_ROWS - 1)
    return;
  row = LIST_Y + net_idx;
  blocks_x = vid_cols - 5;

  ui_line(ENTRY_X, row, NULL);
  vid_text(ENTRY_X, row, ssid_info->ssid, blocks_x - ENTRY_X - 1);

  /* Signal strength as solid blocks */
  if (ssid_info->rssi > -55)
    level = 4;
  else if (ssid_info->rssi > -67)
    level = 3;
  else if (ssid_info->rssi > -78)
    level = 2;
  else
    level = 1;
  for (blk = 0; blk < 4; blk++)
    vid_put(blocks_x + blk, row, blk < level ? G_BLOCK : ' ');
}

void screen_set_wifi_select_network(uint8_t count)
{
  ui_line(ENTRY_X, LIST_Y + count, "<ENTER A NAME>");
  ui_info(count ? "CHOOSE A NETWORK." : "NO NETWORKS FOUND.");
  ui_hints("RET CHOOSE U/D MOVE", "R LOOK AGAIN ESC SKIP");
  bar_set(LIST_Y, BAR_X0, count + 1, 0);
}

void screen_set_wifi_custom(void)
{
  bar_clear(false);
  ui_prompt("NETWORK:");
  screen_edit_hints();
}

void screen_set_wifi_password(void)
{
  bar_clear(false);
  ui_prompt("PASSWORD:");
  screen_edit_hints();
}

void screen_connect_wifi(NetConfig *net_config)
{
  /* A failed SET SSID can leave a second NAK on its way from the FujiNet;
     taken now, it can't answer the next call */
  while (port_getc_timeout(10) >= 0)
    ;

  status_stale = true;
  ui_frame();
  ui_pane("CONNECTING TO WIFI");
  ui_center(LIST_Y + 2, "CONNECTING TO");
  ui_center(LIST_Y + 4, net_config->ssid);
  ui_info(NULL);
  ui_hints("ESC STOPS", NULL);
}

/* Item idx of the info screen: one column, or two on the 48-column screen */
static void info_item(uint8_t idx, const char *label, const char *value)
{
  if (vid_cols >= 48)
    ui_item(idx < 5 ? 0 : 24, LIST_Y + idx % 5, label, value, 17);
  else
    ui_labelled(LIST_Y + idx, label, value);
}

void screen_show_info_extended(bool printerEnabled, AdapterConfigExtended *acx)
{
  (void)printerEnabled;

  ui_status(false);
  ui_frame();
  ui_pane("FUJINET");
  info_item(0, "SSID", acx->ssid);
  info_item(1, "HOST", acx->hostname);
  info_item(2, "IP", acx->sLocalIP);
  info_item(3, "GATE", acx->sGateway);
  info_item(4, "DNS", acx->sDnsIP);
  info_item(5, "MASK", acx->sNetmask);
  info_item(6, "MAC", acx->sMacAddress);
  info_item(7, "BSSID", acx->sBssid);
  info_item(8, "FW", acx->fn_version);
  strcpy(buf, GIT_VERSION);
#ifdef FNLIB_VERSION_FULL
  strcat(buf, " LIB ");
  strcat(buf, FNLIB_VERSION_FULL);
#endif
  info_item(9, "CFG", buf);
  ui_info(NULL);
  ui_hints("S WIFI R RECONNECT", "K CARD ANY KEY: BACK");
}

#endif /* BUILD_OSIC1P */
