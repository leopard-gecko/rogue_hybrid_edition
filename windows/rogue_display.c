/* Windows presentation backend for Hybrid Edition 108.
 * Derived from the tested Rogue 5.4.5 JEC VT cursor/palette design.
 * Win32 code is kept out of the macOS/Linux paths. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Windows and PDCurses both use MOUSE_MOVED. */
#undef MOUSE_MOVED
#include <curses.h>
#include "rogue_display.h"
#include "rogue_palette.h"

/* PDCurses' eight ANSI colors are ordered differently from xterm.
 * Entries 8-15 are the bright variants in PDCursesMod. */
static const short ansi_to_pdc[16] = {
    COLOR_BLACK, COLOR_RED, COLOR_GREEN, COLOR_YELLOW,
    COLOR_BLUE, COLOR_MAGENTA, COLOR_CYAN, COLOR_WHITE,
    COLOR_BLACK + 8, COLOR_RED + 8, COLOR_GREEN + 8,
    COLOR_YELLOW + 8, COLOR_BLUE + 8, COLOR_MAGENTA + 8,
    COLOR_CYAN + 8, COLOR_WHITE + 8
};

static int cursor_visibility = -1;
static int cursor_resume_pending = 0;

static HANDLE
vt_output_handle(void)
{
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    const char *term;
    if (out == NULL || out == INVALID_HANDLE_VALUE)
        return NULL;
    if (GetConsoleMode(out, &mode)) {
        if ((mode & (ENABLE_PROCESSED_OUTPUT |
                     ENABLE_VIRTUAL_TERMINAL_PROCESSING)) ==
                    (ENABLE_PROCESSED_OUTPUT |
                     ENABLE_VIRTUAL_TERMINAL_PROCESSING))
            return out;
        return NULL;
    }
    /* UCRT64's mintty provides a VT output pipe, not a Win32 console.
     * Do not send control codes to redirected/nonterminal stdout. */
    term = getenv("TERM");
    if (GetFileType(out) == FILE_TYPE_PIPE && getenv("MSYSTEM") != NULL &&
        term != NULL && *term != '\0' && strcmp(term, "dumb") != 0)
        return out;
    return NULL;
}

static void
write_vt(HANDLE out, const char *seq, DWORD len)
{
    DWORD written;
    fflush(stdout);  /* PDCursesMod uses the CRT stream too. */
    (void)WriteFile(out, seq, len, &written, NULL);
}

static void
restore_default_shape(void)
{
    static const char shape[] = "\033[0 q"; /* DECSCUSR 0: user default */
    HANDLE out = vt_output_handle();
    if (out != NULL)
        write_vt(out, shape, sizeof shape - 1);
}

