/*
 * File with various monster functions in it
 *
 * @(#)monsters.c	4.46 (Berkeley) 02/05/99
 *
 * Rogue: Exploring the Dungeons of Doom
 * Copyright (C) 1980-1983, 1985, 1999 Michael Toy, Ken Arnold and Glenn Wichman
 * All rights reserved.
 *
 * See the file LICENSE.TXT for full copyright and licensing information.
 */

#include <curses.h>
#include <string.h>
#include "rogue.h"
#include <ctype.h>

/*
 * Hybrid monster rule-set data.  The original Rogue 5.4 monsters[] base
 * table remains in extern.c; selectable DOS 1.48/Rogue 5.2 statistics,
 * names and colors live with the monster behavior that uses them here.
 */
#define ___ 1
#define XX 10
struct monster_spec {
    int carry;
    int flags;
    struct stats stats;
};

static const struct monster_spec monster_specs_54[26] = {
{0,ISMEAN,{XX,20,5,2,___,"0x0/0x0",0}}, {0,ISFLY,{XX,1,1,3,___,"1x2",0}},
{15,0,{XX,17,4,4,___,"1x2/1x5/1x5",0}}, {100,ISMEAN,{XX,5000,10,-1,___,"1x8/1x8/3x10",0}},
{0,ISMEAN,{XX,2,1,7,___,"1x2",0}}, {0,ISMEAN,{XX,80,8,3,___,"0x0",0}},
{20,ISMEAN|ISFLY|ISREGEN,{XX,2000,13,2,___,"4x3/3x5",0}}, {0,ISMEAN,{XX,3,1,5,___,"1x8",0}},
{0,0,{XX,5,1,9,___,"0x0",0}}, {70,0,{XX,3000,15,6,___,"2x12/2x4",0}},
{0,ISMEAN|ISFLY,{XX,1,1,7,___,"1x4",0}}, {0,0,{XX,10,3,8,___,"1x1",0}},
{40,ISMEAN,{XX,200,8,2,___,"3x4/3x4/2x5",0}}, {100,0,{XX,37,3,9,___,"0x0",0}},
{15,ISGREED,{XX,5,1,6,___,"1x8",0}}, {0,ISINVIS,{XX,120,8,3,___,"4x4",0}},
{0,ISMEAN,{XX,15,3,3,___,"1x5/1x5",0}}, {0,ISMEAN,{XX,9,2,3,___,"1x6",0}},
{0,ISMEAN,{XX,2,1,5,___,"1x3",0}}, {50,ISREGEN|ISMEAN,{XX,120,6,4,___,"1x8/1x8/2x6",0}},
{0,ISMEAN,{XX,190,7,-2,___,"1x9/1x9/2x9",0}}, {20,ISREGEN|ISMEAN,{XX,350,8,1,___,"1x10",0}},
{0,0,{XX,55,5,4,___,"1x6",0}}, {30,0,{XX,100,7,7,___,"4x4",0}},
{30,0,{XX,50,4,6,___,"1x6/1x6",0}}, {0,ISMEAN,{XX,6,2,8,___,"1x8",0}}
};

static const struct monster_spec monster_specs_148[26] = {
{0,ISMEAN,{XX,20,5,2,___,"0x0/0x0",0}}, {0,ISFLY,{XX,1,1,3,___,"1x2",0}},
{15,0,{XX,25,4,4,___,"1x6/1x6",0}}, {100,ISMEAN,{XX,6800,10,-1,___,"1x8/1x8/3x10",0}},
{0,ISMEAN,{XX,2,1,7,___,"1x2",0}}, {0,ISMEAN,{XX,80,8,3,___,"0x0",0}},
{20,ISMEAN|ISFLY|ISREGEN,{XX,2000,13,2,___,"4x3/3x5/4x3",0}}, {0,ISMEAN,{XX,3,1,5,___,"1x8",0}},
{0,ISMEAN,{XX,15,1,9,___,"1x2",0}}, {70,0,{XX,4000,15,6,___,"2x12/2x4",0}},
{0,ISMEAN|ISFLY,{XX,1,1,7,___,"1x4",0}}, {64,0,{XX,10,3,8,___,"1x2",0}},
{40,ISMEAN,{XX,200,8,2,___,"3x4/3x4/2x5",0}}, {100,0,{XX,37,3,9,___,"0x0",0}},
{15,ISGREED,{XX,5,1,6,___,"1x8",0}}, {0,ISINVIS,{XX,120,8,3,___,"4x4",0}},
{30,ISMEAN,{XX,32,3,2,___,"1x2/1x2/1x4",0}}, {0,ISMEAN,{XX,9,2,3,___,"1x6",0}},
{0,ISMEAN,{XX,1,2,8,___,"1x3",0}}, {50,ISREGEN|ISMEAN,{XX,120,6,4,___,"1x8/1x8/2x6",0}},
{0,ISMEAN,{XX,190,7,-2,___,"1x3/1x3/1x3/4x6",0}}, {20,ISREGEN|ISMEAN,{XX,350,8,1,___,"1x10",0}},
{0,0,{XX,55,5,4,___,"1x6",0}}, {30,0,{XX,100,7,7,___,"3x4",0}},
{30,0,{XX,50,4,6,___,"1x6/1x6",0}}, {0,ISMEAN,{XX,6,2,8,___,"1x8",0}}
};

