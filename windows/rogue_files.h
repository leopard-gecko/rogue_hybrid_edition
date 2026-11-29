/* UTF-8 file paths for native Windows builds.
 * Game, save and score strings stay UTF-8; only the UCRT/Win32 boundary
 * uses UTF-16.  Do not include windows.h in portable game modules.
 */
#ifndef JROGUE_WINDOWS_FILES_H
#define JROGUE_WINDOWS_FILES_H
#ifdef _WIN32
#include <stdio.h>
#include <wchar.h>
#include <sys/stat.h>
FILE *jrogue_windows_fopen_utf8(const char *path, const wchar_t *mode);
int jrogue_windows_stat_utf8(const char *path, struct stat *st);
int jrogue_windows_open_utf8(const char *path, int flags, int mode);
int jrogue_windows_chmod_utf8(const char *path, int mode);
int jrogue_windows_unlink_utf8(const char *path);
#endif
#endif
