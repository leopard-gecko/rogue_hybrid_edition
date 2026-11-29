/*
    state.c - Portable Rogue Save State Code

    Copyright (C) 1999, 2000, 2005 Nicholas J. Kisseberth
    All rights reserved.

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions
    are met:
    1. Redistributions of source code must retain the above copyright
       notice, this list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright
       notice, this list of conditions and the following disclaimer in the
       documentation and/or other materials provided with the distribution.
    3. Neither the name(s) of the author(s) nor the names of other contributors
       may be used to endorse or promote products derived from this software
       without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE AUTHOR(S) AND CONTRIBUTORS ``AS IS'' AND
    ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
    IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
    ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR(S) OR CONTRIBUTORS BE LIABLE
    FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
    DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
    OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
    HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
    LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
    OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
    SUCH DAMAGE.
*/

#include <stdlib.h>
#include <string.h>
#include <curses.h>
#include <errno.h>
#include "rogue.h"

/************************************************************************/
/* Save State Code                                                      */
/************************************************************************/

#define RSID_STATS        0xABCD0001
#define RSID_THING        0xABCD0002
#define RSID_THING_NULL   0xDEAD0002
#define RSID_OBJECT       0xABCD0003
#define RSID_MAGICITEMS   0xABCD0004
#define RSID_KNOWS        0xABCD0005
#define RSID_GUESSES      0xABCD0006
#define RSID_OBJECTLIST   0xABCD0007
#define RSID_BAGOBJECT    0xABCD0008
#define RSID_MONSTERLIST  0xABCD0009
#define RSID_MONSTERSTATS 0xABCD000A
#define RSID_MONSTERS     0xABCD000B
#define RSID_TRAP         0xABCD000C
#define RSID_WINDOW       0xABCD000D
#define RSID_DAEMONS      0xABCD000E
#define RSID_IWEAPS       0xABCD000F
#define RSID_IARMOR       0xABCD0010
#define RSID_SPELLS       0xABCD0011
#define RSID_ILIST        0xABCD0012
#define RSID_HLIST        0xABCD0013
#define RSID_DEATHTYPE    0xABCD0014
#define RSID_CTYPES       0XABCD0015
#define RSID_COORDLIST    0XABCD0016
#define RSID_ROOMS        0XABCD0017

static int endian = 0x01020304;
#define  big_endian ( *((char *)&endian) == 0x01 )

static void
rs_write(FILE *savef, const void *ptr, size_t size)
{
    encwrite(ptr, size, savef);
}

static void
rs_read(FILE *savef, void *ptr, size_t size)
{
    encread(ptr, size, savef);
}

static void
rs_write_int(FILE *savef, int c)
{
    char bytes[4];
    char *buf = (char *) &c;

    if (big_endian)
    {
        bytes[3] = buf[0];
        bytes[2] = buf[1];
        bytes[1] = buf[2];
        bytes[0] = buf[3];
        buf = bytes;
    }

    rs_write(savef, buf, 4);
}

static void
rs_read_int(FILE *savef, int *i)
{
    char bytes[4];
    int input = 0;
    char *buf = (char *)&input;

    rs_read(savef, &input, 4);

    if (encerror())
	return;

    if (big_endian)
    {
        bytes[3] = buf[0];
        bytes[2] = buf[1];
        bytes[1] = buf[2];
        bytes[0] = buf[3];
        buf = bytes;
    }

    *i = *((int *) buf);
}

static void
rs_write_uint(FILE *savef, unsigned int c)
{
    char bytes[4];
    char *buf = (char *) &c;

    if (big_endian)
    {
        bytes[3] = buf[0];
        bytes[2] = buf[1];
        bytes[1] = buf[2];
        bytes[0] = buf[3];
        buf = bytes;
    }

    rs_write(savef, buf, 4);
}

static void
rs_read_uint(FILE *savef, unsigned int *i)
{
    char bytes[4];
    int input = 0;
    char *buf = (char *)&input;

    rs_read(savef, &input, 4);

    if (encerror())
	return;

    if (big_endian)
    {
        bytes[3] = buf[0];
        bytes[2] = buf[1];
        bytes[1] = buf[2];
        bytes[0] = buf[3];
        buf = bytes;
    }

    *i = *((unsigned int *) buf);
}

static void
rs_write_chars(FILE *savef, const char *c, int cnt)
{
    rs_write_int(savef, cnt);
    rs_write(savef, c, cnt);
}

static void
rs_read_chars(FILE *savef, char *i, int cnt)
{
    int value = 0;

    rs_read_int(savef, &value);

    if (!encerror() && (value != cnt))
	encseterr(EILSEQ);

    rs_read(savef, i, cnt);
}

static void
rs_write_ints(FILE *savef, int *c, int cnt)
{
    int n = 0;

    rs_write_int(savef, cnt);

    for(n = 0; n < cnt; n++)
        rs_write_int(savef,c[n]);
}

static void
rs_read_ints(FILE *savef, int *i, int cnt)
{
    int n, value;

    rs_read_int(savef,&value);

    if (!encerror() && (value != cnt))
	encseterr(EILSEQ);

    for(n = 0; n < cnt; n++)
        rs_read_int(savef, &i[n]);
}

static void
rs_write_marker(FILE *savef, int id)
{
    rs_write_int(savef, id);
}

static void
rs_read_marker(FILE *savef, int id)
{
    int nid;

    rs_read_int(savef, &nid);

    if (!encerror() && (id != nid))
	encseterr(EILSEQ);
}

#define LEGACY_STATS_DMG_SIZE 13
static int rs_stats_dmg_read_size = LEGACY_STATS_DMG_SIZE;

/******************************************************************************/

