/*
 * global variable initializaton
 *
 * @(#)extern.c	4.82 (Berkeley) 02/05/99
 *
 * Rogue: Exploring the Dungeons of Doom
 * Copyright (C) 1980-1983, 1985, 1999 Michael Toy, Ken Arnold and Glenn Wichman
 * All rights reserved.
 *
 * See the file LICENSE.TXT for full copyright and licensing information.
 */

/* Most global variables and original game data are defined here, or in
 * vers.c or init.c.  Hybrid/JEC color/display support is in jec/color.c;
 * shared UTF-8 text boundaries and display widths are in jec/unicode_text.c;
 * selectable monster rule-set data and helpers are in monsters.c. */

#include <curses.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <strings.h>
#include <langinfo.h>
#include <sys/select.h>
#else
#include <windows.h>
#endif
#include "rogue.h"
#ifdef _WIN32
#include "windows/rogue_display.h"
#endif

int  after;				/* True if we want after daemons */
int  again;				/* Repeating the last command */
int  noscore;				/* Was a wizard sometime */
int  seenstairs;			/* Have seen the stairs (for lsd) */
int  amulet = FALSE;			/* He found the amulet */
int  door_stop = FALSE;			/* Stop running when we pass a door */
int  firstmove = FALSE;			/* First move after setting door_stop */
int  has_hit = FALSE;			/* Has a "hit" message pending in msg */
int  in_shell = FALSE;			/* True if executing a shell */
int  inv_describe = TRUE;		/* Say which way items are being used */
int  jump = FALSE;			/* Show running as series of jumps */
int  kamikaze = FALSE;			/* to_death really to DEATH */
int  lower_msg = FALSE;			/* Messages should start w/lower case */
int  move_on = FALSE;			/* Next move shouldn't pick up items */
int  msg_esc = FALSE;			/* Check for ESC from msg's --More-- */
#ifdef MODERN_ROGUE_OPTIONS
int  passgo = TRUE;			/* Follow passages */
#else
int  passgo = FALSE;			/* Follow passages */
#endif
int  q_comm = FALSE;			/* Are we executing a 'Q' command? */
int  running = FALSE;			/* True if player is running */
int  save_msg = TRUE;			/* Remember last msg */
int  stat_msg = FALSE;			/* Should status() print as a msg() */
int  terse = FALSE;				/* True if we should be short */
int  to_death = FALSE;			/* Fighting is to the death! */
int  monster_mode = MONSTER_MODE_54;	/* Selected monster rule set */
#ifdef MASTER
int  wizard = FALSE;			/* True if allows wizard commands */
#endif
int  pack_used[26] = {			/* Is the character used in the pack? */
    FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,
    FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,
    FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE
};

int  dir_ch;				/* Direction from last get_dir() call */
char file_name[MAXSTR];			/* Save file name */
char huh[MAXSTR];			/* The last message printed */
const char *p_colors[MAXPOTIONS];		/* Colors of the potions */
char prbuf[2*MAXSTR];			/* buffer for sprintfs */
const char *r_stones[MAXRINGS];		/* Stone settings of the rings */
int  runch;				/* Direction player is running */
char *s_names[MAXSCROLLS];		/* Names of the scrolls */
int  take;				/* Thing she is taking */
char whoami[MAXSTR];			/* Name of player */
const char *ws_made[MAXSTICKS];		/* What sticks are made of */
const char *ws_type[MAXSTICKS];	/* Is it a wand or a staff */
char fruit[MAXSTR] =			/* Favorite fruit */
		{ JSTR_STATIC("ネバネバかび", "slime-mold") };
char home[MAXSTR] = { '\0' };		/* User's home directory */
char rogue_macro[ROGUE_MACRO_MAX + 1] = "v"; /* DOS 1.48-style macro */
const char *rogue_macro_typeahead = "";	/* pending macro input */
int n_objs;				/* # items listed in inventory() call */
int ntraps;				/* Number of traps on this level */
int hungry_state = 0;			/* How hungry is he */
int inpack = 0;				/* Number of things in pack */
int level = 1;				/* What level she is on */
int max_hit;				/* Max damage done to her in to_death */
int max_level;				/* Deepest player has gone */
int mpos = 0;				/* Where cursor is on top line */
int no_food = 0;			/* Number of levels without food */
const int a_class[MAXARMORS] = {		/* Armor class for each armor type */
	8,	/* LEATHER */
	7,	/* RING_MAIL */
	7,	/* STUDDED_LEATHER */
	6,	/* SCALE_MAIL */
	5,	/* CHAIN_MAIL */
	4,	/* SPLINT_MAIL */
	4,	/* BANDED_MAIL */
	3,	/* PLATE_MAIL */
};

