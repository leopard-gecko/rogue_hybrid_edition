/*
 * File for the fun ends
 * Death or a total win
 *
 * @(#)rip.c	4.57 (Berkeley) 02/05/99
 *
 * Rogue: Exploring the Dungeons of Doom
 * Copyright (C) 1980-1983, 1985, 1999 Michael Toy, Ken Arnold and Glenn Wichman
 * All rights reserved.
 *
 * See the file LICENSE.TXT for full copyright and licensing information.
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#include <sys/types.h>
#include <ctype.h>
#include <fcntl.h>
#include <curses.h>
#include <locale.h>
#include "rogue.h"
#include "score.h"

static const char *rip[] = {
"                       __________  \n",
"                      /          \\\n",
"                     /            \\\n",
JSTR_STATIC("                    /   安らかに   \\\n", "                    /              \\\n"),
JSTR_STATIC("                   /      眠れ      \\\n", "                   /                \\\n"),
"                  /                  \\\n",
"                  |                  |\n",
"                  |                  |\n",
"                  |                  |\n",
JSTR_STATIC("                  |    により死す    |\n", "                  |                  |\n"),
"                  |       1980       |\n",
"                 *|     *  *  *      | *\n",
"         ________)/\\\\_//(\\/(/\\)/\\//\\/|_)_______\n",
    0
};
void
jrogue_apply_rip_language(void)
{
    rip[3] = JSTR("                    /   安らかに   \\\n", "                    /              \\\n");
    rip[4] = JSTR("                   /      眠れ      \\\n", "                   /                \\\n");
    rip[9] = JSTR("                  |    により死す    |\n", "                  |                  |\n");
}




static void
score_reset_attrs(int use_color)
{
#ifdef _WIN32
    md_raw_score_normal(use_color);
#else
    if (use_color)
        printf("\033[0m\033[37m%s", jrogue_black_background_ansi());
    else
        printf("\033[0m");
#endif
}



static void
score_move(int row, int col)
{
#ifdef _WIN32
    md_raw_score_move(row, col);
#else
    printf("\033[%d;%dH", row + 1, col + 1);
#endif
}

#define SCORE_BODY_CELLS_JA (NUMCOLS - 3)
#define SCORE_BODY_CELLS_EN (NUMCOLS - 2)

static void
score_format_entry(char *buf, size_t size, SCORE *scp, int rank,
    const char **reason)
{
    char prefix[64];
    char suffix[MAXSTR];
    const char *killer;
    int max_cells;

    snprintf(prefix, sizeof prefix, "%2d    %6d   ", rank, scp->sc_score);
    if (jrogue_lang_is_japanese)
    {
        if (scp->sc_death_id == SC_DEATH_KILLED ||
            scp->sc_death_id == SC_DEATH_AMULET)
        {
            killer = killname_for_mode(scp->sc_killer_id, FALSE,
                scp->sc_monster_mode);
            snprintf(suffix, sizeof suffix, ": 地下%d階にて%s%s%s",
                scp->sc_level,
                scp->sc_death_id == SC_DEATH_AMULET ?
                    "魔除けを手に、" : "",
                killer,
                isupper(scp->sc_killer_id) ?
                    "と戦いて死す" : reason[scp->sc_death_id]);
        }
        else
            snprintf(suffix, sizeof suffix, ": 地下%d階にて%s",
                scp->sc_level, reason[scp->sc_death_id]);
        /* Reserve two cells for 。 and leave the last column untouched. */
        max_cells = SCORE_BODY_CELLS_JA;
    }
    else
    {
        if (scp->sc_death_id == SC_DEATH_KILLED ||
            scp->sc_death_id == SC_DEATH_AMULET)
        {
            killer = killname_for_mode(scp->sc_killer_id, TRUE,
                scp->sc_monster_mode);
            snprintf(suffix, sizeof suffix, ": %s by %s on level %d",
                reason[scp->sc_death_id], killer, scp->sc_level);
        }
        else
            snprintf(suffix, sizeof suffix, ": %s on level %d",
                reason[scp->sc_death_id], scp->sc_level);
        /* Reserve one cell for . and leave the last column untouched. */
        max_cells = SCORE_BODY_CELLS_EN;
    }

    buf[0] = '\0';
    jrogue_text_append_labeled(buf, size, max_cells, prefix,
                               scp->sc_name, suffix);
}

