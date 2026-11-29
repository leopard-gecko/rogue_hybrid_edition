/*
 * Read and execute the user commands
 *
 * @(#)command.c	4.73 (Berkeley) 08/06/83
 *
 * Rogue: Exploring the Dungeons of Doom
 * Copyright (C) 1980-1983, 1985, 1999 Michael Toy, Ken Arnold and Glenn Wichman
 * All rights reserved.
 *
 * See the file LICENSE.TXT for full copyright and licensing information.
 */

#include <stdlib.h>
#include <string.h>
#include <curses.h>
#include <ctype.h>
#include <unistd.h>
#include "rogue.h"

/* Repeat-command state belongs to the command layer.  Other modules use the
 * narrow direction/item accessors below instead of sharing these globals. */
static int last_comm = '\0';
static int previous_comm = '\0';
static int last_dir = '\0';
static int previous_dir = '\0';
static THING *last_pick = NULL;
static THING *previous_pick = NULL;

int
jrogue_last_direction(void)
{
    return last_dir;
}

void
jrogue_set_last_direction(int ch)
{
    last_dir = ch;
}

THING *
jrogue_last_pick(void)
{
    return last_pick;
}

void
jrogue_set_last_pick(THING *obj)
{
    last_pick = obj;
}

void
reset_last(void)
{
    last_comm = previous_comm;
    last_dir = previous_dir;
    last_pick = previous_pick;
}

/* Command-only localized data.  Keep these tables read-only and private to
 * this module; runtime language selection happens when a string is used, so
 * switching languages does not require rewriting global pointers. */
struct command_localized_text {
    const char *ja;
    const char *en;
};

static const struct command_localized_text command_trap_names[NTRAPS] = {
    { "落とし戸のわな", "a trapdoor" },
    { "矢のわな", "an arrow trap" },
    { "眠りガスのわな", "a sleeping gas trap" },
    { "とらばさみのわな", "a beartrap" },
    { "テレポートのわな", "a teleport trap" },
    { "毒投げ矢のわな", "a poison dart trap" },
    { "さびつきのわな", "a rust trap" },
    { "不思議なわな", "a mysterious trap" },
};

static const char *
command_trap_name(int index)
{
    if (index < 0 || index >= NTRAPS)
        return JSTR("不思議なわな", "a mysterious trap");
    return JSTR(command_trap_names[index].ja, command_trap_names[index].en);
}

struct command_help_entry {
    int h_ch;
    const char *ja;
    const char *en;
    int h_print;
};