int count = 0;				/* Number of times to repeat command */
FILE *scoreboard = NULL;		/* File descriptor for score file */
int food_left;				/* Amount of food in hero's stomach */
int lastscore = -1;			/* Score before this turn */
int no_command = 0;			/* Number of turns asleep */
int no_move = 0;			/* Number of turns held in place */
int purse = 0;				/* How much gold he has */
int quiet = 0;				/* Number of quiet turns */
int vf_hit = 0;				/* Number of time flytrap has hit */
int _COLS;
int _LINES;

unsigned int dnum;				/* Dungeon number */
unsigned int seed;				/* Random number seed */
const int e_levels[] = {
        10L,
	20L,
	40L,
	80L,
       160L,
       320L,
       640L,
      1300L,
      2600L,
      5200L,
     13000L,
     26000L,
     50000L,
    100000L,
    200000L,
    400000L,
    800000L,
   2000000L,
   4000000L,
   8000000L,
	 0L
};

#ifdef MODERN_ROGUE_OPTIONS
int	color_mode = TRUE;	/* Color Char Mode */
int	show_cursor = FALSE;	/* Show cursor during play */
#else
int	color_mode = FALSE;	/* Color Char Mode */
int	show_cursor = TRUE;	/* Show cursor during play */
#endif
int	jrogue_char_mode_pc = FALSE;	/* Use DOS 1.48 extended characters */
int	color_mode2 = FALSE;

size_t
jrogue_strlcpy(char *dst, const char *src, size_t dstsize)
{
    size_t srclen, copylen;

    if (src == NULL)
	src = "";
    srclen = strlen(src);
    if (dstsize != 0)
    {
	copylen = (srclen >= dstsize) ? dstsize - 1 : srclen;
	if (copylen != 0)
	    memcpy(dst, src, copylen);
	dst[copylen] = '\0';
    }
    return srclen;
}

size_t
jrogue_strlcat(char *dst, const char *src, size_t dstsize)
{
    size_t dstlen, srclen, copylen;

    if (src == NULL)
	src = "";
    dstlen = strlen(dst);
    srclen = strlen(src);
    if (dstlen >= dstsize)
	return dstsize + srclen;
    copylen = dstsize - dstlen - 1;
    if (copylen > srclen)
	copylen = srclen;
    if (copylen != 0)
	memcpy(dst + dstlen, src, copylen);
    dst[dstlen + copylen] = '\0';
    return dstlen + srclen;
}



void
jrogue_show_cursor(int show)
{
#ifdef _WIN32
    jrogue_windows_set_cursor_visible(show);
#else
    (void)curs_set(show ? 1 : 0);
#endif
}

void
jrogue_restore_cursor(void)
{
    jrogue_show_cursor(show_cursor);
}

/* During the opening curtain, new_level() and msg() must draw only to
 * stdscr.  In particular endmsg() refreshes the entire window and otherwise
 * reveals the dungeon before the curtain starts rising.  Suppress physical
 * updates *only* while constructing the first level, not during animation.
 * Do not call wnoutrefresh() here either: that would update the virtual
 * terminal image with dungeon cells and allow a later doupdate() to leak it.
 */
static int jrogue_screen_updates_suspended = FALSE;

void
jrogue_suspend_screen_updates(int suspend)
{
    jrogue_screen_updates_suspended = suspend ? TRUE : FALSE;
}

/* Keep all platform-specific cursor/flicker handling behind common wrappers.
 * On macOS/Linux these remain the original curses operations. */
int
jrogue_refresh_window(WINDOW *win)
{
    if (jrogue_screen_updates_suspended)
        return OK;
#ifdef _WIN32
    return jrogue_windows_refresh_window(win);
#else
    return wrefresh(win);
#endif
}

