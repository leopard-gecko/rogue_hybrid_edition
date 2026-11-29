/* Windows Terminal / Console Host startup sizing for Rogue Hybrid Edition.
 * Based on the native console detection used by Rogue 5.4.5 JEC 057.
 *
 * Request 80x24 for a new direct launch only.  Never resize an existing
 * cmd, PowerShell, MSYS2, WSL or other interactive shell session.  A failed
 * or inconclusive check must not be mistaken for permission to resize.
 *
 * Launch detection and resizing remain separate from the existing
 * Windows palette and cursor/display modules.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include "rogue_launch.h"

#define JROGUE_TERMINAL_COLS 80
#define JROGUE_TERMINAL_ROWS 24

/* 0: unknown/retry later; 1: safe direct launch; -1: shell/shared. */
static int resize_permission = 0;

static int
is_interactive_shell(const wchar_t *name)
{
    return lstrcmpiW(name, L"cmd.exe") == 0 ||
           lstrcmpiW(name, L"powershell.exe") == 0 ||
           lstrcmpiW(name, L"pwsh.exe") == 0 ||
           lstrcmpiW(name, L"bash.exe") == 0 ||
           lstrcmpiW(name, L"sh.exe") == 0 ||
           lstrcmpiW(name, L"mintty.exe") == 0 ||
           lstrcmpiW(name, L"wsl.exe") == 0 ||
           lstrcmpiW(name, L"zsh.exe") == 0 ||
           lstrcmpiW(name, L"fish.exe") == 0 ||
           lstrcmpiW(name, L"nu.exe") == 0;
}

/* 1: direct parent, -1: shell parent, 0: unknown. */
static int
launch_parent_kind(void)
{
    HANDLE snapshot;
    PROCESSENTRY32W item;
    DWORD parent_pid = 0, self_pid = GetCurrentProcessId();
    int kind = 0;

    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return 0;
    item.dwSize = sizeof item;
    if (Process32FirstW(snapshot, &item))
    {
        do
        {
            if (item.th32ProcessID == self_pid)
            {
                parent_pid = item.th32ParentProcessID;
                break;
            }
        } while (Process32NextW(snapshot, &item));
    }
    if (parent_pid != 0 && Process32FirstW(snapshot, &item))
    {
        do
        {
            const wchar_t *name;
            if (item.th32ProcessID != parent_pid)
                continue;
            name = item.szExeFile;
            if (is_interactive_shell(name))
                kind = -1;
            else if (lstrcmpiW(name, L"explorer.exe") == 0 ||
                     lstrcmpiW(name, L"WindowsTerminal.exe") == 0 ||
                     lstrcmpiW(name, L"WindowsTerminalPreview.exe") == 0 ||
                     lstrcmpiW(name, L"OpenConsole.exe") == 0 ||
                     lstrcmpiW(name, L"conhost.exe") == 0 ||
                     lstrcmpiW(name, L"wt.exe") == 0)
                kind = 1;
            break;
        } while (Process32NextW(snapshot, &item));
    }
    CloseHandle(snapshot);
    return kind;
}

static int
only_console_client(void)
{
    DWORD pids[32], count;
    count = GetConsoleProcessList(pids, 32);
    return count == 1 && pids[0] == GetCurrentProcessId();
}

/* 1: shell present, 0: no shell in console, -1: can't determine. */
static int
console_has_shell(void)
{
    DWORD pids[64], count, i;
    HANDLE snapshot;
    PROCESSENTRY32W item;
    int result = 0;

    count = GetConsoleProcessList(pids, 64);
    if (count == 0 || count > 64)
        return -1;
    snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return -1;
    item.dwSize = sizeof item;
    if (!Process32FirstW(snapshot, &item))
        result = -1;
    else
    {
        do
        {
            if (is_interactive_shell(item.szExeFile))
            {
                for (i = 0; i < count; i++)
                {
                    if (pids[i] == item.th32ProcessID)
                    {
                        result = 1;
                        break;
                    }
                }
            }
            if (result != 0)
                break;
        } while (Process32NextW(snapshot, &item));
    }
    CloseHandle(snapshot);
    return result;
}

