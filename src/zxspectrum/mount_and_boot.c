#ifdef BUILD_ZXSPECTRUM

/**
 * @file mount_and_boot.c
 * @brief Mount & Boot - ZX Spectrum.
 *
 * Only slot 1 is mounted: mounting a slot has the FujiNet send its image to
 * the card, which keeps one. Once the card has it, the card resets the
 * Spectrum into it.
 */

#include "fujinet-fuji.h"
#include "../mount_and_boot.h"
#include "../globals.h"
#include "../constants.h"
#include "../screen.h"
#include "../system.h"
#include "zxspectrum.h"
#include "kbd.h"
#include "ui.h"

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

/** The game lobby: there is none for the Spectrum yet */
void mount_and_boot_lobby(void)
{
  ui_error("The lobby is not ready yet.");
}

#endif /* BUILD_ZXSPECTRUM */