static void
resume_vt_after_endwin(void)
{
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (out != NULL && out != INVALID_HANDLE_VALUE &&
        GetConsoleMode(out, &mode))
        (void)SetConsoleMode(out, mode | ENABLE_PROCESSED_OUTPUT |
                                        ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}

void
jrogue_windows_set_cursor_visible(int show)
{
    int visible = show ? 1 : 0;
    if (cursor_resume_pending)
        resume_vt_after_endwin();
    if (cursor_visibility == visible)
        return;
    (void)curs_set(visible);
    cursor_visibility = visible;
    if (visible)
        restore_default_shape();
}

/* Used after a completed curses update; never change the internal PDCurses
 * cursor visibility while hiding it briefly to avoid physical flicker. */
static void
begin_refresh(HANDLE *out)
{
    static const char hide[] = "\033[?25l";
    if (cursor_resume_pending)
        resume_vt_after_endwin();
    *out = cursor_visibility == 1 ? vt_output_handle() : NULL;
    if (*out != NULL)
        write_vt(*out, hide, sizeof hide - 1);
}

static void
finish_refresh(HANDLE out, int result)
{
    static const char show[] = "\033[?25h";
    if (result != ERR)
        (void)napms(0); /* Drain pending PDCurses palette redraw. */
    if (out != NULL)
        write_vt(out, show, sizeof show - 1);
    if (result == ERR)
        return;
    if (cursor_resume_pending) {
        if (cursor_visibility >= 0)
            (void)curs_set(cursor_visibility);
        cursor_resume_pending = 0;
    }
    /* The last cursor operation must restore the user's chosen shape. */
    if (cursor_visibility == 1)
        restore_default_shape();
}

int
jrogue_windows_refresh_window(WINDOW *win)
{
    HANDLE out = NULL;
    int result;
    begin_refresh(&out);
    result = wrefresh(win);
    finish_refresh(out, result);
    return result;
}

int
jrogue_windows_update_screen(void)
{
    HANDLE out = NULL;
    int result;
    begin_refresh(&out);
    result = doupdate();
    finish_refresh(out, result);
    return result;
}

void
jrogue_windows_restore_terminal_cursor(void)
{
    static const char restore[] = "\033[0 q\033[?25h";
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode, want;
    if (out != NULL && out != INVALID_HANDLE_VALUE &&
        GetConsoleMode(out, &mode)) {
        /* PDCursesMod endwin() may disable VT and select a block cursor.
         * Temporarily re-enable VT to restore the terminal's own shape. */
        want = mode | ENABLE_PROCESSED_OUTPUT |
                      ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        if (want == mode || SetConsoleMode(out, want)) {
            write_vt(out, restore, sizeof restore - 1);
            if (want != mode)
                (void)SetConsoleMode(out, mode);
        }
    } else {
        out = vt_output_handle();
        if (out != NULL)
            write_vt(out, restore, sizeof restore - 1);
    }
    cursor_visibility = -1;
    cursor_resume_pending = 1;
}

/* PDCursesMod approximates RGB with xterm's 256-color cube unless PDC_VT
 * includes RGB.  The dark-blue #000040 floor would become black otherwise.
 * Set this BEFORE the first initscr(); preserve any other PDC_VT options. */
void
jrogue_windows_enable_vt_rgb(void)
{
    const char *settings = getenv("PDC_VT");
    size_t len;
    char *combined;
    if (settings == NULL || *settings == '\0') {
        (void)_putenv("PDC_VT=RGB");
        return;
    }
    if (strstr(settings, "RGB") != NULL)
        return;
    len = strlen(settings);
    combined = (char *)malloc((sizeof "PDC_VT=" - 1) + len + sizeof " RGB");
    if (combined == NULL)
        return;
    memcpy(combined, "PDC_VT=", sizeof "PDC_VT=" - 1);
    memcpy(combined + sizeof "PDC_VT=" - 1, settings, len);
    memcpy(combined + sizeof "PDC_VT=" - 1 + len, " RGB", sizeof " RGB");
    (void)_putenv(combined);
    free(combined);
}

void
jrogue_windows_init_palette(void)
{
    int index, red, green, blue;
    int max_index = COLORS < 256 ? COLORS : 256;
    if (!can_change_color())
        return;
    /* Let PDCursesMod VT render colors itself, not raw ANSI in the game. */
    for (index = 0; index < max_index; index++) {
        short mapped = index < 16 ? ansi_to_pdc[index] : (short)index;
        jrogue_xterm_rgb(index, &red, &green, &blue);
        (void)init_color(mapped,
            (short)((red * 1000 + 127) / 255),
            (short)((green * 1000 + 127) / 255),
            (short)((blue * 1000 + 127) / 255));
    }
}

short
jrogue_windows_palette_color(int index)
{
    int count;
    if (index == -1)
        return -1;
    if (index < 0)
        return COLOR_BLACK;
    if (index < 16 && index < COLORS)
        return ansi_to_pdc[index];
    if (index < COLORS)
        return (short)index;
    count = COLORS >= 16 ? 16 : COLORS >= 8 ? 8 : COLORS;
    return ansi_to_pdc[jrogue_nearest_ansi_color(index, count)];
}
