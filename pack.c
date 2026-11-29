/*
 * Routines to deal with the pack
 *
 * @(#)pack.c	4.40 (Berkeley) 02/05/99
 *
 * Rogue: Exploring the Dungeons of Doom
 * Copyright (C) 1980-1983, 1985, 1999 Michael Toy, Ken Arnold and Glenn Wichman
 * All rights reserved.
 *
 * See the file LICENSE.TXT for full copyright and licensing information.
 */

#include <string.h>
#include <stdio.h>
#include <curses.h>
#include <ctype.h>
#include "rogue.h"

/*
 * update_mdest:
 *      Called after picking up an object, before discarding it.
 *      If this was the object of something's desire, that monster will
 *      get mad and run at the hero
 */
static void
update_mdest(THING *obj)
{
    register THING *mp;

    for (mp = mlist; mp != NULL; mp = next(mp))
        if (mp->t_dest == &obj->o_pos)
     mp->t_dest = &hero;
}

/*
 * add_pack:
 *	Pick up an object and add it to the pack.  If the argument is
 *	non-null use it as the linked_list pointer instead of gettting
 *	it off the ground.
 */

void
add_pack(THING *obj, int silent)
{
    THING *op, *lp;
    int from_floor;
    int discarded = 0;

    from_floor = FALSE;
    if (obj == NULL)
    {
	if ((obj = find_obj(hero.y, hero.x)) == NULL)
	    return;
	from_floor = TRUE;
    }

    /*
     * Check for and deal with scare monster scrolls
     */
    if (obj->o_type == SCROLL && obj->o_which == S_SCARE)
	if (obj->o_flags & ISFOUND)
	{
	    detach(lvl_obj, obj);
	    mvaddch2(hero.y, hero.x, floor_ch());
	    chat(hero.y, hero.x) = (proom->r_flags & ISGONE) ? PASSAGE : FLOOR;
            update_mdest(obj);
            discarded = 1;
	    discard(obj);
	    msg(JSTR("拾いあげたとたん、巻き物はちりになってしまった。", "the scroll turns to dust as you pick it up"));
	    return;
	}

    if (pack == NULL)
    {
	/*
	 * The first carried object must be removed from the level list just
	 * like every later pickup.  Assigning a floor object directly to pack
	 * would otherwise leave its level-list links intact, making the rest of
	 * lvl_obj appear as carried items and eventually corrupting both lists.
	 */
	if (!pack_room(from_floor, obj))
	    return;
	pack = obj;
	obj->o_packch = pack_char();
    }
    else
    {
	lp = NULL;
	for (op = pack; op != NULL; op = next(op))
	{
	    if (op->o_type != obj->o_type)
		lp = op;
	    else
	    {
		while (op->o_type == obj->o_type && op->o_which != obj->o_which)
		{
		    lp = op;
		    if (next(op) == NULL)
			break;
		    else
			op = next(op);
		}
		if (op->o_type == obj->o_type && op->o_which == obj->o_which)
		{
		    if (ISMULT(op->o_type))
		    {
			if (!pack_room(from_floor, obj))
			    return;
			op->o_count++;
dump_it:
			update_mdest(obj);
			discard(obj);
			obj = op;
                        discarded = 1;
			lp = NULL;
			goto out;
		    }
		    else if (obj->o_group)
		    {
			lp = op;
			while (op->o_type == obj->o_type
			    && op->o_which == obj->o_which
			    && op->o_group != obj->o_group)
			{
			    lp = op;
			    if (next(op) == NULL)
				break;
			    else
				op = next(op);
			}
			if (op->o_type == obj->o_type
			    && op->o_which == obj->o_which
			    && op->o_group == obj->o_group)
			{
				op->o_count += obj->o_count;
				inpack--;
				if (!pack_room(from_floor, obj))
				    return;
				goto dump_it;
			}
		    }
		    else
			lp = op;
		}
out:
		break;
	    }
	}

	if (lp != NULL)
	{
	    if (!pack_room(from_floor, obj))
		return;
	    else
	    {
		obj->o_packch = pack_char();
		next(obj) = next(lp);
		prev(obj) = lp;
		if (next(lp) != NULL)
		    prev(next(lp)) = obj;
		next(lp) = obj;
	    }
	}
    }

    obj->o_flags |= ISFOUND;

    /*
     * If this was the object of something's desire, that monster will
     * get mad and run at the hero.
     */
    if (!discarded)
        update_mdest(obj);

    if (obj->o_type == AMULET)
	amulet = TRUE;
    /*
     * Notify the user
     */
    if (!silent)
    {
if (jrogue_lang_is_japanese)
	{
	    if (!terse)
		addmsg("あなたは");
	    msg("%s (%c)を手に入れた。", inv_name(obj, !terse), obj->o_packch);
	}
	else
	{
	    if (!terse)
		addmsg("you now have ");
	    msg("%s (%c)", inv_name(obj, !terse), obj->o_packch);
	}
    }
}