static void
score_print_list(SCORE *top_ten, SCORE *endp, SCORE *highlight,
    int flags, int prflags, const char **reason, int screen_layout,
    int use_color)
{
    SCORE *scp, *sc2;
    char buf[240];
#ifdef MASTER
    int i;
#endif

#ifndef MASTER
    (void) prflags;
#endif

    sc2 = highlight;
    if (screen_layout)
        score_move(3, 30);
    else if (flags != -1)
	putchar('\n');
    score_reset_attrs(use_color);
    if (use_color)
    {
#ifdef _WIN32
        md_raw_score_color(JROGUE_SCORE_TITLE_COLOR);
#else
        printf(JROGUE_SCORE_TITLE_ANSI);
#endif
    }
    printf("%s", JSTR("最 高 得 点 者", "Top  Ten  Rogueists"));
    if (!screen_layout)
        putchar('\n');
    if (screen_layout)
        score_move(8, 0);
    if (use_color)
    {
#ifdef _WIN32
        md_raw_score_color(JROGUE_SCORE_HEADER_COLOR);
#else
        printf(JROGUE_SCORE_HEADER_ANSI);
#endif
    }
    printf("%s", JSTR("順位    得点   名前", "Rank   Score   Name"));
    if (!screen_layout)
        putchar('\n');
    score_reset_attrs(use_color);
    for (scp = top_ten; scp < endp; scp++)
    {
	if (scp->sc_score) {
	    score_format_entry(buf, sizeof buf, scp,
	        (int) (scp - top_ten + 1), reason);
	    if (screen_layout)
	        score_move((int) (scp - top_ten + 10), 0);
	    if (sc2 == scp)
	        md_raw_standout(use_color);

            printf("%s", buf);

#ifdef MASTER
	    if (prflags == 1)
	    {
                snprintf(buf, sizeof buf, " (%s)", md_getrealname(scp->sc_uid));
	        printf("%s", buf);
	    }
	    else if (prflags == 2)
	    {
		fflush(stdout);
		(void) fgets(prbuf,10,stdin);
		if (prbuf[0] == 'd')
		{
		    for (sc2 = scp; sc2 < endp - 1; sc2++)
			*sc2 = *(sc2 + 1);
		    sc2 = endp - 1;
		    sc2->sc_score = 0;
		    for (i = 0; i < MAXSTR; i++)
			sc2->sc_name[i] = (char) rnd(255);
		    sc2->sc_death_id = RN;
		    sc2->sc_level = RN;
		    sc2->sc_killer_id = RN;
                    sc2->sc_monster_mode = MONSTER_MODE_54;
		    scp--;
		}
	    }
	    else
#endif /* MASTER */
if (jrogue_lang_is_japanese)
            {
                printf("。");
            }
            else
            {
                printf(".");
            }
	    if (highlight == scp)
            {
		md_raw_standend(use_color);
            }
            if (!screen_layout)
                putchar('\n');
	}
	else
	    break;
    }
    score_reset_attrs(use_color);
}

