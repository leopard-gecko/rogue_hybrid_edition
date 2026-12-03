/*
 * Hybrid/JEC color and extended-character display support.
 *
 * Color tables, DOS 1.48-style extended-character rendering, curses drawing
 * wrappers, terminal background handling, and display refresh live here.
 * See LICENSE.TXT for copyright and licensing information.
 */

#include <curses.h>
#include <stdio.h>
#include <stdlib.h>
#include "rogue.h"
#ifdef _WIN32
#include "windows/rogue_display.h"
#endif

int	ccolor[0x60] =
{
/*      !  "  #  $  %  &  '  (  )  *  +  ,  -  .  /  */
     0,13,13,42,13,48,12,12,13,13,12,47,13,41,11,13,
/*   0  1  2  3  4  5  6  7  8  9  :  ;  <  =  >  ?  */
     0, 0, 0, 0, 0, 0, 0, 0, 0, 0,13,13,13,13,13,13,
/*   @  A  B  C  D  E  F  G  H  I  J  K  L  M  N  O  */
    49,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,
/*   P  Q  R  S  T  U  V  W  X  Y  Z  [  \  ]  ^  _  */
    30,31,32,33,34,35,36,37,38,39,40,13,13,13,14,13,
/*   `  a  b  c  d  e  f  g  h  i  j  k  l  m  n  o  */
    13, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
/*   p  q  r  s  t  u  v  w  x  y  z  {  |  }  ~     */
     0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,13,41,13,13,13

};

/*		          0   1   2   3   4	  5   6   7   8   9  10  11  12  13  14  15  16  17  18  19  20  21  22  23  24  25  26  27  28  29  30  31  32  33  34  35  36  37  38  39  40  41  42  43  44  45  46  47  48  49  50  51  52  53  54  55  56  57  58  */
int fcolor[] = { 0, 1, JROGUE_SCORE_HEADER_COLOR, JROGUE_SCORE_TITLE_COLOR, 4, 5, 6, JROGUE_PAIR_NORMAL, 2, 3, 255, 248, 180, 180, 161, 14, 144, 223, 46, 130, 70, 252, 108, 15, 112, 166, 49, 207, 123, 153, 20, 189, 214, 34, 131, 245, 33, 59, 160, 117, 99, 145, 242, 59, 210, 117, 222, 173, 248, 254, 145,  20, 255,  75, 167, 222, 248, 173, 246};
int hcolor[] = {  0,  1,  1,  0,  1,  1,  1,  0,  2,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1};
int bcolor[] = { -1, -1, -1, -1, -1, -1, -1,  0, -1, -1, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17, 17,  0,  0, -1, 17, 17, 17,  0, 17, 17,  0,  0, 242, 17, 17, 17,  0,  0, 17};

int mystout = FALSE;
static int jrogue_screen_chars[NUMLINES][NUMCOLS];
static int jrogue_screen_chars_inited = FALSE;
static int color_background_changed = FALSE;
static void apply_color_background(void);
void restore_terminal_background(void);


static void
write_ansi(const char *seq)
{
#ifdef _WIN32
    /* PDCurses owns this screen: do not mix raw OSC/SGR output with its
     * cursor positioning.  Curses color pairs apply the black background. */
    (void)seq;
#else
    fputs(seq, stdout);
    fflush(stdout);
#endif
}

static int
jrogue_color_index(chtype c, int *ccp)
{
    int ch;

    ch = (int) CCHAR(c);
    /* Extended-character mode uses its own wall, door, and item foregrounds. */
    if (jrogue_char_mode_pc)
    {
	switch (ch)
	{
	case '-':
	case '|':
	    *ccp = JROGUE_PAIR_WALL_EXT;
	    return TRUE;
	case FLOOR:
	    *ccp = JROGUE_PAIR_FLOOR_EXT;
	    return TRUE;
	case DOOR:
	    *ccp = JROGUE_PAIR_DOOR_EXT;
	    return TRUE;
	case GOLD:
	    *ccp = JROGUE_PAIR_GOLD_148;
	    return TRUE;
	case FOOD:
	    *ccp = JROGUE_PAIR_FOOD_148;
	    return TRUE;
	case POTION:
	case SCROLL:
	case WEAPON:
	case ARMOR:
	case AMULET:
	case RING:
	case STICK:
	    *ccp = JROGUE_PAIR_ITEM_148;
	    return TRUE;
	default:
	    break;
	}
    }
    if (ch < 0x20 || ch >= 0x20 + (int)(sizeof ccolor / sizeof ccolor[0]))
	return FALSE;
    *ccp = ccolor[ch - 0x20];
    return TRUE;
}

