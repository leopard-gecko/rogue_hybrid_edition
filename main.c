/*
 * Rogue: Exploring the Dungeons of Doom
 * Copyright (C) 1980-1983, 1985, 1999 Michael Toy, Ken Arnold and Glenn Wichman
 * All rights reserved.
 *
 * See the file LICENSE.TXT for full copyright and licensing information.
 *
 * @(#)main.c	4.22 (Berkeley) 02/05/99
 */

#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#ifdef _WIN32
#include <conio.h> /* Must precede curses.h (getch macro). */
#endif
#include <curses.h>
#include <locale.h>
#ifndef _WIN32
#include <unistd.h>
#else
#include "windows/rogue_console_bootstrap.h"
#include "windows/rogue_launch.h"
#include "windows/rogue_unicode.h"
#endif
#include "rogue.h"

#define START_CURTAIN_PAIR_FRAME JROGUE_PAIR_CURTAIN_FRAME
#define START_CURTAIN_PAIR_FILL JROGUE_PAIR_CURTAIN_FILL
#define START_CURTAIN_DELAY_MS 35
#define START_CURTAIN_FILL_INSET 1
/* The dungeon occupies rows 0..STATLINE-1; row STATLINE is the status bar.
 * Do not use _LINES here: the host may expose more than 24 rows even after
 * a Windows Terminal resize request, and the animation must not descend
 * into the status line or below the fixed 80x24 game viewport. */
#define START_CURTAIN_LAST_ROW (STATLINE - 1)

static int
jrogue_start_curtain_enabled(void)
{
    return LINES >= NUMLINES && COLS >= NUMCOLS && STATLINE >= 20;
}

static void
jrogue_start_curtain_add_glyph(int utf8, const char *glyph, chtype acs)
{
    if (utf8)
        addstr(glyph);
    else
        addch(acs);
}

static void
jrogue_start_curtain_set_attr(int pair)
{
    if (color_mode2 != FALSE)
        attrset(COLOR_PAIR(pair) | A_NORMAL);
    else
        attrset(A_NORMAL);
}

static void
jrogue_start_curtain_set_fill_attr(void)
{
    if (color_mode2 != FALSE)
        attrset(COLOR_PAIR(START_CURTAIN_PAIR_FILL) | A_NORMAL);
    else
        attrset(A_NORMAL);
}

static void
jrogue_start_curtain_normal_attr(void)
{
    if (color_mode2 != FALSE)
        jrogue_set_normal_attr();
    else
        attrset(A_NORMAL);
}

static void
jrogue_start_curtain_draw_frame(void)
{
    int row, col, utf8;

    utf8 = jrogue_locale_is_utf8();
    jrogue_start_curtain_set_attr(START_CURTAIN_PAIR_FRAME);
    move(0, 0);
    jrogue_start_curtain_add_glyph(utf8, "┌", ACS_ULCORNER);
    for (col = 1; col < NUMCOLS - 1; col++)
        jrogue_start_curtain_add_glyph(utf8, "─", ACS_HLINE);
    jrogue_start_curtain_add_glyph(utf8, "┐", ACS_URCORNER);

    for (row = 1; row < START_CURTAIN_LAST_ROW; row++) {
        move(row, 0);
        jrogue_start_curtain_add_glyph(utf8, "│", ACS_VLINE);
        move(row, NUMCOLS - 1);
        jrogue_start_curtain_add_glyph(utf8, "│", ACS_VLINE);
    }

    move(START_CURTAIN_LAST_ROW, 0);
    jrogue_start_curtain_add_glyph(utf8, "└", ACS_LLCORNER);
    for (col = 1; col < NUMCOLS - 1; col++)
        jrogue_start_curtain_add_glyph(utf8, "─", ACS_HLINE);
    jrogue_start_curtain_add_glyph(utf8, "┘", ACS_LRCORNER);
    jrogue_start_curtain_normal_attr();
}

