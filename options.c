/*
 * This file has all the code for the option command.  I would rather
 * this command were not necessary, but it is the only way to keep the
 * wolves off of my back.
 *
 * @(#)options.c	4.24 (Berkeley) 05/10/83
 *
 * Rogue: Exploring the Dungeons of Doom
 * Copyright (C) 1980-1983, 1985, 1999 Michael Toy, Ken Arnold and Glenn Wichman
 * All rights reserved.
 *
 * See the file LICENSE.TXT for full copyright and licensing information.
 */

#include <stdlib.h>
#include <curses.h>
#include <ctype.h>
#include <string.h>
#include "rogue.h"
#ifdef _WIN32
#include "windows/rogue_unicode.h"
/* Option values may contain non-BMP Unicode even when narrow curses cannot. */
#define JROGUE_OPTION_WADDSTR(w, s) jrogue_windows_waddstr_utf8((w), (s))
#define JROGUE_OPTION_REFRESH(w) do { jrogue_refresh_window((w)); \
    jrogue_windows_option_vt_restore_nonbmp((w)); } while (0)
#else
#define JROGUE_OPTION_WADDSTR(w, s) waddstr((w), (s))
#define JROGUE_OPTION_REFRESH(w) jrogue_refresh_window((w))
#endif

#define	EQSTR(a, b, c)	(strncmp(a, b, c) == 0)

#define	NUM_OPTS	(sizeof optlist / sizeof (OPTION))
#define OPT_REDRAW	3
#define MAXINP	48	/* max ordinary string input */

/*
 * description of an option and what to do with it
 */
struct optstruct {
    const char	*o_name;	/* option name */
    const char	*o_prompt;	/* prompt for interactive entry */
    void 	*o_opt;		/* pointer to thing to set */
				/* function to print value */
    void 	(*o_putfunc)(void *opt);
				/* function to get value interactively */
    int		(*o_getfunc)(void *opt, WINDOW *win);
};

typedef struct optstruct	OPTION;

void	pr_optname(const OPTION *op);
static void put_lang(void *vp);
static int get_lang(void *vp, WINDOW *win);
static int get_macro(void *vp, WINDOW *win);
static void option_redraw(void);
static void put_monster_ruleset(void);

static OPTION	optlist[] = {
    {"terse",	 JSTR_STATIC("簡潔な表示", "Terse output"),
		 &terse,	put_bool,	get_bool	},
    {"jump",	 JSTR_STATIC("移動中の表示を行わない", "Show position only at end of run"),
		 &jump,		put_bool,	get_bool	},
    {"passgo",	JSTR_STATIC("通路の角で止まらずに進む", "Follow turnings in passageways"),
		 &passgo,	put_bool,	get_bool	},
    {"name",	 JSTR_STATIC("プレイヤー名", "Name"),
		 whoami,	put_str,	get_str		},
    {"fruit",	 JSTR_STATIC("好きな果物", "Fruit"),
		 fruit,		put_str,	get_str		},
    {"macro",	 JSTR_STATIC("マクロ", "Macro"),
		 rogue_macro,	put_str,	get_macro	},
    {"color", JSTR_STATIC("カラーで表示", "Use color mode"),
		 &color_mode,	put_bool,	get_bool	},
    {"extchars", JSTR_STATIC("拡張文字", "Extended chars"),
		 &jrogue_char_mode_pc,	put_bool,	get_bool	},
    {"cursor", JSTR_STATIC("プレイ中のカーソルを表示", "Show cursor during play"),
		 &show_cursor,	put_bool,	get_bool	},
    {"language", JSTR_STATIC("表示する言語", "Language"),
		 &jrogue_lang_is_japanese,	put_lang,	get_lang	},
    {"file",	 JSTR_STATIC("セーブファイル名", "Save file"),
		 file_name,	put_str,	get_str		}
};
void
jrogue_apply_options_language(void)
{
    optlist[0].o_prompt = JSTR("簡潔な表示", "Terse output");
    optlist[1].o_prompt = JSTR("移動中の表示を行わない", "Show position only at end of run");
    optlist[2].o_prompt = JSTR("通路の角で止まらずに進む", "Follow turnings in passageways");
    optlist[3].o_prompt = JSTR("プレイヤー名", "Name");
    optlist[4].o_prompt = JSTR("好きな果物", "Fruit");
    optlist[5].o_prompt = JSTR("マクロ", "Macro");
    optlist[6].o_prompt = JSTR("カラーで表示", "Use color mode");
    optlist[7].o_prompt = JSTR("拡張文字", "Extended chars");
    optlist[8].o_prompt = JSTR("プレイ中のカーソルを表示", "Show cursor during play");
    optlist[9].o_prompt = JSTR("表示する言語", "Language");
    optlist[10].o_prompt = JSTR("セーブファイル名", "Save file");
}



