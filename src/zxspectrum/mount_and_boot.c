#ifdef BUILD_ZXSPECTRUM

/**
 * @file mount_and_boot.c
 * @brief Mount & Boot - ZX Spectrum.
 *
 * Only slot 1 is mounted: mounting a slot has the FujiNet send its image to
 * the card, which keeps one. Once the card has it, the card resets the
 * Spectrum into it.
 */

#include <string.h>
#include "fujinet-fuji.h"
#include "../mount_and_boot.h"
#include "../globals.h"
#include "../constants.h"
#include "../screen.h"
#include "../system.h"
#include "zxspectrum.h"
#include "kbd.h"
#include "ui.h"

/* The game lobby, on TNFS; make LOBBY_HOST=<host> LOBBY_PATH=<path> moves it */
#ifndef LOBBY_HOST
#define LOBBY_HOST "apps.irata.online"
#endif
#ifndef LOBBY_PATH
#define LOBBY_PATH "/zx-spectrum/lobby.rom"
#endif

void mount_and_boot(void)
{
  static uint8_t mode_bits, state;
  static DeviceSlot *slot;
  static const char *why;
  static FujiUserRomProgress progress;

  why = "Slot 1 could not be booted.";
  screen_mount_and_boot();
  slot = &deviceSlots[0];
  screen_mount_and_boot_slot(0, MOUNT_BUSY);
  mode_bits = slot->mode & (FUJI_DISK_MODE_READ | FUJI_DISK_MODE_WRITE);
  if (fuji_mount_host_slot(slot->hostSlot)
      && fuji_mount_disk_image(0, mode_bits ? mode_bits : FUJI_DISK_MODE_READ))
  {
    state = fuji_user_rom_status(&progress);
    if (state == FUJI_USER_ROM_READY)
    {
      screen_mount_and_boot_slot(0, MOUNT_OK);
      system_boot();
    }
    /* The FujiNet sends the image before it answers the mount, so nothing came:
       no card ROM takes the file */
    else if (state == FUJI_USER_ROM_LOADING)
      why = "No boot image in slot 1.";
  }

  screen_mount_and_boot_slot(0, MOUNT_FAIL);
  screen_mount_and_boot_done(why);
  kbd_wait();
}

/** The game lobby: LOBBY_HOST in the host slot that has it, else in the last
    one (as the lobby does with a game's), and slot 1 at LOBBY_PATH; then
    booted like slot 1 */
void mount_and_boot_lobby(void)
{
  static uint8_t slot;
  static char *host;

  if (!screen_mount_and_boot_lobby())
  {
    screen_hosts_and_devices_again();
    return;
  }

  /* A char pointer: sccz80 steps a HostSlot pointer by one byte, and reads
     through it as if it held a pointer */
  host = (char *)hostSlots[0];
  for (slot = 0; slot < FUJI_MAX_HOSTS - 1; slot++)
  {
    if (strcmp(host, LOBBY_HOST) == 0)
      break;
    host += sizeof(HostSlot);
  }
  if (strcmp(host, LOBBY_HOST) != 0)
  {
    strcpy(host, LOBBY_HOST);
    fuji_put_host_slots(&hostSlots[0], FUJI_MAX_HOSTS);
  }

  /* The FujiNet reads a whole MAX_FILENAME_LEN buffer, not just the string */
  strcpy(response, LOBBY_PATH);
  fuji_set_device_filename(FUJI_DISK_MODE_READ, slot, 0, response);
  deviceSlots[0].hostSlot = slot;
  deviceSlots[0].mode = FUJI_DISK_MODE_READ;
  strcpy((char *)deviceSlots[0].file, LOBBY_PATH);
  slots_dirty = true;

  mount_and_boot();
  screen_hosts_and_devices_again();
}

#endif /* BUILD_ZXSPECTRUM */