/*
 * User-entered strings are saved verbatim.  They are treated as UTF-8 bytes
 * and are not translated when a save file is restored in another language.
 */
static void
rs_write_string(FILE *savef, const char *s)
{
    int len = 0;

    len = (s == NULL) ? 0 : (int) strlen(s) + 1;

    rs_write_int(savef, len);
    rs_write_chars(savef, s, len);
}

static void
rs_read_new_string(FILE *savef, char **s)
{
    int len=0;
    char *buf=0;

    rs_read_int(savef, &len);

    if (encerror())
	return;

    if (len == 0)
        buf = NULL;
    else
    {
        buf = malloc(len);

        if (buf == NULL)
            encseterr(ENOMEM);
    }

    rs_read_chars(savef, buf, len);

    *s = buf;
}


static int
rs_string_index(const char *master[], int max, const char *str)
{
    int i;

    for (i = 0; i < max; i++)
        if (str == master[i])
            return i;

    return -1;
}


static void
rs_write_string_index(FILE *savef, const char *master[], int max, const char *str)
{
    rs_write_int(savef, rs_string_index(master, max, str));
}

static void
rs_read_string_index(FILE *savef, const char *master[], int maxindex, const char **str)
{
    int i;

    rs_read_int(savef, &i);

    if (!encerror() && (i > maxindex))
        encseterr(EILSEQ);
    else if (i >= 0)
        *str = master[i];
    else
        *str = NULL;
}

static void
rs_write_coord(FILE *savef, coord c)
{
    rs_write_int(savef, c.x);
    rs_write_int(savef, c.y);
}

static void
rs_read_coord(FILE *savef, coord *c)
{
    coord in;

    rs_read_int(savef,&in.x);
    rs_read_int(savef,&in.y);

    if (!encerror())
    {
        c->x = in.x;
        c->y = in.y;
    }
}

static void
rs_write_window(FILE *savef, WINDOW *win)
{
    int row,col,height,width;

    width  = getmaxx(win);
    height = getmaxy(win);

    rs_write_marker(savef,RSID_WINDOW);
    rs_write_int(savef,height);
    rs_write_int(savef,width);

    for(row=0;row<height;row++)
        for(col=0;col<width;col++)
            rs_write_int(savef,
		(win == stdscr && row > 0 && row < STATLINE)
		? jrogue_mvinch_char(row, col) : (int)mvwinch(win,row,col));
}

static void
rs_read_window(FILE *savef, WINDOW *win)
{
    int row,col,maxlines,maxcols,value,width,height;

    width  = getmaxx(win);
    height = getmaxy(win);

    rs_read_marker(savef, RSID_WINDOW);

    rs_read_int(savef, &maxlines);
    rs_read_int(savef, &maxcols);

    if (encerror())
	return;

    for(row = 0; row < maxlines; row++)
        for(col = 0; col < maxcols; col++)
        {
            rs_read_int(savef, &value);

            if ((row < height) && (col < width))
                mvwaddch2(win,row,col,value);
        }
}

/******************************************************************************/

static void *
get_list_item(THING *l, int i)
{
    int cnt;

    for(cnt = 0; l != NULL; cnt++, l = l->l_next)
        if (cnt == i)
            return(l);

    return(NULL);
}

static int
find_list_ptr(THING *l, void *ptr)
{
    int cnt;

    for(cnt = 0; l != NULL; cnt++, l = l->l_next)
        if (l == ptr)
            return(cnt);

    return(-1);
}

static int
list_size(THING *l)
{
    int cnt;

    for(cnt = 0; l != NULL; cnt++, l = l->l_next)
        ;

    return(cnt);
}

/******************************************************************************/

static void
rs_write_stats(FILE *savef, struct stats *s)
{
    rs_write_marker(savef, RSID_STATS);
    rs_write_int(savef, s->s_str);
    rs_write_int(savef, s->s_exp);
    rs_write_int(savef, s->s_lvl);
    rs_write_int(savef, s->s_arm);
    rs_write_int(savef, s->s_hpt);
    rs_write_chars(savef, s->s_dmg, sizeof(s->s_dmg));
    rs_write_int(savef,s->s_maxhp);
}

static void
rs_read_stats(FILE *savef, struct stats *s)
{
    rs_read_marker(savef, RSID_STATS);
    rs_read_int(savef,&s->s_str);
    rs_read_int(savef,&s->s_exp);
    rs_read_int(savef,&s->s_lvl);
    rs_read_int(savef,&s->s_arm);
    rs_read_int(savef,&s->s_hpt);
    memset(s->s_dmg, 0, sizeof s->s_dmg);
    rs_read_chars(savef, s->s_dmg, rs_stats_dmg_read_size);
    s->s_dmg[sizeof s->s_dmg - 1] = '\0';
    rs_read_int(savef,&s->s_maxhp);
}

static void
rs_write_stone_index(FILE *savef, const STONE master[], int max, const char *str)
{
    int i;

    for(i = 0; i < max; i++)
        if (str == master[i].st_name)
	{
            rs_write_int(savef,i);
	    return;
	}

    rs_write_int(savef,-1);
}

static void
rs_read_stone_index(FILE *savef, const STONE master[], int maxindex, const char **str)
{
    int i = 0;

    rs_read_int(savef,&i);

    if (!encerror() && (i > maxindex))
        encseterr(EILSEQ);
    else if (i >= 0)
        *str = master[i].st_name;
    else
        *str = NULL;
}

/*
 * Scroll titles are saved as syllable IDs, not as localized strings.
 * They are rebuilt from the current runtime language when restored.
 */
