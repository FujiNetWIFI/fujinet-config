/**
 * Select file from Host Slot
 */

#include <fujinet-fuji.h>
#include "select_file.h"
#include "screen.h"
#include "constants.h"
#include "compat.h"
#include "globals.h"
#include "input.h"

SFSubState sf_subState;
char path[224];
char filter[32] = "";
char source_path[224];
char source_filter[32];
char source_filename[128];
DirectoryPosition pos = 0;
DirectoryPosition old_pos = 0;
bool dir_eof = false;
bool quick_boot = false;
unsigned long selected_size = 0;
unsigned char entry_size[ENTRIES_PER_PAGE];
unsigned short entry_timer = ENTRY_TIMER_DUR;
bool long_entry_displayed = false;
bool copy_mode = false;
bool prev_page = false;

extern unsigned char copy_host_slot;
extern bool backToFiles;
extern bool backFromCopy;

void select_file_init(void)
{
  if (copy_mode == true)
  {
    strncpy(source_path, path, 224);
    strncpy(source_filter, filter, 32);
  }

  fuji_close_directory();
  pos = 0;
  memset(entry_size, 0, ENTRIES_PER_PAGE);

  // clear path and filter
#ifdef BUILD_PMD85
  if ( !backToFiles ) {
    memset(path, 0, 224);
    path[0] = '/';
    memset(filter, 0, 32);
  }
#else
  memset(path, 0, 224);
  path[0] = '/';
  if ( !backToFiles ) {
    memset(filter, 0, 32);
  }
#endif

  sf_subState = SF_DISPLAY;
  quick_boot = dir_eof = prev_page = false;
  screen_select_file();
}

unsigned char select_file_display(void)
{
  char visibleEntries = 0;
  char i;

  if (!fuji_mount_host_slot(selected_host_slot))
  {
    screen_error("  COULD NOT MOUNT HOST SLOT.");
    sf_subState = SF_DONE;
    state = HOSTS_AND_DEVICES;
    return 0;
  }

  screen_select_file_display(path, filter);

  if (!fuji_open_directory_filter(selected_host_slot, path, filter))
  {
    screen_error("  COULD NOT OPEN DIRECTORY.");
    sf_subState = SF_DONE;
    state = HOSTS_AND_DEVICES;
    return 0;
  }

  if (pos > 0)
    fuji_set_directory_position(pos);

  for (i = 0; i < ENTRIES_PER_PAGE; i++)
  {
    fuji_read_directory(DIR_MAX_LEN, 0, response);
#ifdef BUILD_ADAM
#define FUDGE_OFFSET 2
#else
#define FUDGE_OFFSET 1
#endif
    if (response[FUDGE_OFFSET] == FUJI_DIR_EOF) // I am truly ashamed of this, and will fix someday -thom
    {
      dir_eof = true;
      break;
    }
    else
    {
      entry_size[i] = (unsigned char)strlen(response);
      visibleEntries++; // could filter on response[0] to deal with message entries like on FUJINET.PL
      screen_select_file_display_entry(i, response, 0);
    }
  }

  // Do one more read to check EOF
  fuji_read_directory(DIR_MAX_LEN, 0, response);
  if (response[FUDGE_OFFSET] == FUJI_DIR_EOF)
    dir_eof = true;

  fuji_close_directory();

  if (pos > 0)
    screen_select_file_prev();

  if (dir_eof != true)
    screen_select_file_next();

  sf_subState = SF_CHOOSE;
  return visibleEntries;
}

void select_file_set_source_filename(void)
{
  char entry[128];

  fuji_open_directory_filter(selected_host_slot, path, filter);
  fuji_set_directory_position(pos);
  fuji_read_directory(128, 0, entry);
  strcat(path, entry);
  strcpy(source_filename, entry);
}

void select_display_long_filename(void)
{
#ifndef _CMOC_VERSION_
#ifdef BUILD_ATARI
  if ((entry_size[bar_get() - FILES_START_Y] > 30) && (entry_timer == 0))
#else
  if ((entry_size[bar_get()] > 30) && (entry_timer == 0))
#endif
  {
    if (long_entry_displayed == false)
    {
      select_get_filename(64);
      screen_select_file_display_long_filename(response);
      long_entry_displayed = true;
    }
  }
  else
  {
    long_entry_displayed = false;
    screen_select_file_clear_long_filename();
  }
#endif /* _CMOC_VERSION_ */
}