int
jrogue_update_screen(void)
{
    if (jrogue_screen_updates_suspended)
        return OK;
#ifdef _WIN32
    return jrogue_windows_update_screen();
#else
    return doupdate();
#endif
}

int
jrogue_endwin(void)
{
    int result = endwin();
#ifdef _WIN32
    jrogue_windows_restore_terminal_cursor();
#endif
    return result;
}


int
jrogue_locale_is_utf8(void)
{
    const char *codeset;

#ifdef _WIN32
    (void)codeset;
    /* The native Windows console bootstrap selects UTF-8.  This probes
     * the active output code page; input and drawing use their own paths. */
    return GetConsoleOutputCP() == CP_UTF8;
#else
    codeset = nl_langinfo(CODESET);
    return codeset != NULL
	&& (strcasecmp(codeset, "UTF-8") == 0
	    || strcasecmp(codeset, "UTF8") == 0);
#endif
}


void msleep(int sleeptime)
{
#ifdef _WIN32
    if (sleeptime > 0)
        Sleep((DWORD)sleeptime);
#else
    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = sleeptime * 1000;
    select(0, NULL, NULL, NULL, &tv);
#endif
}

coord delta;				/* Change indicated to get_dir() */
coord oldpos;				/* Position before last look() call */
coord stairs;				/* Location of staircase */

PLACE places[MAXLINES*MAXCOLS];		/* level map */

THING *cur_armor;			/* What he is wearing */
THING *cur_ring[2];			/* Which rings are being worn */
THING *cur_weapon;			/* Which weapon he is weilding */
THING *lvl_obj = NULL;			/* List of objects on this level */
THING *mlist = NULL;			/* List of monsters on the level */
THING player;				/* His stats */
					/* restart of game */

WINDOW *hw = NULL;			/* used as a scratch window */

#define INIT_STATS { 16, 0, 1, 10, 12, "1x4", 12 }

struct stats max_stats = INIT_STATS;	/* The maximum for the player */

struct room *oldrp;			/* Roomin(&oldpos) */
struct room rooms[MAXROOMS];		/* One for each room -- A level */
struct room passages[MAXPASS] =		/* One for each passage */
{
    { {0, 0}, {0, 0}, {0, 0}, 0, ISGONE|ISDARK, 0, {{0,0}} },
    { {0, 0}, {0, 0}, {0, 0}, 0, ISGONE|ISDARK, 0, {{0,0}} },
    { {0, 0}, {0, 0}, {0, 0}, 0, ISGONE|ISDARK, 0, {{0,0}} },
    { {0, 0}, {0, 0}, {0, 0}, 0, ISGONE|ISDARK, 0, {{0,0}} },
    { {0, 0}, {0, 0}, {0, 0}, 0, ISGONE|ISDARK, 0, {{0,0}} },
    { {0, 0}, {0, 0}, {0, 0}, 0, ISGONE|ISDARK, 0, {{0,0}} },
    { {0, 0}, {0, 0}, {0, 0}, 0, ISGONE|ISDARK, 0, {{0,0}} },
    { {0, 0}, {0, 0}, {0, 0}, 0, ISGONE|ISDARK, 0, {{0,0}} },
    { {0, 0}, {0, 0}, {0, 0}, 0, ISGONE|ISDARK, 0, {{0,0}} },
    { {0, 0}, {0, 0}, {0, 0}, 0, ISGONE|ISDARK, 0, {{0,0}} },
    { {0, 0}, {0, 0}, {0, 0}, 0, ISGONE|ISDARK, 0, {{0,0}} },
    { {0, 0}, {0, 0}, {0, 0}, 0, ISGONE|ISDARK, 0, {{0,0}} }
};