static void
rs_write_scrolls(FILE *savef)
{
    int i, n, count;
    int ids[MAX_SCROLL_SYLLABLES];
    int breaks[MAX_SCROLL_SYLLABLES];

    for(i = 0; i < MAXSCROLLS; i++)
    {
	jrogue_get_scroll_name_state(i, &count, ids, breaks);
	rs_write_int(savef, count);
	for (n = 0; n < MAX_SCROLL_SYLLABLES; n++)
	{
	    rs_write_int(savef, ids[n]);
	    rs_write_int(savef, breaks[n]);
	}
    }
}

static void
rs_read_scrolls(FILE *savef)
{
    int i, n, count;
    int ids[MAX_SCROLL_SYLLABLES];
    int breaks[MAX_SCROLL_SYLLABLES];

    for(i = 0; i < MAXSCROLLS; i++)
    {
	count = 0;
	memset(ids, 0, sizeof ids);
	memset(breaks, 0, sizeof breaks);
	rs_read_int(savef, &count);
	if (!encerror() &&
	    (count < 0 || count > MAX_SCROLL_SYLLABLES))
	    encseterr(EILSEQ);
	for (n = 0; n < MAX_SCROLL_SYLLABLES; n++)
	{
	    rs_read_int(savef, &ids[n]);
	    rs_read_int(savef, &breaks[n]);
	}
	if (!encerror() &&
	    !jrogue_set_scroll_name_state(i, count, ids, breaks))
	    encseterr(EILSEQ);
    }
    if (!encerror())
	jrogue_rebuild_scroll_names();
}

static void
rs_write_potions(FILE *savef)
{
    int i;

    for(i = 0; i < MAXPOTIONS; i++)
        rs_write_string_index(savef, rainbow, cNCOLORS, p_colors[i]);
}

static void
rs_read_potions(FILE *savef)
{
    int i;

    for(i = 0; i < MAXPOTIONS; i++)
        rs_read_string_index(savef, rainbow, cNCOLORS, &p_colors[i]);
}

static void
rs_write_rings(FILE *savef)
{
    int i;

    for(i = 0; i < MAXRINGS; i++)
        rs_write_stone_index(savef, stones, cNSTONES, r_stones[i]);
}

static void
rs_read_rings(FILE *savef)
{
    int i;

    for(i = 0; i < MAXRINGS; i++)
        rs_read_stone_index(savef, stones, cNSTONES, &r_stones[i]);
}

static void
rs_write_sticks(FILE *savef)
{
    int i;

    for (i = 0; i < MAXSTICKS; i++)
    {
        if (rs_string_index(wood, cNWOOD, ws_made[i]) >= 0)
        {
            rs_write_int(savef,0);
            rs_write_string_index(savef, wood, cNWOOD, ws_made[i]);
        }
        else
        {
            rs_write_int(savef,1);
            rs_write_string_index(savef, metal, cNMETAL, ws_made[i]);
        }
    }
}

static void
rs_read_sticks(FILE *savef, int count)
{
    int i = 0, list = 0;

    for(i = 0; i < count; i++)
    {
        rs_read_int(savef,&list);

        if (list == 0)
        {
            rs_read_string_index(savef, wood, cNWOOD, &ws_made[i]);
            ws_type[i] = JSTR("つえ", "staff");
        }
        else
        {
            rs_read_string_index(savef, metal, cNMETAL, &ws_made[i]);
            ws_type[i] = JSTR("魔法の棒", "wand");
        }
    }
}

/*
 * Add a material for WS_HIT when restoring a fourteen-stick .010 game.
 * Choose an unused material deterministically from the saved RNG seed without
 * advancing it, so restoring does not change the future random sequence.
 */
static void
rs_init_added_stick(void)
{
    const char **materials;
    int count, first, i, j, pass, used;

    for (pass = 0; pass < 2; pass++)
    {
	if (((seed & 1U) != 0) == (pass == 0))
	{
	    materials = metal;
	    count = cNMETAL;
	    ws_type[WS_HIT] = JSTR("魔法の棒", "wand");
	}
	else
	{
	    materials = wood;
	    count = cNWOOD;
	    ws_type[WS_HIT] = JSTR("つえ", "staff");
	}
	first = count == 0 ? 0 : (int)((seed >> (pass + 1)) % (unsigned int)count);
	for (i = 0; i < count; i++)
	{
	    const char *candidate = materials[(first + i) % count];

	    used = FALSE;
	    for (j = 0; j < WS_HIT; j++)
		if (ws_made[j] != NULL
		    && strcmp(ws_made[j], candidate) == 0)
		{
		    used = TRUE;
		    break;
		}
	    if (!used)
	    {
		ws_made[WS_HIT] = candidate;
		return;
	    }
	}
    }
}

/* Production save files contain cumulative pick_one() thresholds. */
static void
rs_set_current_stick_probabilities(void)
{
    static const int cumulative[MAXSTICKS] = {
	11, 16, 19, 22, 25, 39, 48, 57, 67, 75, 76, 81, 86, 91, 100
    };
    int i;

    for (i = 0; i < MAXSTICKS; i++)
	ws_info[i].oi_prob = cumulative[i];
}

static void
rs_write_daemons(FILE *savef, struct delayed_action *dlist, int cnt)
{
    int i = 0;
    int func = 0;

    rs_write_marker(savef, RSID_DAEMONS);
    rs_write_int(savef, cnt);

    for(i = 0; i < cnt; i++)
    {
        if (dlist[i].d_func == rollwand)
            func = 1;
        else if (dlist[i].d_func == doctor)
            func = 2;
        else if (dlist[i].d_func == stomach)
            func = 3;
        else if (dlist[i].d_func == runners)
            func = 4;
        else if (dlist[i].d_func == swander)
            func = 5;
        else if (dlist[i].d_func == nohaste)
            func = 6;
        else if (dlist[i].d_func == unconfuse)
            func = 7;
        else if (dlist[i].d_func == unsee)
            func = 8;
        else if (dlist[i].d_func == sight)
            func = 9;
        else if (dlist[i].d_func == turn_see_off)
            func = 10;
        else if (dlist[i].d_func == visuals)
            func = 11;
        else if (dlist[i].d_func == come_down)
            func = 12;
        else if (dlist[i].d_func == land)
            func = 13;
        else if (dlist[i].d_func == NULL)
            func = 0;
        else
            func = -1;

        rs_write_int(savef, dlist[i].d_type);
        rs_write_int(savef, func);
        rs_write_int(savef, dlist[i].d_arg);
        rs_write_int(savef, dlist[i].d_time);
    }
}

