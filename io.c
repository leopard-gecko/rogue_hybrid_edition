/*
 * Various input/output functions
 *
 * @(#)io.c	4.32 (Berkeley) 02/05/99
 */

#include <stdarg.h>
#include <stdio.h>
#include <curses.h>
#include <locale.h>
#include <ctype.h>
#include <string.h>
#include "rogue.h"

/*
 * msg:
 *	Display a message at the top of the screen.
 */
#define MAXMSG	((int)(2*NUMCOLS - sizeof "--More--"))

static char msgbuf[MAXSTR];
static int newpos = 0;
static int force_status_redraw = FALSE;
/* Message history belongs to the I/O layer.  Save-state code uses the
 * export/import API below instead of reaching into these buffers. */
static char message_history[MESSAGE_HISTORY_SIZE][MAXSTR];
static int message_history_count = 0;
static int message_history_next = 0;

void
force_status(void)
{
    force_status_redraw = TRUE;
}

static int message_recall_age = 0;

/*
 * jrogue_remember_message:
 *	Add a message to the five-entry Clone III-style history.
 */
void
jrogue_remember_message(const char *message)
{
    if (message == NULL || *message == '\0')
	return;

    jrogue_strlcpy(message_history[message_history_next], message, MAXSTR);
    message_history_next = (message_history_next + 1) % MESSAGE_HISTORY_SIZE;
    if (message_history_count < MESSAGE_HISTORY_SIZE)
	message_history_count++;
    jrogue_strlcpy(huh, message, MAXSTR);
    message_recall_age = 0;
}

/*
 * jrogue_message_history_at:
 *	Return age 0 for the newest message, age 1 for the previous one, etc.
 */
const char *
jrogue_message_history_at(int age)
{
    int index;

    if (age < 0 || age >= message_history_count)
	return NULL;
    index = message_history_next - 1 - age;
    while (index < 0)
	index += MESSAGE_HISTORY_SIZE;
    return message_history[index];
}

void
jrogue_reset_message_recall(void)
{
    message_recall_age = 0;
}

/*
 * jrogue_recall_message:
 *	Each consecutive Ctrl-P shows the next older saved message.
 */
void
jrogue_recall_message(void)
{
    const char *message;
    int old_save_msg;

    message = jrogue_message_history_at(message_recall_age);
    if (message == NULL)
	return;
    message_recall_age = (message_recall_age + 1) % message_history_count;
    old_save_msg = save_msg;
    save_msg = FALSE;
    msg("%s", message);
    save_msg = old_save_msg;
}

/* Save-state accessors keep the five-message ring owned by io.c.
 * The exported byte layout is identical to the former global arrays. */
void
jrogue_export_message_history(char history[MESSAGE_HISTORY_SIZE][MAXSTR],
                              int *saved_count, int *saved_next)
{
    if (history != NULL)
	memcpy(history, message_history, sizeof message_history);
    if (saved_count != NULL)
	*saved_count = message_history_count;
    if (saved_next != NULL)
	*saved_next = message_history_next;
}

/* Validate restored state and seed old saves from their single huh message.
 * Passing NULL history represents a save made before the five-message ring. */
void
jrogue_import_message_history(
    const char history[MESSAGE_HISTORY_SIZE][MAXSTR],
    int saved_count, int saved_next)
{
    int i;

    if (history == NULL ||
	saved_count < 0 || saved_count > MESSAGE_HISTORY_SIZE ||
	saved_next < 0 || saved_next >= MESSAGE_HISTORY_SIZE)
    {
	memset(message_history, 0, sizeof message_history);
	message_history_count = 0;
	message_history_next = 0;
    }
    else
    {
	memcpy(message_history, history, sizeof message_history);
	message_history_count = saved_count;
	message_history_next = saved_next;
	for (i = 0; i < MESSAGE_HISTORY_SIZE; i++)
	    message_history[i][MAXSTR - 1] = '\0';
    }

    if (message_history_count == 0)
    {
	if (huh[0] != '\0')
	    jrogue_remember_message(huh);
    }
    else
	jrogue_strlcpy(huh, jrogue_message_history_at(0), MAXSTR);
    message_recall_age = 0;
}

/* VARARGS1 */
int
msg(const char *fmt, ...)
{
    va_list args;

    /*
     * if the string is "", just clear the line
     */
    if (*fmt == '\0')
    {
	jrogue_set_normal_attr();
	move(0, 0);
	clrtoeol();
	mpos = 0;
	return ~ESCAPE;
    }
    /*
     * otherwise add to the message and flush it out
     */
    va_start(args, fmt);
    doadd(fmt, args);
    va_end(args);
    return endmsg();
}