static void
option_redraw(void)
{
    const OPTION *op;

    wclear(hw);
    jrogue_wset_normal_attr(hw);
    for (op = optlist; op <= &optlist[NUM_OPTS-1]; op++)
    {
	pr_optname(op);
	(*op->o_putfunc)(op->o_opt);
	waddch2(hw, '\n');
    }
    put_monster_ruleset();
}


/*
 * put_monster_ruleset:
 *	Show the active monster rule set as a read-only final line.
 */
static void
put_monster_ruleset(void)
{
    JROGUE_OPTION_WADDSTR(hw, JSTR("怪物の設定：", "Monster ruleset: "));
    JROGUE_OPTION_WADDSTR(hw, jrogue_monster_ruleset_name());
    waddch2(hw, '\n');
}


/*
 * option:
 *	Print and then set options from the terminal
 */

static int get_str_use_initial = FALSE;
static int get_str_allow_empty = FALSE;
static int get_str_limit = MAXINP;

void
option(void)
{
    const OPTION *op;
    int		retval;


    /*
     * Display current values of options
     */
    option_redraw();
    /*
     * Set values
     */
    wmove(hw, 0, 0);
    for (op = optlist; op <= &optlist[NUM_OPTS-1]; op++)
    {
	pr_optname(op);
	get_str_use_initial = TRUE;
	retval = (*op->o_getfunc)(op->o_opt, hw);
	get_str_use_initial = FALSE;
	if (retval)
	{
	    if (retval == QUIT)
		break;
	    else if (retval == OPT_REDRAW)
	    {
		option_redraw();
		wmove(hw, (int)(op - optlist) + 1, 0);
	    }
	    else if (op > optlist) {	/* MINUS */
		wmove(hw, (int)(op - optlist) - 1, 0);
		op -= 2;
	    }
	    else	/* trying to back up beyond the top */
	    {
		putchar('\007');
		wmove(hw, 0, 0);
		op--;
	    }
	}
    }
    /*
     * Switch back to original screen
     */
    wmove(hw, _LINES - 1, 0);
    JROGUE_OPTION_WADDSTR(hw, JSTR("--スペースを押してください--", "--Press space to continue--"));
    JROGUE_OPTION_REFRESH(hw);
    jrogue_show_cursor(TRUE);
    wait_for(hw, ' ');
    jrogue_restore_cursor();
    clearok(curscr, TRUE);
    touchwin(stdscr);
    refresh2();

    after = FALSE;
}

/*
 * pr_optname:
 *	Print out the option name prompt
 */

void
pr_optname(const OPTION *op)
{
    wprintw(hw, "%s (\"%s\"): ", op->o_prompt, op->o_name);
}

/*
 * put_bool
 *	Put out a boolean
 */

void
put_bool(void *b)
{
    JROGUE_OPTION_WADDSTR(hw, *(int *) b ? JSTR("有効(T)", "True") : JSTR("無効(F)", "False"));
}

/*
 * put_str:
 *	Put out a string
 */

void
put_str(void *str)
{
    JROGUE_OPTION_WADDSTR(hw, (char *) str);
}

static void
put_lang(void *vp)
{
    int *jp = (int *) vp;

    if (*jp)
	JROGUE_OPTION_WADDSTR(hw, JSTR("日本語(J)", "Japanese(J)"));
    else
	JROGUE_OPTION_WADDSTR(hw, JSTR("英語(E)", "English(E)"));
}

