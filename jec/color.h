/*
 * Hybrid/JEC color and extended-character display support.
 * See LICENSE.TXT for copyright and licensing information.
 */
#ifndef JROGUE_COLOR_H
#define JROGUE_COLOR_H

#define JROGUE_PAIR_WIN_GREEN 2
#define JROGUE_PAIR_WIN_YELLOW 3
#define JROGUE_PAIR_NORMAL 7
#define JROGUE_PAIR_FLOOR 11
#define JROGUE_PAIR_WALL 41
#define JROGUE_PAIR_PASSAGE 42
#define JROGUE_PAIR_PROJECTILE_RED 44
#define JROGUE_PAIR_PROJECTILE_CYAN 45
#define JROGUE_PAIR_PROJECTILE_YELLOW 46
#define JROGUE_PAIR_CURTAIN_FRAME 50
#define JROGUE_PAIR_CURTAIN_FILL 51
#define JROGUE_PAIR_PLAYER_PASSAGE 52
#define JROGUE_PAIR_ITEM_148 53
#define JROGUE_PAIR_FOOD_148 54
#define JROGUE_PAIR_GOLD_148 55
#define JROGUE_PAIR_WALL_EXT 56
#define JROGUE_PAIR_DOOR_EXT 57
#define JROGUE_PAIR_FLOOR_EXT 58
#define JROGUE_PAIR_LAST JROGUE_PAIR_FLOOR_EXT

#define JROGUE_SCORE_TITLE_COLOR 221
#define JROGUE_SCORE_HEADER_COLOR 114
#define JROGUE_SCORE_TITLE_ANSI "\x1b[38;5;221m"
#define JROGUE_SCORE_HEADER_ANSI "\x1b[38;5;114m"
#define JROGUE_SCORE_HIGHLIGHT_ANSI "\x1b[48;5;153m\x1b[30m"

extern int ccolor[0x60];
extern int fcolor[];
extern int bcolor[];
extern int hcolor[];
extern int mystout;

void refresh2(void);
void start_custom_color(void);
void restore_terminal_background(void);
const char *jrogue_black_background_ansi(void);
chtype jrogue_normal_attr(void);
void jrogue_set_normal_attr(void);
void jrogue_wset_normal_attr(WINDOW *wn);
void jrogue_prepare_input_attr(WINDOW *wn);
void mvaddch_projectile(int y, int x, int ch, int pair);

void jrogue_clear_screen_chars(void);
void jrogue_remember_ch(int y, int x, chtype c);
int jrogue_mvinch_char(int y, int x);
const char *jrogue_color_glyph_for(int y, int x, int ch, int map_context);
int jrogue_extchar_reverse_map_cell(int y, int x, int ch, int map_context);

int addch2(const chtype c);
int waddch2(WINDOW *wn, const chtype c);
int mvaddch2(int y, int x, const chtype c);
int mvwaddch2(WINDOW *wn, int y, int x, const chtype c);
int standout2(void);
int wstandout2(WINDOW *wn);
int standend2(void);
int wstandend2(WINDOW *wn);

#endif /* JROGUE_COLOR_H */
