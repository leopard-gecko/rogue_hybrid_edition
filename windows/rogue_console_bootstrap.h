/* Stage 1: minimal Win32 console initialization. */
#ifndef JROGUE_CONSOLE_BOOTSTRAP_H
#define JROGUE_CONSOLE_BOOTSTRAP_H
#ifdef _WIN32
void jrogue_windows_console_bootstrap(void);
void jrogue_windows_enable_vt_rgb(void);
#endif
#endif