static const struct command_help_entry command_help[] = {
    { '?', "	ヘルプを表示する", "	prints help", TRUE },
    { '/', "	画面の文字が表すものを表示", "	identify object", TRUE },
    { 'h', "	左に進む", "	left", TRUE },
    { 'j', "	下に進む", "	down", TRUE },
    { 'k', "	上に進む", "	up", TRUE },
    { 'l', "	右に進む", "	right", TRUE },
    { 'y', "	左上に進む", "	up & left", TRUE },
    { 'u', "	右上に進む", "	up & right", TRUE },
    { 'b', "	左下に進む", "	down & left", TRUE },
    { 'n', "	右下に進む", "	down & right", TRUE },
    { 'H', "	左に走る", "	run left", FALSE },
    { 'J', "	下に走る", "	run down", FALSE },
    { 'K', "	上に走る", "	run up", FALSE },
    { 'L', "	右に走る", "	run right", FALSE },
    { 'Y', "	左上に走る", "	run up & left", FALSE },
    { 'U', "	右上に走る", "	run up & right", FALSE },
    { 'B', "	左下に走る", "	run down & left", FALSE },
    { 'N', "	右下に走る", "	run down & right", FALSE },
    { CTRL('H'), "	何かを見つけるまで左に進む", "	run left until adjacent", FALSE },
    { CTRL('J'), "	何かを見つけるまで下に進む", "	run down until adjacent", FALSE },
    { CTRL('K'), "	何かを見つけるまで上に進む", "	run up until adjacent", FALSE },
    { CTRL('L'), "	何かを見つけるまで右に進む", "	run right until adjacent", FALSE },
    { CTRL('Y'), "	何かを見つけるまで左上に進む", "	run up & left until adjacent", FALSE },
    { CTRL('U'), "	何かを見つけるまで右上に進む", "	run up & right until adjacent", FALSE },
    { CTRL('B'), "	何かを見つけるまで左下に進む", "	run down & left until adjacent", FALSE },
    { CTRL('N'), "	何かを見つけるまで右下に進む", "	run down & right until adjacent", FALSE },
    { '\0', "<SHIFT><方角>: 走る", "	<SHIFT><dir>: run that way", TRUE },
    { '\0', "<CTRL><方角>: 何かを見つけるまで走る", "	<CTRL><dir>: run till adjacent", TRUE },
    { 'f', "<方角>	やられそうになるまで戦う", "<dir>	fight till death or near death", TRUE },
    { 't', "<方角>	物を投げる", "<dir>	throw something", TRUE },
    { 'm', "<方角>	落ちているものの上に乗る", "<dir>	move onto without picking up", TRUE },
    { 'z', "<方角>	つえを振りかざす", "<dir>	zap a wand in a direction", TRUE },
    { '^', "<方角>	わなの種類を調べる", "<dir>	identify trap type", TRUE },
    { 's', "	わなと隠しとびらを探す", "	search for trap/secret door", TRUE },
    { '>', "	階段を降りる", "	go down a staircase", TRUE },
    { '<', "	階段を登る", "	go up a staircase", TRUE },
    { '.', "	その場で休む", "	rest for a turn", TRUE },
    { ',', "	足元のものを拾う", "	pick something up", TRUE },
    { 'i', "	持ちものを見る", "	inventory", TRUE },
    { 'I', "	１つの持ちものを見る", "	inventory single item", TRUE },
    { 'q', "	水薬を飲む", "	quaff potion", TRUE },
    { 'r', "	巻き物を読む", "	read scroll", TRUE },
    { 'e', "	食べ物を食べる", "	eat food", TRUE },
    { 'w', "	武器を手に持つ", "	wield a weapon", TRUE },
    { 'W', "	よろいを着る", "	wear armor", TRUE },
    { 'T', "	よろいを脱ぐ", "	take armor off", TRUE },
    { 'P', "	指輪をはめる", "	put on ring", TRUE },
    { 'R', "	指輪をはずす", "	remove ring", TRUE },
    { 'd', "	持ちものを落とす", "	drop object", TRUE },
    { 'c', "	持ちものに呼び名をつける", "	call object", TRUE },
    { 'a', "	直前のコマンドを繰り返す", "	repeat last command", TRUE },
    { MACRO_DEFINE_KEY, "\tマクロを定義・変更する", "\tdefine or change the macro", TRUE },
    { MACRO_RUN_KEY, "\tマクロを実行する", "\trun the macro", TRUE },
    { ')', "	現在の武器を見る", "	print current weapon", TRUE },
    { ']', "	現在のよろいを見る", "	print current armor", TRUE },
    { '=', "	現在の指輪を見る", "	print current rings", TRUE },
    { '@', "	現在のステータスを表示", "	print current stats", TRUE },
    { 'D', "	今まで何を発見したかを表示", "	recall what's been discovered", TRUE },
    { 'o', "	オプションの表示・設定", "	examine/set options", TRUE },
    { CTRL('R'), "	画面を描き直す", "	redraw screen", TRUE },
    { CTRL('P'), "	直近5件のメッセージを順に表示", "	cycle through last five messages", TRUE },
    { ESCAPE, "	コマンドを中止する", "	cancel command", TRUE },
    { 'S', "	ゲームをセーブして終了する", "	save game", TRUE },
    { 'Q', "	ゲームを終了する", "	quit", TRUE },
    { '!', "	シェルに抜ける", "	shell escape", TRUE },
    { 'F', "<方角>	どちらかが倒れるまで戦う", "<dir>	fight till either of you dies", TRUE },
    { 'v', "	バージョン情報を表示する", "	print version number", TRUE },
    { 0, NULL, NULL, FALSE }
};

static const char *
command_help_desc(const struct command_help_entry *entry)
{
    return JSTR(entry->ja, entry->en);
}


static int
precom(int ch)
{
    switch (ch)
    {
	case 'b': case 'h': case 'j': case 'k':
	case 'l': case 'n': case 'u': case 'y':
	    ch += (CTRL('A') - 'a');
/*	    ch = toupper(ch);	*/
    }
    return(ch);
}

/*
 * define_macro:
 *	Define the DOS 1.48-style macro.  Unlike DOS 1.48's F key, M does not
 *	collide with a Rogue 5.4 command.
 */
static void
define_macro(void)
{
    msg(JSTR("現在のマクロは「%s」です。新しいマクロを入力してください：",
	"macro was \"%s\"; enter new macro: "), rogue_macro);
    prbuf[0] = '\0';
    jrogue_show_cursor(TRUE);
    if (get_str(prbuf, stdscr) == NORM)
	jrogue_set_macro(prbuf, strlen(prbuf));
    msg("");
    rogue_macro_typeahead = "";
    jrogue_restore_cursor();
}