static int
get_lang(void *vp, WINDOW *win)
{
    int *jp = (int *) vp;
    int old_lang;
    int oy, ox;

    old_lang = *jp;
    getyx(win, oy, ox);
    jrogue_wset_normal_attr(win);
    put_lang(vp);

    for (;;)
    {
	wmove(win, oy, ox);
	JROGUE_OPTION_REFRESH(win);
	jrogue_show_cursor(TRUE);
	switch (wreadchar(win))
	{
	    case 'j':
	    case 'J':
		*jp = TRUE;
		break;
	    case 'e':
	    case 'E':
		*jp = FALSE;
		break;
	    case '\n':
	    case '\r':
		wmove(win, oy, ox);
		put_lang(vp);
		wclrtoeol(win);
		waddch2(win, '\n');
		return NORM;
	    case ESCAPE:
		return QUIT;
	    case '-':
		return MINUS;
	    default:
		wmove(win, oy, ox + 15);
		JROGUE_OPTION_WADDSTR(win, JSTR("［日本語(J)、英語(E)］", "(J or E)"));
		continue;
	}
	break;
    }

    jrogue_apply_language();
    wmove(win, oy, ox);
    put_lang(vp);
    wclrtoeol(win);
    waddch2(win, '\n');

    return (*jp != old_lang) ? OPT_REDRAW : NORM;
}


/*
 * get_bool:
 *	Allow changing a boolean option and print it out
 */
int
get_bool(void *vp, WINDOW *win)
{
    int *bp = (int *) vp;
    int oy, ox;
    int op_bad;

    op_bad = TRUE;
    getyx(win, oy, ox);
    jrogue_wset_normal_attr(win);
    JROGUE_OPTION_WADDSTR(win, *bp ? JSTR("有効(T)", "True") : JSTR("無効(F)", "False"));
    while (op_bad)	
    {
	wmove(win, oy, ox);
	JROGUE_OPTION_REFRESH(win);
	jrogue_show_cursor(TRUE);
	switch (wreadchar(win))
	{
	    case 't':
	    case 'T':
		*bp = TRUE;
		op_bad = FALSE;
		break;
	    case 'f':
	    case 'F':
		*bp = FALSE;
		op_bad = FALSE;
		break;
	    case '\n':
	    case '\r':
		op_bad = FALSE;
		break;
	    case ESCAPE:
		return QUIT;
	    case '-':
		return MINUS;
	    default:
		wmove(win, oy, ox + 10);
		JROGUE_OPTION_WADDSTR(win, JSTR("［有効(T)、無効(F)］", "(T or F)"));
	}
    }
    wmove(win, oy, ox);
    JROGUE_OPTION_WADDSTR(win, *bp ? JSTR("有効(T)", "True") : JSTR("無効(F)", "False"));
    waddch2(win, '\n');
    return NORM;
}


/*
 * get_str:
 *	Set a string option
 */
