/*
 * save and restore routines
 *
 * @(#)save.c	4.33 (Berkeley) 06/01/83
 *
 * Rogue: Exploring the Dungeons of Doom
 * Copyright (C) 1980-1983, 1985, 1999 Michael Toy, Ken Arnold and Glenn Wichman
 * All rights reserved.
 *
 * See the file LICENSE.TXT for full copyright and licensing information.
 */

#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <signal.h>
#include <string.h>
#include <curses.h>
#include <locale.h>
#include "rogue.h"
#include "score.h"
#ifdef _WIN32
#include "windows/rogue_launch.h"
#include "windows/rogue_files.h"
#endif

typedef struct stat STAT;
static STAT sbuf;

/* Save streams contain encrypted binary bytes; never allow a Windows CRT
 * code page or text-mode CRLF translation to alter the format. */
static FILE *
open_save_stream(const char *path, int reading)
{
#ifdef _WIN32
    return jrogue_windows_fopen_utf8(path, reading ? L"rb" : L"wb");
#else
    return fopen(path, reading ? "rb" : "wb");
#endif
}

static int
stat_save_path(const char *path, struct stat *info)
{
#ifdef _WIN32
    return jrogue_windows_stat_utf8(path, info);
#else
    return stat(path, info);
#endif
}

static void
restore_welcome_message(void)
{
    char welcome[MAXSTR];

    if (terse)
    {
        if (jrogue_lang_is_japanese)
            snprintf(welcome, sizeof welcome, "%s、おかえりなさい！", whoami);
        else
            snprintf(welcome, sizeof welcome, "%s, Welcome back!", whoami);
    }
    else
    {
        if (jrogue_lang_is_japanese)
            snprintf(welcome, sizeof welcome,
                     "やあ、%s。運命の洞窟へおかえり！", whoami);
        else
            snprintf(welcome, sizeof welcome,
                     "Hello %s, Welcome back to the Dungeons of Doom!",
                     whoami);
    }
    welcome[sizeof welcome - 1] = '\0';

    /*
     * The restored screen contains the old top-line message.  Clear it and
     * replace it with the DOS 1.48-style welcome-back message, then keep the
     * message-repeat state in sync with what is visible.
     */
    jrogue_set_normal_attr();
    move(0, 0);
    clrtoeol();
    printw("%s", welcome);
    clrtoeol();
    jrogue_strlcpy(huh, welcome, MAXSTR);
    mpos = mbstrlen(welcome);
    jrogue_refresh_window(stdscr);
}

/*
 * save_game:
 *	Implement the "save game" command
 */

void
save_game(void)
{
    FILE *savef;
    int c;
    auto char buf[MAXSTR];

    /*
     * get file name
     */
    mpos = 0;
over:
    if (file_name[0] != '\0')
    {
	for (;;)
	{
	    msg(JSTR("ファイル名（%s）でセーブしますか？", "save file (%s)?"), file_name);
	jrogue_show_cursor(TRUE);
	    c = readchar();
	jrogue_restore_cursor();
	    mpos = 0;
	    if (c == ESCAPE)
	    {
		msg("");
		return;
	    }
	    else if (c == 'n' || c == 'N' || c == 'y' || c == 'Y')
		break;
	    else
		msg(JSTR("'Y'か'N'で答えてください。（ESCでキャンセル）", "please answer Y or N"));
	jrogue_show_cursor(TRUE);
	}
	if (c == 'y' || c == 'Y')
	{
	    addstr("Yes\n");
	    jrogue_refresh_window(stdscr);
	    jrogue_strlcpy(buf, file_name, sizeof buf);
	    goto gotfile;
	}
    }

    do
    {
	mpos = 0;
	msg(JSTR("ファイル名：", "file name: "));
	jrogue_show_cursor(TRUE);
	buf[0] = '\0';
	jrogue_set_normal_attr();
	if (get_str(buf, stdscr) == QUIT)
	{
quit_it:
	    msg("");
	jrogue_restore_cursor();
	    return;
	}
	mpos = 0;
gotfile:
	/*
	 * test to see if the file exists
	 */
	if (stat_save_path(buf, &sbuf) >= 0)
	{
	    for (;;)
	    {
		msg(JSTR("そのファイルは存在します。上書きしますか？", "File exists.  Do you wish to overwrite it?"));
	jrogue_show_cursor(TRUE);
		mpos = 0;
		if ((c = readchar()) == ESCAPE)
		    goto quit_it;
		if (c == 'y' || c == 'Y')
		    break;
		else if (c == 'n' || c == 'N')
		    goto over;
		else
		    msg(JSTR("'Y'か'N'で答えてください。", "Please answer Y or N"));
	jrogue_show_cursor(TRUE);
	    }
	    msg(JSTR("ファイル名： %s", "file name: %s"), buf);
	    md_unlink(buf);
	}
	jrogue_strlcpy(file_name, buf, MAXSTR);
	if ((savef = open_save_stream(file_name, 0)) == NULL)
	    msg("%s", strerror(errno));
    } while (savef == NULL);
    msg("");
    save_file(savef);
	jrogue_restore_cursor();
    /* NOTREACHED */
}

