/*
 * All the fighting gets done here
 *
 * @(#)fight.c	4.67 (Berkeley) 09/06/83
 *
 * Rogue: Exploring the Dungeons of Doom
 * Copyright (C) 1980-1983, 1985, 1999 Michael Toy, Ken Arnold and Glenn Wichman
 * All rights reserved.
 *
 * See the file LICENSE.TXT for full copyright and licensing information.
 */

#include <stdlib.h>
#include <curses.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "rogue.h"

#define	EQSTR(a, b)	(strcmp(a, b) == 0)

static const char *h_names[] = {		/* strings for hitting */
	JSTR_STATIC("激しい一撃を食らわせた。", " scored an excellent hit on "),
	JSTR_STATIC("攻撃し命中した。", " hit "),
	JSTR_STATIC("傷を負わせた。", " have injured "),
	JSTR_STATIC("殴りかかり命中した。", " swing and hit "),
	JSTR_STATIC("激しい一撃を食らわせた。", " scored an excellent hit on "),
	JSTR_STATIC("攻撃し命中した。", " hit "),
	JSTR_STATIC("傷を負わせた。", " has injured "),
	JSTR_STATIC("殴りかかり命中した。", " swings and hits ")
};

static const char *m_names[] = {		/* strings for missing */
	JSTR_STATIC("攻撃したが外れた。", " miss"),
	JSTR_STATIC("殴りかかったが外れた。", " swing and miss"),
	JSTR_STATIC("攻撃したがぎりぎりでそれた。", " barely miss"),
	JSTR_STATIC("攻撃したが当たらなかった。", " don't hit"),
	JSTR_STATIC("攻撃したが外れた。", " misses"),
	JSTR_STATIC("殴りかかったが外れた。", " swings and misses"),
	JSTR_STATIC("攻撃したがぎりぎりでそれた。", " barely misses"),
	JSTR_STATIC("攻撃したが当たらなかった。", " doesn't hit"),
};
void
jrogue_apply_fight_language(void)
{
    h_names[0] = JSTR("激しい一撃を食らわせた。", " scored an excellent hit on ");
    h_names[1] = JSTR("攻撃し命中した。", " hit ");
    h_names[2] = JSTR("傷を負わせた。", " have injured ");
    h_names[3] = JSTR("殴りかかり命中した。", " swing and hit ");
    h_names[4] = JSTR("激しい一撃を食らわせた。", " scored an excellent hit on ");
    h_names[5] = JSTR("攻撃し命中した。", " hit ");
    h_names[6] = JSTR("傷を負わせた。", " has injured ");
    h_names[7] = JSTR("殴りかかり命中した。", " swings and hits ");
    m_names[0] = JSTR("攻撃したが外れた。", " miss");
    m_names[1] = JSTR("殴りかかったが外れた。", " swing and miss");
    m_names[2] = JSTR("攻撃したがぎりぎりでそれた。", " barely miss");
    m_names[3] = JSTR("攻撃したが当たらなかった。", " don't hit");
    m_names[4] = JSTR("攻撃したが外れた。", " misses");
    m_names[5] = JSTR("殴りかかったが外れた。", " swings and misses");
    m_names[6] = JSTR("攻撃したがぎりぎりでそれた。", " barely misses");
    m_names[7] = JSTR("攻撃したが当たらなかった。", " doesn't hit");
}


/*
 * adjustments to hit probabilities due to strength
 */
static int str_plus[] = {
    -7, -6, -5, -4, -3, -2, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1,
    1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3,
};

/*
 * adjustments to damage done due to strength
 */
static int add_dam[] = {
    -7, -6, -5, -4, -3, -2, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 3,
    3, 4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6
};

/*
 * fight:
 *	The player attacks the monster.
 */