static void
jrogue_init_screen_chars(void)
{
    int y, x;

    if (jrogue_screen_chars_inited)
	return;
    for (y = 0; y < NUMLINES; y++)
	for (x = 0; x < NUMCOLS; x++)
	    jrogue_screen_chars[y][x] = ' ';
    jrogue_screen_chars_inited = TRUE;
}

void
jrogue_clear_screen_chars(void)
{
    int y, x;

    jrogue_init_screen_chars();
    for (y = 0; y < NUMLINES; y++)
	for (x = 0; x < NUMCOLS; x++)
	    jrogue_screen_chars[y][x] = ' ';
}

void
jrogue_remember_ch(int y, int x, chtype c)
{
    if (y < 0 || y >= NUMLINES || x < 0 || x >= NUMCOLS)
	return;
    jrogue_init_screen_chars();
    jrogue_screen_chars[y][x] = CCHAR(c);
}

int
jrogue_mvinch_char(int y, int x)
{
    if (y < 0 || y >= NUMLINES || x < 0 || x >= NUMCOLS)
	return ' ';
    jrogue_init_screen_chars();
    return jrogue_screen_chars[y][x];
}

static int
jrogue_map_cell(int y, int x)
{
    if (y < 0 || y >= NUMLINES || x < 0 || x >= NUMCOLS)
	return ' ';
    return chat(y, x);
}

static int
jrogue_wall_like(int y, int x)
{
    int ch;

    ch = jrogue_map_cell(y, x);
    return ch == '|' || ch == '-' || ch == DOOR;
}

static const char *
jrogue_wall_glyph(int y, int x, int ch, int map_context)
{
    int up, down, left, right;

    if (ch == '|')
	return "║";
    if (ch != '-')
	return NULL;
    if (!map_context)
	return "═";

    up = jrogue_wall_like(y - 1, x);
    down = jrogue_wall_like(y + 1, x);
    left = jrogue_wall_like(y, x - 1);
    right = jrogue_wall_like(y, x + 1);

    if (right && down && !left && !up)
	return "╔";
    if (left && down && !right && !up)
	return "╗";
    if (right && up && !left && !down)
	return "╚";
    if (left && up && !right && !down)
	return "╝";
    return "═";
}

const char *
jrogue_color_glyph_for(int y, int x, int ch, int map_context)
{
    if (!jrogue_char_mode_pc || MB_CUR_MAX <= 1)
	return NULL;

    ch = CCHAR(ch);
    switch (ch)
    {
    case '|':
    case '-':
	return jrogue_wall_glyph(y, x, ch, map_context);
    case DOOR:
	return "╬";
    case PASSAGE:
	return "░";
    case STAIRS:
	return "≡";
    case FLOOR:
	return "·";
    case PLAYER:
	return "☺";
    case TRAP:
	return "♦";
    case GOLD:
	return "☼";
    case POTION:
	return "¡";
    case SCROLL:
	return "♪";
    case FOOD:
	return "♣";
    case STICK:
	return "τ";
    case ARMOR:
	return "◘";
    case AMULET:
	return "♀";
    case RING:
	return "○";
    case WEAPON:
	return "↑";
    default:
	return NULL;
    }
}

