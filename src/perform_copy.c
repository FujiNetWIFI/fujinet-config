/**
 * Perform Copy operation
 */

#include "perform_copy.h"
#include "typedefs.h"
#include "compat.h"
#include "screen.h"
#include "globals.h"

extern char source_filename[128];

unsigned char copy_host_slot;
char copySpec[256];

/* "|" as a byte: cc65's osic1p target would send a "|" literal as $7D */
static const char copy_separator[] = {0x7C, 0};

extern bool copy_mode;

void perform_copy(void)
{
  /*
   * source_filename can be a full relative path (e.g. when the source
   * was picked from a recursive filter search like "!Carnival"). The
   * destination is the directory the user navigated to (path) plus only
   * the basename of the source, so strip any leading directory portion.
   */
  char *base = strrchr(source_filename, '/');
  if (base != NULL)
    base++;
  else
    base = source_filename;

  strcpy(copySpec, source_path);
  strcat(copySpec, copy_separator);
  strcat(copySpec, path);
  strcat(copySpec, base);

  screen_perform_copy((char *)hostSlots[copy_host_slot],(char *)source_path,(char *)hostSlots[selected_host_slot],(char *)path);

  /**
   * NOTE: On the Fuji, command 0xD8 (copy file) expects the slots to
   * be 1-8, not 0-7 like most things.  That's why we add one, since
   * config is tracking the slots as 0-7
   */
#ifdef BUILD_ATARI
  /*
   * The Atari fujinet-lib fuji_copy_file() takes the slots 0-based and
   * does the +1 itself (it documents "fujinet tracks 1-8, we do 0-7")
   * before writing DAUX1/DAUX2, which the SIO firmware then decrements
   * back. Adding one here too would double-increment and copy from/to
   * the wrong host slot, so hand it the raw 0-based slots.
   */
  fuji_copy_file(copy_host_slot, selected_host_slot, copySpec);
#else
  fuji_copy_file(copy_host_slot + 1, selected_host_slot + 1, copySpec);
#endif

  copy_mode = false;
  
  state=SELECT_FILE;
  backFromCopy = true;
}
