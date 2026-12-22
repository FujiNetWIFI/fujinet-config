#ifdef BUILD_OSIC1P

/**
 * @file system.c
 * @brief Booting the mounted image and creating disk images - TRS-80 Model I.
 */

#include <string.h>
#include "../system.h"
#include "../globals.h"
#include "../constants.h"
#include "con.h"
#include "ui.h"

/* Also where a new disk's request is built */
char response[sizeof(NewDisk)];

/** Slot 1 is drive A, which the ROM boots from. */
void system_boot(void)
{
  ui_message("BOOTING...");
  con_boot();
}

bool system_create_new(uint8_t selected_host_slot, uint8_t selected_device_slot,
                       uint32_t selected_size, const char *path)
{
  NewDisk *new_disk = (NewDisk *)response;

  (void)selected_size;
  memset(new_disk, 0, sizeof(NewDisk));
  /* .65d: 40 tracks of 9 256-byte blocks, left blank for OS-65D to format */
  new_disk->numSectors = 40 * 9;
  new_disk->sectorSize = 256;
  new_disk->hostSlot = selected_host_slot;
  new_disk->deviceSlot = selected_device_slot;
  strncpy(new_disk->filename, path, sizeof(new_disk->filename) - 1);

  return fuji_create_new(new_disk);
}

#endif /* BUILD_OSIC1P */