static const struct monster_spec monster_specs_52[26] = {
{0,ISMEAN,{XX,9,2,3,___,"1x6",0}}, {0,0,{XX,1,1,3,___,"1x2",0}},
{15,0,{XX,15,4,4,___,"1x6/1x6",0}}, {100,ISMEAN,{XX,6800,10,-1,___,"1x8/1x8/3x10",0}},
{0,0,{XX,5,1,9,___,"0x0",0}}, {0,ISMEAN,{XX,80,8,3,___,"0x0",0}},
{10,0,{XX,7,1,5,___,"1x6",0}}, {0,ISMEAN,{XX,3,1,5,___,"1x8",0}},
{0,ISINVIS,{XX,120,8,3,___,"4x4",0}}, {0,ISMEAN,{XX,2,1,7,___,"1x2",0}},
{0,ISMEAN,{XX,1,1,7,___,"1x4",0}}, {0,0,{XX,10,3,8,___,"1x1",0}},
{30,0,{XX,100,7,7,___,"3x4",0}}, {100,0,{XX,37,3,9,___,"0x0",0}},
{15,ISGREED,{XX,5,1,6,___,"1x8",0}}, {70,0,{XX,4000,15,6,___,"2x12/2x4",0}},
{30,ISMEAN,{XX,32,3,2,___,"1x2/1x2/1x4",0}}, {0,ISMEAN,{XX,20,5,2,___,"0x0/0x0",0}},
{0,ISMEAN,{XX,2,1,5,___,"1x3",0}}, {50,ISREGEN|ISMEAN,{XX,120,6,4,___,"1x8/1x8/2x6",0}},
{40,ISMEAN,{XX,200,8,2,___,"3x4/3x4/2x5",0}}, {20,ISREGEN|ISMEAN,{XX,350,8,1,___,"1x10",0}},
{0,0,{XX,55,5,4,___,"1x6",0}}, {0,ISMEAN,{XX,190,7,-2,___,"1x3/1x3/1x3/4x6",0}},
{30,0,{XX,50,4,6,___,"1x6/1x6",0}}, {0,ISMEAN,{XX,6,2,8,___,"1x8",0}}
};

/*
 * Monster foreground colors for the three selectable rule sets.
 * Pair numbers 15 through 40 correspond to monster letters A through Z.
 * Unchanged monsters retain the Rogue 5.4 palette; only monsters whose
 * identity changes in DOS 1.48 or Rogue 5.2 receive a ruleset-specific color.
 */
#define MONSTER_COLOR_PAIR_BASE 15

static const int monster_colors_54[26] = {
     14, 144, 223,  46, 130,  70, 252, 108,  15, 112, 166,  49, 207,
    123, 153,  20, 189, 214,  34, 131, 245,  33,  59, 160, 117,  99
};

static const int monster_colors_148[26] = {
     14, 144, 223,  46, 130,  70, 252, 108, 117, 112, 166,  49, 207,
    123, 153,  20, 189, 214,  75, 131, 178,  33,  59, 160, 117,  99
};

static const int monster_colors_52[26] = {
    244, 144, 223,  46, 196, 141,  70, 108, 252, 130, 160,  49, 126,
    123, 153, 165, 112, 167,  34, 131, 138,  33,  59, 136, 117,  99
};