int
fight(const coord *mp, THING *weap, int thrown)
{
    THING *tp;
    int did_hit = TRUE;
    const char *mname;
    int disguise_type;
	int ch;

    /*
     * Find the monster we want to fight
     */
    if ((tp = moat(mp->y, mp->x)) == NULL)
	{
#ifdef MASTER
		debug("Fight what @ %d,%d", mp->y, mp->x);
#endif
		return FALSE;
	}
    /*
     * Since we are fighting, things are not quiet so no healing takes
     * place.
     */
    count = 0;
    quiet = 0;
    runto(mp);
    /*
     * Let him know it was really a xeroc (if it was one).
     */
    ch = '\0';
    disguise_type = monster_mode == MONSTER_MODE_52 ? 'M' : 'X';
    if (tp->t_type == disguise_type && tp->t_disguise != disguise_type
        && !on(player, ISBLIND))
    {
	tp->t_disguise = disguise_type;
	if (on(player, ISHALU)) {
	    ch = rnd(26) + 'A';
	    mvaddch2(tp->t_pos.y, tp->t_pos.x, ch);
	}
	if (monster_mode == MONSTER_MODE_148)
	{
	    /* DOS 1.48: a thrown attack only reveals a xeroc, while a
	     * melee attack reports it and continues with the blow. */
	    if (thrown)
		return FALSE;
	    msg(choose_str(
		JSTR("しまった！そいつは汚い生き物だ！", "heavy!  That's a nasty critter!"),
		JSTR("待て！そいつはゼロックだ！", "wait!  That's a xeroc!")));
	}
	else if (monster_mode == MONSTER_MODE_52)
	{
	    /* Rogue 5.2 spends a melee turn silently revealing a mimic;
	     * a thrown attack reports it and then continues. */
	    if (!thrown)
		return FALSE;
	    msg(choose_str(
		JSTR("しまった！そいつは汚い生き物だ！", "heavy!  That's a nasty critter!"),
		JSTR("待て！そいつはミミックだ！", "wait!  That's a mimic!")));
	}
	else
	{
	    /* Rogue 5.4 reports a xeroc on either kind of attack.  A melee
	     * attack ends after the reveal; a thrown attack continues. */
	    msg(choose_str(
		JSTR("しまった！そいつは汚い生き物だ！", "heavy!  That's a nasty critter!"),
		JSTR("待て！そいつはゼロックだ！", "wait!  That's a xeroc!")));
	    if (!thrown)
		return FALSE;
	}
    }
    mname = set_mname(tp);
    did_hit = FALSE;
    has_hit = (terse && !to_death);
    if (roll_em(&player, tp, weap, thrown) ||
	(weap != NULL && weap->o_type == POTION))
    {
	did_hit = FALSE;
	if (thrown)
	    thunk(weap, mname, terse);
	else
	    hit(NULL, mname, terse);
	if (weap != NULL && weap->o_type == POTION)
	{
	    th_effect(weap, tp);
	    if (!thrown)
	    {
		THING *potion = weap;
		int discardit = (potion->o_count == 1);

		/* DOS 1.48: a wielded potion shatters on contact, applies
		 * the same effect as a thrown potion, consumes one flask,
		 * and leaves the player empty-handed.  Use leave_pack() so
		 * pack counts and pack-letter bookkeeping stay consistent. */
		potion = leave_pack(potion, FALSE, FALSE);
		cur_weapon = NULL;
		if (discardit)
		    discard(potion);
	    }
	}
	if (on(player, CANHUH))
	{
	    did_hit = TRUE;
	    tp->t_flags |= ISHUH;
	    player.t_flags &= ~CANHUH;
	    endmsg();
	    has_hit = FALSE;
	    msg(JSTR("手の%sの輝きが消えた。", "your hands stop glowing %s"), pick_color(JSTR("赤色", "red")));
	}
	if (tp->t_stats.s_hpt <= 0)
	    killed(tp, TRUE);
	else if (did_hit && !on(player, ISBLIND))
	    msg(JSTR("%sは頭が混乱した。", "%s appears confused"), mname);
	did_hit = TRUE;
    }
    else
    {
	if (thrown)
	    bounce(weap, mname, terse);
	else
	    miss(NULL, mname, terse);
	if (monster_mode == MONSTER_MODE_148 && tp->t_type == 'S' && rnd(100) > 25)
	    slime_split(tp);
    }
    return did_hit;
}

/*
 * attack:
 *	The monster attacks the player
 */
