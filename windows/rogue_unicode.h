/* UTF-16 Win32 environment/input adapters for Rogue Hybrid Edition.
 * These declarations deliberately expose no Win32 types to portable code.
 */
#ifndef JROGUE_WINDOWS_UNICODE_H
#define JROGUE_WINDOWS_UNICODE_H
#ifdef _WIN32
#include <curses.h>

/* A tagged scalar avoids treating Latin-1 codepoints as UTF-8 bytes and
 * avoids collisions with curses KEY_* special keys. */
#define JROGUE_UNICODE_KEY_BASE 0x110000

/* Caller owns the returned writable UTF-8 string (or NULL if unset). */
char *jrogue_windows_rogueopts_utf8(void);
/* UTF-8 argument, caller frees the result. Does not change the CWD. */
char *jrogue_windows_argument_utf8(int argument_index);

/* Console events return 1 for ASCII/special keys, 2 for Unicode scalars
 * >= U+0080. Return 0 for non-console input (curses fallback). */
int jrogue_windows_read_option_key(int *key);

/* UTF-8 curses output, including Unicode supplementary-plane characters. */
int jrogue_windows_waddstr_utf8(WINDOW *win, const char *text);
/* Repair non-BMP emoji output after the option/editor curses refresh. */
void jrogue_windows_option_vt_restore_nonbmp(WINDOW *win);
#endif
#endif