/*
 * Return whether an extended map glyph uses simple reverse video.
 * This applies only to actual map cells, never to symbol/help windows.
 * In color mode, stairs retain the DOS-style reversed color treatment and
 * the player uses a dedicated passage color pair.  In monochrome mode, the
 * player is reversed while standing in a passage or maze, while stairs stay
 * in the terminal's normal attributes.  Monster letters remain reversed on
 * passage or maze-passage cells in either mode.
 */
int
jrogue_extchar_reverse_map_cell(int y, int x, int ch, int map_context)
{
    if (!jrogue_char_mode_pc || !map_context)
	return FALSE;
    if (y <= 0 || y >= STATLINE || x < 0 || x >= NUMCOLS)
	return FALSE;

    ch = CCHAR(ch);
    if (ch == STAIRS)
	return color_mode2 != FALSE;
    if (ch == PLAYER)
	return color_mode2 == FALSE && (flat(y, x) & F_PASS) != 0;
    if (ch < 'A' || ch > 'Z')
	return FALSE;
    return (flat(y, x) & F_PASS) != 0;
}

/*
 * In extended-character mode, draw the player standing in a passage with
 * a white foreground on the same gray used by the passage glyph.
 */
static int
jrogue_extchar_player_on_passage(int y, int x, int ch, int map_context)
{
    return jrogue_char_mode_pc && map_context && CCHAR(ch) == PLAYER
	&& y > 0 && y < STATLINE && x >= 0 && x < NUMCOLS
	&& (flat(y, x) & F_PASS) != 0;
}

static int
jrogue_can_use_true_black_background(void)
{
    return COLORS > 16;
}

const char *
jrogue_black_background_ansi(void)
{
    return jrogue_can_use_true_black_background()
        ? "\033[48;5;16m"
        : "\033[40m";
}

static void
jrogue_use_true_black_background_pairs(void)
{
    int i;

    if (!jrogue_can_use_true_black_background())
        return;

    for (i = 1; i <= JROGUE_PAIR_LAST; i++)
        if (bcolor[i] == COLOR_BLACK || bcolor[i] == -1)
            bcolor[i] = 16;
}

chtype
jrogue_normal_attr(void)
{
    return COLOR_PAIR(JROGUE_PAIR_NORMAL) | A_NORMAL;
}

void
jrogue_set_normal_attr(void)
{
    if (color_mode2 != FALSE)
	attrset(jrogue_normal_attr());
    else
	attrset(A_NORMAL);
}

void
jrogue_wset_normal_attr(WINDOW *wn)
{
    if (color_mode2 != FALSE)
	wattrset(wn, jrogue_normal_attr());
    else
	wattrset(wn, A_NORMAL);
}

void
jrogue_prepare_input_attr(WINDOW *wn)
{
    if (wn != NULL) {
	jrogue_wset_normal_attr(wn);
	jrogue_refresh_window(wn);
    }
    if (color_mode2 != FALSE) {
	write_ansi("\033]10;#c0c0c0\007");
	write_ansi("\033]11;#000000\007");
	write_ansi("\033[0m\033[37m");
	write_ansi(jrogue_black_background_ansi());
    }
}

static void
apply_color_background(void)
{
    if (color_mode) {
        /*
         * Match the color-mode behavior used by the Rogue Clone III macOS
         * port: only while color is enabled, ask terminal emulators that
         * understand OSC 11 to use a black background, force ANSI black
         * background, and make curses erase/blank cells use the normal
         * black-background color pair.
         */
        write_ansi("\033]10;#c0c0c0\007");
        write_ansi("\033]11;#000000\007");
        color_background_changed = TRUE;
        write_ansi("\033[37m");
        write_ansi(jrogue_black_background_ansi());
        bkgd(' ' | jrogue_normal_attr());
        jrogue_set_normal_attr();
    }
    else {
        bkgd(' ' | A_NORMAL);
        attrset(A_NORMAL);
        if (color_background_changed) {
            write_ansi("\033]110\007");
            write_ansi("\033]111\007");
            color_background_changed = FALSE;
        }
        write_ansi("\033[39;49m");
    }
}


