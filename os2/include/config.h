/* Hand written configuration for the OS/2 (Open Watcom) build of mc.
   Replaces the config.h which configure generates on Unix. */
#ifndef MC_CONFIG_H
#define MC_CONFIG_H

/* set for every build of the port, including the Windows test build */
#define MC_OS2 1

#define PROMOTED_MODE_T int
#define PACKAGE "mc"
#define PACKAGE_NAME "GNU Midnight Commander"
#define PACKAGE_TARNAME "mc"
#define PACKAGE_VERSION "4.8.33"
#define PACKAGE_STRING "GNU Midnight Commander 4.8.33"
#define PACKAGE_BUGREPORT "http://brinkbbs.org:8080/robert/mc-os2"
#define PACKAGE_URL "https://www.midnight-commander.org/"
#define MCOS2_RELEASE "1.0"

#define ENABLE_VFS 1
#define ENABLE_VFS_CPIO 1
#define ENABLE_VFS_TAR 1
#define ENABLE_VFS_SFS 1
#define HAVE_CHARSET 1
#define USE_DIFF_VIEW 1
#define USE_INTERNAL_EDIT 1
#define SEARCH_TYPE_GLIB 1

#define STDC_HEADERS 1
#define HAVE_FCNTL_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_LIMITS_H 1
#define HAVE_LOCALE_H 1
#define HAVE_MEMORY_H 1
#define HAVE_SETLOCALE 1
#define HAVE_STDINT_H 1
#define HAVE_STDIO_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRINGS_H 1
#define HAVE_STRING_H 1
#define HAVE_STRNCASECMP 1
#define HAVE_SYS_SELECT_H 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_UINTMAX_T 1
#define HAVE_UNISTD_H 1
#define HAVE_UNSIGNED_LONG_LONG_INT 1
#define HAVE_UTIME_H 1
#define HAVE_WCHAR_H 1
#define HAVE_DECL_ENVIRON 1
#define HAVE_STRUCT_STAT_ST_BLKSIZE 1
#define HAVE_STRUCT_STAT_ST_BLOCKS 1
#define HAVE_STRUCT_STAT_ST_RDEV 1
#define HAVE_ST_BLOCKS 1
#define HAVE_REALPATH 1
#define HAVE_SIGHANDLER_T 1

#define SIG_ATOMIC_VOLATILE_T volatile int
#define SIZEOF_LONG 4
#define SIZEOF_OFF_T 8
#define SIZEOF_UINTMAX_T 8

/* found next to the program at run time */
#define SYSCONFDIR mcos2_data_dir ()
#define DATADIR mcos2_data_dir ()
#define LIBEXECDIR mcos2_data_dir ()
#define EXTHELPERSDIR mcos2_data_dir ()
#define LOCALEDIR mcos2_data_dir ()

#include "mcos2.h"

#endif