#undef ___
#undef XX

static const char *const monster_names54_ja[26] = {
    "水の怪物", "こうもり", "ケンタウロス", "ドラゴン", "エミュー", "ハエトリグサ",
    "グリフィン", "ホブゴブリン", "氷の怪物", "ジャバウォック", "はやぶさ",
    "レプラコーン", "メデューサ", "ニンフ", "オーク", "幽霊", "半シマウマ",
    "がらがらへび", "へび", "トロル", "黒ユニコーン", "ヴァンパイア",
    "死霊", "ゼロック", "イエティ", "ゾンビ"
};
static const char *const monster_names54_en[26] = {
    "aquator", "bat", "centaur", "dragon", "emu", "venus flytrap", "griffin",
    "hobgoblin", "ice monster", "jabberwock", "kestrel", "leprechaun", "medusa",
    "nymph", "orc", "phantom", "quagga", "rattlesnake", "snake", "troll",
    "black unicorn", "vampire", "wraith", "xeroc", "yeti", "zombie"
};
static const char *const monster_names148_ja[26] = {
    "水の怪物", "こうもり", "ケンタウロス", "ドラゴン", "エミュー", "ハエトリグサ",
    "グリフィン", "ホブゴブリン", "氷の怪物", "ジャバウォック", "はやぶさ",
    "レプラコーン", "メデューサ", "ニンフ", "オーク", "幽霊", "半シマウマ",
    "がらがらへび", "スライム", "トロル", "ウル＝ヴァイル", "ヴァンパイア",
    "死霊", "ゼロック", "イエティ", "ゾンビ"
};
static const char *const monster_names148_en[26] = {
    "aquator", "bat", "centaur", "dragon", "emu", "venus flytrap", "griffin",
    "hobgoblin", "ice monster", "jabberwock", "kestrel", "leprechaun", "medusa",
    "nymph", "orc", "phantom", "quagga", "rattlesnake", "slime", "troll",
    "ur-vile", "vampire", "wraith", "xeroc", "yeti", "zombie"
};
static const char *const monster_names52_ja[26] = {
    "巨大アリ", "こうもり", "ケンタウロス", "ドラゴン", "浮遊する目", "菫の大キノコ",
    "ノーム", "ホブゴブリン", "見えざる追手", "ジャッカル", "コボルド",
    "レプラコーン", "ミミック", "ニンフ", "オーク", "紫の巨虫", "小悪魔",
    "さびの怪物", "へび", "トロル", "褐色の大あご虫", "ヴァンパイア",
    "死霊", "ゾーン", "イエティ", "ゾンビ"
};
static const char *const monster_names52_en[26] = {
    "giant ant", "bat", "centaur", "dragon", "floating eye", "violet fungi",
    "gnome", "hobgoblin", "invisible stalker", "jackal", "kobold", "leprechaun",
    "mimic", "nymph", "orc", "purple worm", "quasit", "rust monster", "snake",
    "troll", "umber hulk", "vampire", "wraith", "xorn", "yeti", "zombie"
};

/*
 * jrogue_monster_name_for_mode:
 * Return a language-specific monster name without changing the active ruleset.
 */
const char *
jrogue_monster_name_for_mode(int mode, int index)
{
    const char *const *names;

    if (index < 0 || index >= 26)
        return JSTR("怪物", "monster");

    if (mode == MONSTER_MODE_148)
        names = jrogue_lang_is_japanese ? monster_names148_ja : monster_names148_en;
    else if (mode == MONSTER_MODE_52)
        names = jrogue_lang_is_japanese ? monster_names52_ja : monster_names52_en;
    else
        names = jrogue_lang_is_japanese ? monster_names54_ja : monster_names54_en;

    return names[index];
}

/*
 * jrogue_apply_monster_names:
 * Apply the language-specific names for the selected monster rule set.
 */
void
jrogue_apply_monster_names(void)
{
    int i;

    for (i = 0; i < 26; i++)
        monsters[i].m_name = jrogue_monster_name_for_mode(monster_mode, i);
}

/*
 * jrogue_monster_ruleset_name:
 *	Return the display name of the currently active monster rule set.
 */
