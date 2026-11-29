/* Windows-only PDCursesMod VT palette, refresh and cursor lifecycle.
 * Include after <curses.h>.  The portable wrappers are in extern.c. */
#ifndef JROGUE_WINDOWS_DISPLAY_H
#define JROGUE_WINDOWS_DISPLAY_H
#ifdef _WIN32
void jrogue_windows_init_palette(void);
short jrogue_windows_palette_color(int index);
void jrogue_windows_set_cursor_visible(int show);
int jrogue_windows_refresh_window(WINDOW *win);
int jrogue_windows_update_screen(void);
void jrogue_windows_restore_terminal_cursor(void);
#endif
#endif
