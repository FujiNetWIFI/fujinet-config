#ifndef CONSTANTS_H
#define CONSTANTS_H

#ifdef BUILD_APPLE2
#define MAX_SMARTPORT 8
#define MAX_DISKII    2
#endif

#if defined(_CMOC_VERSION_) && defined(DRAGON)
#define ENTRIES_PER_PAGE 10
#elif defined(_CMOC_VERSION_)
#define ENTRIES_PER_PAGE 12
#elif defined(BUILD_MSDOS)
#define ENTRIES_PER_PAGE 13
#elif defined(BUILD_H89) || defined(BUILD_MODEL2)
#define ENTRIES_PER_PAGE 17
#elif defined(BUILD_TRS80M1)
#define ENTRIES_PER_PAGE 10
#elif defined(BUILD_OSIC1P)
/* The list's lines depend on the screen layout CONFIG picks at run time. */
extern unsigned char entries_per_page;
#define ENTRIES_PER_PAGE entries_per_page
#define ENTRIES_PER_PAGE_MAX 22
#elif defined(BUILD_ATARI)
/* 14, not 15. The file list occupies rows FILES_START_Y(6)..6+EPP-1 and
   the "Next Page" line sits at FILES_START_Y+EPP, which the directory
   refresh clears each time. With 15 that row is 21 - the same row as the
   first command line - so refreshing the listing wiped the [C]opy hint.
   14 puts Next Page on row 20 and leaves both command lines (21,22)
   untouched by the clear. */
#define ENTRIES_PER_PAGE 14
#else
#define ENTRIES_PER_PAGE 15
#endif

#ifndef ENTRIES_PER_PAGE_MAX
#define ENTRIES_PER_PAGE_MAX ENTRIES_PER_PAGE
#endif

#if defined(BUILD_COCO) || defined(BUILD_ADAM)  \
  || defined(BUILD_APPLE2) || defined(BUILD_RC2014)
#define LEGACY_DIR_ENTRY
//#warning "FujiNet firmware should be updated to use new directory entry structure"
#endif

#if defined(BUILD_COCO)
/* The adapter ellipsizes into maxlen-1 bytes including the NUL: maxlen-2 visible characters. */
#ifdef COCO3
#define DIR_MAX_LEN 40
#else
#define DIR_MAX_LEN 42
#endif
#elif defined(BUILD_H89) || defined(BUILD_MODEL2)
/* 80 columns: the frame leaves 74 for a name, plus the NUL and the byte the adapter keeps back. */
#define DIR_MAX_LEN 76
#elif defined(LEGACY_DIR_ENTRY)
#define DIR_MAX_LEN 31
#else
#define DIR_MAX_LEN 36
#endif

/* Device slot a quick boot mounts the selected file into */
#ifdef BUILD_PMD85
#define QUICK_BOOT_DEVICE_SLOT (FUJI_MAX_DISKS - 1) /* ROM module */
#else
#define QUICK_BOOT_DEVICE_SLOT 0
#endif

#if defined(BUILED_APPLE2) || defined(BUILD_C64)
#define PRINTER 0
#else
#define PRINTER 2
#endif

#ifdef BUILD_ATARI
#include "atari/atari_constants.h"
#endif

#endif /* CONSTANTS_H */