int
attack(THING *mp)
{
    const char *mname;
    int oldhp;
    int disguise_type;
    int silent_hit_type;
    int silent_miss_type;

    running = FALSE;
    count = 0;
    quiet = 0;
    if (to_death && !on(*mp, ISTARGET))
    {
        to_death = FALSE;
        kamikaze = FALSE;
    }
    disguise_type = monster_mode == MONSTER_MODE_52 ? 'M' : 'X';
    if (mp->t_type == disguise_type && mp->t_disguise != disguise_type
        && !on(player, ISBLIND))
    {
        mp->t_disguise = disguise_type;
        if (on(player, ISHALU))
            mvaddch2(mp->t_pos.y, mp->t_pos.x, rnd(26) + 'A');
    }
    mname = set_mname(mp);
    oldhp = pstats.s_hpt;
    silent_hit_type = monster_mode == MONSTER_MODE_54 ? 'I' :
        (monster_mode == MONSTER_MODE_52 ? 'E' : 0);
    silent_miss_type = monster_mode == MONSTER_MODE_52 ? 'E' : 'I';

    if (roll_em(mp, &player, NULL, FALSE))
    {
        if (mp->t_type != silent_hit_type)
        {
            if (has_hit)
                addmsg(JSTR("", ".  "));
            hit(mname, NULL, FALSE);
        }
        else if (has_hit)
            endmsg();
        has_hit = FALSE;
        if (pstats.s_hpt <= 0)
            death(mp->t_type);
        else if (!kamikaze)
        {
            oldhp -= pstats.s_hpt;
            if (oldhp > max_hit)
                max_hit = oldhp;
            if (pstats.s_hpt <= max_hit)
                to_death = FALSE;
        }

        if (!on(*mp, ISCANC))
        {
            /* Armor corrosion: aquator in 5.4/1.48, rust monster in 5.2. */
            if ((monster_mode == MONSTER_MODE_52 && mp->t_type == 'R')
                || (monster_mode != MONSTER_MODE_52 && mp->t_type == 'A'))
                monster_rust_armor(cur_armor);

            /* Contact paralysis/freezing differs between 5.4 and 5.2. */
            if (monster_mode == MONSTER_MODE_54 && mp->t_type == 'I')
            {
                player.t_flags &= ~ISRUN;
                if (!no_command)
                {
                    if (jrogue_lang_is_japanese)
                    {
                        if (!terse)
                            addmsg("%sの攻撃で", mname);
                        addmsg("体が凍りついた。");
                    }
                    else
                    {
                        addmsg("you are frozen");
                        if (!terse)
                            addmsg(" by the %s", mname);
                    }
                    endmsg();
                }
                no_command += rnd(2) + 2;
                if (no_command > BORE_LEVEL)
                    death('h');
            }
            else if (monster_mode == MONSTER_MODE_52 && mp->t_type == 'E')
            {
                if (!on(player, ISBLIND))
                {
                    player.t_flags &= ~ISRUN;
                    if (!no_command)
                    {
                        addmsg(JSTR("浮遊する目に見つめられ、身動きできなくなった。",
                                    "you are transfixed"));
                        if (!terse && !jrogue_lang_is_japanese)
                            addmsg(" by the gaze of the floating eye");
                        endmsg();
                    }
                    no_command += rnd(2) + 2;
                }
            }
            else if (monster_mode == MONSTER_MODE_148 && mp->t_type == 'I')
            {
                if (no_command > 1)
                    no_command--;
            }

            /* Poison: giant ant in 5.2, rattlesnake in 5.4/1.48. */
            if ((monster_mode == MONSTER_MODE_52 && mp->t_type == 'A')
                || (monster_mode != MONSTER_MODE_52 && mp->t_type == 'R'))
            {
                if (!save(VS_POISON))
                {
                    if (!ISWEARING(R_SUSTSTR))
                    {
                        chg_str(-1);
                        if (monster_mode == MONSTER_MODE_52)
                            msg(terse ? JSTR("刺されて、力が弱くなった。", "a sting has weakened you") :
                                JSTR("腕を刺されて、力が弱くなったようだ。",
                                     "you feel a sting in your arm and now feel weaker"));
                        else
                            msg(terse ? JSTR("咬まれて、力が弱くなった。", "a bite has weakened you") :
                                JSTR("足を咬まれて、力が弱くなったようだ。",
                                     "you feel a bite in your leg and now feel weaker"));
                    }
                    else if (monster_mode == MONSTER_MODE_52 || !to_death)
                    {
                        if (monster_mode == MONSTER_MODE_52)
                            msg(terse ? JSTR("刺されたが、何ともない。", "sting has no effect") :
                                JSTR("刺されて、ほんの一瞬だけ力が弱くなった。",
                                     "a sting momentarily weakens you"));
                        else
                            msg(terse ? JSTR("咬まれたが、何ともない。", "bite has no effect") :
                                JSTR("咬まれて、ほんの一瞬だけ力が弱くなった。",
                                     "a bite momentarily weakens you"));
                    }
                }
            }

            if (mp->t_type == 'W' || mp->t_type == 'V')
            {
                if (rnd(100) < (mp->t_type == 'W' ? 15 : 30))
                {
                    int fewer;
                    if (mp->t_type == 'W')
                    {
                        if (pstats.s_exp == 0)
                            death('W');
                        if (--pstats.s_lvl == 0)
                        {
                            pstats.s_exp = 0;
                            pstats.s_lvl = 1;
                        }
                        else
                            pstats.s_exp = e_levels[pstats.s_lvl-1]+1;
                        fewer = roll(1, 10);
                    }
                    else
                        fewer = roll(1, monster_mode == MONSTER_MODE_54 ? 3 : 5);
                    pstats.s_hpt -= fewer;
                    max_hp -= fewer;
                    if (pstats.s_hpt <= 0)
                        pstats.s_hpt = 1;
                    if (max_hp <= 0)
                        death(mp->t_type);
                    msg(JSTR("急に弱くなったようだ。", "you suddenly feel weaker"));
                }
            }

            if (mp->t_type == 'F' && !monster_is_levitating(mp))
            {
                player.t_flags |= ISHELD;
                if (monster_mode == MONSTER_MODE_148)
                    snprintf(mp->t_stats.s_dmg, sizeof mp->t_stats.s_dmg,
                        "%dx1", ++vf_hit);
                else
                    snprintf(monsters['F'-'A'].m_stats.s_dmg,
                        sizeof monsters['F'-'A'].m_stats.s_dmg,
                        "%dx1", ++vf_hit);
                if (monster_mode == MONSTER_MODE_54 && --pstats.s_hpt <= 0)
                    death('F');
            }

            if (mp != NULL && mp->t_type == 'L'
                && !monster_is_levitating(mp))
            {
                int lastpurse = purse;
                purse -= GOLDCALC;
                if (!save(VS_MAGIC))
                    purse -= GOLDCALC + GOLDCALC + GOLDCALC + GOLDCALC;
                if (purse < 0)
                    purse = 0;
                remove_mon(&mp->t_pos, mp, FALSE);
                mp = NULL;
                if (purse != lastpurse)
                    msg(JSTR("財布が軽くなった気がするぞ。", "your purse feels lighter"));
            }

            if (mp != NULL && mp->t_type == 'N'
                && !monster_is_levitating(mp))
            {
                THING *obj, *steal = NULL;
                int nobj;
                for (nobj = 0, obj = pack; obj != NULL; obj = next(obj))
                    if (obj != cur_armor && obj != cur_weapon
                        && obj != cur_ring[LEFT] && obj != cur_ring[RIGHT]
                        && is_magic(obj) && rnd(++nobj) == 0)
                        steal = obj;
                if (steal != NULL)
                {
                    remove_mon(&mp->t_pos, moat(mp->t_pos.y, mp->t_pos.x), FALSE);
                    mp = NULL;
                    if (monster_mode == MONSTER_MODE_52)
                    {
                        /* Keep Rogue 5.2's one-item theft rule, but retain the
                         * decremented count in a non-grouped stack. */
                        inpack--;
                        if (steal->o_count > 1 && steal->o_group == 0)
                        {
                            int remaining_count = --steal->o_count;
                            steal->o_count = 1;
                            msg(JSTR("彼女は%sを盗んでいった！", "she stole %s!"),
                                inv_name(steal, TRUE));
                            steal->o_count = remaining_count;
                        }
                        else
                        {
                            detach(pack, steal);
                            pack_used[steal->o_packch - 'a'] = FALSE;
                            msg(JSTR("彼女は%sを盗んでいった！", "she stole %s!"),
                                inv_name(steal, TRUE));
                            discard(steal);
                        }
                    }
                    else
                    {
                        steal = leave_pack(steal, TRUE, FALSE);
                        if (steal != NULL)
                        {
                            msg(JSTR("彼女は%sを盗んでいった！", "she stole %s!"),
                                inv_name(steal, TRUE));
                            discard(steal);
                        }
                    }
                }
            }
        }
    }
    else if (mp->t_type != silent_miss_type)
    {
        if (has_hit)
        {
            addmsg(JSTR("", ".  "));
            has_hit = FALSE;
        }
        if (mp->t_type == 'F')
        {
            pstats.s_hpt -= vf_hit;
            if (pstats.s_hpt <= 0)
                death(mp->t_type);
        }
        miss(mname, NULL, FALSE);
    }
    count = 0;
    status();
    return mp == NULL ? -1 : 0;
}