static SHORT
min_short(SHORT a, SHORT b)
{
    return a < b ? a : b;
}

static SHORT
max_short(SHORT a, SHORT b)
{
    return a > b ? a : b;
}

/* Classic Console Host needs a smaller visible window before reducing its
 * screen buffer, then the visible window can be expanded to exactly 80x24. */
static void
resize_console_host(HANDLE output)
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    COORD target, buffer, max_size;
    SMALL_RECT window;
    SHORT current_cols, current_rows;

    if (!GetConsoleScreenBufferInfo(output, &info))
        return;
    max_size = GetLargestConsoleWindowSize(output);
    if (max_size.X < JROGUE_TERMINAL_COLS ||
        max_size.Y < JROGUE_TERMINAL_ROWS)
        return;

    target.X = JROGUE_TERMINAL_COLS;
    target.Y = JROGUE_TERMINAL_ROWS;
    current_cols = (SHORT)(info.srWindow.Right - info.srWindow.Left + 1);
    current_rows = (SHORT)(info.srWindow.Bottom - info.srWindow.Top + 1);
    if (current_cols <= 0 || current_rows <= 0)
        return;
    window.Left = 0;
    window.Top = 0;
    window.Right = min_short(current_cols, target.X) - 1;
    window.Bottom = min_short(current_rows, target.Y) - 1;
    if (!SetConsoleWindowInfo(output, TRUE, &window))
        return;

    buffer.X = max_short(info.dwSize.X, target.X);
    buffer.Y = max_short(info.dwSize.Y, target.Y);
    if (!SetConsoleScreenBufferSize(output, buffer))
        return;
    if (!SetConsoleScreenBufferSize(output, target))
        return;
    window.Right = target.X - 1;
    window.Bottom = target.Y - 1;
    (void)SetConsoleWindowInfo(output, TRUE, &window);
}

/* Windows Terminal/ConPTY understands CSI 8;rows;cols t.  Send even when
 * Win32 calls have succeeded: a visible HWND is not a reliable test for WT. */
static void
resize_pseudoconsole(HANDLE output, DWORD mode)
{
    static const char request[] = "\033[8;24;80t";
    DWORD written;
    DWORD wanted = mode | ENABLE_PROCESSED_OUTPUT |
                          ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    if (wanted != mode && !SetConsoleMode(output, wanted))
        return;
    (void)WriteFile(output, request, (DWORD)(sizeof request - 1),
                    &written, NULL);
}

static void
try_initial_resize(void)
{
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    HWND window;
    int parent, lone_client, shells;

    if (resize_permission != 0)
        return;
    if (output == NULL || output == INVALID_HANDLE_VALUE ||
        !GetConsoleMode(output, &mode))
        return; /* redirected output or ConPTY handoff: retry later */

    parent = launch_parent_kind();
    if (parent < 0)
    {
        resize_permission = -1;
        return;
    }
    lone_client = only_console_client();
    shells = console_has_shell();
    if (shells > 0)
    {
        resize_permission = -1;
        return;
    }
    if (shells < 0 || (parent == 0 && !lone_client))
        return; /* unverified: never resize by default */

    resize_permission = 1;
    window = GetConsoleWindow();
    if (window != NULL && IsWindowVisible(window) && lone_client)
        resize_console_host(output);
    resize_pseudoconsole(output, mode);
}

void
jrogue_windows_resize_direct_launch(void)
{
    resize_permission = 0;
    try_initial_resize();
}

void
jrogue_windows_retry_direct_launch_resize(int restoring)
{
    HANDLE output;
    DWORD mode;

    if (resize_permission == -1)
        return;
    if (resize_permission == 0)
    {
        try_initial_resize();
        if (resize_permission != 1)
            return;
    }
    if (restoring)
        Sleep(350); /* Wait for ConPTY handoff after restoring a save. */
    output = GetStdHandle(STD_OUTPUT_HANDLE);
    if (output == NULL || output == INVALID_HANDLE_VALUE ||
        !GetConsoleMode(output, &mode))
        return;
    resize_pseudoconsole(output, mode);
}