const char *
jrogue_monster_ruleset_name(void)
{
    if (monster_mode == MONSTER_MODE_148)
        return JSTR("DOS 1.48", "DOS Rogue 1.48");
    if (monster_mode == MONSTER_MODE_52)
        return JSTR("5.2", "Rogue 5.2");
    return JSTR("5.4", "Rogue 5.4");
}

/*
 * jrogue_apply_monster_colors:
 * Apply the A-Z monster palette for the selected rule set.  Reinitialize
 * active curses pairs as well as updating the table used at startup.
 */
void
jrogue_apply_monster_colors(void)
{
    const int *colors;
    int i, pair;

    if (monster_mode == MONSTER_MODE_148)
        colors = monster_colors_148;
    else if (monster_mode == MONSTER_MODE_52)
        colors = monster_colors_52;
    else
        colors = monster_colors_54;

    for (i = 0; i < 26; i++)
    {
        pair = MONSTER_COLOR_PAIR_BASE + i;
        fcolor[pair] = colors[i];
        if (stdscr != NULL && has_colors())
            init_pair((short)pair, (short)fcolor[pair], (short)bcolor[pair]);
    }
}

/*
 * jrogue_apply_monster_mode:
 *	Replace all monster statistics, carrying chances and flags with the
 *	selected Rogue 5.4, DOS 1.48 or Rogue 5.2 rule set.
 */
void
jrogue_apply_monster_mode(void)
{
    const struct monster_spec *specs;
    int i;

    if (monster_mode == MONSTER_MODE_148)
        specs = monster_specs_148;
    else if (monster_mode == MONSTER_MODE_52)
        specs = monster_specs_52;
    else
    {
        monster_mode = MONSTER_MODE_54;
        specs = monster_specs_54;
    }
    for (i = 0; i < 26; i++)
    {
        monsters[i].m_carry = specs[i].carry;
        monsters[i].m_flags = specs[i].flags;
        monsters[i].m_stats = specs[i].stats;
    }
    vf_hit = 0;
    jrogue_apply_monster_colors();
    jrogue_apply_monster_names();
}


/* Monster progressions and wandering lists from each source family. */
static const int lvl_mons_54[] = {
    'K', 'E', 'B', 'S', 'H', 'I', 'R', 'O', 'Z', 'L', 'C', 'Q', 'A',
    'N', 'Y', 'F', 'T', 'W', 'P', 'X', 'U', 'M', 'V', 'G', 'J', 'D'
};
static const int wand_mons_54[] = {
    'K', 'E', 'B', 'S', 'H',   0, 'R', 'O', 'Z',   0, 'C', 'Q', 'A',
      0, 'Y',   0, 'T', 'W', 'P',   0, 'U', 'M', 'V', 'G', 'J',   0
};
static const int lvl_mons_148[] = {
    'K',   0, 'B', 'H', 'I', 'S', 'O', 'R',   0, 'L', 'C', 'A',   0,
    'N', 'Y', 'T', 'W', 'F', 'P',   0, 'G', 'M', 'X', 'V', 'J', 'D'
};
static const int wand_mons_148[] = {
    'K', 'E', 'B', 'H', 'I', 'S', 'O', 'R', 'Z',   0, 'C', 'A', 'Q',
      0, 'Y', 'T', 'W',   0, 'P', 'U', 'G', 'M',   0, 'V', 'J',   0
};
static const int lvl_mons_52[] = {
    'K', 'J', 'B', 'S', 'H', 'E', 'A', 'O', 'Z', 'G', 'L', 'C', 'R',
    'Q', 'N', 'Y', 'T', 'W', 'F', 'I', 'X', 'U', 'M', 'V', 'P', 'D'
};
static const int wand_mons_52[] = {
    'K', 'J', 'B', 'S', 'H',   0, 'A', 'O', 'Z', 'G',   0, 'C', 'R',
    'Q',   0, 'Y', 'T', 'W',   0, 'I', 'X', 'U',   0, 'V', 'P',   0
};

static const int *
active_level_monsters(int wander)
{
    if (monster_mode == MONSTER_MODE_148)
        return wander ? wand_mons_148 : lvl_mons_148;
    if (monster_mode == MONSTER_MODE_52)
        return wander ? wand_mons_52 : lvl_mons_52;
    return wander ? wand_mons_54 : lvl_mons_54;
}