/*
 * set_mname:
 *	return the monster name for the given monster
 */
const char *
set_mname(const THING *tp)
{
    int ch;
    const char *mname;
    static char tbuf[MAXSTR] = { 't', 'h', 'e', ' ' };

    if (!see_monst(tp) && !on(player, SEEMONST))
	return (terse ? JSTR("何か", "it") : JSTR("何者か", "something"));
    else if (on(player, ISHALU))
    {
	move(tp->t_pos.y, tp->t_pos.x);
	ch = toascii(jrogue_mvinch_char(tp->t_pos.y, tp->t_pos.x));
	if (!isupper(ch))
	    ch = rnd(26);
	else
	    ch -= 'A';
	mname = monsters[ch].m_name;
    }
    else
	mname = monsters[tp->t_type - 'A'].m_name;
    jrogue_strlcpy(tbuf, mname, sizeof tbuf);
    return tbuf;
}

/*
 * swing:
 *	Returns true if the swing hits
 */
int
swing(int at_lvl, int op_arm, int wplus)
{
    int res = rnd(20);
    int need = (20 - at_lvl) - op_arm;

    return (res + wplus >= need);
}

/*
 * roll_em:
 *	Roll several attacks
 */
int
roll_em(const THING *thatt, THING *thdef, const THING *weap, int hurl)
{
    const struct stats *att;
    struct stats *def;
    const char *cp;
    int ndice, nsides, def_arm;
    int did_hit = FALSE;
    int hplus;
    int dplus;
    int damage;

    att = &thatt->t_stats;
    def = &thdef->t_stats;
    if (weap == NULL)
    {
	cp = att->s_dmg;
	dplus = 0;
	hplus = 0;
    }
    else
    {
	hplus = (weap == NULL ? 0 : weap->o_hplus);
	dplus = (weap == NULL ? 0 : weap->o_dplus);
	if (weap->o_enemy != 0 && thdef->t_type == weap->o_enemy)
	{
	    hplus += 4;
	    dplus += 4;
	}
	if (weap == cur_weapon)
	{
	    if (ISRING(LEFT, R_ADDDAM))
		dplus += cur_ring[LEFT]->o_arm;
	    else if (ISRING(LEFT, R_ADDHIT))
		hplus += cur_ring[LEFT]->o_arm;
	    if (ISRING(RIGHT, R_ADDDAM))
		dplus += cur_ring[RIGHT]->o_arm;
	    else if (ISRING(RIGHT, R_ADDHIT))
		hplus += cur_ring[RIGHT]->o_arm;
	}
	cp = weap->o_damage;
	if (hurl)
	{
	    if ((weap->o_flags&ISMISL) && cur_weapon != NULL &&
	      cur_weapon->o_which == weap->o_launch)
	    {
		cp = weap->o_hurldmg;
		hplus += cur_weapon->o_hplus;
		dplus += cur_weapon->o_dplus;
	    }
	    else if (weap->o_launch < 0)
		cp = weap->o_hurldmg;
	}
    }
    /*
     * If the creature being attacked is not running (alseep or held)
     * then the attacker gets a plus four bonus to hit.
     */
    if (!on(*thdef, ISRUN))
	hplus += 4;
    def_arm = def->s_arm;
    if (def == &pstats)
    {
	if (cur_armor != NULL)
	    def_arm = cur_armor->o_arm;
	if (ISRING(LEFT, R_PROTECT))
	    def_arm -= cur_ring[LEFT]->o_arm;
	if (ISRING(RIGHT, R_PROTECT))
	    def_arm -= cur_ring[RIGHT]->o_arm;
    }
    while(cp != NULL && *cp != '\0')
    {
	ndice = atoi(cp);
	if ((cp = strchr(cp, 'x')) == NULL)
	    break;
	nsides = atoi(++cp);
	if (swing(att->s_lvl, def_arm, hplus + str_plus[att->s_str]))
	{
	    int proll;

	    proll = roll(ndice, nsides);
#ifdef MASTER
	    if (ndice + nsides > 0 && proll <= 0)
		debug("Damage for %dx%d came out %d, dplus = %d, add_dam = %d, def_arm = %d", ndice, nsides, proll, dplus, add_dam[att->s_str], def_arm);
#endif
	    damage = dplus + proll + add_dam[att->s_str];
	    /* Hybrid Edition halves incoming combat damage before level 2 in every monster ruleset. */
	    if (thdef == &player && max_level == 1)
		damage = (damage + 1) / 2;
	    def->s_hpt -= max(0, damage);
	    did_hit = TRUE;
	}
	if ((cp = strchr(cp, '/')) == NULL)
	    break;
	cp++;
    }
    return did_hit;
}

