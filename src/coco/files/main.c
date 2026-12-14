#include <cmoc.h>
#include "../../select_file.h"
#include "../../select_slot.h"
#include "../../perform_copy.h"
#include "../../destination_host_slot.h"
#include "../../hosts_and_devices.h"
#include "../../system.h"
#include "../coco_screen.h"
#include "../../typedefs.h"
#include "../../globals.h"
#include "../../constants.h"
#include "../launch/entry.h"

extern void runm(const char *filename);

State state;
bool backToFiles = false;
bool backFromCopy = false;

int main(void)
{
  unsigned char e = entry_take();

  if (e != ENTRY_NONE)
  {
    selected_host_slot = ENTRY_DATA->host_slot;
    selected_device_slot = ENTRY_DATA->device_slot;
  }

  screen_init();
  fuji_get_host_slots(&hostSlots[0], FUJI_MAX_HOSTS);
  strcpy(selected_host_name, (char *)hostSlots[selected_host_slot]);
  state = SELECT_FILE;
  if (e == ENTRY_IMAGE_DIR)
  {
    fuji_get_device_slots(deviceSlots, FUJI_MAX_DISKS);
    select_file_image_dir(selected_device_slot);
  }

  while (true)
  {
    fuji_get_device_slots(deviceSlots, FUJI_MAX_DISKS);
    slots_dirty = false;
    switch (state)
    {
    case SELECT_FILE:
      select_file();
      break;
    case SELECT_SLOT:
      select_slot();
      break;
    case DESTINATION_HOST_SLOT:
      destination_host_slot();
      break;
    case PERFORM_COPY:
      perform_copy();
      break;
    case DONE:
      screen_mount_and_boot();
      hosts_and_devices_done();
      fuji_set_boot_config(0);
      screen_handoff();
      system_boot();
      break;
    default:
      entry_set(ENTRY_HOSTS, selected_host_slot, selected_device_slot);
      screen_loading("Hosts and Devices");
      screen_handoff();
      remount_config_disk();
      runm(APP("MAIN"));
      break;
    }
  }

  return 0;
}
