/* Rogue Hybrid Edition: MSYS2/PDCursesMod VT console bootstrap.
 * Initialize VT output and UTF-8 code pages before curses starts.
 * Direct-launch sizing, Unicode input and display policy live in their
 * respective Windows modules. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "rogue_console_bootstrap.h"


void
jrogue_windows_console_bootstrap(void)
{
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;

    /* No VT escapes to redirected stdout or consoles without VT support. */
    jrogue_windows_enable_vt_rgb();
    (void)SetConsoleOutputCP(CP_UTF8);
    (void)SetConsoleCP(CP_UTF8);
    if (output != NULL && output != INVALID_HANDLE_VALUE &&
        GetConsoleMode(output, &mode))
    {
        (void)SetConsoleMode(output,
            mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
}