/*
 * addmsg:
 *	Add things to the current message
 */
/* VARARGS1 */
void
addmsg(const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    doadd(fmt, args);
    va_end(args);
}

/*
 * endmsg:
 *	Display a new msg (giving him a chance to see the previous one
 *	if it is up there with the --More--)
 */
int
endmsg(void)
{
    int ch;

    if (save_msg)
	jrogue_remember_message(msgbuf);
    if (mpos)
    {
	/*
	 * Keep the play cursor state while redrawing the screen.  Only show
	 * the terminal cursor for the actual --More-- input wait; otherwise a
	 * hidden play cursor can briefly appear at the hero position.
	 */
	jrogue_restore_cursor();
	look(FALSE);
	jrogue_set_normal_attr();
	mvaddstr(0, mpos, JSTR(" --続く--", " --More--"));
	jrogue_show_cursor(TRUE);
	jrogue_refresh_window(stdscr);
	if (!msg_esc)
	    wait_for(stdscr, ' ');
	else
	{
	    while ((ch = readchar()) != ' ')
		if (ch == ESCAPE)
		{
		    jrogue_restore_cursor();
		    msgbuf[0] = '\0';
		    mpos = 0;
		    newpos = 0;
		    msgbuf[0] = '\0';
		    return ESCAPE;
		}
	}
	jrogue_restore_cursor();
    }
    /*
     * All English messages should start with uppercase, except ones that
     * start with a pack addressing character.  Do not apply ctype/toupper
     * to Japanese UTF-8 text.
     */
    if (!jrogue_lang_is_japanese
        && islower((unsigned char) msgbuf[0])
        && !lower_msg
        && msgbuf[1] != ')')
	msgbuf[0] = (char) toupper((unsigned char) msgbuf[0]);
    jrogue_set_normal_attr();
    mvaddstr(0, 0, msgbuf);
    clrtoeol();
    mpos = newpos;
    newpos = 0;
    msgbuf[0] = '\0';
    jrogue_restore_cursor();
    jrogue_refresh_window(stdscr);
    return ~ESCAPE;
}

/*
 * doadd:
 *	Perform an add onto the message buffer
 */
void
doadd(const char *fmt, va_list args)
{
    static char buf[MAXSTR];
    int len;

    /*
     * Build the text safely before appending it to the message buffer.
     * MAXMSG is a display-width limit, while UTF-8 text needs more bytes,
     * so msgbuf is bounded by MAXSTR and appended with byte-size checks.
     */
    len = vsnprintf(buf, sizeof buf, fmt, args);
    if (len < 0)
	buf[0] = '\0';
    else
	buf[sizeof buf - 1] = '\0';

    if (mbstrlen(buf) + newpos >= MAXMSG)
        endmsg(); 
    jrogue_strlcat(msgbuf, buf, sizeof msgbuf);
    newpos = (int) mbstrlen(msgbuf);
}

/*
 * step_ok:
 *	Returns true if it is ok to step on ch
 */
int
step_ok(int ch)
{
    switch (ch)
    {
	case ' ':
	case '|':
	case '-':
	    return FALSE;
	default:
	    return (!isalpha(ch));
    }
}


static int
utf8_expected_len(int ch)
{
    unsigned char c = (unsigned char) ch;

    if (c < 0x80)
	return 1;
    if ((c & 0xe0) == 0xc0)
	return 2;
    if ((c & 0xf0) == 0xe0)
	return 3;
    if ((c & 0xf8) == 0xf0)
	return 4;
    return 1;
}

static int
read_command_char(WINDOW *win)
{
    int ch, i, len, next;

    jrogue_prepare_input_attr(win);
    ch = md_readchar(win);

    if (ch >= 0x80 && ch <= 0xff)
    {
	len = utf8_expected_len(ch);
	for (i = 1; i < len; i++)
	{
	    next = md_readchar(win);
	    if (!(next >= 0x80 && next <= 0xff)
	    || (((unsigned char)next & 0xc0) != 0x80))
		break;
	}
	return INVALID_INPUT;
    }
    return ch;
}


/*
 * readchar:
 *	Reads and returns a character, checking for gross input errors
 */

int
readchar(void)
{
    int ch;

    if (rogue_macro_typeahead != NULL && *rogue_macro_typeahead != '\0')
	return (unsigned char)*rogue_macro_typeahead++;

    ch = read_command_char(stdscr);

    if (ch == 3)
    {
		quit(0);
        return(27);
    }

    return(ch);
}