static int
score_show_screen(SCORE *top_ten, SCORE *endp, SCORE *highlight,
    int flags, int prflags, const char **reason)
{
    int prompt_row;
    int use_alt_screen;
    int use_color = color_mode == TRUE;

    /*
     * On Windows the game is drawn by PDCurses, but scores are printed
     * through stdout after endwin().  A mintty VT pipe must not be driven
     * by Win32 attribute calls or another alternate-screen transition.
     * It gets the same colored layout on a freshly cleared NORMAL screen.
     * Native Windows Terminal can still use the alternate score screen.
     */
#ifdef _WIN32
    md_raw_score_prepare();
    use_alt_screen = use_color && md_raw_score_uses_vt() &&
                     !md_raw_score_is_vt_pipe();
    if (use_alt_screen)
    {
        fputs("\033[?1049h", stdout);
        fflush(stdout);
    }
    md_raw_score_clear_screen();
    if (use_color && md_raw_score_uses_vt())
        fputs(jrogue_black_background_ansi(), stdout);
#else
    use_alt_screen = use_color;
    if (use_alt_screen)
    {
        printf("\033[?1049h");
        printf("%s", jrogue_black_background_ansi());
    }
    else
        score_reset_attrs(use_alt_screen);
    printf("\033[H\033[2J");
#endif

    score_print_list(top_ten, endp, highlight, flags, prflags, reason,
                     TRUE, use_color);
    prompt_row = _LINES > 0 ? _LINES - 1 : 23;
    score_move(prompt_row, 0);
    score_reset_attrs(use_color);
    printf("%s", JSTR("［リターンを押してください］", "[Press return to exit]"));
    fflush(stdout);
    (void) fgets(prbuf, 80, stdin);
    score_reset_attrs(use_color);
    if (use_alt_screen)
    {
        fputs("\033[?1049l", stdout);
        fflush(stdout);
#ifdef _WIN32
        /* When leaving the separate viewing screen, leave a plain score
         * copy in the normal terminal, as in Rogue 5.4.5 JEC. */
        md_raw_score_clear_screen();
        score_print_list(top_ten, endp, highlight, flags, prflags, reason,
                         FALSE, FALSE);
#endif
    }
    fflush(stdout);
    return TRUE;
}


/*
 * score:
 *	Figure score and post it.
 */
/* VARARGS2 */