static void
rs_read_daemons(FILE *savef, struct delayed_action *dlist, int cnt)
{
    int i = 0;
    int func = 0;
    int value = 0;

    rs_read_marker(savef, RSID_DAEMONS);
    rs_read_int(savef, &value);

    if (!encerror() && (value > cnt))
    {
	encseterr(EILSEQ);
	return;
    }

    for(i=0; i < cnt; i++)
    {
        func = 0;
        rs_read_int(savef, &dlist[i].d_type);
        rs_read_int(savef, &func);
        rs_read_int(savef, &dlist[i].d_arg);
        rs_read_int(savef, &dlist[i].d_time);

	if (encerror())
	    return;

        switch(func)
        {
            case 1: dlist[i].d_func = rollwand;
                    break;
            case 2: dlist[i].d_func = doctor;
                    break;
            case 3: dlist[i].d_func = stomach;
                    break;
            case 4: dlist[i].d_func = runners;
                    break;
            case 5: dlist[i].d_func = swander;
                    break;
            case 6: dlist[i].d_func = nohaste;
                    break;
            case 7: dlist[i].d_func = unconfuse;
                    break;
            case 8: dlist[i].d_func = unsee;
                    break;
            case 9: dlist[i].d_func = sight;
                    break;
            case 10: dlist[i].d_func = turn_see_off;
                     break;
            case 11: dlist[i].d_func = visuals;
                     break;
            case 12: dlist[i].d_func = come_down;
                     break;
            case 13: dlist[i].d_func = land;
                     break;
            default:dlist[i].d_func = NULL;
                    break;
        }

	if (dlist[i].d_func == NULL)
	{
	    dlist[i].d_type = 0;
	    dlist[i].d_arg = 0;
	    dlist[i].d_time = 0;
	}
    }
}

/*
 * Object names themselves are not saved.  They are regenerated from the
 * internal object IDs and the current runtime language.  Only player-entered
 * guesses/call names are saved as UTF-8 strings.
 */
static void
rs_write_obj_info(FILE *savef, struct obj_info *i, int cnt)
{
    int n;

    rs_write_marker(savef, RSID_MAGICITEMS);
    rs_write_int(savef, cnt);

    for(n = 0; n < cnt; n++)
    {
        /* oi_name is constant, defined at compile time in all cases */
        rs_write_int(savef,i[n].oi_prob);
        rs_write_int(savef,i[n].oi_worth);
        rs_write_string(savef,i[n].oi_guess);
        rs_write_int(savef,i[n].oi_know);
    }
}

static void
rs_read_obj_info(FILE *savef, struct obj_info *mi, int cnt)
{
    int n;
    int value;

    rs_read_marker(savef, RSID_MAGICITEMS);

    rs_read_int(savef, &value);

    if (!encerror() && (value > cnt))
    {
	encseterr(EILSEQ);
	return;
    }

    for(n = 0; n < value; n++)
    {
        /* mi_name is const, defined at compile time in all cases */
        rs_read_int(savef,&mi[n].oi_prob);
        rs_read_int(savef,&mi[n].oi_worth);
        rs_read_new_string(savef,&mi[n].oi_guess);
        rs_read_int(savef,&mi[n].oi_know);
    }
}

static void
rs_write_room(FILE *savef, struct room *r)
{
    rs_write_coord(savef, r->r_pos);
    rs_write_coord(savef, r->r_max);
    rs_write_coord(savef, r->r_gold);
    rs_write_int(savef,   r->r_goldval);
    rs_write_int(savef, r->r_flags);
    rs_write_int(savef, r->r_nexits);
    rs_write_coord(savef, r->r_exit[0]);
    rs_write_coord(savef, r->r_exit[1]);
    rs_write_coord(savef, r->r_exit[2]);
    rs_write_coord(savef, r->r_exit[3]);
    rs_write_coord(savef, r->r_exit[4]);
    rs_write_coord(savef, r->r_exit[5]);
    rs_write_coord(savef, r->r_exit[6]);
    rs_write_coord(savef, r->r_exit[7]);
    rs_write_coord(savef, r->r_exit[8]);
    rs_write_coord(savef, r->r_exit[9]);
    rs_write_coord(savef, r->r_exit[10]);
    rs_write_coord(savef, r->r_exit[11]);
}

static void
rs_read_room(FILE *savef, struct room *r)
{
    rs_read_coord(savef,&r->r_pos);
    rs_read_coord(savef,&r->r_max);
    rs_read_coord(savef,&r->r_gold);
    rs_read_int(savef,&r->r_goldval);
    rs_read_int(savef,&r->r_flags);
    rs_read_int(savef,&r->r_nexits);
    rs_read_coord(savef,&r->r_exit[0]);
    rs_read_coord(savef,&r->r_exit[1]);
    rs_read_coord(savef,&r->r_exit[2]);
    rs_read_coord(savef,&r->r_exit[3]);
    rs_read_coord(savef,&r->r_exit[4]);
    rs_read_coord(savef,&r->r_exit[5]);
    rs_read_coord(savef,&r->r_exit[6]);
    rs_read_coord(savef,&r->r_exit[7]);
    rs_read_coord(savef,&r->r_exit[8]);
    rs_read_coord(savef,&r->r_exit[9]);
    rs_read_coord(savef,&r->r_exit[10]);
    rs_read_coord(savef,&r->r_exit[11]);
}