void
restore_terminal_background(void)
{
    /* A failed `-r` restore can reach my_exit() before initscr().
     * In PDCursesMod, isendwin() asserts that SP is initialized; both
     * curses attributes and background restoration are unnecessary until
     * a curses screen exists.  In particular, preserve the original
     * file-open error instead of aborting with "Assertion failed: SP". */
    if (stdscr == NULL)
        return;

    if (!isendwin()) {
        bkgd(' ' | A_NORMAL);
        attrset(A_NORMAL);
    }
    if (color_background_changed) {
        write_ansi("\033]110\007");
        write_ansi("\033]111\007");
        color_background_changed = FALSE;
    }
    write_ansi("\033[39;49m");
}

void
refresh2(void)
{
    int i, j;

    color_mode = (color_mode) ? 1 : 0;
    color_mode2 = color_mode;

    apply_color_background();
    jrogue_set_normal_attr();
    /* Recolor the message line without reading and rewriting its glyphs.
     * mvinch() only returns the character part of a curses cell, not a
     * complete UTF-8 / wide-character cluster.  The old per-cell mvaddch()
     * loop corrupted Japanese text after restoring a colored save (and when
     * switching color mode).  mvchgat() preserves the existing text while
     * changing only its attributes. */
    (void) mvchgat(0, 0, NUMCOLS, A_NORMAL,
                   color_mode2 ? JROGUE_PAIR_NORMAL : 0, NULL);
    for (i = 0; i < NUMCOLS; i++)
	for (j = 1; j < STATLINE; j++)
	    mvaddch2(j, i, jrogue_mvinch_char(j, i));

    /*
     * The status line is intentionally not redrawn by the map loop above.
     * When color is switched off, its old color-pair attributes can otherwise
     * remain visible until some numeric status value changes.
     */
    move(STATLINE, 0);
    jrogue_set_normal_attr();
    clrtoeol();
    force_status();
    status();
}

void
start_custom_color(void)
{
    int i;

    start_color();
    use_default_colors();

    /*
     * Some terminals display curses/ANSI color 0 as dark gray instead of
     * true black.  Also, cells drawn with the default background (-1) can
     * reveal the terminal profile background instead of the game background.
     * On 256-color terminals, use xterm color 16 for every black/default
     * background cell so color mode remains consistently black.
     */
    jrogue_use_true_black_background_pairs();

    /*
     * Color 17 is used as the blue background for floor-like cells.
     * Make it darker on terminals that allow palette changes.
     */
#ifdef _WIN32
    /* Recreate the original xterm 256 palette and the #000040 floor in
     * PDCursesMod, which has a different order for its first 16 colors. */
    jrogue_windows_init_palette();
#else
    if (can_change_color() && COLORS > 16)
	init_color(16, 0, 0, 0);
    if (can_change_color() && COLORS > 17)
	init_color(17, 0, 0, 250);
#endif
/*
    init_color( 1,    0,    0,  500);
    init_color( 2,    0,  500,    0);
    init_color( 3,    0,  500,  500);
    init_color( 4,  500,    0,    0);
    init_color( 5,  500,    0,  500);
    init_color( 6,  500,  500,    0);
    init_color( 7,  500,  500,  500);
*/
    for (i = 1; i <= JROGUE_PAIR_LAST; i++) {
#ifdef _WIN32
        (void)init_pair((short)i,
            jrogue_windows_palette_color(fcolor[i]),
            jrogue_windows_palette_color(bcolor[i]));
#else
        (void)init_pair((short)i, (short)fcolor[i], (short)bcolor[i]);
#endif
    }

    apply_color_background();
}


void
mvaddch_projectile(int y, int x, int ch, int pair)
{
    if (color_mode2 != FALSE) {
	attrset(COLOR_PAIR(pair) | A_NORMAL);
	mvaddch(y, x, ch);
	jrogue_set_normal_attr();
    }
    else {
	/* Projectiles are temporary effects, not wall/map cells. */
	attrset(A_NORMAL);
	mvaddch(y, x, ch);
    }
}