int
wreadchar(WINDOW *win)
{
    int ch;

    if (rogue_macro_typeahead != NULL && *rogue_macro_typeahead != '\0')
	return (unsigned char)*rogue_macro_typeahead++;

    ch = read_command_char(win);

    if (ch == 3)
    {
		quit(0);
        return(27);
    }

    return(ch);
}


/*
 * status:
 *	Display the important stats line.  Keep the cursor where it was.
 */
void
status(void)
{
    int oy, ox, temp;
    static int hpwidth = 0;
    static int s_hungry = 0;
    static int s_lvl = 0;
    static int s_pur = -1;
    static int s_hp = 0;
    static int s_arm = 0;
    static int s_str = 0;
    static int s_exp = 0;
    static int s_color_mode = -1;
    static int s_lang_is_japanese = -1;
    const char *state_name[] =
    {"", JSTR("空腹", "Hungry"), JSTR("飢餓", "Weak"), JSTR("瀕死", "Faint") };
    
    /*
     * If nothing has changed since the last status, don't
     * bother.
     */
    temp = (cur_armor != NULL ? cur_armor->o_arm : pstats.s_arm);
    if (s_hp == pstats.s_hpt && s_exp == pstats.s_exp && s_pur == purse
	&& s_arm == temp && s_str == pstats.s_str && s_lvl == level
	&& s_hungry == hungry_state
	&& s_color_mode == color_mode2
	&& s_lang_is_japanese == jrogue_lang_is_japanese
	&& !stat_msg
	&& !force_status_redraw
	)
	    return;

    force_status_redraw = FALSE;
    s_arm = temp;

    getyx(stdscr, oy, ox);
    if (s_hp != max_hp)
    {
	temp = max_hp;
	s_hp = max_hp;
	for (hpwidth = 0; temp; hpwidth++)
	    temp /= 10;
    }

    /*
     * Save current status
     */
    s_lvl = level;
    s_pur = purse;
    s_hp = pstats.s_hpt;
    s_str = pstats.s_str;
    s_exp = pstats.s_exp; 
    s_hungry = hungry_state;
    s_color_mode = color_mode2;
    s_lang_is_japanese = jrogue_lang_is_japanese;

    jrogue_set_normal_attr();

    if (stat_msg)
    {
        move(0, 0);
        msg(JSTR("階: %d  金塊: %-5d  体力: %*d(%*d)  強さ: %2d(%d)  守備: %-2d  経験: %d/%d  %s", "Level: %d  Gold: %-5d  Hp: %*d(%*d)  Str: %2d(%d)  Arm: %-2d  Exp: %d/%d  %s"),
        level, purse, hpwidth, pstats.s_hpt, hpwidth, max_hp, pstats.s_str,
        max_stats.s_str, 10 - s_arm, pstats.s_lvl, pstats.s_exp,
        state_name[hungry_state]);
    }
    else
    {
	move(STATLINE, 0);


        if (jrogue_lang_is_japanese)
            printw("階: %d  金塊: %-5d  体力: %*d(%*d)  強さ: %2d(%d)  守備: %-2d  経験: %d/%d  %s",
                level, purse, hpwidth, pstats.s_hpt, hpwidth, max_hp,
                pstats.s_str, max_stats.s_str, 10 - s_arm, pstats.s_lvl,
                pstats.s_exp, state_name[hungry_state]);
        else
            printw("Level: %d  Gold: %-5d  Hp: %*d(%*d)  Str: %2d(%d)  Arm: %-2d  Exp: %d/%d  %s",
                level, purse, hpwidth, pstats.s_hpt, hpwidth, max_hp,
                pstats.s_str, max_stats.s_str, 10 - s_arm, pstats.s_lvl,
                pstats.s_exp, state_name[hungry_state]);

    }

    clrtoeol();
    move(oy, ox);
}

/*
 * wait_for
 *	Sit around until the guy types the right key
 */
void
wait_for(WINDOW *win, int ch)
{
    int c;

    if (ch == '\n')
        while ((c = wreadchar(win)) != '\n' && c != '\r')
	    continue;
    else
        while (wreadchar(win) != ch)
	    continue;
}

/*
 * show_win:
 *	Function used to display a window and wait before returning
 */
void
show_win(const char *message)
{
    WINDOW *win;

    win = hw;
    jrogue_wset_normal_attr(win);
    wmove(win, 0, 0);
    waddstr(win, message);
    touchwin(win);
    jrogue_refresh_window(win);
    wait_for(win, ' ');
    clearok(curscr, TRUE);
    touchwin(stdscr);
}