static void
jrogue_start_curtain_fill(int animate)
{
    int row, col, utf8;

    utf8 = jrogue_locale_is_utf8();
    jrogue_start_curtain_draw_frame();
    if (animate) {
        jrogue_refresh_window(stdscr);
        msleep(START_CURTAIN_DELAY_MS);
    }

    for (row = START_CURTAIN_FILL_INSET;
        row < START_CURTAIN_LAST_ROW; row++) {
        jrogue_start_curtain_set_fill_attr();
        move(row, START_CURTAIN_FILL_INSET);
        for (col = START_CURTAIN_FILL_INSET;
            col < NUMCOLS - START_CURTAIN_FILL_INSET; col++)
            jrogue_start_curtain_add_glyph(utf8, "▒", ACS_CKBOARD);
        jrogue_start_curtain_normal_attr();
        if (animate) {
            jrogue_refresh_window(stdscr);
            msleep(START_CURTAIN_DELAY_MS);
        }
    }
    jrogue_start_curtain_normal_attr();
}

static void
jrogue_start_drop_curtain(void)
{
    jrogue_start_curtain_fill(TRUE);
}

static void
jrogue_start_restore_curtain_virtual(void)
{
    jrogue_start_curtain_fill(FALSE);
}

static void
jrogue_start_raise_curtain(WINDOW *dungeon)
{
    int row;

    if (dungeon == NULL)
        return;

    for (row = START_CURTAIN_LAST_ROW; row >= 0; row--) {
        copywin(dungeon, stdscr, row, 0, row, 0,
            row, NUMCOLS - 1, FALSE);
        wnoutrefresh(stdscr);
        jrogue_update_screen();
        msleep(START_CURTAIN_DELAY_MS);
    }
    jrogue_start_curtain_normal_attr();
}

/*
 * main:
 *	The main program, of course
 */