void select_get_filename(uint8_t len)
{
  fuji_mount_host_slot(selected_host_slot);

  fuji_open_directory_filter(selected_host_slot, path, filter);

#ifdef BUILD_ATARI
	  fuji_set_directory_position(pos + bar_get() - FILES_START_Y);
#else
	  fuji_set_directory_position(pos + bar_get());
#endif
	  fuji_read_directory(len, 0, response);
	  fuji_close_directory();
}

void select_next_page(void)
{
  bar_clear(false);
  pos += ENTRIES_PER_PAGE;
  sf_subState = SF_DISPLAY;
  dir_eof = false;
  prev_page = false;
}

void select_prev_page(void)
{
  bar_clear(false);
  pos -= ENTRIES_PER_PAGE;
  sf_subState = SF_DISPLAY;
  dir_eof = false;
  prev_page = true;
}

void select_file_filter(void)
{
  screen_select_file_filter();
  input_line_filter(filter);
  dir_eof = quick_boot = prev_page = false;
  pos = 0;
  sf_subState = SF_DISPLAY;
}

void select_file_choose(char visibleEntries)
{
  char k = 0;

  screen_select_file_choose(visibleEntries);

  while (sf_subState == SF_CHOOSE)
  {
    sf_subState = input_select_file_choose();
    select_display_long_filename();
  }
}

void select_file_link(void)
{
  char tnfsHostname[128];
  bar_clear(false);

  if (!fuji_open_directory_filter(selected_host_slot, path, filter))
  {
      sf_subState = SF_DONE;
      state = HOSTS_AND_DEVICES;
      return;
  }

  fuji_set_directory_position(pos);

  fuji_read_directory(128, 0x20, response);
  strcpy(tnfsHostname, &response[1]);

  fuji_close_directory();

  strcpy((char *)hostSlots[FUJI_MAX_HOSTS-1], tnfsHostname);
  fuji_put_host_slots(&hostSlots[0], FUJI_MAX_HOSTS);
  slots_dirty = true;

  selected_host_slot = FUJI_MAX_HOSTS-1;
  strcpy(selected_host_name, tnfsHostname);
  sf_subState = SF_INIT;

}

void select_file_advance(void)
{
  bar_clear(false);

  fuji_open_directory_filter(selected_host_slot, path, filter);

  fuji_set_directory_position(pos);

  fuji_read_directory(128, 1, response);

  strcat(path, response); // append directory entry to end of current path

  fuji_close_directory();

  pos = 0;
  dir_eof = quick_boot = prev_page = false;

  sf_subState = SF_DISPLAY; // and display the result.
}

void select_file_devance(void)
{
  int i;
  char *p = strrchr(path, '/'); // find end of directory string (last /)

  bar_clear(false);

  while (*--p != '/')
    ; // scoot backward until we reach next /

  p++;

  *p = 0; // truncate string.

  for ( i = strlen (path); i < 224; i++ )
  {
    path[i] = 0;
  }

  pos = 0;
  dir_eof = quick_boot = prev_page = false;

  sf_subState = SF_DISPLAY; // And display the result.
}

unsigned select_file_entry_type(void)
{
  unsigned result;

  fuji_open_directory_filter(selected_host_slot, path, filter);

  fuji_set_directory_position(pos);

  fuji_read_directory(MAX_FILENAME_LEN - 1 - (unsigned char)strlen(path), 0, response);

  if (response[0] != '\0' && response[strlen(response)-1] == '/') result = ENTRY_TYPE_FOLDER;
  else if (response[0] == '+') result = ENTRY_TYPE_LINK;
  else result = ENTRY_TYPE_FILE;

  fuji_close_directory();

  return result;
}