int
jrogue_windows_is_direct_launch(void)
{
    int parent, shells;
    if (resize_permission < 0)
        return 0;
    parent = launch_parent_kind();
    if (parent < 0)
        return 0;
    shells = console_has_shell();
    if (shells != 0)
        return 0;
    return resize_permission == 1 || parent == 1 || only_console_client();
}

/* The physical frontend of Windows Terminal may accept CSI 8;t only
 * after its ConPTY UI has been created.  The original Hybrid stage 3
 * retried after initscr() and then called resize_term(0,0).  This can make
 * PDCurses and the visible terminal disagree while the curtain is drawn.
 *
 * Rogue 3.4 JEC and 5.4.5 JEC allow the frontend to settle before curses.
 * For direct launches, wait for the requested EXACT 80x24 visible viewport
 * (not merely >=80x24, which would accept a stale 120x40 window).  Keep the
 * wait bounded, retry the CSI request, then clear only this newly-created
 * console to remove a scrollback offset.  Existing shells never wait, resize,
 * or receive a clear-screen command here.
 */
void
jrogue_windows_prepare_direct_launch_screen(int restoring)
{
    HANDLE output;
    DWORD mode, written;
    CONSOLE_SCREEN_BUFFER_INFO info;
    static const char erase[] = "\033[2J\033[H";
    int attempt, stable = 0;

    if (resize_permission == 0)
    {
        /* An Explorer/Windows Terminal handoff may not have a console
         * handle yet.  Retry only when the parent is a known direct
         * launcher; never keep an interactive shell waiting. */
        for (attempt = 0; attempt < 8 && resize_permission == 0; ++attempt)
        {
            try_initial_resize();
            if (resize_permission != 0 || launch_parent_kind() != 1)
                break;
            Sleep(100);
        }
    }
    if (resize_permission != 1)
        return;

    /* The first 350ms on the restore path used to be spent AFTER initscr.
     * It must precede curses' initial discovery of the viewport. */
    jrogue_windows_retry_direct_launch_resize(restoring);
    for (attempt = 0; attempt < 12; ++attempt)
    {
        int cols, rows;
        Sleep(100);
        output = GetStdHandle(STD_OUTPUT_HANDLE);
        if (output != NULL && output != INVALID_HANDLE_VALUE &&
            GetConsoleScreenBufferInfo(output, &info))
        {
            cols = info.srWindow.Right - info.srWindow.Left + 1;
            rows = info.srWindow.Bottom - info.srWindow.Top + 1;
            if (cols == JROGUE_TERMINAL_COLS &&
                rows == JROGUE_TERMINAL_ROWS)
            {
                ++stable;
                /* Even an immediately reported 80x24 ConPTY buffer can
                 * precede the visible frontend's actual resize.  The
                 * working 5.4.5/3.4 startup flows provide a settling delay. */
                if (stable >= 2 && attempt >= 6)
                    break;
                continue;
            }
        }
        stable = 0;
        if (attempt == 2 || attempt == 5 || attempt == 8)
            jrogue_windows_retry_direct_launch_resize(0);
    }

    /* Do not let a previous shell/ConPTY scroll position shift the game.
     * Clearing takes place BEFORE initscr(), not while curses owns stdout. */
    output = GetStdHandle(STD_OUTPUT_HANDLE);
    if (output == NULL || output == INVALID_HANDLE_VALUE ||
        !GetConsoleMode(output, &mode))
        return;
    if ((mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0)
    {
        (void)WriteFile(output, erase, (DWORD)(sizeof erase - 1),
                        &written, NULL);
    }
}

int
jrogue_windows_resize_approved(void)
{
    return resize_permission == 1;
}
