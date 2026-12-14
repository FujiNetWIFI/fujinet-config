/**
 * Select file from Host Slot
 */

#ifndef SELECT_FILE_H
#define SELECT_FILE_H

#include <fujinet-fuji.h>

#define ENTRY_TIMER_DUR 128

/* New disk name buffer, including the terminator */
#define NEW_NAME_SIZE 128

void select_file(void);
void select_display_long_filename(void);
void select_get_filename(uint8_t len);
void select_file_set_source_filename(void);
unsigned char select_file_is_folder(void);
unsigned select_file_entry_type(void);
bool select_file_image_dir(unsigned char ds);

#endif /* SELECT_FILE */
