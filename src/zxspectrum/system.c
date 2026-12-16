#ifdef BUILD_ZXSPECTRUM

/**
 * @file system.c
 * @brief Booting the fetched image - ZX Spectrum.
 */

#include "fujinet-fuji.h"
#include "../system.h"
#include "../globals.h"
#include "../constants.h"
#include "ui.h"

char response[256];

/** The card resets the Spectrum into the cartridge it fetched for slot 1.
    Returns only if the card refuses. */
void system_boot(void)
{
  ui_message("Booting...");
  fuji_enable_user_rom();
  ui_message("The card could not boot it.");
}

/** No blank image to make: the card boots cartridges, which nothing writes */
bool system_create_new(uint8_t selected_host_slot, uint8_t selected_device_slot,
                       uint32_t selected_size, const char *path)
{
  (void)selected_host_slot;
  (void)selected_device_slot;
  (void)selected_size;
  (void)path;
  return false;
}

#endif /* BUILD_ZXSPECTRUM */