/*
 * command:
 *	Process the user commands
 */
void
command(void)
{
    int ch;
    int ntimes = 1;			/* Number of player moves */
    int *fp;
    THING *mp;
    static int countch, direction, newcount = FALSE;
    static int prerun = 0;

    if (on(player, ISHASTE))
	ntimes++;
    /*
     * Let the daemons start up
     */
    do_daemons(BEFORE);
    do_fuses(BEFORE);
    while (ntimes--)
    {
	if (color_mode != color_mode2)
	    refresh2();
	again = FALSE;
	if (has_hit)
	{
	    endmsg();
	    has_hit = FALSE;
	}
	/*
	 * these are illegal things for the player to be, so if any are
	 * set, someone's been poking in memeory
	 */
	if (on(player, ISSLOW|ISGREED|ISINVIS|ISREGEN|ISTARGET))
	    exit(1);

	look(TRUE);
	if (!running)
	    door_stop = FALSE;
	if (running && !jump)
	    msleep(24);
	status();
	lastscore = purse;
	move(hero.y, hero.x);
	if (!((running || count) && jump))
	{
	    jrogue_restore_cursor();
	    jrogue_refresh_window(stdscr);			/* Draw screen */
	}
	take = 0;
	after = TRUE;
	/*
	 * Read command or continue run
	 */
#ifdef MASTER
	if (wizard)
	    noscore = TRUE;
#endif
	if (!no_command)
	{
	    if (running || to_death)
		ch = runch;
	    else if (count)
		ch = countch;
	    else
	    {
		ch = readchar();
		if (!count && prerun) ch = precom(ch);
		move_on = FALSE;
		if (mpos != 0)		/* Erase message if its there */
		{
		    if (ch != '.')
			msg("");
		}
	    }
	}
	else
	    ch = '.';
	if (ch != CTRL('P'))
	    jrogue_reset_message_recall();
	if (no_command)
	{
	    if (--no_command == 0)
	    {
		player.t_flags |= ISRUN;
		msg(JSTR("また動けるようになった。", "you can move again"));
	    }
	}
	else
	{
	    /*
	     * check for prefixes
	     */
	    if (ch == '-')
	    {
		prerun = 1 - prerun;
		ch = readchar();
		if (!count && prerun) ch = precom(ch);
	    }
	    newcount = FALSE;
	    if (isdigit(ch))
	    {
		count = 0;
		newcount = TRUE;
		while (isdigit(ch))
		{
		    count = count * 10 + (ch - '0');
		    if (count > 255)
			count = 255;
		    ch = readchar();
		    if (!count && prerun) ch = precom(ch);
		}
		countch = ch;
		/*
		 * turn off count for commands which don't make sense
		 * to repeat
		 */
		switch (ch)
		{
		    case CTRL('B'): case CTRL('H'): case CTRL('J'):
		    case CTRL('K'): case CTRL('L'): case CTRL('N'):
		    case CTRL('U'): case CTRL('Y'):
		    case '.': case 'a': case 'b': case 'h': case 'j':
		    case 'k': case 'l': case 'm': case 'n': case 'q':
		    case 'r': case 's': case 't': case 'u': case 'y':
		    case 'z': case 'B': case 'C': case 'H': case 'I':
		    case 'J': case 'K': case 'L': case 'N': case 'U':
		    case 'Y':
#ifdef MASTER
		    case CTRL('D'): case CTRL('A'):
#endif
			break;
		    default:
			count = 0;
		}
	    }
	    /*
	     * execute a command
	     */
	    if (count && !running)
		count--;
	    if (ch != 'a' && ch != ESCAPE && ch != INVALID_INPUT && !(running || count || to_death))
	    {
		previous_comm = last_comm;
		previous_dir = last_dir;
		previous_pick = last_pick;
		last_comm = ch;
		last_dir = '\0';
		last_pick = NULL;
	    }
over:
	    switch (ch)
	    {
		case ',': {
		    THING *obj = NULL;
		    int found = 0;
		    for (obj = lvl_obj; obj != NULL; obj = next(obj))
    			{
			    if (obj->o_pos.y == hero.y && obj->o_pos.x == hero.x)
			    {
				found=1;
				break;
			    }
    			}

		    if (found) {
			if (levit_check())
			    ;
			else
			    pick_up(obj->o_type);
		    }
		    else {
		    addmsg(JSTR("ここには", "there is "));
			if (!terse)
			    addmsg(JSTR("拾えるものは", "nothing here"));
			addmsg(JSTR("何もない。", " to pick up"));
                        endmsg();
		    }
		}
		when '!': shell();
		when 'h': do_move(0, -1);
		when 'j': do_move(1, 0);
		when 'k': do_move(-1, 0);
		when 'l': do_move(0, 1);
		when 'y': do_move(-1, -1);
		when 'u': do_move(-1, 1);
		when 'b': do_move(1, -1);
		when 'n': do_move(1, 1);
		when 'H': do_run('h');
		when 'J': do_run('j');
		when 'K': do_run('k');
		when 'L': do_run('l');
		when 'Y': do_run('y');
		when 'U': do_run('u');
		when 'B': do_run('b');
		when 'N': do_run('n');
		when CTRL('H'): case CTRL('J'): case CTRL('K'): case CTRL('L'):
		case CTRL('Y'): case CTRL('U'): case CTRL('B'): case CTRL('N'):
		{
		    if (!on(player, ISBLIND))
		    {
			door_stop = TRUE;
			firstmove = TRUE;
		    }
		    if (count && !newcount)
			ch = direction;
		    else
		    {
			ch += ('A' - CTRL('A'));
			direction = ch;
		    }
		    goto over;
		}
		when 'F':
		    kamikaze = TRUE;
		    /* FALLTHROUGH */
		case 'f':
		    if (!get_dir())
		    {
			after = FALSE;
			break;
		    }
		    delta.y += hero.y;
		    delta.x += hero.x;
		    if ( ((mp = moat(delta.y, delta.x)) == NULL)
			|| ((!see_monst(mp)) && !on(player, SEEMONST)))
		    {
			if (!terse)
			    addmsg(JSTR("その方向には", "I see "));
			msg(JSTR("怪物がいない。", "no monster there"));
			after = FALSE;
		    }
		    else if (diag_ok(&hero, &delta))
		    {
			to_death = TRUE;
			max_hit = 0;
			mp->t_flags |= ISTARGET;
			runch = ch = dir_ch;
			goto over;
		    }
		when 't':
		    if (!get_dir())
			after = FALSE;
		    else
			missile(delta.y, delta.x);
		when 'a':
		    if (last_comm == '\0')
		    {
			msg(JSTR("まだコマンドを入力していない。", "you haven't typed a command yet"));
			after = FALSE;
		    }
		    else
		    {
			ch = last_comm;
			again = TRUE;
			goto over;
		    }
		when 'q': quaff();
		when 'Q':
		    after = FALSE;
		    q_comm = TRUE;
		    quit(0);
		    q_comm = FALSE;
		when 'i': after = FALSE; inventory(pack, 0);
		when 'I': after = FALSE; picky_inven();
		when 'd': drop();
		when 'r': read_scroll();
		when 'e': eat();
		when 'w': wield();
		when 'W': wear();
		when 'T': take_off();
		when 'P': ring_on();
		when 'R': ring_off();
		when 'o':
		    option();
		    after = FALSE;
		when 'c':
		    call();
		    after = FALSE;
		when '>': after = FALSE; d_level();
		when '<': after = FALSE; u_level();
		when '?': after = FALSE; help();
		when '/': after = FALSE; identify();
		when 's': search();
		when 'z':
		    if (get_dir())
			do_zap();
		    else
			after = FALSE;
		when 'D': after = FALSE; discovered();
		when CTRL('P'): after = FALSE; jrogue_recall_message();
		when CTRL('R'):
		    after = FALSE;
		    clearok(curscr,TRUE);
		    jrogue_refresh_window(curscr);
		when 'v':
		    after = FALSE;
		    msg("%s Monster ruleset: %s", version,
		        monster_mode == MONSTER_MODE_148 ? "DOS Rogue 1.48" :
		        monster_mode == MONSTER_MODE_52 ? "Rogue 5.2" :
		        "Rogue 5.4");
		when 'S': 
		    after = FALSE;
		    save_game();
		when '.': ;			/* Rest command */
		when ' ': after = FALSE;	/* "Legal" illegal command */
		when '^':
		    after = FALSE;
		    if (get_dir()) {
			delta.y += hero.y;
			delta.x += hero.x;
			fp = &flat(delta.y, delta.x);
                        if (!terse)
                            addmsg(JSTR("その方向には", "You have found "));
			if (chat(delta.y, delta.x) != TRAP)
			    msg(JSTR("わながない。", "no trap there"));
			else if (on(player, ISHALU))
			    msg("%s", command_trap_name(rnd(NTRAPS)));
			else {
			    msg("%s", command_trap_name(*fp & F_TMASK));
			    *fp |= F_SEEN;
			}
		    }
#ifdef MASTER
		when '+':
		    after = FALSE;
		    if (wizard)
		    {
			wizard = FALSE;
			turn_see(TRUE);
			msg(JSTR("もはや、魔法使いではない。", "not wizard any more"));
		    }
		    else
		    {
			wizard = passwd();
			if (wizard) 
			{
			    noscore = TRUE;
			    turn_see(FALSE);
			    msg(JSTR("あなたは洞窟（#%d）の中で、突然ケン・アーノルドのように賢くなった。", "you are suddenly as smart as Ken Arnold in dungeon #%d"), dnum);
			}
			else
			    msg(JSTR("残念でした。", "sorry"));
		    }
#endif
		when ESCAPE:	/* Escape */
		    door_stop = FALSE;
		    count = 0;
		    after = FALSE;
		    again = FALSE;
		when 'm':
		    move_on = TRUE;
		    if (!get_dir())
			after = FALSE;
		    else
		    {
			ch = dir_ch;
			countch = dir_ch;
			goto over;
		    }
		when ')': current(cur_weapon, JSTR("使っている", "wielding"), NULL);
		when ']': current(cur_armor, JSTR("着ている", "wearing"), NULL);
		when '=':
		    current(cur_ring[LEFT], JSTR("はめている", "wearing"),
					    terse ? JSTR("（左手）", "(L)") : JSTR("（左の手）", "on left hand"));
		    current(cur_ring[RIGHT], JSTR("はめている", "wearing"),
					    terse ? JSTR("（右手）", "(R)") : JSTR("（右の手）", "on right hand"));
		when '@':
		    stat_msg = TRUE;
		    status();
		    stat_msg = FALSE;
		    after = FALSE;
		when MACRO_DEFINE_KEY:
		    after = FALSE;
		    define_macro();
		when MACRO_RUN_KEY:
		    after = FALSE;
		    rogue_macro_typeahead = rogue_macro;
		otherwise:
		    after = FALSE;
#ifdef MASTER
		    if (wizard)
		    {
			switch (ch)
			{
			case '|': msg("@ %d,%d", hero.y, hero.x);
			when 'C': create_obj();
			when '$': msg(JSTR("荷物の数：%d", "inpack = %d"), inpack);
			when CTRL('G'): inventory(lvl_obj, 0);
			when CTRL('W'): whatis(FALSE, 0);
			when CTRL('D'): level++; new_level();
			when CTRL('A'): level--; new_level();
			when CTRL('F'): show_map();
			when CTRL('T'): teleport();
			when CTRL('E'): msg(JSTR("食べものの残り：%d", "food left: %d"), food_left);
			when CTRL('Q'): add_pass();
			when CTRL('X'): turn_see(on(player, SEEMONST));
			when '~':
			{
			    THING *item;

			    if ((item = get_item(JSTR("チャージするつえ/魔法の棒", "charge"), STICK)) != NULL)
				item->o_charges = 10000;
			}
			when CTRL('I'):
			{
			    int i;
			    THING *obj;

			    for (i = 0; i < 9; i++)
				raise_level();
			    /*
			     * Give him a sword (+1,+1)
			     */
			    obj = new_item();
			    init_weapon(obj, TWOSWORD);
			    obj->o_hplus = 1;
			    obj->o_dplus = 1;
			    add_pack(obj, TRUE);
			    cur_weapon = obj;
			    /*
			     * And his suit of armor
			     */
			    obj = new_item();
			    obj->o_type = ARMOR;
			    obj->o_which = PLATE_MAIL;
			    obj->o_arm = -5;
			    obj->o_flags |= ISKNOW;
			    obj->o_count = 1;
			    obj->o_group = 0;
			    cur_armor = obj;
			    add_pack(obj, TRUE);
			}
			when '*' :
			    pr_list();
			otherwise:
			    illcom(ch);
			}
			jrogue_restore_cursor();
		    }
		    else
#endif
			illcom(ch);
	    }
	    /*
	     * turn off flags if no longer needed
	     */
	    if (!running)
		door_stop = FALSE;
	}
	/*
	 * If he ran into something to take, let him pick it up.
	 */
	if (take != 0)
	    pick_up(take);
	if (!running)
	    door_stop = FALSE;
	if (!after)
	    ntimes++;
    }
    do_daemons(AFTER);
    do_fuses(AFTER);
    if (ISRING(LEFT, R_SEARCH))
	search();
    else if (ISRING(LEFT, R_TELEPORT) && rnd(50) == 0)
	teleport();
    if (ISRING(RIGHT, R_SEARCH))
	search();
    else if (ISRING(RIGHT, R_TELEPORT) && rnd(50) == 0)
	teleport();
}