/*
 * auto_save:
 *	Automatically save a file.  This is used if a HUP signal is
 *	received
 */

void
auto_save(int sig)
{
    FILE *savef = NULL;
    NOOP(sig);

    md_ignoreallsignals();
    if (file_name[0] != '\0')
    {
	savef = open_save_stream(file_name, 0);
	if (savef == NULL)
	{
	    md_unlink(file_name);
	    savef = open_save_stream(file_name, 0);
	}
	if (savef != NULL)
	    save_file(savef);
    }
    exit(1);
}

/*
 * save_file:
 *	Write the saved game on the file
 */

void
save_file(FILE *savef)
{
    char buf[80];
    int save_err = 0;
    size_t len;

    mvcur(0, _COLS - 1, _LINES - 1, 0); 
    putchar('\n');
    restore_terminal_background();
    jrogue_endwin();
    resetltchars();
    md_chmod(file_name, 0400);

    encclearerr();
    len = strlen(save_version) + 1;
    if (encwrite(save_version, len, savef) != len && encerror() == 0)
	encseterr(EIO);
    snprintf(buf, sizeof buf, "%d x %d lang %s\n", _LINES, _COLS, jrogue_language_code());
    if (encerror() == 0 && encwrite(buf, 80, savef) != 80 && encerror() == 0)
	encseterr(EIO);

    if (encerror() != 0)
	save_err = encclearerr();
    else
	save_err = rs_save_file(savef);

    if (fflush(savef) == EOF && save_err == 0)
	save_err = (errno != 0) ? errno : EIO;
    if (ferror(savef) && save_err == 0)
	save_err = (errno != 0) ? errno : EIO;
    if (fclose(savef) == EOF && save_err == 0)
	save_err = (errno != 0) ? errno : EIO;

    if (save_err != 0)
    {
	(void) md_unlink(file_name);
	fprintf(stderr, "%s: %s\n",
	    JSTR("セーブファイルの書き込みに失敗しました", "could not write save file"),
	    strerror(save_err));
	exit(1);
    }

    exit(0);
}

/*
 * restore:
 *	Restore a saved game from a file with elaborate checks for file
 *	integrity from cheaters
 */