int
addch2(const chtype c)
{
    int cc, rc;
    int y, x;
    int reverse;
    const char *glyph;

    getyx(stdscr, y, x);
    jrogue_remember_ch(y, x, c);
    reverse = jrogue_extchar_reverse_map_cell(y, x, CCHAR(c), TRUE);

    if (color_mode2 != FALSE
	&& jrogue_extchar_player_on_passage(y, x, CCHAR(c), TRUE))
	attrset(COLOR_PAIR(JROGUE_PAIR_PLAYER_PASSAGE) | A_NORMAL);
    else if (color_mode2 != FALSE && jrogue_color_index(c, &cc))
    {
	switch (hcolor[cc])
	{
	case 0:
	    attrset(cc == 0 ? jrogue_normal_attr() : (COLOR_PAIR(cc) | A_NORMAL));
	    break;
	case 1:
	    attrset(cc == 0 ? jrogue_normal_attr() : (COLOR_PAIR(cc) | A_NORMAL));
	    break;
	case 2:
	    attrset(COLOR_PAIR(cc) | A_REVERSE | A_BLINK);
	    break;
	case 3:
	    attrset(COLOR_PAIR(cc) | A_REVERSE );
	    break;
	default:
	    attrset(COLOR_PAIR(cc) | A_BLINK);
	    break;
	}
	if (mystout)
    attron(A_STANDOUT);
    }
    if (reverse)
	attron(A_REVERSE);
    glyph = jrogue_color_glyph_for(y, x, CCHAR(c), TRUE);
    if (glyph != NULL)
	rc = addstr(glyph);
    else
	rc = addch(c);
    if (color_mode2 == FALSE)
	standend();
    else
	jrogue_set_normal_attr();
    return rc;
}

int
waddch2(WINDOW *wn, const chtype c)
{
    int cc, rc;
    int y, x;
    int map_context, reverse;
    const char *glyph;

    getyx(wn, y, x);
    map_context = (wn == stdscr);
    if (map_context)
	jrogue_remember_ch(y, x, c);
    reverse = jrogue_extchar_reverse_map_cell(y, x, CCHAR(c), map_context);

    if (color_mode2 != FALSE
	&& jrogue_extchar_player_on_passage(y, x, CCHAR(c), map_context))
	wattrset(wn, COLOR_PAIR(JROGUE_PAIR_PLAYER_PASSAGE) | A_NORMAL);
    else if (color_mode2 != FALSE && jrogue_color_index(c, &cc))
    {
	switch (hcolor[cc])
	{
	case 0:
	    wattrset(wn, cc == 0 ? jrogue_normal_attr() : (COLOR_PAIR(cc) | A_NORMAL));
	    break;
	case 1:
	    wattrset(wn, cc == 0 ? jrogue_normal_attr() : (COLOR_PAIR(cc) | A_NORMAL));
	    break;
	case 2:
	    wattrset(wn, COLOR_PAIR(cc) | A_REVERSE | A_BLINK);
	    break;
	case 3:
	    wattrset(wn, COLOR_PAIR(cc) | A_REVERSE );
	    break;
	default:
	    wattrset(wn, COLOR_PAIR(cc) | A_BLINK);
	    break;
	}
	if (mystout)
    wattron(wn, A_STANDOUT);
    }
    if (reverse)
	wattron(wn, A_REVERSE);
    glyph = jrogue_color_glyph_for(y, x, CCHAR(c), map_context);
    if (glyph != NULL)
	rc = waddstr(wn, glyph);
    else
	rc = waddch(wn, c);
    if (color_mode2 == FALSE)
	standend();
    else
	jrogue_wset_normal_attr(wn);
    return rc;
}