static void
rs_write_rooms(FILE *savef, struct room r[], int cnt)
{
    int n = 0;

    rs_write_int(savef, cnt);

    for(n = 0; n < cnt; n++)
        rs_write_room(savef, &r[n]);
}

static void
rs_read_rooms(FILE *savef, struct room *r, int cnt)
{
    int value = 0, n = 0;

    rs_read_int(savef,&value);

    if (!encerror() && (value > cnt))
        encseterr(EILSEQ);
    else
	for(n = 0; n < value; n++)
	    rs_read_room(savef,&r[n]);
}

static void
rs_write_room_reference(FILE *savef, struct room *rp)
{
    int i, room = -1;

    for (i = 0; i < MAXROOMS; i++)
        if (&rooms[i] == rp)
            room = i;

    rs_write_int(savef, room);
}

static void
rs_read_room_reference(FILE *savef, struct room **rp)
{
    int i;

    rs_read_int(savef, &i);

    if (!encerror())
	*rp = &rooms[i];
}

static void
rs_write_monsters(FILE *savef, struct monster *m, int cnt)
{
    int n;

    rs_write_marker(savef, RSID_MONSTERS);
    rs_write_int(savef, cnt);

    for(n=0;n<cnt;n++)
        rs_write_stats(savef, &m[n].m_stats);
}

static void
rs_read_monsters(FILE *savef, struct monster *m, int cnt)
{
    int value = 0, n = 0;

    rs_read_marker(savef, RSID_MONSTERS);

    rs_read_int(savef, &value);

    if (!encerror() && (value != cnt))
	encseterr(EILSEQ);
    else
	for(n = 0; n < cnt; n++)
	    rs_read_stats(savef, &m[n].m_stats);
}

static void
rs_write_object(FILE *savef, THING *o)
{
    rs_write_marker(savef, RSID_OBJECT);
    rs_write_int(savef, o->_o._o_type);
    rs_write_coord(savef, o->_o._o_pos);
    rs_write_int(savef, o->_o._o_launch);
    rs_write_int(savef, o->_o._o_packch);
    rs_write_chars(savef, o->_o._o_damage, sizeof(o->_o._o_damage));
    rs_write_chars(savef, o->_o._o_hurldmg, sizeof(o->_o._o_hurldmg));
    rs_write_int(savef, o->_o._o_count);
    rs_write_int(savef, o->_o._o_which);
    rs_write_int(savef, o->_o._o_hplus);
    rs_write_int(savef, o->_o._o_dplus);
    rs_write_int(savef, o->_o._o_arm);
    rs_write_int(savef, o->_o._o_flags);
    rs_write_int(savef, o->_o._o_enemy);
    rs_write_int(savef, o->_o._o_group);
    rs_write_string(savef, o->_o._o_label);
}

static void
rs_read_object(FILE *savef, THING *o)
{
    rs_read_marker(savef, RSID_OBJECT);
    rs_read_int(savef, &o->_o._o_type);
    rs_read_coord(savef, &o->_o._o_pos);
    rs_read_int(savef, &o->_o._o_launch);
    rs_read_int(savef, &o->_o._o_packch);
    rs_read_chars(savef, o->_o._o_damage, sizeof(o->_o._o_damage));
    rs_read_chars(savef, o->_o._o_hurldmg, sizeof(o->_o._o_hurldmg));
    rs_read_int(savef, &o->_o._o_count);
    rs_read_int(savef, &o->_o._o_which);
    rs_read_int(savef, &o->_o._o_hplus);
    rs_read_int(savef, &o->_o._o_dplus);
    rs_read_int(savef, &o->_o._o_arm);
    rs_read_int(savef, &o->_o._o_flags);
    rs_read_int(savef, &o->_o._o_enemy);
    rs_read_int(savef, &o->_o._o_group);
    rs_read_new_string(savef, &o->_o._o_label);
}

static void
rs_write_object_list(FILE *savef, THING *l)
{
    rs_write_marker(savef, RSID_OBJECTLIST);
    rs_write_int(savef, list_size(l));

    for( ;l != NULL; l = l->l_next)
        rs_write_object(savef, l);
}

static void
rs_read_object_list(FILE *savef, THING **list)
{
    int i, cnt;
    THING *l = NULL, *previous = NULL, *head = NULL;

    rs_read_marker(savef, RSID_OBJECTLIST);
    rs_read_int(savef, &cnt);

    if (encerror())
	return;

    for (i = 0; i < cnt; i++)
    {
        l = new_item();

        l->l_prev = previous;

        if (previous != NULL)
            previous->l_next = l;

        rs_read_object(savef,l);

        if (previous == NULL)
            head = l;

        previous = l;
    }

    if (l != NULL)
        l->l_next = NULL;

    *list = head;
}

static void
rs_write_object_reference(FILE *savef, THING *list, THING *item)
{
    int i;

    i = find_list_ptr(list, item);

    rs_write_int(savef, i);
}

static void
rs_read_object_reference(FILE *savef, THING *list, THING **item)
{
    int i;

    rs_read_int(savef, &i);

    if (!encerror())
	*item = get_list_item(list,i);
    else
	*item = NULL;
}

static int
find_room_coord(const struct room *rmlist,const coord *c, int n)
{
    int i = 0;

    for(i = 0; i < n; i++)
        if(&rmlist[i].r_gold == c)
            return(i);

    return(-1);
}