/*
 * illcom:
 *	What to do with an illegal command
 */
void
illcom(int ch)
{
    save_msg = FALSE;
    count = 0;
    if (ch == INVALID_INPUT)
	msg(JSTR("入力エラーです。", "input error"));
    else
	msg(JSTR("'%s' コマンドが違います。", "illegal command '%s'"), unctrl(ch));
    save_msg = TRUE;
}

/*
 * search:
 *	player gropes about him to find hidden things.
 */
void
search(void)
{
    int y, x;
    int *fp;
    int ey, ex;
    int probinc;
    int found;

    ey = hero.y + 1;
    ex = hero.x + 1;
    probinc = (on(player, ISHALU) ? 3 : 0);
    probinc += (on(player, ISBLIND) ? 2 : 0);
    found = FALSE;
    for (y = hero.y - 1; y <= ey; y++) 
	for (x = hero.x - 1; x <= ex; x++)
	{
	    if (y == hero.y && x == hero.x)
		continue;
	    fp = &flat(y, x);
	    if (!(*fp & F_REAL))
		switch (chat(y, x))
		{
		    case '|':
		    case '-':
			if (rnd(5 + probinc) != 0)
			    break;
			chat(y, x) = DOOR;
                        msg(JSTR("隠しとびらを見つけた。", "a secret door"));
foundone:
			found = TRUE;
			*fp |= F_REAL;
			count = FALSE;
			running = FALSE;
			break;
		    case FLOOR:
			if (rnd(2 + probinc) != 0)
			    break;
			chat(y, x) = TRAP;
			if (on(player, ISHALU))
			    addmsg("%s", command_trap_name(rnd(NTRAPS)));
			else {
			    addmsg("%s", command_trap_name(*fp & F_TMASK));
			    *fp |= F_SEEN;
			}
			if (!terse)
			    addmsg(JSTR("を見つけた。", "you found "));
			endmsg();
			goto foundone;
			break;
		    case ' ':
			if (rnd(3 + probinc) != 0)
			    break;
			chat(y, x) = PASSAGE;
			goto foundone;
		}
	}
    if (found)
	look(FALSE);
}