static int
classic_disguise(void)
{
    static const int things[] = {
        GOLD, POTION, SCROLL, STAIRS, WEAPON, ARMOR, RING, STICK
    };

    if (level >= AMULETLEVEL && rnd(9) == 0)
        return AMULET;
    return things[rnd((int)(sizeof things / sizeof things[0]))];
}

static int
mimic_disguise(void)
{
    static const int things[] = {
        GOLD, POTION, SCROLL, STAIRS, WEAPON, ARMOR, RING, STICK, AMULET
    };
    return things[rnd(level > 25 ? 9 : 8)];
}

/* Monster levitation uses high t_flags bits so the effect can survive the
 * existing save/restore format without changing the save record. */
int
monster_levit_turns(const THING *tp)
{
    if (tp == NULL)
        return 0;
    return (tp->t_flags & MONLEVIT_MASK) >> MONLEVIT_SHIFT;
}

int
monster_is_levitating(const THING *tp)
{
    return monster_levit_turns(tp) > 0;
}

void
set_monster_levitation(THING *tp, int turns)
{
    if (tp == NULL)
        return;
    if (turns < 0)
        turns = 0;
    if (turns > 15)
        turns = 15;
    tp->t_flags = (tp->t_flags & ~MONLEVIT_MASK)
        | (turns << MONLEVIT_SHIFT);
}

void
tick_monster_levitation(THING *tp)
{
    int turns;
    const char *mname;
    struct room *rp;

    if (tp == NULL || (turns = monster_levit_turns(tp)) == 0)
        return;
    set_monster_levitation(tp, --turns);
    if (turns == 0)
    {
        if (has_hit)
        {
            endmsg();
            has_hit = FALSE;
        }
        if (see_monst(tp) || on(player, SEEMONST))
        {
            mname = set_mname(tp);
            msg(JSTR("%sは床に降り立った。",
                     "the %s settles back onto the floor"), mname);
        }
        else
            msg(JSTR("何かが床に降り立った。",
                     "something settles back onto the floor"));
        if (on(*tp, ISRUN))
        {
            rp = monster_roomin(&tp->t_pos);
            if (on(*tp, ISGREED) && rp != NULL && rp->r_goldval)
                tp->t_dest = &rp->r_gold;
            else
                tp->t_dest = find_dest(tp);
        }
    }
}

/*
 * randmonster:
 *	Pick a monster with the selected version's depth distribution.
 */
int
randmonster(int wander)
{
    int d;
    const int *mons = active_level_monsters(wander);

    do
    {
        if (monster_mode == MONSTER_MODE_148)
        {
            d = level + (rnd(5) + rnd(6) - 5);
            if (d < 1)
                d = rnd(5) + 1;
            if (d > 26)
                d = rnd(5) + 22;
            d--;
        }
        else if (monster_mode == MONSTER_MODE_52)
        {
            d = level + (rnd(10) - 5);
            if (d < 1)
                d = rnd(5) + 1;
            if (d > 26)
                d = rnd(5) + 22;
            d--;
        }
        else
        {
            d = level + (rnd(10) - 6);
            if (d < 0)
                d = rnd(5);
            if (d > 25)
                d = rnd(5) + 21;
        }
    } while (mons[d] == 0);
    return mons[d];
}

/*
 * new_monster:
 *	Create a monster using the selected table and disguise rules.
 */
