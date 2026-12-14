/**
 * Open the file browser on a mounted image's folder
 */

#include <fujinet-fuji.h>
#include "select_file.h"
#include "image_dir.h"
#include "compat.h"
#include "globals.h"

// select_file() reopens source_path when backToFiles is set; PMD 85 keeps path instead.
bool select_file_image_dir(unsigned char ds)
{
  if (!image_dir(ds, source_path))
    return false;
  strcpy(path, source_path);
  filter[0] = 0;
  return true;
}