/*
 * help:
 *	Give single character help, or the whole mess if he wants it
 */
void
help(void)
{
    const struct command_help_entry *strp;
    int helpch;
    int numprint;
    msg(JSTR("どのコマンドのヘルプを表示しますか？ ('*'で全て表示): ", "character you want help for (* for all): "));
    helpch = readchar();
    mpos = 0;
    /*
     * If its not a *, print the right help string
     * or an error if he typed a funny character.
     */
    if (helpch != '*')
    {
	move(0, 0);
	for (strp = command_help; strp->ja != NULL; strp++)
	    if (strp->h_ch == helpch)
	    {
		lower_msg = TRUE;
		msg("%s%s", unctrl(strp->h_ch), command_help_desc(strp));
		lower_msg = FALSE;
		return;
	    }
	msg(JSTR("'%s' コマンドが違います。", "unknown character '%s'"), unctrl(helpch));
	return;
    }
    /*
     * Here we print help for everything.
     * Then wait before we return to command mode
     */
    numprint = 0;
    for (strp = command_help; strp->ja != NULL; strp++)
	if (strp->h_print)
	    numprint++;

    /*
     * The command list has grown beyond one 80x24 screen.  Keep the
     * traditional two-column layout, but page it instead of silently
     * dropping entries after the first screen.  Reserve the last line
     * for the continuation/final prompt, as Rogue Clone III does.
     */
    {
	int page_start = 0;
	int page_capacity = (_LINES - 1) * 2;

	while (page_start < numprint)
	{
	    int page_count = numprint - page_start;
	    int left_count;
	    int item_index = 0;

	    if (page_count > page_capacity)
		page_count = page_capacity;
	    left_count = (page_count + 1) / 2;

	    wclear(hw);
	    jrogue_wset_normal_attr(hw);
		    for (strp = command_help; strp->ja != NULL; strp++)
		if (strp->h_print)
		{
		    int local_index;
		    int row, col;

		    if (item_index++ < page_start)
			continue;
		    local_index = item_index - 1 - page_start;
		    if (local_index >= page_count)
			break;

		    if (local_index < left_count)
		    {
			row = local_index;
			col = 0;
		    }
		    else
		    {
			row = local_index - left_count;
			col = _COLS / 2;
		    }

		    wmove(hw, row, col);
		    if (strp->h_ch)
			waddstr(hw, unctrl(strp->h_ch));
		    waddstr(hw, command_help_desc(strp));
		}

	    wmove(hw, _LINES - 1, 0);
	    if (page_start + page_count < numprint)
		waddstr(hw, JSTR("--続く--", "--More--"));
	    else
		waddstr(hw, JSTR("--スペースを押してください--",
		    "--Press space to continue--"));
	    jrogue_refresh_window(hw);
	    jrogue_show_cursor(TRUE);
	    wait_for(hw, ' ');
	    jrogue_restore_cursor();

	    page_start += page_count;
	}
    }
    clearok(stdscr, TRUE);
/*
    jrogue_refresh_window(stdscr);
*/
    msg("");
    touchwin(stdscr);
    jrogue_refresh_window(stdscr);
}