int
score(int amount, int flags, int monst)
{
    SCORE *scp;
    int i;
    SCORE *sc2;
    SCORE *top_ten, *endp;
    int prflags = 0;
    int score_locked = FALSE;
    int waited_for_exit = FALSE;
    void (*fp)(int);
    jrogue_uid_t uid;
    const char *reason[] = {
	JSTR("により死す", "killed"),
	JSTR("逃亡す", "quit"),
	JSTR("完全勝利者", "A total winner"),
	JSTR("により死す", "killed with Amulet")  // 魔除けを手に、
    };
    start_score();

 if (flags >= 0
#ifdef MASTER
            || wizard
#endif
        )
    {
	mvaddstr(_LINES - 1, 0 , JSTR("［リターンを押してください］", "[Press return to continue]"));
        jrogue_prepare_input_attr(stdscr);
        jrogue_refresh_window(stdscr);
        wgetnstr(stdscr,prbuf,80);
        /* Keep stdio score output ordered after PDCurses shuts down. */
        fflush(stdout);
	jrogue_endwin();
        fflush(stdout);
        resetltchars();
	/*
	 * free up space to "guarantee" there is space for the top_ten
	 */
	delwin(stdscr);
	delwin(curscr);
	if (hw != NULL)
	    delwin(hw);
    }

    top_ten = malloc(numscores * sizeof (SCORE));

	if (top_ten == NULL)
		return FALSE;

    endp = &top_ten[numscores];
    for (scp = top_ten; scp < endp; scp++)
    {
	scp->sc_score = 0;
	for (i = 0; i < MAXSTR; i++)
	    scp->sc_name[i] = (char) rnd(255);
	scp->sc_death_id = RN;
	scp->sc_level = RN;
	scp->sc_killer_id = RN;
        scp->sc_monster_mode = MONSTER_MODE_54;
	scp->sc_uid = RN;
    }

    signal(SIGINT, SIG_DFL);

#ifdef MASTER
    if (wizard)
    {
	if (strcmp(prbuf, "names") == 0)
	    prflags = 1;
	else if (strcmp(prbuf, "edit") == 0)
	    prflags = 2;
    }
#endif
    /*
     * Lock before reading so ranking and writing use one consistent snapshot.
     * Release the lock before displaying scores or waiting for user input.
     */
    if (scoreboard != NULL)
        score_locked = lock_sc();
    if (score_locked)
        rd_score(top_ten);
    /*
     * Insert her in list if need be
     */
    sc2 = NULL;
    if (!noscore)
    {
	uid = md_getuid();
	for (scp = top_ten; scp < endp; scp++)
	    if (amount > scp->sc_score)
		break;
	    else if (!allscore &&	/* only one score per nowin uid */
		flags != SC_DEATH_WINNER && scp->sc_uid == uid && scp->sc_death_id != SC_DEATH_WINNER)
		    scp = endp;
	if (scp < endp)
	{
	    if (flags != SC_DEATH_WINNER && !allscore)
	    {
		for (sc2 = scp; sc2 < endp; sc2++)
		{
		    if (sc2->sc_uid == uid && sc2->sc_death_id != SC_DEATH_WINNER)
			break;
		}
		if (sc2 >= endp)
		    sc2 = endp - 1;
	    }
	    else
		sc2 = endp - 1;
	    while (sc2 > scp)
	    {
		*sc2 = sc2[-1];
		sc2--;
	    }
	    scp->sc_score = amount;
	    jrogue_strlcpy(scp->sc_name, whoami, sizeof scp->sc_name);
	    scp->sc_death_id = flags;
	    if (flags == 2)
		scp->sc_level = max_level;
	    else
		scp->sc_level = level;
	    scp->sc_killer_id = monst;
            scp->sc_monster_mode = monster_mode;
	    scp->sc_uid = uid;
	    sc2 = scp;
	}
    }
    /*
     * Commit while the same lock still protects the snapshot used for ranking.
     * Keep SIGINT ignored only for the short write itself.
     */
    if (score_locked)
    {
        if (sc2 != NULL)
        {
            fp = signal(SIGINT, SIG_IGN);
            if (!wr_score(top_ten))
                fprintf(stderr, "%s\n",
                    JSTR("スコアを書き込めませんでした。",
                         "Could not save the score."));
            signal(SIGINT, fp);
        }
        unlock_sc();
        score_locked = FALSE;
    }

    /* Use Clone III's screen layout for every normal game-over display. */
#ifdef MASTER
    if (flags != -1 && prflags != 2)
#else
    if (flags != -1)
#endif
        waited_for_exit = score_show_screen(top_ten, endp, sc2, flags, prflags, reason);
    else
        score_print_list(top_ten, endp, sc2, flags, prflags, reason, FALSE,
                         FALSE);

    free(top_ten);
    return waited_for_exit;
}


#define RIP_PAIR_BORDER 43
#define RIP_PAIR_FLOWER 3
#define RIP_PAIR_GRASS 2
#define RIP_PAIR_CURTAIN_FRAME JROGUE_PAIR_CURTAIN_FRAME
#define RIP_PAIR_CURTAIN_FILL JROGUE_PAIR_CURTAIN_FILL
#define RIP_ANIM_DELAY_MS 35
#define RIP_CURTAIN_FILL_INSET 1

static int
rip_animation_enabled(void)
{
    return _LINES >= 20 && NUMCOLS >= 40;
}

static void
rip_wset_attr(WINDOW *wn, int pair)
{
    if (color_mode == TRUE)
        wattrset(wn, COLOR_PAIR(pair) | A_NORMAL);
    else
        wattrset(wn, A_NORMAL);
}

static void
rip_wset_curtain_fill_attr(WINDOW *wn)
{
    if (color_mode == TRUE)
        wattrset(wn, COLOR_PAIR(RIP_PAIR_CURTAIN_FILL) | A_NORMAL);
    else
        wattrset(wn, A_NORMAL);
}

static void
rip_wnormal_attr(WINDOW *wn)
{
    if (color_mode == TRUE)
        jrogue_wset_normal_attr(wn);
    else
        wattrset(wn, A_NORMAL);
}

static void
rip_mvwadd(WINDOW *wn, int row, int col, const char *str)
{
    wmove(wn, row, col);
    waddstr(wn, str);
}