int
main(int argc, char **argv)
{
    char *env;
    time_t lowtime;
    int start_curtain = FALSE;
    WINDOW *start_snapshot = NULL;
#ifdef _WIN32
    char *windows_argument_utf8 = NULL;
    int windows_argument_index = 1;
#endif

#ifdef _WIN32
    /* Always decode UTF-8 strings as UTF-8, independent of the ANSI CP. */
    if (setlocale(LC_ALL, ".UTF8") == NULL)
        (void)setlocale(LC_ALL, "");
#else
    setlocale(LC_ALL, "");
#endif
    jrogue_detect_language();
    jrogue_apply_language();
#ifdef __CYGWIN__
    setenv("TERMINFO", "terminfo", 1);
#endif

    md_init();
#ifdef _WIN32
    jrogue_windows_console_bootstrap();
    /* Resize only a verified Explorer/direct launch, before curses. */
    jrogue_windows_resize_direct_launch();
#endif

#ifdef MASTER
    /*
     * Check to see if he is a wizard
     */
    if (argc >= 2 && argv[1][0] == '\0')
	if (strcmp(PASSWD, md_crypt(md_getpass(JSTR("魔法使いの合言葉は？", "wizard's password: ")), "mT")) == 0)
	{
	    wizard = TRUE;
	    player.t_flags |= SEEMONST;
	    argv++;
	    argc--;
#ifdef _WIN32
            windows_argument_index++;
#endif
	}

#endif

    /*
     * get home and options from environment
     */

#ifdef __CYGWIN__
    jrogue_strlcpy(file_name, DEFAULT_SAVEFILE, MAXSTR);
#else
    jrogue_strlcpy(home, md_gethomedir(), MAXSTR);

	if (strlen(home) > MAXSTR - strlen(DEFAULT_SAVEFILE) - 1)
		*home = 0;
//    strcpy(file_name, home);
//    strcat(file_name, DEFAULT_SAVEFILE);
    jrogue_strlcpy(file_name, DEFAULT_SAVEFILE, MAXSTR);

#endif

#ifdef _WIN32
    env = jrogue_windows_rogueopts_utf8();
#else
    env = getenv("ROGUEOPTS");
#endif
    if (env != NULL)
        parse_opts(env);
    jrogue_apply_language();
    if (env == NULL || whoami[0] == '\0')
        strucpy(whoami, md_getusername(), strlen(md_getusername()));
#ifdef _WIN32
    free(env);
#endif
    lowtime = time(NULL);
    dnum = (unsigned int) lowtime + md_getpid();
#ifdef MASTER
    if (wizard && getenv("SEED") != NULL)
    {
	dnum = atoi(getenv("SEED"));
	noscore = 1;
    }
#endif
    seed = dnum;

    open_score();

	/* 
     * Drop setuid/setgid after opening the scoreboard file. 
     */ 

    md_normaluser();

    /*
     * check for print-score option
     */

	md_normaluser(); /* we drop any setgid/setuid priveldges here */

#ifdef _WIN32
    /* MinGW main() argv may use CP932; read the actual Unicode command line. */
    if (argc == 2)
    {
        windows_argument_utf8 =
            jrogue_windows_argument_utf8(windows_argument_index);
        if (windows_argument_utf8 != NULL)
            argv[1] = windows_argument_utf8;
    }
#endif
    if (argc == 2)
    {
	if (strcmp(argv[1], "-s") == 0)
	{
	    noscore = TRUE;
	    score(0, -1, 0);
	    exit(0);
	}
	else if (strcmp(argv[1], "-d") == 0)
	{
	    dnum = rnd(100);	/* throw away some rnd()s to break patterns */
	    while (--dnum)
		rnd(100);
	    purse = rnd(100) + 1;
	    level = rnd(100) + 1;
#ifdef _WIN32
            jrogue_windows_prepare_direct_launch_screen(0);
#endif
	    initscr();
	    start_custom_color();
	    getltchars();
#ifdef _WIN32
        /* The logical dungeon stays 80x24 even when ConPTY reports a larger
         * host size after a resize request. */
        _COLS = NUMCOLS;
        _LINES = NUMLINES;
#else
        _COLS = COLS;
        _LINES = LINES;
#endif
	    color_mode2 = color_mode ? TRUE : FALSE;
	    death(death_monst());
	    exit(0);
	}
    }
    init_check();			/* check for legal startup */
    if (argc == 2)
	if (!restore(argv[1]))	/* Note: restore will never return */
	    my_exit(1);

#ifdef _WIN32
    /* Allow a direct-launch ConPTY to finish the outer resize first, then
     * let PDCurses discover the final viewport itself.  Do NOT call
     * resize_term(0,0): it cannot resize the Windows Terminal window. */
    jrogue_windows_prepare_direct_launch_screen(0);
#endif
    initscr();				/* Start up cursor package */
    start_custom_color();
    init_probs();			/* Set up prob tables for objects */
    init_player();			/* Set up initial player stats */
    init_names();			/* Set up names of scrolls */
    init_colors();			/* Set up colors of potions */
    init_stones();			/* Set up stone settings of rings */
    init_materials();			/* Set up materials of wands */
    setup();

    /*
     * The screen must be at least NUMLINES x NUMCOLS
     */
    if (LINES < NUMLINES || COLS < NUMCOLS)
    {
	jrogue_endwin();
	if (jrogue_lang_is_japanese)
	    printf("\nごめん！ 画面の大きさは最低 %dx%d なんだ。\n",
	           NUMLINES, NUMCOLS);
	else
	    printf("\nSorry, the screen must be at least %dx%d.\n",
	           NUMLINES, NUMCOLS);
/*	endwin();	*/
	my_exit(1);
    }

#ifdef _WIN32
    /* The terminal resize request can complete *after* initscr().  Its
     * LINES/COLS therefore describe the old host window on some builds.
     * The actual Rogue playfield is always 80x24.  Keeping this logical
     * boundary avoids overwriting the status row during startup. */
    _COLS = NUMCOLS;
    _LINES = NUMLINES;
#else
    if (COLS > MAXCOLS)
        _COLS = MAXCOLS;
    else
        _COLS = COLS;
    if (LINES > MAXLINES)
        _LINES = MAXLINES;
    else
        _LINES = LINES;
#endif

    /* The curtain is drawn before refresh2() first synchronizes this state. */
    color_mode2 = color_mode ? TRUE : FALSE;

    /*
     * Set up windows
     */
    hw = newwin(_LINES, _COLS, 0, 0);
    jrogue_wset_normal_attr(hw);
    if (color_mode)
    {
	bkgd(' ' | jrogue_normal_attr());
	attrset(jrogue_normal_attr());
	erase();
	jrogue_refresh_window(stdscr);
	wbkgd(hw, ' ' | jrogue_normal_attr());
	wattrset(hw, jrogue_normal_attr());
    }
    idlok(stdscr, TRUE);
    idlok(hw, TRUE);
    jrogue_restore_cursor();
#ifdef MASTER
    noscore = wizard;
#endif
    start_curtain = jrogue_start_curtain_enabled();
    if (start_curtain) {
        /* Keep the cursor out of the startup curtain even when cursor is on. */
        jrogue_show_cursor(FALSE);
        jrogue_start_drop_curtain();
        /* Leave the fully lowered curtain visible.  Level generation and
         * the welcome message may call refresh, but they must not reveal
         * the dungeon until the curtain actually rises. */
        jrogue_suspend_screen_updates(TRUE);
    }

    new_level();			/* Draw current level */
    /*
     * Start up daemons and fuses
     */
    start_daemon(runners, 0, AFTER);
    start_daemon(doctor, 0, AFTER);
    fuse(swander, 0, WANDERTIME, AFTER);
    start_daemon(stomach, 0, AFTER);

    if (jrogue_lang_is_japanese)
	msg(terse ? "やあ、%s。" : "やあ、%s。運命の洞窟へようこそ！", whoami);
    else
	msg(terse ? "Hello %s." :
	    "Hello %s.  Welcome to the Dungeons of Doom.", whoami);

    if (start_curtain) {
        start_snapshot = newwin(STATLINE, NUMCOLS, 0, 0);
        if (start_snapshot != NULL) {
            copywin(stdscr, start_snapshot, 0, 0, 0, 0,
                START_CURTAIN_LAST_ROW, NUMCOLS - 1, FALSE);
            jrogue_start_restore_curtain_virtual();
        }
        /* Re-enable screen updates only after the complete curtain has
         * replaced the dungeon in stdscr.  Synchronize the physical/virtual
         * curses buffers before uncovering rows one at a time. */
        jrogue_suspend_screen_updates(FALSE);
        /* A failed snapshot allocation instead reveals the finished level. */
        jrogue_refresh_window(stdscr);
    }

    if (start_snapshot != NULL) {
        jrogue_start_raise_curtain(start_snapshot);
        delwin(start_snapshot);
    }
    if (start_curtain)
        jrogue_restore_cursor();
    playit();
    return(0);
}