/*
 * pack_room:
 *	See if there's room in the pack.  If not, print out an
 *	appropriate message
 */
int
pack_room(int from_floor, THING *obj)
{
    if (++inpack > MAXPACK)
    {
if (jrogue_lang_is_japanese)
	{
	    if (!terse)
		addmsg("もう");
	    addmsg("これ以上、物は持てない。");
	}
	else
	{
	    if (!terse)
		addmsg("there is ");
	    addmsg("no room in your pack");
	}
	endmsg();
	if (from_floor)
	    move_msg(obj);
	inpack = MAXPACK;
	return FALSE;
    }

    if (from_floor)
    {
	detach(lvl_obj, obj);
	mvaddch2(hero.y, hero.x, floor_ch());
	chat(hero.y, hero.x) = (proom->r_flags & ISGONE) ? PASSAGE : FLOOR;
    }

    return TRUE;
}

/*
 * leave_pack:
 *	take an item out of the pack
 */
THING *
leave_pack(THING *obj, int newobj, int all)
{
    THING *nobj;

    inpack--;
    nobj = obj;
    if (obj->o_count > 1 && !all)
    {
	jrogue_set_last_pick(obj);
	obj->o_count--;
	if (obj->o_group)
	    inpack++;
	if (newobj)
	{
	    nobj = new_item();
	    *nobj = *obj;
	    next(nobj) = NULL;
	    prev(nobj) = NULL;
	    nobj->o_count = 1;
	}
    }
    else
    {
	jrogue_set_last_pick(NULL);
	pack_used[obj->o_packch - 'a'] = FALSE;
	detach(pack, obj);
    }
    return nobj;
}

/*
 * pack_char:
 *	Return the next unused pack character.
 */
int
pack_char(void)
{
    int *bp;

    for (bp = pack_used; *bp; bp++)
	continue;
    *bp = TRUE;
    return ((int)(bp - pack_used) + 'a');
}

/* Map Clone III's contextual inventory-filter keys to exact object types. */
int
jrogue_item_filter_type(int ch)
{
    switch (ch)
    {
	case '?': return SCROLL;
	case '!': return POTION;
	case ':': return FOOD;
	case ')': return WEAPON;
	case ']': return ARMOR;
	case '/': return STICK;
	case '=': return RING;
	case ',': return AMULET;
	default:  return 0;
    }
}

static int
inventory_match(const THING *obj, int type, int strict)
{
    if (type == 0 || type == obj->o_type)
	return TRUE;
    if (strict)
	return FALSE;
    if (type == CALLABLE && obj->o_type != FOOD && obj->o_type != AMULET)
	return TRUE;
    if (type == R_OR_S && (obj->o_type == RING || obj->o_type == STICK))
	return TRUE;
    if (type == WEAPON && obj->o_type == POTION)
	return TRUE;
    if (type == STICK && obj->o_enemy != 0 && obj->o_charges > 0)
	return TRUE;
    return FALSE;
}

/*
 * inventory_impl:
 *	List pack objects.  A strict list is used by the contextual Clone III
 *	category keys; the ordinary list retains Hybrid Edition's purpose-based
 *	exceptions (such as potions being throwable).
 */
static int
inventory_impl(const THING *list, int type, int strict)
{
    static char inv_temp[MAXSTR];

    n_objs = 0;
    for (; list != NULL; list = next(list))
    {
	if (!inventory_match(list, type, strict))
		continue;
	n_objs++;
#ifdef MASTER
	if (!list->o_packch)
	    jrogue_strlcpy(inv_temp, "%s", sizeof inv_temp);
	else
#endif
	    snprintf(inv_temp, sizeof inv_temp, "%c) %%s", list->o_packch);
	msg_esc = TRUE;
	if (add_line(inv_temp, inv_name(list, FALSE)) == ESCAPE)
	{
	    msg_esc = FALSE;
	    msg("");
	    return TRUE;
	}
	msg_esc = FALSE;
    }
    if (n_objs == 0)
    {
	if (terse)
	    msg(type == 0 ? JSTR("何も持っていない。", "empty handed") :
			    JSTR("それは１つも持っていない。", "nothing appropriate"));
	else
	    msg(type == 0 ? JSTR("何も持っていない。", "you are empty handed") :
			    JSTR("それは１つも持っていない。", "you don't have anything appropriate"));
	return FALSE;
    }
    end_line();
    return TRUE;
}

