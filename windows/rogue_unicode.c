/* Unicode input, environment and option-screen rendering on Windows.
 * Based on the corresponding services in Rogue 5.4.5 JEC 057; adapted
 * for Hybrid Edition's UTF-8 editor and existing portable text helpers.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#undef MOUSE_MOVED
#include <curses.h>
#include "rogue.h"
#include "windows/rogue_unicode.h"

static char *
wide_to_utf8(const wchar_t *wide)
{
    char *result;
    int n;
    if (wide == NULL)
        return NULL;
    n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
                            wide, -1, NULL, 0, NULL, NULL);
    if (n <= 0)
        return NULL;
    result = (char *)malloc((size_t)n);
    if (result != NULL &&
        WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide, -1,
                            result, n, NULL, NULL) != n)
    {
        free(result);
        return NULL;
    }
    return result;
}

char *
jrogue_windows_rogueopts_utf8(void)
{
    DWORD size, received;
    wchar_t *wide;
    char *result;
    size = GetEnvironmentVariableW(L"ROGUEOPTS", NULL, 0);
    if (size == 0 || size > 32767)
        return NULL;
    wide = (wchar_t *)malloc((size_t)size * sizeof(*wide));
    if (wide == NULL)
        return NULL;
    received = GetEnvironmentVariableW(L"ROGUEOPTS", wide, size);
    if (received == 0 || received >= size)
    {
        free(wide);
        return NULL;
    }
    result = wide_to_utf8(wide);
    free(wide);
    return result;
}

char *
jrogue_windows_argument_utf8(int index)
{
    int count = 0;
    LPWSTR *arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    char *result = NULL;
    if (arguments != NULL)
    {
        if (index > 0 && index < count)
            result = wide_to_utf8(arguments[index]);
        LocalFree(arguments);
    }
    return result;
}

/* Reading KEY_EVENT directly is important for Win32 IME Unicode input:
 * wgetch may truncate supplementary characters, and even wget_wch may
 * yield incomplete surrogate halves on some ConPTY setups. Preserve
 * keydown characters and use keyup surrogate halves only when necessary.
 * Return 2 for a non-ASCII Unicode scalar, 1 for ASCII/special keys.
 * The function deliberately does not alter PDCurses input mode. */
int
jrogue_windows_read_option_key(int *result)
{
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode, count;
    INPUT_RECORD event;
    static WCHAR seen_down_high, seen_down_low;
    unsigned int high = 0;

    if (result == NULL || input == NULL || input == INVALID_HANDLE_VALUE ||
        !GetConsoleMode(input, &mode))
        return 0;

    for (;;)
    {
        KEY_EVENT_RECORD *key;
        unsigned int cp;
        int keydown;
        if (!ReadConsoleInputW(input, &event, 1, &count) || count != 1)
        {
            *result = ERR;
            return 1;
        }
        if (event.EventType != KEY_EVENT)
            continue;
        key = &event.Event.KeyEvent;
        keydown = key->bKeyDown != FALSE;
        cp = (unsigned int)key->uChar.UnicodeChar;

        if (keydown)
        {
            switch (key->wVirtualKeyCode)
            {
                case VK_LEFT:   *result = KEY_LEFT; return 1;
                case VK_RIGHT:  *result = KEY_RIGHT; return 1;
                case VK_DELETE: *result = KEY_DC; return 1;
                case VK_BACK:   *result = KEY_BACKSPACE; return 1;
                case VK_RETURN: *result = '\n'; return 1;
                case VK_ESCAPE: *result = ESCAPE; return 1;
            }
        }
        if (cp >= 0xd800U && cp <= 0xdbffU)
        {
            if (keydown)
                seen_down_high = (WCHAR)cp;
            else if (seen_down_high == (WCHAR)cp)
            {
                seen_down_high = 0;
                continue;
            }
            high = cp;
            continue;
        }
        if (cp >= 0xdc00U && cp <= 0xdfffU)
        {
            if (keydown)
                seen_down_low = (WCHAR)cp;
            else if (seen_down_low == (WCHAR)cp)
            {
                seen_down_low = 0;
                continue;
            }
            if (!high)
                continue;
            *result = (int)(0x10000U + ((high - 0xd800U) << 10)
                            + (cp - 0xdc00U));
            return 2;
        }
        if (!keydown || cp == 0)
            continue;
        high = 0;
        *result = cp == '\r' ? '\n' : (int)cp;
        return cp >= 0x80U ? 2 : 1;
    }
}