/*
 * endit:
 *	Exit the program abnormally.
 */

void
endit(int sig)
{
    NOOP(sig);
    fatal(JSTR("それでは、またね。\n", "Okay, bye bye!\n"));
}

/*
 * fatal:
 *	Exit the program, printing a message.
 */

void
fatal(const char *s)
{
    mvaddstr(_LINES - 2, 0, s);
    jrogue_refresh_window(stdscr);
    jrogue_endwin();
    my_exit(0);
}

/*
 * rnd:
 *	Pick a very random number.
 */
int
rnd(int range)
{
    return range == 0 ? 0 : abs((int) RN) % range;
}

/*
 * roll:
 *	Roll a number of dice
 */
int 
roll(int number, int sides)
{
    int dtotal = 0;

    while (number--)
	dtotal += rnd(sides)+1;
    return dtotal;
}

/*
 * tstp:
 *	Handle stop and start signals
 */

void
tstp(int ignored)
{
    int y, x;
    int oy, ox;

	NOOP(ignored);

    /*
     * leave nicely
     */
    getyx(curscr, oy, ox);
    mvcur(0, _COLS - 1, _LINES - 1, 0);
    jrogue_endwin();
    resetltchars();
    fflush(stdout);
	md_tstpsignal();

    /*
     * start back up again
     */
	md_tstpresume();
    raw();
    noecho();
    keypad(stdscr,1);
    playltchars();
    clearok(curscr, TRUE);
    jrogue_refresh_window(curscr);
    getyx(curscr, y, x);
    mvcur(y, x, oy, ox);
    fflush(stdout);
    /* Modern curses/ncurses (including macOS) keeps WINDOW opaque. */
    wmove(curscr, oy, ox);
}

/*
 * playit:
 *	The main loop of the program.  Loop until the game is over,
 *	refreshing things and looking at the proper times.
 */