static void
rip_mvwadd_glyph(WINDOW *wn, int row, int col, int utf8,
    const char *glyph, chtype acs)
{
    wmove(wn, row, col);
    if (utf8)
        waddstr(wn, glyph);
    else
        waddch(wn, acs);
}

static void
rip_wdraw_single_box(WINDOW *wn, int top, int left, int width, int height,
    int pair)
{
    int row, col, right, bottom, utf8;

    utf8 = jrogue_locale_is_utf8();
    right = left + width - 1;
    bottom = top + height - 1;

    rip_wset_attr(wn, pair);
    rip_mvwadd_glyph(wn, top, left, utf8, "┌", ACS_ULCORNER);
    for (col = left + 1; col < right; col++)
        rip_mvwadd_glyph(wn, top, col, utf8, "─", ACS_HLINE);
    rip_mvwadd_glyph(wn, top, right, utf8, "┐", ACS_URCORNER);

    for (row = top + 1; row < bottom; row++) {
        rip_mvwadd_glyph(wn, row, left, utf8, "│", ACS_VLINE);
        rip_mvwadd_glyph(wn, row, right, utf8, "│", ACS_VLINE);
    }

    rip_mvwadd_glyph(wn, bottom, left, utf8, "└", ACS_LLCORNER);
    for (col = left + 1; col < right; col++)
        rip_mvwadd_glyph(wn, bottom, col, utf8, "─", ACS_HLINE);
    rip_mvwadd_glyph(wn, bottom, right, utf8, "┘", ACS_LRCORNER);
    rip_wnormal_attr(wn);
}

static void
rip_wgrave_bounds(int row, int *left, int *right)
{
    switch (row) {
    case 9:  *left = 23; *right = 32; break;
    case 10: *left = 22; *right = 33; break;
    case 11: *left = 21; *right = 34; break;
    case 12: *left = 20; *right = 35; break;
    case 13: *left = 19; *right = 36; break;
    default: *left = 19; *right = 36; break;
    }
}

static void
rip_wgrave_text(WINDOW *wn, int row, const char *text)
{
    int left, right, width, len, col, i;

    rip_wgrave_bounds(row, &left, &right);
    width = right - left + 1;
    len = (int) mbstrlen(text);
    col = left + (width - len) / 2;
    if (col < left)
        col = left;

    wmove(wn, row, left);
    for (i = 0; i < width; i++)
        waddch(wn, ' ');
    rip_mvwadd(wn, row, col, text);
}

static void
rip_render_grave(WINDOW *wn, int monst, const struct tm *lt)
{
    const char **dp;
    const char *killer;

    if (color_mode == TRUE)
        wbkgd(wn, ' ' | jrogue_normal_attr());
    else
        wbkgd(wn, ' ' | A_NORMAL);
    werase(wn);
    rip_wnormal_attr(wn);

    killer = killname(monst, FALSE);
    wmove(wn, 8, 0);
    rip_wset_attr(wn, RIP_PAIR_BORDER);
    for (dp = rip; *dp != NULL; dp++)
        waddstr(wn, *dp);

    if (color_mode == TRUE) {
        rip_wnormal_attr(wn);
        if (jrogue_lang_is_japanese) {
            rip_wgrave_text(wn, 11, "安らかに");
            rip_wgrave_text(wn, 12, "眠れ");
            rip_wgrave_text(wn, 17, "により死す");
        }
        else {
            rip_wgrave_text(wn, 10, "REST");
            rip_wgrave_text(wn, 11, "IN");
            rip_wgrave_text(wn, 12, "PEACE");
        }
        rip_wset_attr(wn, RIP_PAIR_FLOWER);
        rip_mvwadd(wn, 19, 17, "*");
        rip_mvwadd(wn, 19, 24, "*");
        rip_mvwadd(wn, 19, 27, "*");
        rip_mvwadd(wn, 19, 30, "*");
        rip_mvwadd(wn, 19, 39, "*");
        rip_wset_attr(wn, RIP_PAIR_GRASS);
        rip_mvwadd(wn, 20, 9, "________)/\\\\_//(\\/(/\\)/\\//\\/");
        rip_mvwadd(wn, 20, 38, "_)_______");
        rip_wnormal_attr(wn);
    }

    rip_wnormal_attr(wn);
    if (jrogue_lang_is_japanese)
        rip_wgrave_text(wn, 16, killer);
    else {
        const char *deathline = isupper(monst) ? "killed by a" : "killed by";

        rip_wgrave_text(wn, 16, deathline);
        rip_wgrave_text(wn, 17, killer);
    }
    rip_wgrave_text(wn, 14, whoami);
    if (jrogue_lang_is_japanese)
        snprintf(prbuf, PRBUF_SIZE, "＄%d", purse);
    else
        snprintf(prbuf, PRBUF_SIZE, "%d Au", purse);
    rip_wgrave_text(wn, 15, prbuf);
    snprintf(prbuf, PRBUF_SIZE, "%4d", 1900 + lt->tm_year);
    rip_wgrave_text(wn, 18, prbuf);
    if (jrogue_lang_is_japanese && isupper(monst))
        rip_wgrave_text(wn, 17, "と戦いて死す");
}