static int
find_thing_coord(THING *monlist, const coord *c)
{
    THING *mitem;
    THING *tp;
    int i = 0;

    for(mitem = monlist; mitem != NULL; mitem = mitem->l_next)
    {
        tp = mitem;

        if (c == &tp->t_pos)
            return(i);

        i++;
    }

    return(-1);
}

static int
find_object_coord(THING *objlist, const coord *c)
{
    THING *oitem;
    THING *obj;
    int i = 0;

    for(oitem = objlist; oitem != NULL; oitem = oitem->l_next)
    {
        obj = oitem;

        if (c == &obj->o_pos)
            return(i);

        i++;
    }

    return(-1);
}

static void
rs_write_thing(FILE *savef, THING *t)
{
    int i = -1;

    rs_write_marker(savef, RSID_THING);

    if (t == NULL)
    {
        rs_write_int(savef, 0);
        return;
    }

    rs_write_int(savef, 1);
    rs_write_coord(savef, t->_t._t_pos);
    rs_write_int(savef, t->_t._t_turn);
    rs_write_int(savef, t->_t._t_type);
    rs_write_int(savef, t->_t._t_disguise);
    rs_write_int(savef, t->_t._t_oldch);

    /*
        t_dest can be:
        0,0: NULL
        0,1: location of hero
        1,i: location of a thing (monster)
        2,i: location of an object
        3,i: location of gold in a room

        We need to remember what we are chasing rather than
        the current location of what we are chasing.
    */

    if (t->t_dest == &hero)
    {
        rs_write_int(savef,0);
        rs_write_int(savef,1);
    }
    else if (t->t_dest != NULL)
    {
        i = find_thing_coord(mlist, t->t_dest);

        if (i >=0 )
        {
            rs_write_int(savef,1);
            rs_write_int(savef,i);
        }
        else
        {
            i = find_object_coord(lvl_obj, t->t_dest);

            if (i >= 0)
            {
                rs_write_int(savef,2);
                rs_write_int(savef,i);
            }
            else
            {
                i = find_room_coord(rooms, t->t_dest, MAXROOMS);

                if (i >= 0)
                {
                    rs_write_int(savef,3);
                    rs_write_int(savef,i);
                }
                else
                {
                    rs_write_int(savef, 0);
                    rs_write_int(savef,1); /* chase the hero anyway */
                }
            }
        }
    }
    else
    {
        rs_write_int(savef,0);
        rs_write_int(savef,0);
    }

    rs_write_int(savef, t->_t._t_flags);
    rs_write_stats(savef, &t->_t._t_stats);
    rs_write_room_reference(savef, t->_t._t_room);
    rs_write_object_list(savef, t->_t._t_pack);
}

static void
rs_read_thing(FILE *savef, THING *t)
{
    int listid = 0, index = -1;
    THING *item;

    rs_read_marker(savef, RSID_THING);
    rs_read_int(savef, &index);

    if (encerror())
	return;

    if (index == 0)
        return;

    rs_read_coord(savef,&t->_t._t_pos);
    rs_read_int(savef,&t->_t._t_turn);
    rs_read_int(savef,&t->_t._t_type);
    rs_read_int(savef,&t->_t._t_disguise);
    rs_read_int(savef,&t->_t._t_oldch);

    /*
        t_dest can be (listid,index):
        0,0: NULL
        0,1: location of hero
        1,i: location of a thing (monster)
        2,i: location of an object
        3,i: location of gold in a room

        We need to remember what we are chasing rather than
        the current location of what we are chasing.
    */

    rs_read_int(savef, &listid);
    rs_read_int(savef, &index);
    t->_t._t_reserved = -1;

    if (encerror())
	return;

    if (listid == 0) /* hero or NULL */
    {
        if (index == 1)
            t->_t._t_dest = &hero;
        else
            t->_t._t_dest = NULL;
    }
    else if (listid == 1) /* monster/thing */
    {
        t->_t._t_dest     = NULL;
        t->_t._t_reserved = index;
    }
    else if (listid == 2) /* object */
    {
        THING *obj;

        item = get_list_item(lvl_obj, index);

        if (item != NULL)
        {
            obj = item;
            t->_t._t_dest = &obj->o_pos;
        }
    }
    else if (listid == 3) /* gold */
    {
        t->_t._t_dest = &rooms[index].r_gold;
    }
    else
        t->_t._t_dest = NULL;

    rs_read_int(savef,&t->_t._t_flags);
    rs_read_stats(savef,&t->_t._t_stats);
    rs_read_room_reference(savef, &t->_t._t_room);
    rs_read_object_list(savef,&t->_t._t_pack);
}

static void
rs_fix_thing(THING *t)
{
    THING *item;
    THING *tp;

    if (t->t_reserved < 0)
        return;

    item = get_list_item(mlist,t->t_reserved);

    if (item != NULL)
    {
        tp = item;
        t->t_dest = &tp->t_pos;
    }
}

static void
rs_write_thing_list(FILE *savef, THING *l)
{
    int cnt = 0;

    rs_write_marker(savef, RSID_MONSTERLIST);

    cnt = list_size(l);

    rs_write_int(savef, cnt);

    if (cnt < 1)
        return;

    while (l != NULL) {
        rs_write_thing(savef, l);
        l = l->l_next;
    }
}

static void
rs_read_thing_list(FILE *savef, THING **list)
{
    int i, cnt;
    THING *l = NULL, *previous = NULL, *head = NULL;

    rs_read_marker(savef, RSID_MONSTERLIST);
    rs_read_int(savef, &cnt);

    if (encerror())
	return;

    for (i = 0; i < cnt; i++)
    {
        l = new_item();

        l->l_prev = previous;

        if (previous != NULL)
            previous->l_next = l;

        rs_read_thing(savef,l);

        if (previous == NULL)
            head = l;

        previous = l;
    }

    if (l != NULL)
        l->l_next = NULL;

    *list = head;
}