void
new_monster(THING *tp, int type, const coord *cp)
{
    struct monster *mp;
    int lev_add;

    if ((lev_add = level - AMULETLEVEL) < 0)
        lev_add = 0;
    attach(mlist, tp);
    tp->t_type = type;
    tp->t_disguise = type;
    tp->t_pos = *cp;
    move(cp->y, cp->x);
    tp->t_oldch = jrogue_mvinch_char(cp->y, cp->x);
    tp->t_room = roomin(cp);
    moat(cp->y, cp->x) = tp;
    mp = &monsters[tp->t_type-'A'];
    tp->t_stats.s_lvl = mp->m_stats.s_lvl + lev_add;
    tp->t_stats.s_maxhp = tp->t_stats.s_hpt = roll(tp->t_stats.s_lvl, 8);
    tp->t_stats.s_arm = mp->m_stats.s_arm - lev_add;
    jrogue_strlcpy(tp->t_stats.s_dmg, mp->m_stats.s_dmg, sizeof tp->t_stats.s_dmg);
    tp->t_stats.s_str = mp->m_stats.s_str;
    tp->t_stats.s_exp = mp->m_stats.s_exp + lev_add * 10 + exp_add(tp);
    tp->t_flags = mp->m_flags;
    if (monster_mode == MONSTER_MODE_54 && level > 29)
        tp->t_flags |= ISHASTE;
    tp->t_turn = TRUE;
    tp->t_pack = NULL;
    if (ISWEARING(R_AGGR))
        runto(cp);
    if (monster_mode == MONSTER_MODE_52 && type == 'M')
        tp->t_disguise = mimic_disguise();
    else if ((monster_mode == MONSTER_MODE_54 ||
              monster_mode == MONSTER_MODE_148) && type == 'X')
        tp->t_disguise = monster_mode == MONSTER_MODE_148 ?
            classic_disguise() : rnd_thing();
}

/* Restore flytrap/fungus damage according to the selected implementation. */
void
jrogue_restore_fungus_damage(void)
{
    THING *tp;

    vf_hit = 0;
    jrogue_strlcpy(monsters['F' - 'A'].m_stats.s_dmg, "0x0",
        sizeof monsters['F' - 'A'].m_stats.s_dmg);
    if (monster_mode == MONSTER_MODE_148)
        for (tp = mlist; tp != NULL; tp = next(tp))
            if (tp->t_type == 'F')
                jrogue_strlcpy(tp->t_stats.s_dmg, "0x0",
                    sizeof tp->t_stats.s_dmg);
}

/*
 * expadd:
 *	Experience to add for this monster's level/hit points.
 */
int
exp_add(const THING *tp)
{
    int mod;

    if (tp->t_stats.s_lvl == 1)
        mod = tp->t_stats.s_maxhp / 8;
    else
        mod = tp->t_stats.s_maxhp / 6;
    if (tp->t_stats.s_lvl > 9)
        mod *= 20;
    else if (tp->t_stats.s_lvl > 6)
        mod *= 4;
    return mod;
}

/*
 * wanderer:
 *	Create a wandering monster using the selected version's placement rules.
 */
void
wanderer(void)
{
    THING *tp;
    coord cp = {0, 0};
    struct room *rp = NULL;
    struct room *hero_room;
    int cnt = 0;

    hero_room = monster_roomin(&hero);
    tp = new_item();
    if (tp == NULL)
        return;
    do
    {
        if (cnt++ >= 500)
        {
            discard(tp);
            return;
        }
        if (monster_mode == MONSTER_MODE_52)
        {
            rp = &rooms[rnd_room()];
            if (rp == hero_room)
                continue;
            rnd_pos(rp, &cp);
        }
        else
            find_floor(NULL, &cp, FALSE, TRUE);
    } while (monster_mode == MONSTER_MODE_52 ?
        (rp == hero_room || !step_ok(winat(cp.y, cp.x))) :
        (monster_roomin(&cp) == hero_room
            && moat(cp.y, cp.x) == NULL));
    new_monster(tp, randmonster(TRUE), &cp);
    /* Detection-potion rendering is Hybrid/Rogue 5.4 display behavior in
     * every monster ruleset.  The 5.2 rules affect placement, not drawing. */
    if (on(player, SEEMONST))
    {
        standout2();
        if (!on(player, ISHALU))
            addch2(tp->t_type);
        else
            addch2(rnd(26) + 'A');
        standend2();
    }
    runto(&tp->t_pos);
#ifdef MASTER
    if (wizard)
        msg(JSTR("%sがさまよい始めた", "started a wandering %s"),
            monsters[tp->t_type-'A'].m_name);
#endif
}

/*
 * wake_monster:
 *	Wake and apply the selected version's gaze behavior.
 */
