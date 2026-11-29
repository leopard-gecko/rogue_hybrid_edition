/* Exact xterm/ANSI colors used by the Windows PDCursesMod VT palette.
 * Kept Win32-independent so the conversion can be tested on Linux. */
#include "rogue_palette.h"

static const unsigned char ansi_rgb[16][3] = {
    {0,0,0}, {128,0,0}, {0,128,0}, {128,128,0},
    {0,0,128}, {128,0,128}, {0,128,128}, {192,192,192},
    {128,128,128}, {255,0,0}, {0,255,0}, {255,255,0},
    {0,0,255}, {255,0,255}, {0,255,255}, {255,255,255}
};

void
jrogue_xterm_rgb(int index, int *red, int *green, int *blue)
{
    static const unsigned char steps[6] = {0,95,135,175,215,255};
    int n;
    if (index >= 0 && index < 16) {
        *red = ansi_rgb[index][0];
        *green = ansi_rgb[index][1];
        *blue = ansi_rgb[index][2];
    } else if (index >= 16 && index < 232) {
        n = index - 16;
        *red = steps[n / 36];
        *green = steps[(n / 6) % 6];
        *blue = steps[n % 6];
    } else if (index >= 232 && index < 256) {
        *red = *green = *blue = 8 + (index - 232) * 10;
    } else {
        *red = *green = *blue = 0;
    }
    /* Hybrid's floor background: xterm 17 is overridden to #000040. */
    if (index == 17)
        *blue = 64;
}

int
jrogue_nearest_ansi_color(int index, int count)
{
    int red, green, blue, dr, dg, db, distance, best = 0;
    int min_distance = 0x7fffffff;
    int i;
    if (count <= 0) return 0;
    if (count > 16) count = 16;
    jrogue_xterm_rgb(index, &red, &green, &blue);
    for (i = 0; i < count; i++) {
        dr = red - ansi_rgb[i][0];
        dg = green - ansi_rgb[i][1];
        db = blue - ansi_rgb[i][2];
        distance = dr * dr + dg * dg + db * db;
        if (distance < min_distance) {
            min_distance = distance;
            best = i;
        }
    }
    return best;
}