/*
 * prname:
 *	The print name of a combatant
 */

static char *
prname(const char *mname, int upper)
{
    static char tbuf[MAXSTR];

    *tbuf = '\0';
    if (jrogue_lang_is_japanese)
    {
	if (mname == 0)
	    jrogue_strlcpy(tbuf, "あなた", sizeof tbuf); 
	else
	    jrogue_strlcpy(tbuf, mname, sizeof tbuf);
    }
    else
    {
	if (mname == 0)
	    jrogue_strlcpy(tbuf, "you", sizeof tbuf);
	else
	    jrogue_strlcpy(tbuf, mname, sizeof tbuf);
	if (upper)
	    *tbuf = (char) toupper(*tbuf);
    }
    return tbuf;
}

/*
 * thunk:
 *	A missile hits a monster
 */
void
thunk(const THING *weap, const char *mname, int noend)
{
    if (to_death)
	return;

    if (jrogue_lang_is_japanese)
    {
	if (weap->o_type == WEAPON)
	    addmsg("%sは", weap_info[weap->o_which].oi_name);
	addmsg("%s", mname);
	addmsg("に命中した。");
    }
    else
    {
	if (weap->o_type == WEAPON)
	    addmsg("the %s hits ", weap_info[weap->o_which].oi_name);
	else
	    addmsg("you hit ");
	addmsg("%s", mname);
    }
    if (!noend)
	endmsg();
}