static void
rs_fix_thing_list(THING *list)
{
    THING *item;

    for(item = list; item != NULL; item = item->l_next)
        rs_fix_thing(item);
}

static void
rs_write_thing_reference(FILE *savef, THING *list, THING *item)
{
    int i;

    if (item == NULL)
        rs_write_int(savef,-1);
    else
    {
        i = find_list_ptr(list, item);

        rs_write_int(savef, i);
    }
}

static void
rs_read_thing_reference(FILE *savef, THING *list, THING **item)
{
    int i;

    rs_read_int(savef, &i);

    if (encerror())
	return;

    if (i == -1)
        *item = NULL;
    else
        *item = get_list_item(list,i);

}

static void
rs_write_places(FILE *savef, PLACE *p, int cnt)
{
    int i = 0;

    for(i = 0; i < cnt; i++)
    {
        rs_write_int(savef, p[i].p_ch);
        rs_write_int(savef, p[i].p_flags);
        rs_write_thing_reference(savef, mlist, p[i].p_monst);
    }
}

static void
rs_read_places(FILE *savef, PLACE *p, int cnt)
{
    int i = 0;

    for(i = 0; i < cnt; i++)
    {
        rs_read_int(savef,&p[i].p_ch);
        rs_read_int(savef,&p[i].p_flags);
        rs_read_thing_reference(savef, mlist, &p[i].p_monst);
    }
}

int
rs_save_file(FILE *savef)
{
    char saved_history[MESSAGE_HISTORY_SIZE][MAXSTR];
    int saved_history_count, saved_history_next;
    int history_index, i;

    encclearerr();

    rs_write_int(savef, noscore);
    rs_write_int(savef, seenstairs);
    rs_write_int(savef, amulet);
    rs_write_int(savef, jump);
    rs_write_int(savef, passgo);
    rs_write_int(savef, terse);

    i = 0;
    if (color_mode)	i |= 2;
    if (show_cursor)	i |= 4;
    if (jrogue_char_mode_pc)	i |= 16;
    i |= 32;			/* Legacy monster-mode field is present. */
    if (monster_mode == MONSTER_MODE_148)	i |= 64;
    i |= 1024;			/* Three-way monster-mode field is present. */
    if (monster_mode == MONSTER_MODE_148)	i |= 2048;
    else if (monster_mode == MONSTER_MODE_52)	i |= 4096;
    i |= 128;			/* Macro value is appended to the state. */
    i |= 256;			/* Five-message history is appended. */
    i |= 512;			/* Fifteen stick materials are present. */
    i |= 8192;			/* 24-byte monster damage strings are present. */
    rs_write_int(savef, i);

    rs_write_ints(savef, pack_used, 26);
    rs_write_chars(savef, file_name, MAXSTR);
    rs_write_chars(savef, huh, MAXSTR);
    rs_write_potions(savef);
    rs_write_rings(savef);
    rs_write_scrolls(savef);
    rs_write_chars(savef, whoami, MAXSTR);
    rs_write_sticks(savef);
    rs_write_chars(savef, fruit, MAXSTR);
    rs_write_int(savef,n_objs);
    rs_write_int(savef, ntraps);
    rs_write_int(savef, hungry_state);
    rs_write_int(savef, inpack);
    rs_write_int(savef, level);
    rs_write_int(savef, max_level);
    rs_write_int(savef, no_food);
    rs_write_int(savef, food_left);
    rs_write_int(savef, lastscore);
    rs_write_int(savef, no_move);
    rs_write_int(savef, purse);
    rs_write_int(savef, quiet);
    rs_write_int(savef, vf_hit);
    rs_write_uint(savef, seed);
    rs_write_coord(savef, stairs);
    rs_write_thing(savef, &player);
    rs_write_object_reference(savef, player.t_pack, cur_armor);
    rs_write_object_reference(savef, player.t_pack, cur_ring[0]);
    rs_write_object_reference(savef, player.t_pack, cur_ring[1]);
    rs_write_object_reference(savef, player.t_pack, cur_weapon);
    rs_write_object_list(savef, lvl_obj);
    rs_write_thing_list(savef, mlist);
    rs_write_places(savef,places,MAXLINES*MAXCOLS);
    rs_write_stats(savef,&max_stats);
    rs_write_rooms(savef, rooms, MAXROOMS);
    rs_write_rooms(savef, passages, MAXPASS);
    rs_write_monsters(savef,monsters,26);
    rs_write_obj_info(savef, things,  NUMTHINGS);
    rs_write_obj_info(savef, arm_info,  MAXARMORS);
    rs_write_obj_info(savef, pot_info,  MAXPOTIONS);
    rs_write_obj_info(savef, ring_info,  MAXRINGS);
    rs_write_obj_info(savef, scr_info,  MAXSCROLLS);
    rs_write_obj_info(savef, weap_info,  MAXWEAPONS+1);
    rs_write_obj_info(savef, ws_info, MAXSTICKS);
    rs_write_daemons(savef, &d_list[0], 20);
    rs_write_int(savef,between);
    rs_write_int(savef, group);
    rs_write_window(savef,stdscr);
    rs_write_chars(savef, rogue_macro, ROGUE_MACRO_MAX + 1);
    jrogue_export_message_history(saved_history, &saved_history_count,
                                  &saved_history_next);
    rs_write_int(savef, saved_history_count);
    rs_write_int(savef, saved_history_next);
    for (history_index = 0; history_index < MESSAGE_HISTORY_SIZE;
	 history_index++)
	rs_write_chars(savef, saved_history[history_index], MAXSTR);

    return( encclearerr() );
}