static void
identify_symbol_list(const struct h_list *list)
{
    const struct h_list *hp;
    int row;

    wclear(hw);
    jrogue_wset_normal_attr(hw);
    row = 0;
    for (hp = list; hp->h_desc != NULL; hp++)
    {
	wmove(hw, row++, 0);
	if (hp->h_ch != '\0')
	{
	    waddch2(hw, hp->h_ch);
	    waddstr(hw, "\t");
	}
	waddstr(hw, hp->h_desc);
    }
    wmove(hw, row, 0);
    waddstr(hw, JSTR("A-Z\t26種類の怪物", "A-Z\t26 different monsters"));
    wmove(hw, _LINES - 1, 0);
    waddstr(hw, JSTR("--スペースを押してください--", "--Press space to continue--"));
    jrogue_refresh_window(hw);
    jrogue_show_cursor(TRUE);
    wait_for(hw, ' ');
    jrogue_restore_cursor();
    clearok(stdscr, TRUE);
    touchwin(stdscr);
    jrogue_refresh_window(stdscr);
}

/*
 * identify:
 *	List the symbols used on the screen.
 */
void
identify(void)
{
    const struct h_list ident_list[] = {
	{PLAYER,	JSTR("プレイヤー", "you"),				FALSE},
	{'|',		JSTR("部屋の壁", "wall of a room"),		FALSE},
	{'-',		JSTR("部屋の壁", "wall of a room"),		FALSE},
	{DOOR,		JSTR("部屋のドア", "door"),				FALSE},
	{FLOOR,		JSTR("部屋の床", "room floor"),			FALSE},
	{PASSAGE,	JSTR("部屋と部屋をむすぶ通路", "passage"),			FALSE},
	{' ',		JSTR("硬い岩", "solid rock"),			FALSE},
	{STAIRS,	JSTR("隣の階への階段", "a staircase"),			FALSE},
	{TRAP,		JSTR("隠されたわな", "trap"),				FALSE},
	{GOLD,		JSTR("金塊", "gold"),				FALSE},
	{FOOD,		JSTR("食糧", "food"),				FALSE},
	{WEAPON,	JSTR("武器", "weapon"),			FALSE},
	{ARMOR,		JSTR("よろい", "armor"),			FALSE},
	{POTION,	JSTR("水薬", "potion"),			FALSE},
	{SCROLL,	JSTR("巻き物", "scroll"),			FALSE},
	{RING,		JSTR("魔法の指輪", "ring"),				FALSE},
	{STICK,		JSTR("魔法の杖か棒", "wand or staff"),		FALSE},
	{AMULET,	JSTR("イェンダーの魔除け", "the Amulet of Yendor"),		FALSE},
	{'\0',		JSTR("$,+\t安全な魔法と危険な魔法", "$,+\tsafe and perilous magic"), TRUE},
	{'\0', NULL, FALSE}
    };

    /* DOS 1.48 lists every screen symbol at once in both character modes. */
    identify_symbol_list(ident_list);
}