#define ___ 1
#define XX 10
struct monster monsters[26] =
    {
/* Rogue 5.4 defaults.  jrogue_apply_monster_mode() replaces the complete
 * table when monster=148 or monster=52 is selected. */
/* Name                 CARRY FLAG                         str, exp, lvl, amr, hpt, dmg */
{ JSTR_STATIC("水の怪物", "aquator"),       0, ISMEAN,                    { XX,  20,  5,  2, ___, "0x0/0x0", 0 } },
{ JSTR_STATIC("こうもり", "bat"),            0, ISFLY,                     { XX,   1,  1,  3, ___, "1x2", 0 } },
{ JSTR_STATIC("ケンタウロス", "centaur"),   15, 0,                         { XX,  17,  4,  4, ___, "1x2/1x5/1x5", 0 } },
{ JSTR_STATIC("ドラゴン", "dragon"),       100, ISMEAN,                    { XX,5000, 10, -1, ___, "1x8/1x8/3x10", 0 } },
{ JSTR_STATIC("エミュー", "emu"),            0, ISMEAN,                    { XX,   2,  1,  7, ___, "1x2", 0 } },
{ JSTR_STATIC("ハエトリグサ", "venus flytrap"), 0, ISMEAN,                { XX,  80,  8,  3, ___, "0x0", 0 } },
{ JSTR_STATIC("グリフィン", "griffin"),      20, ISMEAN|ISFLY|ISREGEN,     { XX,2000, 13,  2, ___, "4x3/3x5", 0 } },
{ JSTR_STATIC("ホブゴブリン", "hobgoblin"),  0, ISMEAN,                    { XX,   3,  1,  5, ___, "1x8", 0 } },
{ JSTR_STATIC("氷の怪物", "ice monster"),    0, 0,                         { XX,   5,  1,  9, ___, "0x0", 0 } },
{ JSTR_STATIC("ジャバウォック", "jabberwock"),70, 0,                      { XX,3000, 15,  6, ___, "2x12/2x4", 0 } },
{ JSTR_STATIC("はやぶさ", "kestrel"),         0, ISMEAN|ISFLY,              { XX,   1,  1,  7, ___, "1x4", 0 } },
{ JSTR_STATIC("レプラコーン", "leprechaun"),  0, 0,                         { XX,  10,  3,  8, ___, "1x1", 0 } },
{ JSTR_STATIC("メデューサ", "medusa"),       40, ISMEAN,                    { XX, 200,  8,  2, ___, "3x4/3x4/2x5", 0 } },
{ JSTR_STATIC("ニンフ", "nymph"),           100, 0,                         { XX,  37,  3,  9, ___, "0x0", 0 } },
{ JSTR_STATIC("オーク", "orc"),              15, ISGREED,                   { XX,   5,  1,  6, ___, "1x8", 0 } },
{ JSTR_STATIC("幽霊", "phantom"),             0, ISINVIS,                    { XX, 120,  8,  3, ___, "4x4", 0 } },
{ JSTR_STATIC("半シマウマ", "quagga"),         0, ISMEAN,                    { XX,  15,  3,  3, ___, "1x5/1x5", 0 } },
{ JSTR_STATIC("がらがらへび", "rattlesnake"), 0, ISMEAN,                    { XX,   9,  2,  3, ___, "1x6", 0 } },
{ JSTR_STATIC("へび", "snake"),               0, ISMEAN,                    { XX,   2,  1,  5, ___, "1x3", 0 } },
{ JSTR_STATIC("トロル", "troll"),            50, ISREGEN|ISMEAN,            { XX, 120,  6,  4, ___, "1x8/1x8/2x6", 0 } },
{ JSTR_STATIC("黒ユニコーン", "black unicorn"),0, ISMEAN,                  { XX, 190,  7, -2, ___, "1x9/1x9/2x9", 0 } },
{ JSTR_STATIC("ヴァンパイア", "vampire"),    20, ISREGEN|ISMEAN,            { XX, 350,  8,  1, ___, "1x10", 0 } },
{ JSTR_STATIC("死霊", "wraith"),              0, 0,                         { XX,  55,  5,  4, ___, "1x6", 0 } },
{ JSTR_STATIC("ゼロック", "xeroc"),          30, 0,                         { XX, 100,  7,  7, ___, "4x4", 0 } },
{ JSTR_STATIC("イエティ", "yeti"),           30, 0,                         { XX,  50,  4,  6, ___, "1x6/1x6", 0 } },
{ JSTR_STATIC("ゾンビ", "zombie"),            0, ISMEAN,                    { XX,   6,  2,  8, ___, "1x8", 0 } }
    };

#undef ___
#undef XX