/*
 * hit:
 *	Print a message to indicate a successful hit
 */
void
hit(const char *er, const char *ee, int noend)
{
    int i;
    const char *s;

    if (to_death)
	return;

    if (jrogue_lang_is_japanese)
    {
	addmsg("%s", prname(er, TRUE));
	if (terse)
	    s = "の攻撃は命中した。";
	else
	{
	    addmsg("は%sに", prname(ee, FALSE));
	    i = rnd(4);
	    if (er != NULL)
		i += 4;
	    s = h_names[i];
	}
	addmsg("%s", s);
    }
    else
    {
	addmsg("%s", prname(er, TRUE));
	if (terse)
	    s = " hit";
	else
	{
	    i = rnd(4);
	    if (er != NULL)
		i += 4;
	    s = h_names[i];
	}
	addmsg("%s", s);
	if (!terse)
	    addmsg("%s", prname(ee, FALSE));
    }
    if (!noend)
	endmsg();
}

/*
 * miss:
 *	Print a message to indicate a poor swing
 */
void
miss(const char *er, const char *ee, int noend)
{
    int i;

    if (to_death)
	return;

    if (jrogue_lang_is_japanese)
    {
	addmsg("%sは", prname(er, TRUE));
	if (!terse)
	    addmsg("%sに", prname(ee, FALSE));
	if (terse)
	    i = 0;
	else
	    i = rnd(4);
	if (er != NULL)
	    i += 4;
	addmsg("%s", m_names[i]);
    }
    else
    {
	addmsg("%s", prname(er, TRUE));
	if (terse)
	    i = 0;
	else
	    i = rnd(4);
	if (er != NULL)
	    i += 4;
	addmsg("%s", m_names[i]);
	if (!terse)
	    addmsg(" %s", prname(ee, FALSE));
    }
    if (!noend)
	endmsg();
}