void select_file_new(void)
{
  char f[NEW_NAME_SIZE];
  char k;

  memset(f, 0, sizeof(f));

  screen_select_file_new_type();
  k = input_select_file_new_type();
  if (k == 0)
  {
    sf_subState = SF_CHOOSE;
    return;
  }

  screen_select_file_new_size(k);
  selected_size = input_select_file_new_size(k);

#ifndef _CMOC_VERSION_
  if (selected_size == 1) // User selected custom
  {
    screen_select_file_new_custom();
    selected_size = input_select_file_new_custom();
  }
#endif /* _CMOC_VERSION_ */

  if (selected_size == 0) // Aborted from size
  {
    sf_subState = SF_CHOOSE;
    return;
  }

  screen_select_file_new_name();
  input_select_file_new_name(f);

  if (f[0] == 0x00)
  {
    sf_subState = SF_CHOOSE;
    return;
  }
  else if (strlen(path) + strlen(f) >= sizeof(path))
  {
    screen_error("  NAME TOO LONG.");
    sf_subState = SF_CHOOSE;
    return;
  }
  else
  {
    create = true;
    // Some platforms leave the slot picker through source_path; come back to this folder
    if (!copy_mode)
      strcpy(source_path, path);
    strcat(path, f);
    state = SELECT_SLOT;
  }
}

void select_file_copy(void)
{
  sf_subState = SF_DONE;
  old_pos = pos;
  state = DESTINATION_HOST_SLOT;
}

void select_file_done(void)
{
  if (copy_mode == true)
    state = PERFORM_COPY;
  else
    state = SELECT_SLOT;
}

// Open the browser on slot ds's host, in the folder its image came from.
bool select_file_image_dir(unsigned char ds)
{
  char *p;

  if (deviceSlots[ds].file[0] == 0)
    return false;
  selected_device_slot = ds;
  selected_host_slot = deviceSlots[ds].hostSlot;
  strcpy(selected_host_name, (char *)hostSlots[selected_host_slot & (FUJI_MAX_HOSTS - 1)]);
  if (selected_host_name[0] == 0)
    return false;

  // Keep up to the last '/' if it fits in path; otherwise open the root.
  fuji_get_device_filename(ds, response);
  p = strrchr(response, '/');
  if (response[0] != '/' || p == NULL || p >= response + sizeof(path) - 1)
    p = response;
  p[1] = 0;
  response[0] = '/';

  // select_file() reopens source_path when backToFiles is set; PMD 85 keeps path.
  strcpy(source_path, response);
  strcpy(path, response);
  filter[0] = 0;
  backToFiles = true;
  state = SELECT_FILE;
  return true;
}

void select_file(void)
{
  char visibleEntries = 0;
  char *match;
  int len;

  if (backToFiles)
  {
    // Return to the previous dir
    select_file_init();
    backToFiles = false;
#ifndef BUILD_PMD85
    strncpy(path, source_path, sizeof(path));
#endif
  }
  else if (backFromCopy)
  {
    // Return to the source dir
    sf_subState = SF_DISPLAY;
    backFromCopy = false;
    // get rid of filename from path
    len = strlen(source_filename);
    while ((match = strstr(source_path, source_filename))) {
        *match = '\0';
        strcat(source_path, match+len);
    }
    strncpy(path, source_path, sizeof(path));
    selected_host_slot = copy_host_slot;
    strcpy((char *)selected_host_name, (char *)hostSlots[selected_host_slot]);
    pos = 0;
    screen_select_file();
  }
  else
  {
    sf_subState = SF_INIT;
  }

  while (state == SELECT_FILE)
  {
    switch (sf_subState)
    {
    case SF_INIT:
      select_file_init(); // get things ready, clear screen, status area
      break;
    case SF_DISPLAY:
      visibleEntries = select_file_display(); // put the list of files on the screen
      break;
    case SF_NEXT_PAGE:
      select_next_page();
      break;
    case SF_PREV_PAGE:
      select_prev_page();
      break;
    case SF_CHOOSE:
      select_file_choose(visibleEntries); // allow user to pick a file
      break;
    case SF_FILTER:
      select_file_filter();
      break;
    case SF_LINK:
      select_file_link();
      break;
    case SF_ADVANCE_FOLDER:
      select_file_advance();
      break;
    case SF_DEVANCE_FOLDER:
      select_file_devance();
      break;
    case SF_NEW:
      select_file_new();
      break;
    case SF_COPY:
      select_file_copy();
      break;
    case SF_DONE:
      select_file_done();
      break;
    }
  }
}
