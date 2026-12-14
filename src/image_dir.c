/**
 * Folder of a mounted image
 */

#include <fujinet-fuji.h>
#include "image_dir.h"
#include "compat.h"
#include "constants.h"
#include "globals.h"

// Select slot ds's host, copy the folder its image came from into dir and head for the browser.
bool image_dir(unsigned char ds, char *dir)
{
  char *p;

  if (deviceSlots[ds].file[0] == 0)
    return false;
  selected_device_slot = ds;
  selected_host_slot = deviceSlots[ds].hostSlot;
  strcpy(selected_host_name, (char *)hostSlots[selected_host_slot & (FUJI_MAX_HOSTS - 1)]);
  if (selected_host_name[0] == 0)
    return false;

  // Keep up to the last '/' if it fits in a path; otherwise open the root.
  fuji_get_device_filename(ds, response);
  p = strrchr(response, '/');
  if (response[0] != '/' || p == NULL || p >= response + PATH_SIZE - 1)
    p = response;
  p[1] = 0;
  response[0] = '/';

  strcpy(dir, response);
  backToFiles = true;
  state = SELECT_FILE;
  return true;
}