static void
rip_drop_curtain(void)
{
    int row, col, utf8;

    utf8 = jrogue_locale_is_utf8();
    rip_wdraw_single_box(stdscr, 0, 0, NUMCOLS, _LINES,
        RIP_PAIR_CURTAIN_FRAME);
    wnoutrefresh(stdscr);
    jrogue_update_screen();
    msleep(RIP_ANIM_DELAY_MS);

    for (row = RIP_CURTAIN_FILL_INSET;
        row < _LINES - RIP_CURTAIN_FILL_INSET; row++) {
        rip_wset_curtain_fill_attr(stdscr);
        wmove(stdscr, row, RIP_CURTAIN_FILL_INSET);
        for (col = RIP_CURTAIN_FILL_INSET;
            col < NUMCOLS - RIP_CURTAIN_FILL_INSET; col++) {
            if (utf8)
                waddstr(stdscr, "▒");
            else
                waddch(stdscr, ACS_CKBOARD);
        }
        rip_wnormal_attr(stdscr);
        wnoutrefresh(stdscr);
        jrogue_update_screen();
        msleep(RIP_ANIM_DELAY_MS);
    }
}

static void
rip_raise_curtain(WINDOW *grave)
{
    int row;

    for (row = _LINES - 1; row >= 0; row--) {
        copywin(grave, stdscr, row, 0, row, 0,
            row, NUMCOLS - 1, FALSE);
        wnoutrefresh(stdscr);
        jrogue_update_screen();
        msleep(RIP_ANIM_DELAY_MS);
    }
    rip_wnormal_attr(stdscr);
}

static void
rip_show_grave(WINDOW *grave)
{
    copywin(grave, stdscr, 0, 0, 0, 0,
        _LINES - 1, NUMCOLS - 1, FALSE);
    wnoutrefresh(stdscr);
    jrogue_update_screen();
    rip_wnormal_attr(stdscr);
}

/*
 * death:
 *	Do something really fun when he dies
 */

void
death(int monst)
{
    struct tm *lt;
    time_t date;
    WINDOW *grave;
    int animate;

    signal(SIGINT, SIG_IGN);
    purse -= purse / 10;
    signal(SIGINT, leave);
    time(&date);
    lt = localtime(&date);
    animate = rip_animation_enabled();

    if (animate) {
        jrogue_show_cursor(FALSE);
        rip_drop_curtain();
    }

    grave = newwin(_LINES, NUMCOLS, 0, 0);
    if (grave != NULL) {
        rip_render_grave(grave, monst, lt);
        if (animate)
            rip_raise_curtain(grave);
        else
            rip_show_grave(grave);
        delwin(grave);
    }
    else {
        erase();
        rip_render_grave(stdscr, monst, lt);
        jrogue_refresh_window(stdscr);
    }

    if (animate)
        jrogue_restore_cursor();
    move(_LINES - 1, 0);
    jrogue_refresh_window(stdscr);
    if (!score(purse, amulet ? SC_DEATH_AMULET : SC_DEATH_KILLED, monst))
    {
        printf("%s", JSTR("［リターンを押してください］", "[Press return to exit]\n"));
        fflush(stdout);
        (void) fgets(prbuf,10,stdin);
    }
    my_exit(0);
}