struct obj_info things[NUMTHINGS] = {
    { NULL, 27, 0, NULL, FALSE },	/* potion */
    { NULL, 30, 0, NULL, FALSE },	/* scroll */
    { NULL, 17, 0, NULL, FALSE },	/* food */
    { NULL,  8, 0, NULL, FALSE },	/* weapon */
    { NULL,  8, 0, NULL, FALSE },	/* armor */
    { NULL,  5, 0, NULL, FALSE },	/* ring */
    { NULL,  5, 0, NULL, FALSE }	/* stick */
};

struct obj_info arm_info[MAXARMORS] = {
    { JSTR_STATIC("革のよろい", "leather armor"),		     20,	 20, NULL, FALSE },
    { JSTR_STATIC("鉄環のよろい", "ring mail"),		 15,	 25, NULL, FALSE },
    { JSTR_STATIC("鋲つき革のよろい", "studded leather armor"),	 15,	 20, NULL, FALSE },
    { JSTR_STATIC("鱗のよろい", "scale mail"),		     13,	 30, NULL, FALSE },
    { JSTR_STATIC("鎖のよろい", "chain mail"),		     12,	 75, NULL, FALSE },
    { JSTR_STATIC("鉄片のよろい", "splint mail"),		 10,	 80, NULL, FALSE },
    { JSTR_STATIC("帯金のよろい", "banded mail"),		 10,	 90, NULL, FALSE },
    { JSTR_STATIC("全身のよろい", "plate mail"),		  5,	150, NULL, FALSE },
};
/*
 * The original 14 weights are proportionally scaled from 100% to 92%
 * using largest-remainder rounding.  P_PARALYZE and P_NOP use the
 * requested 7% and 1%, leaving the complete table at exactly 100%.
 */