static int
str_utf8_len(unsigned char c)
{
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
str_read_utf8_char(WINDOW *win, int first, char *out)
{
    int i, need, c;

#ifdef _WIN32
    /* Native Unicode key events are tagged to distinguish U+00E9, etc.
     * from a raw UTF-8 lead byte received via the curses fallback. */
    if (first >= JROGUE_UNICODE_KEY_BASE)
        return jrogue_utf8_encode_scalar(
            (unsigned int)(first - JROGUE_UNICODE_KEY_BASE), out);
#endif
    if (first < 0 || first > 255)
	return 0;
    need = str_utf8_len((unsigned char)first);
    out[0] = (char)first;

    for (i = 1; i < need; i++)
    {
	jrogue_prepare_input_attr(win);
	c = wgetch(win);
	if (c < 0 || c > 255 || (((unsigned char)c & 0xc0) != 0x80))
	    return i;
	out[i] = (char)c;
    }
    return need;
}

static void
str_redraw_edit(WINDOW *win, int y, int x, const char *buf, int pos)
{
    jrogue_wset_normal_attr(win);
    wmove(win, y, x);
    JROGUE_OPTION_WADDSTR(win, buf);
    wclrtoeol(win);
    wmove(win, y, x + jrogue_text_width_n(buf, (size_t)pos));
    JROGUE_OPTION_REFRESH(win);
}


static int
str_read_edit_key(WINDOW *win)
{
    int c, c2, c3;

#ifdef _WIN32
    {
        int kind = jrogue_windows_read_option_key(&c);
        if (kind == 2)
            return JROGUE_UNICODE_KEY_BASE + c;
        if (kind == 1)
            return c;
    }
#endif
    c = wgetch(win);
    if (c != ESCAPE)
	return c;

    nodelay(win, TRUE);
    c2 = wgetch(win);
    nodelay(win, FALSE);
    if (c2 == ERR)
	return ESCAPE;

    if (c2 == '[' || c2 == 'O')
    {
	c3 = wgetch(win);
	switch (c3)
	{
	    case 'D': return KEY_LEFT;
	    case 'C': return KEY_RIGHT;
	    case '3':
		(void) wgetch(win);	/* usually '~' */
		return KEY_DC;
	}
    }
    return ESCAPE;
}


int
get_str(void *vopt, WINDOW *win)
{
    char *opt = (char *) vopt;
    int oy, ox;
    int c, len, pos, next, clen;
    char chbuf[5];
    static char buf[MAXSTR];

    getyx(win, oy, ox);
    keypad(win, TRUE);
    if (get_str_use_initial)
    {
	/*
	 * Only the option screen should edit the current value in-place.
	 * Prompts on the main screen, such as scroll/ring/stick naming,
	 * start with an empty input field.
	 */
	jrogue_strlcpy(buf, opt, (size_t)get_str_limit + 1);
	len = (int)strlen(buf);
    }
    else
    {
	buf[0] = '\0';
	len = 0;
    }
    pos = len;
    str_redraw_edit(win, oy, ox, buf, pos);
    jrogue_show_cursor(TRUE);

    /*
     * Loop reading in the string, and put it in a temporary buffer.
     * Prepare the terminal attribute immediately before wgetch(); this is
     * important for IME/preedit text, which may be drawn by the terminal
     * before curses receives the confirmed characters.
     */
    for (;;)
    {
	jrogue_prepare_input_attr(win);
	c = str_read_edit_key(win);

	if (c == '\n' || c == '\r' || c == ESCAPE)
	    break;
	if (c == -1)
	    continue;
	if (c == KEY_LEFT)
	{
	    pos = (int)jrogue_text_prev(buf, (size_t)pos);
	    str_redraw_edit(win, oy, ox, buf, pos);
	    continue;
	}
	if (c == KEY_RIGHT)
	{
	    pos = (int)jrogue_text_next(buf, (size_t)pos);
	    str_redraw_edit(win, oy, ox, buf, pos);
	    continue;
	}
	if (c == KEY_BACKSPACE || c == erasechar() || c == '\b' || c == 0177)
	{
	    if (pos > 0)
	    {
		int prev = (int)jrogue_text_prev(buf, (size_t)pos);
		memmove(&buf[prev], &buf[pos], (size_t)(len - pos + 1));
		len -= pos - prev;
		pos = prev;
	    }
	    str_redraw_edit(win, oy, ox, buf, pos);
	    continue;
	}
	if (c == KEY_DC)
	{
	    if (pos < len)
	    {
		next = (int)jrogue_text_next(buf, (size_t)pos);
		memmove(&buf[pos], &buf[next], (size_t)(len - next + 1));
		len -= next - pos;
	    }
	    str_redraw_edit(win, oy, ox, buf, pos);
	    continue;
	}
	if (c == killchar())	/* process kill character */
	{
	    len = 0;
	    pos = 0;
	    buf[0] = '\0';
	    str_redraw_edit(win, oy, ox, buf, pos);
	    continue;
	}
	if (len == 0 && pos == 0)
	{
	    if (c == '-' && win != stdscr)
		break;
	    else if (c == '~')
	    {
		len = (int)strlen(home);
		if (len > get_str_limit)
		    len = get_str_limit;
		jrogue_strlcpy(buf, home, (size_t)len + 1);
		pos = len;
		str_redraw_edit(win, oy, ox, buf, pos);
		continue;
	    }
	}
#ifdef _WIN32
        /* The tagged scalar is valid input, not a curses special key. */
        if (c < 0 || (c > 255 && c < JROGUE_UNICODE_KEY_BASE))
#else
	if (c < 0 || c > 255)
#endif
	{
	    putchar(CTRL('G'));
	    continue;
	}
	clen = str_read_utf8_char(win, c, chbuf);
	if (clen <= 0)
	{
	    putchar(CTRL('G'));
	    continue;
	}
	if (len + clen > get_str_limit)
	    putchar(CTRL('G'));
	else
	{
	    memmove(&buf[pos + clen], &buf[pos], (size_t)(len - pos + 1));
	    memcpy(&buf[pos], chbuf, (size_t)clen);
	    len += clen;
	    pos += clen;
	    str_redraw_edit(win, oy, ox, buf, pos);
	}
    }
    if (len > 0 || get_str_allow_empty)
	jrogue_strlcpy(opt, buf, MAXSTR);
    jrogue_wset_normal_attr(win);
#ifdef _WIN32
    wmove(win, oy, ox);
    JROGUE_OPTION_WADDSTR(win, opt);
    waddch(win, '\n');
#else
    mvwprintw(win, oy, ox, "%s\n", opt);
#endif
    JROGUE_OPTION_REFRESH(win);
    if (win == stdscr)
	mpos += jrogue_text_width_n(buf, (size_t)len);
    if (c == '-')
	return MINUS;
    else if (c == ESCAPE)
	return QUIT;
    else
	return NORM;
}

/*
 * get_macro:
 *	Edit the macro on the option screen while preserving its 40-command
 *	limit and removal of the run key.  A temporary MAXSTR buffer keeps the
 *	ordinary string editor from writing past rogue_macro's 41-byte storage.
 */
static int
get_macro(void *vp, WINDOW *win)
{
    char buf[MAXSTR];
    int oy, ox;
    int result;

    getyx(win, oy, ox);
    jrogue_strlcpy(buf, (const char *)vp, sizeof buf);
    get_str_limit = ROGUE_MACRO_MAX;
    get_str_allow_empty = TRUE;
    result = get_str(buf, win);
    get_str_allow_empty = FALSE;
    get_str_limit = MAXINP;

    if (result == NORM)
    {
	jrogue_set_macro(buf, strlen(buf));
	jrogue_wset_normal_attr(win);
	wmove(win, oy, ox);
	JROGUE_OPTION_WADDSTR(win, rogue_macro);
	wclrtoeol(win);
	waddch2(win, '\n');
	JROGUE_OPTION_REFRESH(win);
    }
    return result;
}


#ifdef MASTER
/*
 * get_num:
 *	Get a numeric option
 */
int
get_num(void *vp, WINDOW *win)
{
    int *opt = (int *) vp;
    int i;
    static char buf[MAXSTR];

    if ((i = get_str(buf, win)) == NORM)
	*opt = atoi(buf);
    return i;
}
#endif

/*
 * parse_opts:
 *	Parse options from string, usually taken from the environment.
 *	The string is a series of comma seperated values, with booleans
 *	being stated as "name" (true) or "noname" (false), and strings
 *	being "name=....", with the string being defined up to a comma
 *	or the end of the entire option string.
 */

void
parse_opts(char *str)
{
    char *sp;
    const OPTION *op;
    int len;
    int hidden_opt;
    char *start;

    while (*str)
    {
	/*
	 * Get option name
	 */
	for (sp = str; isalpha((int)*sp); sp++)
	    continue;
	len = (int)(sp - str);
	hidden_opt = FALSE;
	if (len == 7 && EQSTR(str, "monster", 7) && *sp == '=')
	{
	    char *value = sp + 1;
	    int selected = 0;

	    while (*value == '=')
		value++;
	    for (sp = value; *sp && *sp != ','; sp++)
		continue;
	    if ((sp - value) == 2 && strncmp(value, "54", 2) == 0)
		selected = MONSTER_MODE_54;
	    else if ((sp - value) == 3 && strncmp(value, "148", 3) == 0)
		selected = MONSTER_MODE_148;
	    else if ((sp - value) == 2 && strncmp(value, "52", 2) == 0)
		selected = MONSTER_MODE_52;
	    if (selected != 0)
	    {
		monster_mode = selected;
		jrogue_apply_monster_mode();
	    }
	    hidden_opt = TRUE;
	}
	/*
	 * Handle ``macro'' specially so ROGUEOPTS uses the same 40-command
	 * limit and run-key removal as the interactive option screen.
	 */
	else if (len == 5 && EQSTR(str, "macro", 5) && *sp == '=')
	{
	    char *value;

	    for (value = sp + 1; *value == '='; value++)
		continue;
	    for (sp = value; *sp && *sp != ','; sp++)
		continue;
	    jrogue_set_macro(value, (size_t)(sp - value));
	    hidden_opt = TRUE;
	}
	/*
	 * Look it up and deal with it
	 */
	for (op = optlist; !hidden_opt && op <= &optlist[NUM_OPTS-1]; op++)
	    if (EQSTR(str, op->o_name, len)
	      && (op->o_putfunc != put_lang || len == (int)strlen(op->o_name)))
	    {
		if (op->o_putfunc == put_bool)	/* if option is a boolean */
		    *(int *)op->o_opt = TRUE;	/* NOSTRICT */
		else				/* string option */
		{
		    /*
		     * Skip to start of string value
		     */
		    for (str = sp + 1; *str == '='; str++)
			continue;
		    if (*str == '~')
		    {
			jrogue_strlcpy((char *) op->o_opt, home, MAXSTR);	  /* NOSTRICT */
			start = (char *) op->o_opt + strlen(home);/* NOSTRICT */
			while (*++str == '/')
			    continue;
		    }
		    else
			start = (char *) op->o_opt;	/* NOSTRICT */
		    /*
		     * Skip to end of string value
		     */
		    for (sp = str + 1; *sp && *sp != ','; sp++)
			continue;
		    if (op->o_putfunc == put_lang)
		    {
			char save_ch;

			save_ch = *sp;
			*sp = '\0';
			if (jrogue_set_language(str))
			    jrogue_apply_language();
			*sp = save_ch;
		    }
		    else
			strucpy2(start, str, (size_t)(sp - str));
		}
		break;
	    }
	    /*
	     * check for "noname" for booleans
	     */
	    else if (op->o_putfunc == put_bool
	      && EQSTR(str, "no", 2) && EQSTR(str + 2, op->o_name, len - 2))
	    {
		*(int *)op->o_opt = FALSE;	/* NOSTRICT */
		break;
	    }

	/*
	 * skip to start of next option name
	 */
	while (*sp && !isalpha((int)*sp))
	    sp++;
	str = sp;
    }
}

/*
 * jrogue_set_macro:
 *	Set a macro of at most 40 commands.  The run key is omitted to keep a
 *	macro from invoking itself recursively.
 */
void
jrogue_set_macro(const char *src, size_t len)
{
    char *dst = rogue_macro;
    size_t left = ROGUE_MACRO_MAX;

    while (len-- > 0 && *src != '\0' && left > 0)
    {
	if ((unsigned char)*src != (unsigned char)MACRO_RUN_KEY)
	{
	    *dst++ = *src;
	    left--;
	}
	src++;
    }
    *dst = '\0';
    rogue_macro_typeahead = "";
}

/*
 * strucpy:
 *	Copy string using unctrl for things
 */

void
strucpy(char *s1, const char *s2, size_t len)
{
    size_t i = 0, out = 0;

    /* Used for the default player name.  UTF-8 is not a sequence of
     * independently printable bytes: the old isprint((int)*s2) discarded
     * high-bit bytes (and invoked undefined behavior for signed char).
     * Copy whole, valid Unicode scalars and omit ASCII control bytes. */
    if (len > MAXINP)
        len = MAXINP;
    len = jrogue_text_prefix(s2, len);
    while (i < len && s2[i] != '\0')
    {
        unsigned char c = (unsigned char)s2[i];
        size_t need, j;
        unsigned int cp;
        int valid = TRUE;

        if (c < 0x80)
        {
            if (c >= 0x20 && c != 0x7f)
                s1[out++] = (char)c;
            ++i;
            continue;
        }
        need = (size_t)str_utf8_len(c);
        if (need == 1 || i + need > len)
        {
            ++i; /* Skip a stray or truncated UTF-8 byte. */
            continue;
        }
        cp = (unsigned int)(c & (0x7fU >> need));
        for (j = 1; j < need; ++j)
        {
            unsigned char d = (unsigned char)s2[i + j];
            if (d == 0 || (d & 0xc0) != 0x80)
            {
                valid = FALSE;
                break;
            }
            cp = (cp << 6) | (d & 0x3f);
        }
        if (valid && ((need == 2 && cp < 0x80) ||
                      (need == 3 && cp < 0x800) ||
                      (need == 4 && cp < 0x10000) ||
                      (cp >= 0xd800 && cp <= 0xdfff) ||
                      cp > 0x10ffff))
            valid = FALSE;
        if (valid)
        {
            memcpy(s1 + out, s2 + i, need);
            out += need;
            i += need;
        }
        else
            ++i;
    }
    s1[out] = '\0';
}

void
strucpy2(char *s1, const char *s2, size_t len)
{
    if (len > MAXINP)
	len = MAXINP;
    while (len--)
    {
	*s1++ = *s2;
	s2++;
    }
    *s1 = '\0';
}