int
rs_restore_file(FILE *savef)
{
    char saved_history[MESSAGE_HISTORY_SIZE][MAXSTR];
    int history_index, i, saved_history_count, saved_history_next;
    int state_flags;
    THING *tp;

    encclearerr();

    rs_read_int(savef, &noscore);
    rs_read_int(savef, &seenstairs);
    rs_read_int(savef, &amulet);
    rs_read_int(savef, &jump);
    rs_read_int(savef, &passgo);
    rs_read_int(savef, &terse);

    rs_read_int(savef, &i);
    state_flags = i;
    rs_stats_dmg_read_size = (state_flags & 8192) ?
        (int) sizeof max_stats.s_dmg : LEGACY_STATS_DMG_SIZE;
    color_mode	= (state_flags&2) ? TRUE : FALSE;
    show_cursor	= (state_flags&4) ? TRUE : FALSE;
    jrogue_char_mode_pc = (state_flags&16) ? TRUE : FALSE;
    if (state_flags & 1024)
    {
	if (state_flags & 4096)
	    monster_mode = MONSTER_MODE_52;
	else if (state_flags & 2048)
	    monster_mode = MONSTER_MODE_148;
	else
	    monster_mode = MONSTER_MODE_54;
    }
    else if (state_flags & 32)
	monster_mode = (state_flags & 64) ? MONSTER_MODE_148 : MONSTER_MODE_54;
    else
	monster_mode = MONSTER_MODE_54;
    /* Carry chances and flags are not stored in the save file. */
    jrogue_apply_monster_mode();

    rs_read_ints(savef, pack_used, 26);
    rs_read_chars(savef, file_name, MAXSTR);
    rs_read_chars(savef, huh, MAXSTR);
    huh[MAXSTR - 1] = '\0';
    rs_read_potions(savef);
    rs_read_rings(savef);
    rs_read_scrolls(savef);
    rs_read_chars(savef, whoami, MAXSTR);
    rs_read_sticks(savef, (state_flags&512) ? MAXSTICKS : MAXSTICKS - 1);
    rs_read_chars(savef, fruit, MAXSTR);
    rs_read_int(savef, &n_objs);
    rs_read_int(savef, &ntraps);
    rs_read_int(savef, &hungry_state);
    rs_read_int(savef, &inpack);
    rs_read_int(savef, &level);
    rs_read_int(savef, &max_level);
    rs_read_int(savef, &no_food);
    rs_read_int(savef, &food_left);
    rs_read_int(savef, &lastscore);
    rs_read_int(savef, &no_move);
    rs_read_int(savef, &purse);
    rs_read_int(savef, &quiet);
    rs_read_int(savef, &vf_hit);
    rs_read_uint(savef, &seed);
    if (!(state_flags&512))
	rs_init_added_stick();
    rs_read_coord(savef, &stairs);
    rs_read_thing(savef, &player);
    rs_read_object_reference(savef, player.t_pack, &cur_armor);
    rs_read_object_reference(savef, player.t_pack, &cur_ring[0]);
    rs_read_object_reference(savef, player.t_pack, &cur_ring[1]);
    rs_read_object_reference(savef, player.t_pack, &cur_weapon);
    rs_read_object_list(savef, &lvl_obj);
    rs_read_thing_list(savef, &mlist);
    rs_fix_thing(&player);
    rs_fix_thing_list(mlist);
    rs_read_places(savef,places,MAXLINES*MAXCOLS);
    rs_read_stats(savef, &max_stats);
    rs_read_rooms(savef, rooms, MAXROOMS);
    rs_read_rooms(savef, passages, MAXPASS);
    rs_read_monsters(savef,monsters,26);
    jrogue_apply_monster_names();
    rs_read_obj_info(savef, things,  NUMTHINGS);
    rs_read_obj_info(savef, arm_info,   MAXARMORS);
    rs_read_obj_info(savef, pot_info,  MAXPOTIONS);
    rs_read_obj_info(savef, ring_info,  MAXRINGS);
    rs_read_obj_info(savef, scr_info,  MAXSCROLLS);
    rs_read_obj_info(savef, weap_info, MAXWEAPONS+1);
    rs_read_obj_info(savef, ws_info, MAXSTICKS);
    if (!(state_flags&512))
	rs_set_current_stick_probabilities();
    rs_read_daemons(savef, d_list, 20);
    rs_read_int(savef,&between);
    rs_read_int(savef,&group);
    rs_read_window(savef,stdscr);
    if (state_flags&128)
    {
	rs_read_chars(savef, rogue_macro, ROGUE_MACRO_MAX + 1);
	rogue_macro[ROGUE_MACRO_MAX] = '\0';
	jrogue_set_macro(rogue_macro, ROGUE_MACRO_MAX);
    }
    else
	rogue_macro_typeahead = "";

    if (state_flags&256)
    {
	rs_read_int(savef, &saved_history_count);
	rs_read_int(savef, &saved_history_next);
	for (history_index = 0; history_index < MESSAGE_HISTORY_SIZE;
	     history_index++)
	    rs_read_chars(savef, saved_history[history_index], MAXSTR);
	jrogue_import_message_history(saved_history, saved_history_count,
	                              saved_history_next);
    }
    else
	jrogue_import_message_history(NULL, 0, 0);

    /* t_room is map/display state and always follows the Rogue 5.4 roomin()
     * model.  Recompute it after loading so saves made while the older
     * room-first monster modes were active are normalized as well. */
    for (tp = mlist; tp != NULL; tp = next(tp))
	tp->t_room = roomin(&tp->t_pos);

    return( encclearerr() );
}