int
inventory(const THING *list, int type)
{
    return inventory_impl(list, type, FALSE);
}

int
inventory_filter(const THING *list, int type)
{
    return inventory_impl(list, type, TRUE);
}

/*
 * inventory_select:
 *	Show the items appropriate for an action and let the player select one.
 *	Use the DOS 1.48 selection message with the Rogue 5.4-style temporary
 *	overlay, so the dungeon remains underneath the list.  Letters for items
 *	not shown in the filtered list are also accepted; the calling command
 *	then applies Rogue 5.4's normal type check and message.  ESCAPE cancels.
 */
static int
inventory_select(const THING *list, int type, const char *purpose)
{
    const THING *obj;
    WINDOW *tw;
    unsigned char selectable[256];
    char inv_temp[MAXSTR];
    char prompt[MAXSTR];
    int ch, height, maxlen, row, width, xpos, ypos;

    memset(selectable, 0, sizeof selectable);
    n_objs = 0;
    maxlen = 0;

    for (obj = list; obj != NULL; obj = next(obj))
    {
	/*
	 * The menu shows only the normal objects for this action, but Rogue
	 * 5.4 still accepts the letter of any carried object.  The command
	 * itself then gives its usual type-specific error (or accepts the
	 * object, as wield and throw do).
	 */
	selectable[(unsigned char)obj->o_packch] = TRUE;
	if (!inventory_match(obj, type, FALSE))
	    continue;
	n_objs++;
	snprintf(inv_temp, sizeof inv_temp, "%c) %s",
	    obj->o_packch, inv_name(obj, FALSE));
	if (maxlen < mbstrlen(inv_temp))
	    maxlen = mbstrlen(inv_temp);
    }

    if (jrogue_lang_is_japanese)
        snprintf(prompt, sizeof prompt,
                 "-%sを選んでください。ESCでキャンセル-", purpose);
    else
        snprintf(prompt, sizeof prompt,
                 "-Select item to %s. Esc to cancel-", purpose);
    if (maxlen < mbstrlen(prompt))
	maxlen = mbstrlen(prompt);

    height = n_objs + 1;
    width = maxlen + 2;
    if (width > COLS)
	width = COLS;

    /* Match add_line()'s Rogue 5.4 overlay placement. */
    if (LINES > NUMLINES && NUMLINES + height <= LINES)
    {
	ypos = NUMLINES;
	xpos = 0;
    }
    else
    {
	ypos = 0;
	xpos = COLS - width;
	if (xpos < 0)
	    xpos = 0;
    }

    msg("");
    jrogue_refresh_window(stdscr);
    tw = newwin(height, width, ypos, xpos);
    if (tw == NULL)
	return 0;
    jrogue_wset_normal_attr(tw);
    werase(tw);

    row = 0;
    for (obj = list; obj != NULL; obj = next(obj))
    {
	if (!inventory_match(obj, type, FALSE))
	    continue;
	snprintf(inv_temp, sizeof inv_temp, "%c) %s",
	    obj->o_packch, inv_name(obj, FALSE));
	mvwprintw(tw, row++, 1, "%s", inv_temp);
    }
    mvwprintw(tw, height - 1, 1, "%s", prompt);
    wclrtoeol(tw);
    touchwin(tw);
    jrogue_refresh_window(tw);

    jrogue_show_cursor(TRUE);
    do
	ch = wreadchar(tw);
    while (ch != ESCAPE
	&& (ch < 0 || ch > 255 || !selectable[(unsigned char)ch]));
    jrogue_restore_cursor();

    if (md_hasclreol())
    {
	werase(tw);
	leaveok(tw, TRUE);
	jrogue_refresh_window(tw);
    }
    delwin(tw);
    touchwin(stdscr);
    jrogue_refresh_window(stdscr);
    msg("");

    return ch;
}

/*
 * pick_up:
 *	Add something to characters pack.
 */