/*
 * center:
 *	Return the index to center the given string
 */
int
center(const char *str)
{
    return 28 - (((int)mbstrlen(str) + 1) / 2);
}

/*
 * total_winner:
 *	Code for a winner
 */

void
total_winner(void)
{
    THING *obj;
    struct obj_info *op;
    int worth = 0;
    int oldpurse;

    clear();
    standout2();
    if (color_mode == TRUE)
	    attrset(COLOR_PAIR(JROGUE_PAIR_WIN_GREEN) | A_NORMAL);
    addstr("                                                               \n");
    addstr("  @   @               @   @           @          @@@  @     @  \n");
    addstr("  @   @               @@ @@           @           @   @     @  \n");
    addstr("  @   @  @@@  @   @   @ @ @  @@@   @@@@  @@@      @  @@@    @  \n");
    addstr("   @@@@ @   @ @   @   @   @     @ @   @ @   @     @   @     @  \n");
    addstr("      @ @   @ @   @   @   @  @@@@ @   @ @@@@@     @   @     @  \n");
    addstr("  @   @ @   @ @  @@   @   @ @   @ @   @ @         @   @  @     \n");
    addstr("   @@@   @@@   @@ @   @   @  @@@@  @@@@  @@@     @@@   @@   @  \n");
    addstr("                                                               \n");
    if (color_mode == TRUE)
	    attrset(COLOR_PAIR(JROGUE_PAIR_WIN_YELLOW) | A_NORMAL);
    addstr(JSTR("     おめでとう！  君はようやく太陽の光のもとにたどりついた。  \n", "     Congratulations, you have made it to the light of day!    \n"));
    standend2();
    if (color_mode == TRUE)
	    attrset(COLOR_PAIR(JROGUE_PAIR_WIN_YELLOW) | A_NORMAL);
    addstr(JSTR("\n     そして、運命の洞窟から生きて戻った精鋭の一人となった。    \n", "\nYou have joined the elite ranks of those who have escaped the\n"));
    addstr(JSTR("     君は故郷へ帰り、すべての戦利品を売って大金を手に入れ、    \n", "Dungeons of Doom alive.  You journey home and sell all your loot at\n"));
    addstr(JSTR("     戦士ギルドに迎え入れられたということである・・・。        \n", "a great profit and are admitted to the Fighters' Guild.\n"));
    jrogue_set_normal_attr();
    mvaddstr(_LINES - 1, 0, JSTR("--スペースを押してください--", "--Press space to continue--"));
    jrogue_refresh_window(stdscr);
    jrogue_show_cursor(TRUE);
    wait_for(stdscr, ' ');
    jrogue_restore_cursor();
    clear();
    mvaddstr(0, 0, JSTR("    価値  持ちもの\n", "   Worth  Item\n"));
    oldpurse = purse;
    for (obj = pack; obj != NULL; obj = next(obj))
    {
	switch (obj->o_type)
	{
	    case FOOD:
		worth = 2 * obj->o_count;
	    when WEAPON:
		worth = weap_info[obj->o_which].oi_worth;
		worth *= 3 * (obj->o_hplus + obj->o_dplus) + obj->o_count;
		obj->o_flags |= ISKNOW;
	    when ARMOR:
		worth = arm_info[obj->o_which].oi_worth;
		worth += (9 - obj->o_arm) * 100;
		worth += (10 * (a_class[obj->o_which] - obj->o_arm));
		obj->o_flags |= ISKNOW;
	    when SCROLL:
		worth = scr_info[obj->o_which].oi_worth;
		worth *= obj->o_count;
		op = &scr_info[obj->o_which];
		if (!op->oi_know)
		    worth /= 2;
		op->oi_know = TRUE;
	    when POTION:
		worth = pot_info[obj->o_which].oi_worth;
		worth *= obj->o_count;
		op = &pot_info[obj->o_which];
		if (!op->oi_know)
		    worth /= 2;
		op->oi_know = TRUE;
	    when RING:
		op = &ring_info[obj->o_which];
		worth = op->oi_worth;
		if (obj->o_which == R_ADDSTR || obj->o_which == R_ADDDAM ||
		    obj->o_which == R_PROTECT || obj->o_which == R_ADDHIT)
		{
			if (obj->o_arm > 0)
			    worth += obj->o_arm * 100;
			else
			    worth = 10;
		}
		if (!(obj->o_flags & ISKNOW))
		    worth /= 2;
		obj->o_flags |= ISKNOW;
		op->oi_know = TRUE;
	    when STICK:
		op = &ws_info[obj->o_which];
		worth = op->oi_worth;
		worth += 20 * obj->o_charges;
		if (!(obj->o_flags & ISKNOW))
		    worth /= 2;
		obj->o_flags |= ISKNOW;
		op->oi_know = TRUE;
	    when AMULET:
		worth = 1000;
	}
	if (worth < 0)
	    worth = 0;
	printw("%c) %5d  %s\n", obj->o_packch, worth, inv_name(obj, FALSE));
	purse += worth;
    }
    if (jrogue_lang_is_japanese)
        printw("   %5d  金塊          ", oldpurse);
    else
        printw("   %5d  Gold Pieces          ", oldpurse);
    jrogue_refresh_window(stdscr);
    if (!score(purse, SC_DEATH_WINNER, ' '))
    {
        printf("%s", JSTR("［リターンを押してください］", "[Press return to exit]\n"));
        fflush(stdout);
        (void) fgets(prbuf,10,stdin);
    }
    my_exit(0);
}