/*
 * d_level:
 *	He wants to go down a level
 */
void
d_level(void)
{
    if (levit_check())
	return;
    if (chat(hero.y, hero.x) != STAIRS)
	msg(JSTR("降りる階段がない。", "I see no way down"));
    else
    {
	level++;
	seenstairs = FALSE;
	new_level();
    }
}

/*
 * u_level:
 *	He wants to go up a level
 */
void
u_level(void)
{
    if (levit_check())
	return;
    if (chat(hero.y, hero.x) == STAIRS)
	if (amulet)
	{
	    level--;
	    if (level == 0)
		total_winner();
	    new_level();
	    msg(JSTR("はらわたをねじ切られるような感じだ。", "you feel a wrenching sensation in your gut"));
	}
	else
	    msg(JSTR("階段は不思議な力でふさがれている。", "your way is magically blocked"));
    else
	msg(JSTR("登る階段がない。", "I see no way up"));
}

/*
 * levit_check:
 *	Check to see if she's levitating, and if she is, print an
 *	appropriate message.
 */
int
levit_check(void)
{
    if (!on(player, ISLEVIT))
	return FALSE;
    msg(JSTR("それはできない。宙に浮いている！", "You can't.  You're floating off the ground!"));
    return TRUE;
}

/*
 * call:
 *	Allow a user to call a potion, scroll, or ring something
 */