void
pick_up(int ch)
{
    THING *obj;

    if (on(player, ISLEVIT))
	return;

    obj = find_obj(hero.y, hero.x);
    if (move_on)
	move_msg(obj);
    else
	switch (ch)
	{
	    case GOLD:
		if (obj == NULL)
		    return;
		money(obj->o_goldval);
		detach(lvl_obj, obj);
		update_mdest(obj);
		discard(obj);
		proom->r_goldval = 0;
		break;
	    default:
#ifdef MASTER
		debug(JSTR("どこで'%s'なんかを拾ったの？？？", "Where did you pick a '%s' up???"), unctrl(ch));
#endif
		/* fall through */
	    case ARMOR:
	    case POTION:
	    case FOOD:
	    case WEAPON:
	    case SCROLL:	
	    case AMULET:
	    case RING:
	    case STICK:
		add_pack(NULL, FALSE);
		break;
	}
}

/*
 * move_msg:
 *	Print out the message if you are just moving onto an object
 */

void
move_msg(const THING *obj)
{
    if (!terse)
	addmsg(JSTR("あなたは", "you "));
    msg(JSTR("%sの上にいる。", "moved onto %s"), inv_name(obj, TRUE));
}

/*
 * picky_inven:
 *	Allow player to inventory a single item
 */

void
picky_inven(void)
{
    THING *obj;
    int filter_type, mch;

    if (pack == NULL)
	msg(JSTR("何も持っていない。", "you aren't carrying anything"));
    else if (next(pack) == NULL)
	msg("a) %s", inv_name(pack, FALSE));
    else
    {
	for (;;)
	{
	    msg(terse ? JSTR("調べる持ちものは？", "item: ") :
		JSTR("どの持ちもの？ ('*'でリスト表示) ",
		     "which item (* or type symbol for list): "));
	    mpos = 0;
	    mch = readchar();
	    if (mch == ESCAPE)
	    {
		msg("");
		return;
	    }
	    if (mch == '*')
	    {
		inventory(pack, 0);
		continue;
	    }
	    filter_type = jrogue_item_filter_type(mch);
	    if (filter_type != 0)
	    {
		inventory_filter(pack, filter_type);
		continue;
	    }
	    for (obj = pack; obj != NULL; obj = next(obj))
		if (mch == obj->o_packch)
		{
		    msg("%c) %s", mch, inv_name(obj, FALSE));
		    return;
		}
	    msg(JSTR("'%s'は持っていない。", "'%s' not in pack"), unctrl(mch));
	    return;
	}
    }
}

/*
 * get_item:
 *	Pick something out of a pack for a purpose
 */
THING *
get_item(const char *purpose, int type)
{
    THING *obj;
    int ch;

    if (pack == NULL)
	msg(JSTR("何も持っていない。", "you aren't carrying anything"));
    else if (again)
    {
	THING *last_pick = jrogue_last_pick();
	if (last_pick != NULL)
	    return last_pick;
	msg(JSTR("使い果たした。", "you ran out"));
    }
    else
    {
	/* DOS 1.48-style direct selection, with a Rogue 5.4 overlay. */
	ch = inventory_select(pack, type, purpose);
	if (ch == 0)
	{
	    after = FALSE;
	    return NULL;
	}
	if (ch == ESCAPE)
	{
	    reset_last();
	    after = FALSE;
	    msg("");
	    return NULL;
	}

	for (obj = pack; obj != NULL; obj = next(obj))
	    if (obj->o_packch == ch)
		break;
	if (obj == NULL)
	{
	    msg(JSTR("'%s' それはできない。", "'%s' is not a valid item"),
		unctrl(ch));
	    after = FALSE;
	    return NULL;
	}
	msg("");
	return obj;
    }
    jrogue_restore_cursor();
    return NULL;
}

/*
 * money:
 *	Add or subtract gold from the pack
 */

void
money(int value)
{
    purse += value;
    mvaddch2(hero.y, hero.x, floor_ch());
    chat(hero.y, hero.x) = (proom->r_flags & ISGONE) ? PASSAGE : FLOOR;
    if (value > 0)
    {
    if (!terse)
	    addmsg(JSTR("あなたは", "you found "));
	msg(JSTR("%d個の金塊を見つけた。", "%d gold pieces"), value);
    }
}

/*
 * floor_ch:
 *	Return the appropriate floor character for her room
 */
int
floor_ch(void)
{
    if (proom->r_flags & ISGONE)
	return PASSAGE;
    return (show_floor() ? FLOOR : ' ');
}

/*
 * floor_at:
 *	Return the character at hero's position.
 */
int
floor_at(void)
{
    int ch;

    ch = chat(hero.y, hero.x);
    if (ch == FLOOR)
	ch = floor_ch();
    return ch;
}


