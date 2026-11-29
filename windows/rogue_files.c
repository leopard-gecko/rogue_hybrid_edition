/* Windows-only UTF-8 path boundary for save files and score files.
 * Follows Rogue 5.4.5 JEC 057: UTF-8 is never passed to an ANSI UCRT API.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "rogue_files.h"

static wchar_t *
utf8_to_wide_path(const char *path)
{
    int count;
    wchar_t *wide;

    if (path == NULL)
    {
        errno = EINVAL;
        return NULL;
    }
    count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                path, -1, NULL, 0);
    if (count <= 0)
    {
        errno = EILSEQ;
        return NULL;
    }
    wide = (wchar_t *)malloc((size_t)count * sizeof *wide);
    if (wide == NULL)
        return NULL;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                            path, -1, wide, count) != count)
    {
        free(wide);
        errno = EILSEQ;
        return NULL;
    }
    return wide;
}

FILE *
jrogue_windows_fopen_utf8(const char *path, const wchar_t *mode)
{
    wchar_t *wide = utf8_to_wide_path(path);
    FILE *fp = NULL;
    if (wide != NULL)
    {
        fp = _wfopen(wide, mode);
        free(wide);
    }
    return fp;
}

int
jrogue_windows_stat_utf8(const char *path, struct stat *st)
{
    wchar_t *wide;
    struct _stat64 found;
    int result = -1;
    if (st == NULL)
    {
        errno = EINVAL;
        return -1;
    }
    wide = utf8_to_wide_path(path);
    if (wide != NULL)
    {
        if (_wstat64(wide, &found) == 0)
        {
            memset(st, 0, sizeof *st);
            st->st_mode = found.st_mode;
            st->st_nlink = found.st_nlink;
            st->st_mtime = (time_t)found.st_mtime;
            result = 0;
        }
        free(wide);
    }
    return result;
}

int
jrogue_windows_open_utf8(const char *path, int flags, int mode)
{
    wchar_t *wide = utf8_to_wide_path(path);
    int fd = -1;
    if (wide != NULL)
    {
        fd = _wopen(wide, flags, mode);
        free(wide);
    }
    return fd;
}

int
jrogue_windows_chmod_utf8(const char *path, int mode)
{
    wchar_t *wide = utf8_to_wide_path(path);
    int result = -1;
    if (wide != NULL)
    {
        result = _wchmod(wide, mode);
        free(wide);
    }
    return result;
}

int
jrogue_windows_unlink_utf8(const char *path)
{
    wchar_t *wide = utf8_to_wide_path(path);
    int result = -1;
    if (wide != NULL)
    {
        result = _wunlink(wide);
        free(wide);
    }
    return result;
}
