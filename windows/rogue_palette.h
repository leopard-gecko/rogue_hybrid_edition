/* Portable xterm 256-color reference, with Hybrid floor override. */
#ifndef JROGUE_WINDOWS_PALETTE_H
#define JROGUE_WINDOWS_PALETTE_H
void jrogue_xterm_rgb(int index, int *red, int *green, int *blue);
int jrogue_nearest_ansi_color(int index, int count);
#endif