/*
 * killname:
 *	Convert a code to a monster name
 */
const char *
killname_for_mode(int monst, int doart, int mode)
{
    struct h_list *hp;
    const char *sp;
    int article;
    struct h_list nlist[] = {
	{'a',	JSTR("矢", "arrow"),		TRUE},
	{'b',	JSTR("ボルト", "bolt"),			TRUE},
	{'d',	JSTR("毒投げ矢", "dart"),			TRUE},
	{'f',	JSTR("落下", "fall"),			FALSE},
	{'h',	JSTR("寒さ", "hypothermia"),		FALSE},
	{'s',	JSTR("飢え", "starvation"),		FALSE},
	{'\0', NULL, FALSE}
    };

    if (isupper(monst))
    {
	sp = jrogue_monster_name_for_mode(mode, monst - 'A');
	article = TRUE;
    }
    else
    {
	sp = JSTR("驚くべきアナグマのウォリー", "Wally the Wonder Badger");
	article = FALSE;
	for (hp = nlist; hp->h_ch; hp++)
	    if (hp->h_ch == monst)
	    {
		sp = hp->h_desc;
		article = hp->h_print;
		break;
	    }
    }
    if (doart && article)
	snprintf(prbuf, PRBUF_SIZE, "a%s ", vowelstr(sp));
    else
	prbuf[0] = '\0';
    jrogue_strlcat(prbuf, sp, PRBUF_SIZE);
    return prbuf;
}

const char *
killname(int monst, int doart)
{
    return killname_for_mode(monst, doart, monster_mode);
}

/*
 * death_monst:
 *	Return a monster appropriate for a random death.
 */
int
death_monst(void)
{
    int poss[] =
    {
	'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L',
	'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X',
	'Y', 'Z', 'a', 'b', 'h', 'd', 's',
	' '	/* This is provided to generate the "Wally the Wonder Badger"
		   message for killer */
    };

    return poss[rnd(sizeof poss / sizeof (int))];
}