struct obj_info pot_info[MAXPOTIONS] = {
    { JSTR_STATIC("頭が混乱する", "confusion"),		         6,   5, NULL, FALSE },
    { JSTR_STATIC("幻覚をおこす", "hallucination"),	         	 7,   5, NULL, FALSE },
    { JSTR_STATIC("毒の", "poison"),			             7,   5, NULL, FALSE },
    { JSTR_STATIC("強さが増す", "gain strength"),		            12, 150, NULL, FALSE },
    { JSTR_STATIC("見えないものが見える", "see invisible"),		 3, 100, NULL, FALSE },
    { JSTR_STATIC("傷を治す", "healing"),	        	12, 130, NULL, FALSE },
    { JSTR_STATIC("怪物探知の", "monster detection"),	                 6, 130, NULL, FALSE },
    { JSTR_STATIC("魔法探知の", "magic detection"),	                 5, 105, NULL, FALSE },
    { JSTR_STATIC("レベルが上がる", "raise level"),	        	 2, 250, NULL, FALSE },
    { JSTR_STATIC("とてもよく傷を治す", "extra healing"),		 5, 200, NULL, FALSE },
    { JSTR_STATIC("素早くなる", "haste self"),		             5, 190, NULL, FALSE },
    { JSTR_STATIC("強さが元にもどる", "restore strength"),	        12, 130, NULL, FALSE },
    { JSTR_STATIC("目が見えなくなる", "blindness"),	     	 5,   5, NULL, FALSE },
    { JSTR_STATIC("空中に浮きあがる", "levitation"),	     	 5,  75, NULL, FALSE },
    { JSTR_STATIC("体が動かなくなる", "paralysis"),		 7,   5, NULL, FALSE },
    { JSTR_STATIC("のどをうるおす", "thirst quenching"),		 1,   5, NULL, FALSE },
};
struct obj_info ring_info[MAXRINGS] = {
    { JSTR_STATIC("守りの", "protection"),		                 9, 400, NULL, FALSE },
    { JSTR_STATIC("強さが増す", "add strength"),		             9, 400, NULL, FALSE },
    { JSTR_STATIC("強さが減らない", "sustain strength"),	             5, 280, NULL, FALSE },
    { JSTR_STATIC("探索の", "searching"),		                10, 420, NULL, FALSE },
    { JSTR_STATIC("見えないものが見える", "see invisible"),		10, 310, NULL, FALSE },
    { JSTR_STATIC("飾りものの", "adornment"),		             1,  10, NULL, FALSE },
    { JSTR_STATIC("怪物を怒らせる", "aggravate monster"),	            10,  10, NULL, FALSE },
    { JSTR_STATIC("機敏になる", "dexterity"),		             8, 440, NULL, FALSE },
    { JSTR_STATIC("ダメージを増やす", "increase damage"),	         8, 400, NULL, FALSE },
    { JSTR_STATIC("再生の", "regeneration"),		                 4, 460, NULL, FALSE },
    { JSTR_STATIC("消化が遅くなる", "slow digestion"),	        	 9, 240, NULL, FALSE },
    { JSTR_STATIC("テレポートする", "teleportation"),	        	 5,  30, NULL, FALSE },
    { JSTR_STATIC("身を隠す", "stealth"),		             7, 470, NULL, FALSE },
    { JSTR_STATIC("よろいが丈夫になる", "maintain armor"),	     	 5, 380, NULL, FALSE },
};
struct obj_info scr_info[MAXSCROLLS] = {
    { JSTR_STATIC("怪物を混乱させる", "monster confusion"),       8, 140, NULL, FALSE },
    { JSTR_STATIC("魔法の地図の", "magic mapping"),               5, 150, NULL, FALSE },
    { JSTR_STATIC("怪物を封じこめる", "hold monster"),            3, 180, NULL, FALSE },
    { JSTR_STATIC("眠りにおちる", "sleep"),                       5,   5, NULL, FALSE },
    { JSTR_STATIC("よろいに魔法をかける", "enchant armor"),       8, 160, NULL, FALSE },
    { JSTR_STATIC("持ちものの種類がわかる", "identify"),         27, 100, NULL, FALSE },
    { JSTR_STATIC("怪物を怖がらせる", "scare monster"),           4, 200, NULL, FALSE },
    { JSTR_STATIC("食糧を見つける", "food detection"),            4,  50, NULL, FALSE },
    { JSTR_STATIC("テレポートする", "teleportation"),             7, 165, NULL, FALSE },
    { JSTR_STATIC("武器に魔法をかける", "enchant weapon"),       10, 150, NULL, FALSE },
    { JSTR_STATIC("怪物を作りだす", "create monster"),            5,  75, NULL, FALSE },
    { JSTR_STATIC("のろいを解く", "remove curse"),                8, 105, NULL, FALSE },
    { JSTR_STATIC("怪物を怒らせる", "aggravate monsters"),        4,  20, NULL, FALSE },
    { JSTR_STATIC("白紙の", "blank paper"),                       1,   5, NULL, FALSE },
    { JSTR_STATIC("武器を怪物殺しにする", "vorpalize weapon"),    1, 300, NULL, FALSE },
};

struct obj_info weap_info[MAXWEAPONS + 1] = {
    { JSTR_STATIC("つちほこ", "mace"),				11,   8, NULL, FALSE },
    { JSTR_STATIC("長い剣", "long sword"),			11,  15, NULL, FALSE },
    { JSTR_STATIC("短弓", "short bow"),			12,  15, NULL, FALSE },
    { JSTR_STATIC("矢", "arrow"),				12,   1, NULL, FALSE },
    { JSTR_STATIC("短剣", "dagger"),				 8,   3, NULL, FALSE },
    { JSTR_STATIC("両手持ちの剣", "two handed sword"),		10,  75, NULL, FALSE },
    { JSTR_STATIC("投げ矢", "dart"),				12,   2, NULL, FALSE },
    { JSTR_STATIC("手裏剣", "shuriken"),			12,   5, NULL, FALSE },
    { JSTR_STATIC("やり", "spear"),				12,   5, NULL, FALSE },
    { NULL, 0, 0, NULL, FALSE },	/* DO NOT REMOVE: fake entry for dragon/ice monster breath */
};
struct obj_info ws_info[MAXSTICKS] = {
    { JSTR_STATIC("灯りの", "light"),			11, 250, NULL, FALSE },
    { JSTR_STATIC("怪物を見えなくする", "invisibility"),		 5,   5, NULL, FALSE },
    { JSTR_STATIC("いなずまの", "lightning"),		 3, 330, NULL, FALSE },
    { JSTR_STATIC("火の", "fire"),			 3, 330, NULL, FALSE },
    { JSTR_STATIC("冷気の", "cold"),			 3, 330, NULL, FALSE },
    { JSTR_STATIC("変身させる", "polymorph"),		14, 310, NULL, FALSE },
    { JSTR_STATIC("魔法のミサイルの", "magic missile"),		 9, 170, NULL, FALSE },
    { JSTR_STATIC("怪物を素早くする", "haste monster"),		 9,   5, NULL, FALSE },
    { JSTR_STATIC("怪物を遅くする", "slow monster"),		10, 350, NULL, FALSE },
    { JSTR_STATIC("いのちを削る", "drain life"),		 8, 300, NULL, FALSE },
    { JSTR_STATIC("役に立たない", "nothing"),		 1,   5, NULL, FALSE },
    { JSTR_STATIC("怪物を遠くに飛ばす", "teleport away"),		 5, 340, NULL, FALSE },
    { JSTR_STATIC("怪物を引き寄せる", "teleport to"),		 5,  50, NULL, FALSE },
    { JSTR_STATIC("魔力を封じる", "cancellation"),		 5, 280, NULL, FALSE },
    { JSTR_STATIC("打撃の", "striking"),			 9,  75, NULL, FALSE },
};