void
playit(void)
{
    char *opts;
    char whoami2[MAXSTR];
    struct monster saved_monsters[26];
    int saved_monster_mode;
    int saved_vf_hit;
    /*
     * set up defaults for slow terminals
     */

    if (baudrate() <= 1200)
    {
	terse = TRUE;
	jump = TRUE;
    }

    /*
     * parse environment declaration of options
     */
    jrogue_strlcpy(whoami2, whoami, sizeof whoami2);
    saved_monster_mode = monster_mode;
    saved_vf_hit = vf_hit;
    memcpy(saved_monsters, monsters, sizeof saved_monsters);
#ifdef _WIN32
    opts = jrogue_windows_rogueopts_utf8();
#else
    opts = getenv("ROGUEOPTS");
#endif
    if (opts != NULL)
        parse_opts(opts);
#ifdef _WIN32
    free(opts);
#endif
    /*
     * Monster rules are a game-start setting.  main() has already applied
     * ROGUEOPTS for a new game, while restore() has loaded the saved mode and
     * its mutable monster statistics.  The legacy second option pass must not
     * replace either one, even when the environment contains monster=... .
     */
    monster_mode = saved_monster_mode;
    vf_hit = saved_vf_hit;
    memcpy(monsters, saved_monsters, sizeof saved_monsters);
    jrogue_apply_monster_colors();
    jrogue_apply_language();
    jrogue_strlcpy(whoami, whoami2, MAXSTR);


    oldpos = hero;
    oldrp = roomin(&hero);
    for (;;)
	command();			/* Command execution */
}

/*
 * quit:
 *	Have player make certain, then exit.
 */

void
quit(int sig)
{
    int oy, ox;
    int ch;

    NOOP(sig);

    /*
     * Reset the signal in case we got here via an interrupt
     */
    if (!q_comm)
	mpos = 0;
    getyx(curscr, oy, ox);
    msg(JSTR("本当に終了してよいのですか？ y/n ", "really quit?"));
    jrogue_show_cursor(TRUE);
    ch = readchar();
    jrogue_restore_cursor();
    if (ch == 'y')
    {
	signal(SIGINT, leave);
	clear();
	if (jrogue_lang_is_japanese)
	    mvprintw(_LINES - 2, 0, "所持金は＄%d", purse);
	else
	    mvprintw(_LINES - 2, 0, "You quit with %d gold pieces", purse);
	move(_LINES - 1, 0);
	jrogue_refresh_window(stdscr);
	if (!score(purse, 1, 0))
    {
        printf("%s", JSTR("［リターンを押してください］", "[Press return to exit]\n"));
        fflush(stdout);
        (void) fgets(prbuf,10,stdin);
    }
	my_exit(0);
    }
    else
    {
	move(0, 0);
	clrtoeol();
	status();
	move(oy, ox);
	jrogue_refresh_window(stdscr);
	mpos = 0;
	count = 0;
	to_death = FALSE;
    }
}

/*
 * leave:
 *	Leave quickly, but curteously
 */

void
leave(int sig)
{
    static char buf[BUFSIZ];

    NOOP(sig);

    setbuf(stdout, buf);	/* throw away pending output */

    if (!isendwin())
    {
	mvcur(0, _COLS - 1, _LINES - 1, 0);
	jrogue_endwin();
    }

    putchar('\n');
    my_exit(0);
}

/*
 * shell:
 *	Let them escape for a while
 */

void
shell(void)
{
    /*
     * Set the terminal back to original mode
     */
    move(_LINES-1, 0);
    jrogue_refresh_window(stdscr);
    restore_terminal_background();
    jrogue_endwin();
    resetltchars();
    putchar('\n');
    in_shell = TRUE;
    after = FALSE;
    fflush(stdout);
    /*
     * Fork and do a shell
     */
    md_shellescape();

    noecho();
    raw();
    keypad(stdscr,1);
    playltchars();
    refresh2();
    in_shell = FALSE;
    clearok(stdscr, TRUE);
}

/*
 * my_exit:
 *	Leave the process properly
 */

void
my_exit(int st)
{
    restore_terminal_background();
    resetltchars();
    exit(st);
}