/*
 * bounce:
 *	A missile misses a monster
 */
void
bounce(const THING *weap, const char *mname, int noend)
{
    if (to_death)
	return;

    if (jrogue_lang_is_japanese)
    {
	if (weap->o_type == WEAPON)
	    addmsg("%sはそれて、", weap_info[weap->o_which].oi_name);
	addmsg("%s", mname);
	addmsg("には当たらなかった。");
    }
    else
    {
	if (weap->o_type == WEAPON)
	    addmsg("the %s misses ", weap_info[weap->o_which].oi_name);
	else
	    addmsg("you missed ");
	addmsg("%s", mname);
    }
    if (!noend)
	endmsg();
}


/*
 * remove_mon:
 *	Remove a monster from the screen
 */
void
remove_mon(const coord *mp, THING *tp, int waskill)
{
    THING *obj, *nexti;

    for (obj = tp->t_pack; obj != NULL; obj = nexti)
    {
	nexti = next(obj);
	obj->o_pos = tp->t_pos;
	detach(tp->t_pack, obj);
	if (waskill)
	    fall(obj, FALSE);
	else
	    discard(obj);
    }
    moat(mp->y, mp->x) = NULL;
    mvaddch2(mp->y, mp->x, tp->t_oldch);
    detach(mlist, tp);
    if (on(*tp, ISTARGET))
    {
	kamikaze = FALSE;
	to_death = FALSE;
    }
    discard(tp);
}

/*
 * killed:
 *	Called to put a monster to death
 */
void
killed(THING *tp, int pr)
{
    const char *mname;

    pstats.s_exp += tp->t_stats.s_exp;

    /*
     * If the monster was a venus flytrap, un-hold him
     */
    switch (tp->t_type)
    {
	case 'F':
	    player.t_flags &= ~ISHELD;
	    jrogue_restore_fungus_damage();
	when 'L':
	{
	    THING *gold;

	    /* A leprechaun may die outside a valid room or passage.  Do not
	     * dereference t_room if roomin() could not resolve its position.
	     * DOS 1.48 deliberately drops gold without calling fallpos(). */
	    if (monster_mode == MONSTER_MODE_148
	        || (tp->t_room != NULL
	            && fallpos(&tp->t_pos, &tp->t_room->r_gold)
	            && (monster_mode == MONSTER_MODE_52 || level >= max_level)))
	    {
		gold = new_item();
		if (gold != NULL)
		{
		    gold->o_type = GOLD;
		    gold->o_goldval = GOLDCALC;
		    if (save(VS_MAGIC))
			gold->o_goldval += GOLDCALC + GOLDCALC
				       + GOLDCALC + GOLDCALC;
		    attach(tp->t_pack, gold);
		}
	    }
	}
    }
    /*
     * Get rid of the monster.
     */
    mname = set_mname(tp);
    remove_mon(&tp->t_pos, tp, TRUE);
    if (pr)
    {
if (jrogue_lang_is_japanese)
	{
	    if (has_hit)
	    {
		addmsg("");
		has_hit = FALSE;
	    }
	    else
	    {
		if (!terse)
		    addmsg("あなたは");
	    }
	    msg("%sを倒した。", mname);
	}
	else
	{
	    if (has_hit)
	    {
		addmsg(".  Defeated ");
		has_hit = FALSE;
	    }
	    else
	    {
		if (!terse)
		    addmsg("you have ");
		addmsg("defeated ");
	    }
	    msg("%s", mname);
	}
    }
    /*
     * Do adjustments if he went up a level
     */
    check_level();
}