int
restore(const char *file)
{
    FILE *inf;
    int syml;
    auto char buf[MAXSTR];
    auto STAT sbuf2;
    int lines = 0, cols = 0;
    int err;
    char saved_lang[8];

    if (strcmp(file, "-r") == 0)
	file = file_name;

    md_tstphold();

    if ((inf = open_save_stream(file, 1)) == NULL)
    {
	perror(file);
	return FALSE;
    }
    if (stat_save_path(file, &sbuf2) < 0)
    {
	perror(file);
	fclose(inf);
	return FALSE;
    }
    syml = is_symlink(file);

    if (jrogue_lang_is_japanese)
        printf("%s から再開しています...\n", file);
    else
        printf("Restoring %s\n", file);
    fflush(stdout);
    md_sleep(1);

    encclearerr();
    if (encread(buf, strlen(save_version) + 1, inf) != strlen(save_version) + 1 || encerror() != 0)
    {
	fclose(inf);
	printf("%s", JSTR("セーブファイルを読み込めません。\n", "Cannot read save file.\n"));
	return FALSE;
    }
    if (strcmp(buf, save_version) != 0
	&& strcmp(buf, "rogue_dos148_jec.010") != 0)
    {
	fclose(inf);
	printf("%s", JSTR("古いバージョンのセーブファイルは使えません。\n", "Sorry, saved game is out of date.\n"));
	return FALSE;
    }
    if (encread(buf,80,inf) != 80 || encerror() != 0)
    {
	fclose(inf);
	printf("%s", JSTR("セーブファイルを読み込めません。\n", "Cannot read save file.\n"));
	return FALSE;
    }
    saved_lang[0] = '\0';
    if (sscanf(buf,"%d x %d lang %7s\n", &lines, &cols, saved_lang) < 2
	|| lines <= 0 || cols <= 0)
    {
	fclose(inf);
	printf("%s", JSTR("セーブファイルを読み込めません。\n", "Cannot read save file.\n"));
	return FALSE;
    }

    /* saved_lang records the language used when the file was saved.
     * The saved game itself is language-independent: object types and
     * discoveries are restored by internal IDs, while user-entered names
     * and labels remain raw UTF-8 strings.  A language mismatch is allowed.
     */

    /* The Unix reset program is not present in native Windows.  Keep the
     * UTF-8 C locale chosen at startup when entering curses for a restore. */
#ifndef _WIN32
    system("reset");
    setlocale(LC_ALL, "");
#else
    if (setlocale(LC_ALL, ".UTF8") == NULL)
        (void)setlocale(LC_ALL, "");
#endif
#ifdef _WIN32
    /* A restored game must use the same settled frontend geometry as a new
     * one; a resize after initscr() may wipe or displace the restored map. */
    jrogue_windows_prepare_direct_launch_screen(1);
#endif
    initscr();                          /* Start up cursor package */
    start_custom_color();
    keypad(stdscr, 1);

#ifdef _WIN32
    /* A saved game contains a fixed 80x24 dungeon irrespective of the
     * terminal's transient ConPTY dimensions.  rs_read_window() already
     * clips oversized saved windows to the current curses window. */
    _COLS = NUMCOLS;
    _LINES = NUMLINES;
#else
    _COLS = COLS;
    _LINES = LINES;
#endif

    if (lines > _LINES
#ifdef _WIN32
        /* Permit pre-fix Windows saves made with 32+ visible host rows:
         * their playable dungeon remains entirely within the first 24.
         * Reject absurd dimensions from damaged saves. */
        && lines > 128
#endif
        )
    {
        restore_terminal_background();
        jrogue_endwin();
        if (jrogue_lang_is_japanese)
        {
            printf("セーブ元のゲームは%d行でプレイされていたようです。\n",
                   lines);
            printf("このスクリーンは%d行なので、そのファイルを使うことはできません。\n",
                   _LINES);
        }
        else
        {
            printf("The saved game appears to have been played with %d lines.\n",
                   lines);
            printf("This screen has %d lines, so that file cannot be used.\n",
                   _LINES);
        }
	fclose(inf);
        return(FALSE);
    }
    if (cols > _COLS)
    {
        restore_terminal_background();
        jrogue_endwin();
        if (jrogue_lang_is_japanese)
        {
            printf("セーブ元のゲームは%d列でプレイされていたようです。\n",
                   cols);
            printf("このスクリーンは%d列なので、そのファイルを使うことはできません。\n",
                   _COLS);
        }
        else
        {
            printf("The saved game appears to have been played with %d columns.\n",
                   cols);
            printf("This screen has %d columns, so that file cannot be used.\n",
                   _COLS);
        }
	fclose(inf);
        return(FALSE);
    }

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
    setup();

    if ((err = rs_restore_file(inf)) != 0)
    {
	restore_terminal_background();
	jrogue_endwin();
	fclose(inf);
	printf("%s: %s\n",
	    JSTR("セーブファイルが壊れているか、最後まで読み込めません",
	         "Save file is damaged or incomplete"),
	    strerror(err));
	return FALSE;
    }
    /*
     * we do not close the file so that we will have a hold of the
     * inode for as long as possible
     */

    if (
#ifdef MASTER
	!wizard &&
#endif
        md_unlink_open_file(file, inf) < 0)
    {
	restore_terminal_background();
	jrogue_endwin();
	printf("Cannot unlink file\n");
	return FALSE;
    }
    mpos = 0;
/*    printw(0, 0, "%s: %s", file, ctime(&sbuf2.st_mtime)); */
/*
    printw("%s: %s", file, ctime(&sbuf2.st_mtime));
*/
    clearok(stdscr,TRUE);
    /*
     * defeat multiple restarting from the same place
     */
#ifdef MASTER
    if (!wizard)
#endif
	if (sbuf2.st_nlink != 1 || syml)
	{
	    restore_terminal_background();
	    jrogue_endwin();
	    printf("%s", JSTR("\nそのファイルから再開することはできません。\n", "\nCannot restore from a linked file\n"));
#ifndef _WIN32
	    fclose(inf);
#endif
	    return FALSE;
	}

    if (pstats.s_hpt <= 0)
    {
	restore_terminal_background();
	jrogue_endwin();
	printf("%s", JSTR("\n\"彼は死んだんだよ、ジム。\"\n", "\n\"He's dead, Jim\"\n"));
#ifndef _WIN32
	fclose(inf);
#endif
	return FALSE;
    }

	md_tstpresume();

    jrogue_strlcpy(file_name, file, MAXSTR);
    clearok(curscr, TRUE);
    srand(md_getpid());
/*    msg("file name: %s", file); ### */
#ifndef _WIN32
    fclose(inf);
#endif
    jrogue_restore_cursor();
    restore_welcome_message();
    playit();
    /*NOTREACHED*/
    return(0);
}

static int encerrno = 0;

int
encerror(void)
{
    return encerrno;
}

void
encseterr(int err)
{
    encerrno = err;
}

int
encclearerr(void)
{
    int n = encerrno;

    encerrno = 0;

    return(n);
}

