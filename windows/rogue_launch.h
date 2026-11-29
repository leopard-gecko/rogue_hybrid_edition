/* Windows terminal sizing policy for Rogue Hybrid Edition.
 * Only Explorer/direct launches may request a new 80x24 terminal size.
 * Deliberately independent of curses and of the other Windows modules.
 */
#ifndef JROGUE_WINDOWS_LAUNCH_H
#define JROGUE_WINDOWS_LAUNCH_H

#ifdef _WIN32
void jrogue_windows_resize_direct_launch(void);
void jrogue_windows_retry_direct_launch_resize(int restoring);
void jrogue_windows_prepare_direct_launch_screen(int restoring);
int jrogue_windows_is_direct_launch(void);
int jrogue_windows_resize_approved(void);
#endif

#endif /* JROGUE_WINDOWS_LAUNCH_H */