void
call(void)
{
    THING *obj;
    struct obj_info *op = NULL;
    char **guess;
    const char *elsewise = NULL;
    int *know;

    obj = get_item(JSTR("呼び名をつける持ちもの", "call"), CALLABLE);
    /*
     * Make certain that it is somethings that we want to wear
     */
    if (obj == NULL)
	return;
    switch (obj->o_type)
    {
	case RING:
	    op = &ring_info[obj->o_which];
	    elsewise = r_stones[obj->o_which];
	    goto norm;
	when POTION:
	    op = &pot_info[obj->o_which];
	    elsewise = p_colors[obj->o_which];
	    goto norm;
	when SCROLL:
	    op = &scr_info[obj->o_which];
	    elsewise = s_names[obj->o_which];
	    goto norm;
	when STICK:
	    op = &ws_info[obj->o_which];
	    elsewise = ws_made[obj->o_which];
norm:
	    know = &op->oi_know;
	    guess = &op->oi_guess;
	    if (*guess != NULL)
		elsewise = *guess;
	when FOOD:
	    msg(JSTR("それには呼び名をつけることができない。", "you can't call that anything"));
	    return;
	otherwise:
	    guess = &obj->o_label;
	    know = NULL;
	    elsewise = obj->o_label;
    }
    if (know != NULL && *know)
    {
	msg(JSTR("それはすでに鑑別されている。", "that has already been identified"));
	return;
    }
    if (elsewise != NULL && elsewise == *guess)
    {
	msg(JSTR("\"%s\"という呼び名が付いている", "called \"%s\""), elsewise);
    }
    if (terse)
	msg(JSTR("呼び名は？", "call it: "));
    else
	msg(JSTR("どんな呼び名をつける？", "what do you want to call it?"));
    jrogue_show_cursor(TRUE);
    if (elsewise == NULL)
	prbuf[0] = '\0';
    else
	jrogue_strlcpy(prbuf, elsewise, PRBUF_SIZE);
    jrogue_set_normal_attr();
	if (get_str(prbuf, stdscr) == NORM)
    {
	if (*guess != NULL)
	    free(*guess);
	*guess = malloc(strlen(prbuf) + 1);
	if (*guess != NULL)
		jrogue_strlcpy(*guess, prbuf, MAXSTR);
    }
    msg("");
    jrogue_restore_cursor();
}

/*
 * current:
 *	Print the current weapon/armor
 */
void
current(const THING *cur, const char *how, const char *where)
{
    after = FALSE;
    if (cur != NULL)
    {
	if (jrogue_lang_is_japanese)
	{
	    inv_describe = FALSE;
	    addmsg("%c) %s", cur->o_packch, inv_name(cur, TRUE));
	    if (!terse)
		addmsg("（%s）", how);
	    inv_describe = TRUE;
	}
	else
	{
	    if (!terse)
		addmsg("you are %s (", how);
	    inv_describe = FALSE;
	    addmsg("%c) %s", cur->o_packch, inv_name(cur, TRUE));
	    inv_describe = TRUE;
	}
	if (where)
	    addmsg(" %s", where);
	endmsg();
    }
    else
    {
	if (jrogue_lang_is_japanese)
	{
	    if (strcmp(how, "使っている") == 0)
		addmsg("武器を手にしていない。");
	    else if (strcmp(how, "着ている") == 0)
		addmsg("よろいを身につけていない。");
	    else if (where != NULL && strstr(where, "左") != NULL)
		addmsg("左手に指輪をはめていない。");
	    else if (where != NULL && strstr(where, "右") != NULL)
		addmsg("右手に指輪をはめていない。");
	    else
		addmsg("指輪をはめていない。");
	}
	else
	{
	    if (!terse)
		addmsg("you are ");
	    addmsg("%s nothing", how);
	    if (where)
		addmsg(" %s", where);
	}
	endmsg();
    }
}