int
mvaddch2(int y, int x, const chtype c)
{
    int cc, rc;
    int reverse;
    const char *glyph;

    jrogue_remember_ch(y, x, c);
    reverse = jrogue_extchar_reverse_map_cell(y, x, CCHAR(c), TRUE);

    if (color_mode2 != FALSE
	&& jrogue_extchar_player_on_passage(y, x, CCHAR(c), TRUE))
	attrset(COLOR_PAIR(JROGUE_PAIR_PLAYER_PASSAGE) | A_NORMAL);
    else if (color_mode2 != FALSE && jrogue_color_index(c, &cc))
    {
	switch (hcolor[cc])
	{
	case 0:
	    attrset(cc == 0 ? jrogue_normal_attr() : (COLOR_PAIR(cc) | A_NORMAL));
	    break;
	case 1:
	    attrset(cc == 0 ? jrogue_normal_attr() : (COLOR_PAIR(cc) | A_NORMAL));
	    break;
	case 2:
	    attrset(COLOR_PAIR(cc) | A_REVERSE | A_BLINK);
	    break;
	case 3:
	    attrset(COLOR_PAIR(cc) | A_REVERSE );
	    break;
	default:
	    attrset(COLOR_PAIR(cc) | A_BLINK);
	    break;
	}
	if (mystout)
    attron(A_STANDOUT);
    }
    if (reverse)
	attron(A_REVERSE);
    glyph = jrogue_color_glyph_for(y, x, CCHAR(c), TRUE);
    if (glyph != NULL) {
	move(y, x);
	rc = addstr(glyph);
    }
    else
	rc = mvaddch(y, x, c);
    if (color_mode2 == FALSE)
	standend();
    else
	jrogue_set_normal_attr();
    return rc;
}

int
mvwaddch2(WINDOW *wn, int y, int x, const chtype c)
{
    int cc, rc;
    int map_context, reverse;
    const char *glyph;

    map_context = (wn == stdscr);
    if (map_context)
	jrogue_remember_ch(y, x, c);
    reverse = jrogue_extchar_reverse_map_cell(y, x, CCHAR(c), map_context);

    if (color_mode2 != FALSE
	&& jrogue_extchar_player_on_passage(y, x, CCHAR(c), map_context))
	wattrset(wn, COLOR_PAIR(JROGUE_PAIR_PLAYER_PASSAGE) | A_NORMAL);
    else if (color_mode2 != FALSE && jrogue_color_index(c, &cc))
    {
	switch (hcolor[cc])
	{
	case 0:
	    wattrset(wn, cc == 0 ? jrogue_normal_attr() : (COLOR_PAIR(cc) | A_NORMAL));
	    break;
	case 1:
	    wattrset(wn, cc == 0 ? jrogue_normal_attr() : (COLOR_PAIR(cc) | A_NORMAL));
	    break;
	case 2:
	    wattrset(wn, COLOR_PAIR(cc) | A_REVERSE | A_BLINK);
	    break;
	case 3:
	    wattrset(wn, COLOR_PAIR(cc) | A_REVERSE );
	    break;
	default:
	    wattrset(wn, COLOR_PAIR(cc) | A_BLINK);
	    break;
	}
	if (mystout)
    wattron(wn, A_STANDOUT);
    }
    if (reverse)
	wattron(wn, A_REVERSE);
    glyph = jrogue_color_glyph_for(y, x, CCHAR(c), map_context);
    if (glyph != NULL)
	rc = mvwaddstr(wn, y, x, glyph);
    else
	rc = mvwaddch(wn, y, x, c);
    if (color_mode2 == FALSE)
	standend();
    else
	jrogue_wset_normal_attr(wn);
    return rc;
}

int
standout2(void)
{
    int rc;
    
    rc = standout();
    mystout = TRUE;
    return rc;
}

int
wstandout2(WINDOW *wn)
{
    int rc;

    rc = wstandout(wn);
    mystout = TRUE;
    return rc;
}

int
standend2(void)
{
    int rc;

    rc = standend();
    if (color_mode2 != FALSE)
	jrogue_set_normal_attr();
    mystout = FALSE;
    return rc;
}

int
wstandend2(WINDOW *wn)
{
    int rc;

    rc = wstandend(wn);
    if (color_mode2 != FALSE)
	jrogue_wset_normal_attr(wn);
    mystout = FALSE;
    return rc;
}