/*
 * encwrite:
 *	Perform an encrypted write
 */

size_t
encwrite(const char *start, size_t size, FILE *outf)
{
    const char *e1, *e2;
    char fb;
    int temp;
    size_t o_size = size;
    e1 = encstr;
    e2 = statlist;
    fb = 0;

    if (encerrno) {
	errno = encerrno;
	return 0;
    }

    while(size)
    {
	if (putc(*start++ ^ *e1 ^ *e2 ^ fb, outf) == EOF)
	{
	    encerrno = (errno != 0) ? errno : EIO;
            break;
	}

	temp = *e1++;
	fb = fb + ((char) (temp * *e2++));
	if (*e1 == '\0')
	    e1 = encstr;
	if (*e2 == '\0')
	    e2 = statlist;
	size--;
    }

    return(o_size - size);
}

/*
 * encread:
 *	Perform an encrypted read
 */
size_t
encread(char *start, size_t size, FILE *inf)
{
    const char *e1, *e2;
    char fb;
    int temp;
    size_t read_size;
    size_t items;
    fb = 0;

    if (encerrno) {
	errno = encerrno;
	return 0;
    }

    items = read_size = fread(start,1,size,inf);

    e1 = encstr;
    e2 = statlist;

    while (read_size--)
    {
	*start++ ^= *e1 ^ *e2 ^ fb;
	temp = *e1++;
	fb = fb + (char)(temp * *e2++);
	if (*e1 == '\0')
	    e1 = encstr;
	if (*e2 == '\0')
	    e2 = statlist;
    }

    if (items != size)
	encerrno = (errno != 0) ? errno : EIO;

    return(items);
}

/*
 * read_scrore
 *	Read in the score file
 */
void
rd_score(SCORE *top_ten)
{
    char scoreline[100];
    int i;

    if (scoreboard == NULL)
	return;

    /*
     * encread() deliberately treats a short read as an error for saved
     * games.  A scoreboard, however, is allowed to be empty on its first
     * run (or shorter than the current NUMSCORES after an upgrade).  Keep
     * that expected EOF from poisoning the following wr_score() call.
     */
    encclearerr();
    rewind(scoreboard);

    for(i = 0; i < numscores; i++)
    {
	if (encread(top_ten[i].sc_name, MAXSTR, scoreboard) != MAXSTR)
	    break;
	scoreline[0] = '\0';
	if (encread(scoreline, sizeof scoreline, scoreboard) != sizeof scoreline)
	    break;
	if (sscanf(scoreline, " %u %d %u %d %d %d %x \n",
            &top_ten[i].sc_uid, &top_ten[i].sc_score,
            &top_ten[i].sc_death_id, &top_ten[i].sc_killer_id,
            &top_ten[i].sc_monster_mode, &top_ten[i].sc_level,
            &top_ten[i].sc_time) != 7)
	{
	    top_ten[i].sc_score = 0;
	    break;
	}
        if (top_ten[i].sc_monster_mode != MONSTER_MODE_54 &&
            top_ten[i].sc_monster_mode != MONSTER_MODE_148 &&
            top_ten[i].sc_monster_mode != MONSTER_MODE_52)
            top_ten[i].sc_monster_mode = MONSTER_MODE_54;
	top_ten[i].sc_name[MAXSTR - 1] = '\0';
    }


    encclearerr();
    rewind(scoreboard);
}

/*
 * write_scrore
 *	Read in the score file
 */
int
wr_score(SCORE *top_ten)
{
    char scoreline[100];
    int i;
    int failed = FALSE;

    if (scoreboard == NULL)
        return FALSE;

    /* rd_score() may have reached the normal end of a short score file. */
    encclearerr();
    rewind(scoreboard);

    for (i = 0; i < numscores; i++)
    {
        memset(scoreline, 0, sizeof scoreline);
        if (encwrite(top_ten[i].sc_name, MAXSTR, scoreboard) != MAXSTR)
        {
            failed = TRUE;
            break;
        }
        snprintf(scoreline, sizeof scoreline, " %u %d %u %d %d %d %x \n",
            top_ten[i].sc_uid, top_ten[i].sc_score,
            top_ten[i].sc_death_id, top_ten[i].sc_killer_id,
            top_ten[i].sc_monster_mode, top_ten[i].sc_level,
            top_ten[i].sc_time);
        if (encwrite(scoreline, sizeof scoreline, scoreboard) != sizeof scoreline)
        {
            failed = TRUE;
            break;
        }
    }

    /* Do not release the OS lock while stdio still has score bytes buffered. */
    if (fflush(scoreboard) == EOF)
        failed = TRUE;
    if (failed)
        fprintf(stderr, "Could not write score file: %s\n",
                strerror(encerror() ? encerror() : (errno ? errno : EIO)));

    encclearerr();
    rewind(scoreboard);
    return !failed;
}