/* numscores and allscore are defined in mach_dep.c. */
int between;

#define _X_ { EMPTY }

struct delayed_action d_list[MAXDAEMONS] = {
    _X_, _X_, _X_, _X_, _X_, _X_, _X_, _X_, _X_, _X_,
    _X_, _X_, _X_, _X_, _X_, _X_, _X_, _X_, _X_, _X_,
};

int group = 2;


static void
jrogue_apply_default_fruit(void)
{
    if (strcmp(fruit, "slime-mold") == 0 || strcmp(fruit, "ネバネバかび") == 0)
	jrogue_strlcpy(fruit, JSTR("ネバネバかび", "slime-mold"), MAXSTR);
}


void
jrogue_apply_language(void)
{
    jrogue_apply_init_language();
    jrogue_apply_fight_language();
    jrogue_apply_options_language();
    jrogue_apply_potions_language();
    jrogue_apply_rip_language();
    jrogue_apply_default_fruit();
    jrogue_rebuild_scroll_names();
    jrogue_apply_monster_names();
    arm_info[0].oi_name = JSTR("革のよろい", "leather armor");
    arm_info[1].oi_name = JSTR("鉄環のよろい", "ring mail");
    arm_info[2].oi_name = JSTR("鋲つき革のよろい", "studded leather armor");
    arm_info[3].oi_name = JSTR("鱗のよろい", "scale mail");
    arm_info[4].oi_name = JSTR("鎖のよろい", "chain mail");
    arm_info[5].oi_name = JSTR("鉄片のよろい", "splint mail");
    arm_info[6].oi_name = JSTR("帯金のよろい", "banded mail");
    arm_info[7].oi_name = JSTR("全身のよろい", "plate mail");
    pot_info[0].oi_name = JSTR("頭が混乱する", "confusion");
    pot_info[1].oi_name = JSTR("幻覚をおこす", "hallucination");
    pot_info[2].oi_name = JSTR("毒の", "poison");
    pot_info[3].oi_name = JSTR("強さが増す", "gain strength");
    pot_info[4].oi_name = JSTR("見えないものが見える", "see invisible");
    pot_info[5].oi_name = JSTR("傷を治す", "healing");
    pot_info[6].oi_name = JSTR("怪物探知の", "monster detection");
    pot_info[7].oi_name = JSTR("魔法探知の", "magic detection");
    pot_info[8].oi_name = JSTR("レベルが上がる", "raise level");
    pot_info[9].oi_name = JSTR("とてもよく傷を治す", "extra healing");
    pot_info[10].oi_name = JSTR("素早くなる", "haste self");
    pot_info[11].oi_name = JSTR("強さが元にもどる", "restore strength");
    pot_info[12].oi_name = JSTR("目が見えなくなる", "blindness");
    pot_info[13].oi_name = JSTR("空中に浮きあがる", "levitation");
    pot_info[14].oi_name = JSTR("体が動かなくなる", "paralysis");
    pot_info[15].oi_name = JSTR("のどをうるおす", "thirst quenching");
    ring_info[0].oi_name = JSTR("守りの", "protection");
    ring_info[1].oi_name = JSTR("強さが増す", "add strength");
    ring_info[2].oi_name = JSTR("強さが減らない", "sustain strength");
    ring_info[3].oi_name = JSTR("探索の", "searching");
    ring_info[4].oi_name = JSTR("見えないものが見える", "see invisible");
    ring_info[5].oi_name = JSTR("飾りものの", "adornment");
    ring_info[6].oi_name = JSTR("怪物を怒らせる", "aggravate monster");
    ring_info[7].oi_name = JSTR("機敏になる", "dexterity");
    ring_info[8].oi_name = JSTR("ダメージを増やす", "increase damage");
    ring_info[9].oi_name = JSTR("再生の", "regeneration");
    ring_info[10].oi_name = JSTR("消化が遅くなる", "slow digestion");
    ring_info[11].oi_name = JSTR("テレポートする", "teleportation");
    ring_info[12].oi_name = JSTR("身を隠す", "stealth");
    ring_info[13].oi_name = JSTR("よろいが丈夫になる", "maintain armor");
    scr_info[0].oi_name = JSTR("怪物を混乱させる", "monster confusion");
    scr_info[1].oi_name = JSTR("魔法の地図の", "magic mapping");
    scr_info[2].oi_name = JSTR("怪物を封じこめる", "hold monster");
    scr_info[3].oi_name = JSTR("眠りにおちる", "sleep");
    scr_info[4].oi_name = JSTR("よろいに魔法をかける", "enchant armor");
    scr_info[5].oi_name = JSTR("持ちものの種類がわかる", "identify");
    scr_info[6].oi_name = JSTR("怪物を怖がらせる", "scare monster");
    scr_info[7].oi_name = JSTR("食糧を見つける", "food detection");
    scr_info[8].oi_name = JSTR("テレポートする", "teleportation");
    scr_info[9].oi_name = JSTR("武器に魔法をかける", "enchant weapon");
    scr_info[10].oi_name = JSTR("怪物を作りだす", "create monster");
    scr_info[11].oi_name = JSTR("のろいを解く", "remove curse");
    scr_info[12].oi_name = JSTR("怪物を怒らせる", "aggravate monsters");
    scr_info[13].oi_name = JSTR("白紙の", "blank paper");
    scr_info[14].oi_name = JSTR("武器を怪物殺しにする", "vorpalize weapon");
    weap_info[0].oi_name = JSTR("つちほこ", "mace");
    weap_info[1].oi_name = JSTR("長い剣", "long sword");
    weap_info[2].oi_name = JSTR("短弓", "short bow");
    weap_info[3].oi_name = JSTR("矢", "arrow");
    weap_info[4].oi_name = JSTR("短剣", "dagger");
    weap_info[5].oi_name = JSTR("両手持ちの剣", "two handed sword");
    weap_info[6].oi_name = JSTR("投げ矢", "dart");
    weap_info[7].oi_name = JSTR("手裏剣", "shuriken");
    weap_info[8].oi_name = JSTR("やり", "spear");
    ws_info[0].oi_name = JSTR("灯りの", "light");
    ws_info[1].oi_name = JSTR("怪物を見えなくする", "invisibility");
    ws_info[2].oi_name = JSTR("いなずまの", "lightning");
    ws_info[3].oi_name = JSTR("火の", "fire");
    ws_info[4].oi_name = JSTR("冷気の", "cold");
    ws_info[5].oi_name = JSTR("変身させる", "polymorph");
    ws_info[6].oi_name = JSTR("魔法のミサイルの", "magic missile");
    ws_info[7].oi_name = JSTR("怪物を素早くする", "haste monster");
    ws_info[8].oi_name = JSTR("怪物を遅くする", "slow monster");
    ws_info[9].oi_name = JSTR("いのちを削る", "drain life");
    ws_info[10].oi_name = JSTR("役に立たない", "nothing");
    ws_info[11].oi_name = JSTR("怪物を遠くに飛ばす", "teleport away");
    ws_info[12].oi_name = JSTR("怪物を引き寄せる", "teleport to");
    ws_info[13].oi_name = JSTR("魔力を封じる", "cancellation");
    ws_info[14].oi_name = JSTR("打撃の", "striking");
}