/* PDCursesMod wide chtype can store a full scalar. Use narrow waddstr for
 * BMP text (which preserves Japanese cell widths under PDC_FORCE_UTF8),
 * but do not send four bytes of a supplementary glyph as four cells. */
int
jrogue_windows_waddstr_utf8(WINDOW *win, const char *text)
{
    const unsigned char *p;
    size_t total, length = 0;
    char *segment;
    int result = OK;

    if (win == NULL || text == NULL)
        return ERR;
    total = strlen(text);
    segment = (char *)malloc(total + 1);
    if (segment == NULL)
        return waddstr(win, text);
    p = (const unsigned char *)text;
    while (*p != '\0')
    {
        unsigned int cp = 0;
        size_t remaining = total - (size_t)(p - (const unsigned char *)text);
        if (remaining >= 4 && p[0] >= 0xf0 && p[0] <= 0xf4 &&
            (p[1] & 0xc0) == 0x80 && (p[2] & 0xc0) == 0x80 &&
            (p[3] & 0xc0) == 0x80)
        {
            cp = ((unsigned int)(p[0] & 7) << 18) |
                 ((unsigned int)(p[1] & 0x3f) << 12) |
                 ((unsigned int)(p[2] & 0x3f) << 6) |
                 (unsigned int)(p[3] & 0x3f);
        }
        if (cp >= 0x10000U && cp <= 0x10ffffU)
        {
            if (length > 0)
            {
                segment[length] = '\0';
                if (waddstr(win, segment) == ERR)
                    result = ERR;
                length = 0;
            }
            if (waddch(win, (chtype)cp) == ERR)
                result = ERR;
            p += 4;
        }
        else
            segment[length++] = (char)*p++;
    }
    if (length > 0)
    {
        segment[length] = '\0';
        if (waddstr(win, segment) == ERR)
            result = ERR;
    }
    free(segment);
    return result;
}

/* PDCursesMod VT currently narrows non-BMP cells before UTF-8 encoding.
 * Repaint only those option cells with the correct four-byte scalar and
 * restore the curses cursor afterward. No raw escapes on redirected output. */
void
jrogue_windows_option_vt_restore_nonbmp(WINDOW *win)
{
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode, written;
    int rows, cols, beg_y, beg_x, cur_y, cur_x, y, x;
    char vt[64];
    if ((win != hw && win != stdscr) || out == NULL || out == INVALID_HANDLE_VALUE ||
        !GetConsoleMode(out, &mode) ||
        (mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) == 0)
        return;
    getmaxyx(win, rows, cols);
    getbegyx(win, beg_y, beg_x);
    getyx(win, cur_y, cur_x);
    for (y = 0; y < rows; y++)
    {
        for (x = 0; x < cols; x++)
        {
            unsigned int cp = (unsigned int)(mvwinch(win, y, x) & A_CHARTEXT);
            char utf8[4];
            int n;
            if (cp < 0x10000U || cp > 0x10ffffU || beg_x + x >= COLS - 1)
                continue;
            if (jrogue_utf8_encode_scalar(cp, utf8) != 4)
                continue;
            n = snprintf(vt, sizeof vt, "\033[%d;%dH%c%c%c%c",
                         beg_y + y + 1, beg_x + x + 1,
                         utf8[0], utf8[1], utf8[2], utf8[3]);
            if (n > 0 && (size_t)n < sizeof vt)
                (void)WriteFile(out, vt, (DWORD)n, &written, NULL);
        }
    }
    (void)wmove(win, cur_y, cur_x);
    {
        int n = snprintf(vt, sizeof vt, "\033[%d;%dH",
                         beg_y + cur_y + 1, beg_x + cur_x + 1);
        if (n > 0 && (size_t)n < sizeof vt)
            (void)WriteFile(out, vt, (DWORD)n, &written, NULL);
    }
}