const THING *
wake_monster(int y, int x)
{
    THING *tp;
    struct room *rp;
    int ch, gaze_type, gaze_time;
    const char *mname;

    if ((tp = moat(y, x)) == NULL)
    {
#ifdef MASTER
        msg("can't find monster in wake_monster");
#endif
        return NULL;
    }
    ch = tp->t_type;
    if (!on(*tp, ISRUN)
        && rnd(3) != 0 && on(*tp, ISMEAN) && !on(*tp, ISHELD)
        && !ISWEARING(R_STEALTH) && !on(player, ISLEVIT))
    {
        tp->t_dest = &hero;
        tp->t_flags |= ISRUN;
    }
    gaze_type = monster_mode == MONSTER_MODE_52 ? 'U' : 'M';
    if (ch == gaze_type
        && !on(player, ISBLIND) && !on(player, ISHALU)
        && !on(*tp, ISFOUND) && !on(*tp, ISCANC) && on(*tp, ISRUN))
    {
        /* Whether the hero can be affected is Hybrid/Rogue 5.4 visibility;
         * only the gaze monster and duration come from the selected ruleset. */
        rp = proom;
        if ((rp != NULL && !(rp->r_flags & ISDARK))
            || dist(y, x, hero.y, hero.x) < LAMPDIST)
        {
            tp->t_flags |= ISFOUND;
            if (!save(VS_MAGIC))
            {
                if (monster_mode == MONSTER_MODE_52)
                    gaze_time = rnd(20) + HUHDURATION;
                else if (monster_mode == MONSTER_MODE_148)
                    gaze_time = rnd(20) + spread(HUHDURATION);
                else
                    gaze_time = spread(HUHDURATION);
                if (on(player, ISHUH))
                    lengthen(unconfuse, gaze_time);
                else
                    fuse(unconfuse, 0, gaze_time, AFTER);
                player.t_flags |= ISHUH;
                mname = set_mname(tp);
                msg(JSTR("%sににらまれ、頭が混乱してしまった。",
                         "the gaze of %s has confused you"), mname);
            }
        }
    }
    if (!monster_is_levitating(tp)
        && on(*tp, ISGREED) && !on(*tp, ISRUN))
    {
        rp = monster_roomin(&hero);
        tp->t_flags |= ISRUN;
        if (rp != NULL && rp->r_goldval)
            tp->t_dest = &rp->r_gold;
        else
            tp->t_dest = &hero;
    }
    return tp;
}

/* Give packs under the selected version's depth condition. */
void
give_pack(THING *tp)
{
    if ((monster_mode != MONSTER_MODE_54 || level >= max_level)
        && rnd(100) < monsters[tp->t_type-'A'].m_carry)
    {
        THING *obj = new_thing();
        if (obj != NULL)
            attach(tp->t_pack, obj);
    }
}

/* Select a vorpal enemy from the active version's level ordering. */
int
pick_mons(void)
{
    const int *mons = active_level_monsters(FALSE);
    int i;

    for (i = 25; i >= 0 && rnd(10) != 0; i--)
        continue;
    if (i < 0 || mons[i] == 0)
        return 'M';
    return mons[i];
}

/*
 * plop_monster:
 *	Choose an unoccupied square around the hero for a created monster.
 */
int
plop_monster(int r, int c, coord *cp)
{
    int y, x;
    int appear = 0;
    int ch;

    for (y = r - 1; y <= r + 1; y++)
	for (x = c - 1; x <= c + 1; x++)
	{
	    if ((y == hero.y && x == hero.x) || x < 0 || x >= NUMCOLS
		|| y <= 0 || y >= NUMLINES - 1)
		continue;
	    ch = winat(y, x);
	    if (step_ok(ch))
	    {
		if (ch == SCROLL)
		{
		    THING *obj = find_obj(y, x);

		    if (obj != NULL && obj->o_which == S_SCARE)
			continue;
		}
		if (rnd(++appear) == 0)
		{
		    cp->y = y;
		    cp->x = x;
		}
	    }
	}
    return appear;
}

/*
 * save_throw:
 *	See if a creature save against something
 */
int
save_throw(int which, const THING *tp)
{
    int need;

    need = 14 + which - tp->t_stats.s_lvl / 2;
    return (roll(1, 20) >= need);
}

/*
 * save:
 *	See if he saves against various nasty things
 */
int
save(int which)
{
    if (which == VS_MAGIC)
    {
	if (ISRING(LEFT, R_PROTECT))
	    which -= cur_ring[LEFT]->o_arm;
	if (ISRING(RIGHT, R_PROTECT))
	    which -= cur_ring[RIGHT]->o_arm;
    }
    return save_throw(which, &player);
}
