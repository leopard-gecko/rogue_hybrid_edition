/*
 * global variable initializaton
 *
 * @(#)init.c	4.31 (Berkeley) 02/05/99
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

/*
 * init_player:
 *	Roll her up
 */
void
init_player(void)
{
    THING *obj;

    pstats = max_stats;
    food_left = HUNGERTIME;
    /*
     * Give him some food
     */
    obj = new_item();
    obj->o_type = FOOD;
    obj->o_count = 1;
    add_pack(obj, TRUE);
    /*
     * And his suit of armor
     */
    obj = new_item();
    obj->o_type = ARMOR;
    obj->o_which = RING_MAIL;
    obj->o_arm = a_class[RING_MAIL] - 1;
    obj->o_flags |= ISKNOW;
    obj->o_count = 1;
    cur_armor = obj;
    add_pack(obj, TRUE);
    /*
     * Give him his weaponry.  First a mace.
     */
    obj = new_item();
    init_weapon(obj, MACE);
    obj->o_hplus = 1;
    obj->o_dplus = 1;
    obj->o_flags |= ISKNOW;
    add_pack(obj, TRUE);
    cur_weapon = obj;
    /*
     * Now a +1 bow
     */
    obj = new_item();
    init_weapon(obj, BOW);
    obj->o_hplus = 1;
    obj->o_flags |= ISKNOW;
    add_pack(obj, TRUE);
    /*
     * Now some arrows
     */
    obj = new_item();
    init_weapon(obj, ARROW);
    obj->o_count = rnd(15) + 25;
    obj->o_flags |= ISKNOW;
    add_pack(obj, TRUE);
}

/*
 * Contains defintions and functions for dealing with things like
 * potions and scrolls
 */

const char *rainbow[] = {
    JSTR_STATIC("こはく色", "amber"),
    JSTR_STATIC("淡い青緑色", "aquamarine"),
    JSTR_STATIC("黒色", "black"),
    JSTR_STATIC("青色", "blue"),
    JSTR_STATIC("茶色", "brown"),
    JSTR_STATIC("透明", "clear"),
    JSTR_STATIC("深紅色", "crimson"),
    JSTR_STATIC("水色", "cyan"),
    JSTR_STATIC("ベージュ色", "ecru"),
    JSTR_STATIC("金色", "gold"),
    JSTR_STATIC("緑色", "green"),
    JSTR_STATIC("灰色", "grey"),
    JSTR_STATIC("赤紫色", "magenta"),
    JSTR_STATIC("オレンジ色", "orange"),
    JSTR_STATIC("ピンク色", "pink"),
    JSTR_STATIC("格子柄", "plaid"),
    JSTR_STATIC("紫色", "purple"),
    JSTR_STATIC("赤色", "red"),
    JSTR_STATIC("銀色", "silver"),
    JSTR_STATIC("淡い茶色", "tan"),
    JSTR_STATIC("みかん色", "tangerine"),
    JSTR_STATIC("淡褐色", "topaz"),
    JSTR_STATIC("青緑色", "turquoise"),
    JSTR_STATIC("朱色", "vermilion"),
    JSTR_STATIC("すみれ色", "violet"),
    JSTR_STATIC("白色", "white"),
    JSTR_STATIC("黄色", "yellow"),
};

#define NCOLORS (sizeof rainbow / sizeof (char *))

static const char *sylls[] = {
    JSTR_STATIC("ア", "a"), JSTR_STATIC("アブ", "ab"), JSTR_STATIC("アグ", "ag"), JSTR_STATIC("アクス", "aks"), JSTR_STATIC("アラ", "ala"), JSTR_STATIC("アン", "an"), JSTR_STATIC("アプ", "app"), JSTR_STATIC("アーグ", "arg"), JSTR_STATIC("アーゼ", "arze"), JSTR_STATIC("アッシュ", "ash"),
    JSTR_STATIC("ベク", "bek"), JSTR_STATIC("ビー", "bie"), JSTR_STATIC("ビット", "bit"), JSTR_STATIC("ビジョー", "bjor"), JSTR_STATIC("ブル", "blu"), JSTR_STATIC("ボット", "bot"), JSTR_STATIC("ブ", "bu"), JSTR_STATIC("バイト", "byt"), JSTR_STATIC("コンプ", "comp"),
    JSTR_STATIC("コン", "con"), JSTR_STATIC("コス", "cos"), JSTR_STATIC("クレ", "cre"), JSTR_STATIC("ダルフ", "dalf"), JSTR_STATIC("ダン", "dan"), JSTR_STATIC("デン", "den"), JSTR_STATIC("ド", "do"), JSTR_STATIC("エ", "e"), JSTR_STATIC("イープ", "eep"), JSTR_STATIC("エル", "el"),
    JSTR_STATIC("エング", "eng"), JSTR_STATIC("エー", "er"), JSTR_STATIC("エレ", "ere"), JSTR_STATIC("イーク", "erk"), JSTR_STATIC("エッシュ", "esh"), JSTR_STATIC("エブス", "evs"), JSTR_STATIC("ファ", "fa"), JSTR_STATIC("フィッド", "fid"), JSTR_STATIC("フライ", "fri"), JSTR_STATIC("フー", "fu"),
    JSTR_STATIC("ガン", "gan"), JSTR_STATIC("ガー", "gar"), JSTR_STATIC("グレン", "glen"), JSTR_STATIC("ゴップ", "gop"), JSTR_STATIC("グレ", "gre"), JSTR_STATIC("ハー", "ha"), JSTR_STATIC("ヒド", "hyd"), JSTR_STATIC("イ", "i"), JSTR_STATIC("イング", "ing"), JSTR_STATIC("イップ", "ip"),
    JSTR_STATIC("イッシュ", "ish"), JSTR_STATIC("イット", "it"), JSTR_STATIC("アイト", "ite"), JSTR_STATIC("イブ", "iv"), JSTR_STATIC("ジョー", "jo"), JSTR_STATIC("コー", "kho"), JSTR_STATIC("クリ", "kli"), JSTR_STATIC("クリス", "klis"), JSTR_STATIC("ラー", "la"), JSTR_STATIC("レック", "lech"),
    JSTR_STATIC("マー", "mar"), JSTR_STATIC("メ", "me"), JSTR_STATIC("マイ", "mi"), JSTR_STATIC("マイク", "mic"), JSTR_STATIC("ミク", "mik"), JSTR_STATIC("モン", "mon"), JSTR_STATIC("ムング", "mung"), JSTR_STATIC("マー", "mur"), JSTR_STATIC("ネジュ", "nej"),
    JSTR_STATIC("ネルグ", "nelg"), JSTR_STATIC("ネップ", "nep"), JSTR_STATIC("ナー", "ner"), JSTR_STATIC("ネス", "nes"), JSTR_STATIC("ネス", "nes"), JSTR_STATIC("ニー", "nih"), JSTR_STATIC("ニン", "nin"), JSTR_STATIC("オ", "o"), JSTR_STATIC("オッド", "od"), JSTR_STATIC("オード", "ood"),
    JSTR_STATIC("オーグ", "org"), JSTR_STATIC("オルン", "orn"), JSTR_STATIC("オックス", "ox"), JSTR_STATIC("オキシー", "oxy"), JSTR_STATIC("ペイ", "pay"), JSTR_STATIC("プル", "ple"), JSTR_STATIC("プルー", "plu"), JSTR_STATIC("ポ", "po"), JSTR_STATIC("ポット", "pot"),
    JSTR_STATIC("プロック", "prok"), JSTR_STATIC("リ", "re"), JSTR_STATIC("レー", "rea"), JSTR_STATIC("ロブ", "rhov"), JSTR_STATIC("リー", "ri"), JSTR_STATIC("ロ", "ro"), JSTR_STATIC("ログ", "rog"), JSTR_STATIC("ロク", "rok"), JSTR_STATIC("ロル", "rol"), JSTR_STATIC("サ", "sa"),
    JSTR_STATIC("サン", "san"), JSTR_STATIC("サット", "sat"), JSTR_STATIC("セフ", "sef"), JSTR_STATIC("ゼー", "seh"), JSTR_STATIC("シュ", "shu"), JSTR_STATIC("スキ", "ski"), JSTR_STATIC("スネイ", "sna"), JSTR_STATIC("スネ", "sne"), JSTR_STATIC("スニック", "snik"),
    JSTR_STATIC("スノ", "sno"), JSTR_STATIC("ソ", "so"), JSTR_STATIC("ソル", "sol"), JSTR_STATIC("スリ", "sri"), JSTR_STATIC("スタ", "sta"), JSTR_STATIC("サン", "sun"), JSTR_STATIC("タ", "ta"), JSTR_STATIC("タブ", "tab"), JSTR_STATIC("テム", "tem"),
    JSTR_STATIC("ザー", "ther"), JSTR_STATIC("ティ", "ti"), JSTR_STATIC("トックス", "tox"), JSTR_STATIC("トロール", "trol"), JSTR_STATIC("チュー", "tue"), JSTR_STATIC("ターズ", "turs"), JSTR_STATIC("ウ", "u"), JSTR_STATIC("ウルク", "ulk"), JSTR_STATIC("ウム", "um"), JSTR_STATIC("ウン", "un"),
    JSTR_STATIC("ウニ", "uni"), JSTR_STATIC("アー", "ur"), JSTR_STATIC("ヴァル", "val"), JSTR_STATIC("ヴィヴ", "viv"), JSTR_STATIC("ヴライ", "vly"), JSTR_STATIC("ヴォム", "vom"), JSTR_STATIC("ワー", "wah"), JSTR_STATIC("ウェド", "wed"), JSTR_STATIC("ワーグ", "werg"),
    JSTR_STATIC("ウェックス", "wex"), JSTR_STATIC("ホン", "whon"), JSTR_STATIC("ウン", "wun"), JSTR_STATIC("クソー", "xo"), JSTR_STATIC("イ", "y"), JSTR_STATIC("ヨット", "yot"), JSTR_STATIC("ユ", "yu"), JSTR_STATIC("ザント", "zant"), JSTR_STATIC("ゼブ", "zeb"), JSTR_STATIC("ジム", "zim"),
    JSTR_STATIC("ゾック", "zok"), JSTR_STATIC("ゾン", "zon"), JSTR_STATIC("ズム", "zum"),
};

#define NSYLLS (sizeof sylls / sizeof sylls[0])

STONE stones[] = {
    { JSTR_STATIC("めのう", "agate"),		 25},
    { JSTR_STATIC("アレキサンドライト", "alexandrite"),	 40},
    { JSTR_STATIC("紫水晶", "amethyst"),	 50},
    { JSTR_STATIC("カーネリアン", "carnelian"),	 40},
    { JSTR_STATIC("ダイヤ", "diamond"),	300},
    { JSTR_STATIC("エメラルド", "emerald"),	300},
    { JSTR_STATIC("ゲルマニウム", "germanium"),	225},
    { JSTR_STATIC("御影石", "granite"),	  5},
    { JSTR_STATIC("ざくろ石", "garnet"),		 50},
    { JSTR_STATIC("ひすい", "jade"),		150},
    { JSTR_STATIC("クリプトナイト", "kryptonite"),	300},
    { JSTR_STATIC("るり", "lapis lazuli"),	 50},
    { JSTR_STATIC("月長石", "moonstone"),	 50},
    { JSTR_STATIC("黒曜石", "obsidian"),	 15},
    { JSTR_STATIC("オニキス", "onyx"),		 60},
    { JSTR_STATIC("オパール", "opal"),		200},
    { JSTR_STATIC("真珠", "pearl"),		220},
    { JSTR_STATIC("ペリドット", "peridot"),	 63},
    { JSTR_STATIC("ルビー", "ruby"),		350},
    { JSTR_STATIC("サファイア", "sapphire"),	285},
    { JSTR_STATIC("安タンタル石", "stibotantalite"),	200},
    { JSTR_STATIC("虎目石", "tiger eye"),	 50},
    { JSTR_STATIC("トパーズ", "topaz"),		 60},
    { JSTR_STATIC("トルコ石", "turquoise"),	 70},
    { JSTR_STATIC("ターフェアイト", "taaffeite"),	300},
    { JSTR_STATIC("ジルコン", "zircon"),	 	 80},
};

#define NSTONES (sizeof stones / sizeof (STONE))

const char *wood[] = {
    JSTR_STATIC("アボカド", "avocado wood"),
    JSTR_STATIC("バルサ", "balsa"),
    JSTR_STATIC("竹", "bamboo"),
    JSTR_STATIC("バニヤン", "banyan"),
    JSTR_STATIC("白樺", "birch"),
    JSTR_STATIC("杉", "cedar"),
    JSTR_STATIC("桜", "cherry"),
    JSTR_STATIC("辰砂", "cinnibar"),
    JSTR_STATIC("糸杉", "cypress"),
    JSTR_STATIC("ハナミズキ", "dogwood"),
    JSTR_STATIC("流木", "driftwood"),
    JSTR_STATIC("黒檀", "ebony"),
    JSTR_STATIC("楡", "elm"),
    JSTR_STATIC("ユーカリ", "eucalyptus"),
    JSTR_STATIC("堕落", "fall"),
    JSTR_STATIC("ツガ", "hemlock"),
    JSTR_STATIC("ヒイラギ", "holly"),
    JSTR_STATIC("鉄樹", "ironwood"),
    JSTR_STATIC("ククイノキ", "kukui wood"),
    JSTR_STATIC("マホガニー", "mahogany"),
    JSTR_STATIC("マンザニータ", "manzanita"),
    JSTR_STATIC("楓", "maple"),
    JSTR_STATIC("樫", "oaken"),
    JSTR_STATIC("柿", "persimmon wood"),
    JSTR_STATIC("ピーカン", "pecan"),
    JSTR_STATIC("松", "pine"),
    JSTR_STATIC("ポプラ", "poplar"),
    JSTR_STATIC("アメリカ杉", "redwood"),
    JSTR_STATIC("紫檀", "rosewood"),
    JSTR_STATIC("トウヒ", "spruce"),
    JSTR_STATIC("チーク", "teak"),
    JSTR_STATIC("胡桃", "walnut"),
    JSTR_STATIC("ゼブラウッド", "zebrawood"),
};

#define NWOOD (sizeof wood / sizeof (char *))

const char *metal[] = {
    JSTR_STATIC("アルミニウム", "aluminum"),
    JSTR_STATIC("ベリリウム", "beryllium"),
    JSTR_STATIC("骨", "bone"),
    JSTR_STATIC("真ちゅう", "brass"),
    JSTR_STATIC("青銅", "bronze"),
    JSTR_STATIC("銅", "copper"),
    JSTR_STATIC("琥珀金", "electrum"),
    JSTR_STATIC("金", "gold"),
    JSTR_STATIC("鉄", "iron"),
    JSTR_STATIC("鉛", "lead"),
    JSTR_STATIC("マグネシウム", "magnesium"),
    JSTR_STATIC("水銀", "mercury"),
    JSTR_STATIC("ニッケル", "nickel"),
    JSTR_STATIC("ピューター", "pewter"),
    JSTR_STATIC("プラチナ", "platinum"),
    JSTR_STATIC("鋼鉄", "steel"),
    JSTR_STATIC("銀", "silver"),
    JSTR_STATIC("シリコン", "silicon"),
    JSTR_STATIC("すず", "tin"),
    JSTR_STATIC("チタン", "titanium"),
    JSTR_STATIC("タングステン", "tungsten"),
    JSTR_STATIC("亜鉛", "zinc"),
};

#define NMETAL (sizeof metal / sizeof (char *))

const int cNWOOD = NWOOD;
const int cNMETAL = NMETAL;
const int cNSTONES = NSTONES;
const int cNCOLORS = NCOLORS;

/*
 * init_colors:
 *	Initialize the potion color scheme for this time
 */
void
init_colors(void)
{
    size_t i;
    int j;
    int used[NCOLORS];

    for (i = 0; i < NCOLORS; i++)
	used[i] = FALSE;
    for (i = 0; i < MAXPOTIONS; i++)
    {
	do
	    j = rnd(NCOLORS);
	until (!used[j]);
	used[j] = TRUE;
	p_colors[i] = rainbow[j];
    }
}

/*
 * init_names:
 *	Generate the names of the various scrolls
 */
#define MAXNAME	40	/* Max number of characters in a name */

/* The generated scroll title recipe belongs to init.c.  It remains in the
 * save file exactly as before, but state.c accesses it through copies. */
static int scroll_syll_count[MAXSCROLLS];
static int scroll_syll_ids[MAXSCROLLS][MAX_SCROLL_SYLLABLES];
static int scroll_syll_breaks[MAXSCROLLS][MAX_SCROLL_SYLLABLES];

void
jrogue_get_scroll_name_state(int which, int *count,
                             int ids[MAX_SCROLL_SYLLABLES],
                             int breaks[MAX_SCROLL_SYLLABLES])
{
    if (which < 0 || which >= MAXSCROLLS)
	return;
    if (count != NULL)
	*count = scroll_syll_count[which];
    if (ids != NULL)
	memcpy(ids, scroll_syll_ids[which], sizeof scroll_syll_ids[which]);
    if (breaks != NULL)
	memcpy(breaks, scroll_syll_breaks[which],
	       sizeof scroll_syll_breaks[which]);
}

int
jrogue_set_scroll_name_state(int which, int count,
                             const int ids[MAX_SCROLL_SYLLABLES],
                             const int breaks[MAX_SCROLL_SYLLABLES])
{
    if (which < 0 || which >= MAXSCROLLS ||
	count < 0 || count > MAX_SCROLL_SYLLABLES ||
	ids == NULL || breaks == NULL)
	return FALSE;

    scroll_syll_count[which] = count;
    memcpy(scroll_syll_ids[which], ids, sizeof scroll_syll_ids[which]);
    memcpy(scroll_syll_breaks[which], breaks,
	   sizeof scroll_syll_breaks[which]);
    return TRUE;
}

static void
free_scroll_name(int which)
{
    if (s_names[which] != NULL)
    {
	free(s_names[which]);
	s_names[which] = NULL;
    }
}

void
jrogue_rebuild_scroll_names(void)
{
    int i, n, id;
    size_t len;
    char *name, *cp;
    const char *sp;

    for (i = 0; i < MAXSCROLLS; i++)
    {
	if (scroll_syll_count[i] <= 0)
	    continue;
	len = 0;
	for (n = 0; n < scroll_syll_count[i]; n++)
	{
	    id = scroll_syll_ids[i][n];
	    if (id < 0 || id >= (int) NSYLLS)
		continue;
	    len += strlen(sylls[id]);
	    if (scroll_syll_breaks[i][n] && n + 1 < scroll_syll_count[i])
		len++;
	}
	name = malloc(len + 1);
	if (name == NULL)
	    continue;
	cp = name;
	for (n = 0; n < scroll_syll_count[i]; n++)
	{
	    id = scroll_syll_ids[i][n];
	    if (id < 0 || id >= (int) NSYLLS)
		continue;
	    sp = sylls[id];
	    while (*sp)
		*cp++ = *sp++;
	    if (scroll_syll_breaks[i][n] && n + 1 < scroll_syll_count[i])
		*cp++ = ' ';
	}
	*cp = '\0';
	free_scroll_name(i);
	s_names[i] = name;
    }
}

void
init_names(void)
{
    int nsyl, sid;
    const char *sp;
    char *cp;
    int i, nwords, n, broke;
    int j = 1;

    for (i = 0; i < MAXSCROLLS; i++)
    {
	cp = prbuf;
	nwords = rnd(3) + 2;
	n = 0;
	while (nwords-- && n < MAX_SCROLL_SYLLABLES)
	{
	    nsyl = rnd(3) + 1;
	    broke = FALSE;
	    while (nsyl-- && n < MAX_SCROLL_SYLLABLES)
	    {
		sid = rnd((int) NSYLLS);
		sp = sylls[sid];
		if (&cp[strlen(sp)] > &prbuf[MAXNAME])
		{
		    broke = TRUE;
		    break;
		}
		while (*sp)
		    *cp++ = *sp++;
		scroll_syll_ids[i][n] = sid;
		scroll_syll_breaks[i][n] = FALSE;
		n++;
		j = 1;
	    }
	    if (j && n > 0)
	    {
		if (n > 0)
		    scroll_syll_breaks[i][n - 1] = TRUE;
		*cp++ = ' ';
		j = 0;
	    }
	    if (broke)
		break;
	}
	if (cp > prbuf && cp[-1] == ' ')
	    cp--;
	*cp = '\0';
	scroll_syll_count[i] = n;
    }
    jrogue_rebuild_scroll_names();
}


/*
 * init_stones:
 *	Initialize the ring stone setting scheme for this time
 */
void
init_stones(void)
{
    int used[NSTONES];
    size_t i;
    int j;

    for (i = 0; i < NSTONES; i++)
	used[i] = FALSE;
    for (i = 0; i < MAXRINGS; i++)
    {
	do
	    j = rnd(NSTONES);
	until (!used[j]);
	used[j] = TRUE;
	r_stones[i] = stones[j].st_name;
	ring_info[i].oi_worth += stones[j].st_value;
    }
}

/*
 * init_materials:
 *	Initialize the construction materials for wands and staffs
 */
void
init_materials(void)
{
    size_t i;
    int j;
    const char *str;
    int metused[NMETAL];
    int used[NWOOD];

    for (i = 0; i < NWOOD; i++)
	used[i] = FALSE;
    for (i = 0; i < NMETAL; i++)
	metused[i] = FALSE;
    for (i = 0; i < MAXSTICKS; i++)
    {
	for (;;)
	    if (rnd(2) == 0)
	    {
		j = rnd(NMETAL);
		if (!metused[j])
		{
		    ws_type[i] = JSTR("魔法の棒", "wand");
		    str = metal[j];
		    metused[j] = TRUE;
		    break;
		}
	    }
	    else
	    {
		j = rnd(NWOOD);
		if (!used[j])
		{
		    ws_type[i] = JSTR("つえ", "staff");
		    str = wood[j];
		    used[j] = TRUE;
		    break;
		}
	    }
	ws_made[i] = str;
    }
}

#ifdef MASTER
# define	NT	NUMTHINGS, "things"
# define	MP	MAXPOTIONS, "potions"
# define	MS	MAXSCROLLS, "scrolls"
# define	MR	MAXRINGS, "rings"
# define	MWS	MAXSTICKS, "sticks"
# define	MW	MAXWEAPONS, "weapons"
# define	MA	MAXARMORS, "armor"
#else
# define	NT	NUMTHINGS
# define	MP	MAXPOTIONS
# define	MS	MAXSCROLLS
# define	MR	MAXRINGS
# define	MWS	MAXSTICKS
# define	MW	MAXWEAPONS
# define	MA	MAXARMORS
#endif

/*
 * sumprobs:
 *	Sum up the probabilities for items appearing
 */
static void
sumprobs(struct obj_info *info, int bound
#ifdef MASTER
	, char *name
#endif
)
{
#ifdef MASTER
	struct obj_info *start = info;
#endif
    struct obj_info *endp;

    endp = info + bound;
    while (++info < endp)
	info->oi_prob += (info - 1)->oi_prob;
#ifdef MASTER
    badcheck(name, start, bound);
#endif
}

/*
 * init_probs:
 *	Initialize the probabilities for the various items
 */
void
init_probs(void)
{
    sumprobs(things, NT);
    sumprobs(pot_info, MP);
    sumprobs(scr_info, MS);
    sumprobs(ring_info, MR);
    sumprobs(ws_info, MWS);
    sumprobs(weap_info, MW);
    sumprobs(arm_info, MA);
}

#ifdef MASTER
/*
 * badcheck:
 *	Check to see if a series of probabilities sums to 100
 */
void
badcheck(const char *name, const struct obj_info *info, int bound)
{
    const struct obj_info *end;

    if (info[bound - 1].oi_prob == 100)
	return;
    printf("\nBad percentages for %s (bound = %d):\n", name, bound);
    for (end = &info[bound]; info < end; info++)
	printf("%3d%% %s\n", info->oi_prob, info->oi_name);
    printf("[hit RETURN to continue]");
    fflush(stdout);
    while (getchar() != '\n')
	continue;
}
#endif

/*
 * pick_color:
 *	If he is halucinating, pick a random color name and return it,
 *	otherwise return the given color.
 */
const char *
pick_color(const char *col)
{
    return (on(player, ISHALU) ? rainbow[rnd(NCOLORS)] : col);
}


static void
jrogue_capture_color_indexes(int pot_index[], int ring_index[],
    int stick_is_staff[], int stick_index[])
{
    int i, j;

    for (i = 0; i < MAXPOTIONS; i++)
    {
	pot_index[i] = -1;
	if (p_colors[i] == NULL)
	    continue;
	for (j = 0; j < cNCOLORS; j++)
	    if (p_colors[i] == rainbow[j] || strcmp(p_colors[i], rainbow[j]) == 0)
	    {
		pot_index[i] = j;
		break;
	    }
    }

    for (i = 0; i < MAXRINGS; i++)
    {
	ring_index[i] = -1;
	if (r_stones[i] == NULL)
	    continue;
	for (j = 0; j < cNSTONES; j++)
	    if (r_stones[i] == stones[j].st_name
		|| strcmp(r_stones[i], stones[j].st_name) == 0)
	    {
		ring_index[i] = j;
		break;
	    }
    }

    for (i = 0; i < MAXSTICKS; i++)
    {
	stick_is_staff[i] = FALSE;
	stick_index[i] = -1;
	if (ws_made[i] == NULL)
	    continue;

	for (j = 0; j < cNWOOD; j++)
	    if (ws_made[i] == wood[j] || strcmp(ws_made[i], wood[j]) == 0)
	    {
		stick_is_staff[i] = TRUE;
		stick_index[i] = j;
		break;
	    }

	if (stick_index[i] >= 0)
	    continue;

	for (j = 0; j < cNMETAL; j++)
	    if (ws_made[i] == metal[j] || strcmp(ws_made[i], metal[j]) == 0)
	    {
		stick_is_staff[i] = FALSE;
		stick_index[i] = j;
		break;
	    }
    }
}

static void
jrogue_reapply_color_indexes(int pot_index[], int ring_index[],
    int stick_is_staff[], int stick_index[])
{
    int i;

    for (i = 0; i < MAXPOTIONS; i++)
	if (pot_index[i] >= 0 && pot_index[i] < cNCOLORS)
	    p_colors[i] = rainbow[pot_index[i]];

    for (i = 0; i < MAXRINGS; i++)
	if (ring_index[i] >= 0 && ring_index[i] < cNSTONES)
	    r_stones[i] = stones[ring_index[i]].st_name;

    for (i = 0; i < MAXSTICKS; i++)
    {
	if (stick_index[i] < 0)
	    continue;

	if (stick_is_staff[i])
	{
	    if (stick_index[i] < cNWOOD)
	    {
		ws_type[i] = JSTR("つえ", "staff");
		ws_made[i] = wood[stick_index[i]];
	    }
	}
	else
	{
	    if (stick_index[i] < cNMETAL)
	    {
		ws_type[i] = JSTR("魔法の棒", "wand");
		ws_made[i] = metal[stick_index[i]];
	    }
	}
    }
}


void
jrogue_apply_init_language(void)
{
    int pot_index[MAXPOTIONS], ring_index[MAXRINGS];
    int stick_is_staff[MAXSTICKS], stick_index[MAXSTICKS];

    jrogue_capture_color_indexes(pot_index, ring_index, stick_is_staff, stick_index);

    rainbow[0] = JSTR("こはく色", "amber");
    rainbow[1] = JSTR("淡い青緑色", "aquamarine");
    rainbow[2] = JSTR("黒色", "black");
    rainbow[3] = JSTR("青色", "blue");
    rainbow[4] = JSTR("茶色", "brown");
    rainbow[5] = JSTR("透明", "clear");
    rainbow[6] = JSTR("深紅色", "crimson");
    rainbow[7] = JSTR("水色", "cyan");
    rainbow[8] = JSTR("ベージュ色", "ecru");
    rainbow[9] = JSTR("金色", "gold");
    rainbow[10] = JSTR("緑色", "green");
    rainbow[11] = JSTR("灰色", "grey");
    rainbow[12] = JSTR("赤紫色", "magenta");
    rainbow[13] = JSTR("オレンジ色", "orange");
    rainbow[14] = JSTR("ピンク色", "pink");
    rainbow[15] = JSTR("格子柄", "plaid");
    rainbow[16] = JSTR("紫色", "purple");
    rainbow[17] = JSTR("赤色", "red");
    rainbow[18] = JSTR("銀色", "silver");
    rainbow[19] = JSTR("淡い茶色", "tan");
    rainbow[20] = JSTR("みかん色", "tangerine");
    rainbow[21] = JSTR("淡褐色", "topaz");
    rainbow[22] = JSTR("青緑色", "turquoise");
    rainbow[23] = JSTR("朱色", "vermilion");
    rainbow[24] = JSTR("すみれ色", "violet");
    rainbow[25] = JSTR("白色", "white");
    rainbow[26] = JSTR("黄色", "yellow");
    sylls[0] = JSTR("ア", "a");
    sylls[1] = JSTR("アブ", "ab");
    sylls[2] = JSTR("アグ", "ag");
    sylls[3] = JSTR("アクス", "aks");
    sylls[4] = JSTR("アラ", "ala");
    sylls[5] = JSTR("アン", "an");
    sylls[6] = JSTR("アプ", "app");
    sylls[7] = JSTR("アーグ", "arg");
    sylls[8] = JSTR("アーゼ", "arze");
    sylls[9] = JSTR("アッシュ", "ash");
    sylls[10] = JSTR("ベク", "bek");
    sylls[11] = JSTR("ビー", "bie");
    sylls[12] = JSTR("ビット", "bit");
    sylls[13] = JSTR("ビジョー", "bjor");
    sylls[14] = JSTR("ブル", "blu");
    sylls[15] = JSTR("ボット", "bot");
    sylls[16] = JSTR("ブ", "bu");
    sylls[17] = JSTR("バイト", "byt");
    sylls[18] = JSTR("コンプ", "comp");
    sylls[19] = JSTR("コン", "con");
    sylls[20] = JSTR("コス", "cos");
    sylls[21] = JSTR("クレ", "cre");
    sylls[22] = JSTR("ダルフ", "dalf");
    sylls[23] = JSTR("ダン", "dan");
    sylls[24] = JSTR("デン", "den");
    sylls[25] = JSTR("ド", "do");
    sylls[26] = JSTR("エ", "e");
    sylls[27] = JSTR("イープ", "eep");
    sylls[28] = JSTR("エル", "el");
    sylls[29] = JSTR("エング", "eng");
    sylls[30] = JSTR("エー", "er");
    sylls[31] = JSTR("エレ", "ere");
    sylls[32] = JSTR("イーク", "erk");
    sylls[33] = JSTR("エッシュ", "esh");
    sylls[34] = JSTR("エブス", "evs");
    sylls[35] = JSTR("ファ", "fa");
    sylls[36] = JSTR("フィッド", "fid");
    sylls[37] = JSTR("フライ", "fri");
    sylls[38] = JSTR("フー", "fu");
    sylls[39] = JSTR("ガン", "gan");
    sylls[40] = JSTR("ガー", "gar");
    sylls[41] = JSTR("グレン", "glen");
    sylls[42] = JSTR("ゴップ", "gop");
    sylls[43] = JSTR("グレ", "gre");
    sylls[44] = JSTR("ハー", "ha");
    sylls[45] = JSTR("ヒド", "hyd");
    sylls[46] = JSTR("イ", "i");
    sylls[47] = JSTR("イング", "ing");
    sylls[48] = JSTR("イップ", "ip");
    sylls[49] = JSTR("イッシュ", "ish");
    sylls[50] = JSTR("イット", "it");
    sylls[51] = JSTR("アイト", "ite");
    sylls[52] = JSTR("イブ", "iv");
    sylls[53] = JSTR("ジョー", "jo");
    sylls[54] = JSTR("コー", "kho");
    sylls[55] = JSTR("クリ", "kli");
    sylls[56] = JSTR("クリス", "klis");
    sylls[57] = JSTR("ラー", "la");
    sylls[58] = JSTR("レック", "lech");
    sylls[59] = JSTR("マー", "mar");
    sylls[60] = JSTR("メ", "me");
    sylls[61] = JSTR("マイ", "mi");
    sylls[62] = JSTR("マイク", "mic");
    sylls[63] = JSTR("ミク", "mik");
    sylls[64] = JSTR("モン", "mon");
    sylls[65] = JSTR("ムング", "mung");
    sylls[66] = JSTR("マー", "mur");
    sylls[67] = JSTR("ネジュ", "nej");
    sylls[68] = JSTR("ネルグ", "nelg");
    sylls[69] = JSTR("ネップ", "nep");
    sylls[70] = JSTR("ナー", "ner");
    sylls[71] = JSTR("ネス", "nes");
    sylls[72] = JSTR("ネス", "nes");
    sylls[73] = JSTR("ニー", "nih");
    sylls[74] = JSTR("ニン", "nin");
    sylls[75] = JSTR("オ", "o");
    sylls[76] = JSTR("オッド", "od");
    sylls[77] = JSTR("オード", "ood");
    sylls[78] = JSTR("オーグ", "org");
    sylls[79] = JSTR("オルン", "orn");
    sylls[80] = JSTR("オックス", "ox");
    sylls[81] = JSTR("オキシー", "oxy");
    sylls[82] = JSTR("ペイ", "pay");
    sylls[83] = JSTR("プル", "ple");
    sylls[84] = JSTR("プルー", "plu");
    sylls[85] = JSTR("ポ", "po");
    sylls[86] = JSTR("ポット", "pot");
    sylls[87] = JSTR("プロック", "prok");
    sylls[88] = JSTR("リ", "re");
    sylls[89] = JSTR("レー", "rea");
    sylls[90] = JSTR("ロブ", "rhov");
    sylls[91] = JSTR("リー", "ri");
    sylls[92] = JSTR("ロ", "ro");
    sylls[93] = JSTR("ログ", "rog");
    sylls[94] = JSTR("ロク", "rok");
    sylls[95] = JSTR("ロル", "rol");
    sylls[96] = JSTR("サ", "sa");
    sylls[97] = JSTR("サン", "san");
    sylls[98] = JSTR("サット", "sat");
    sylls[99] = JSTR("セフ", "sef");
    sylls[100] = JSTR("ゼー", "seh");
    sylls[101] = JSTR("シュ", "shu");
    sylls[102] = JSTR("スキ", "ski");
    sylls[103] = JSTR("スネイ", "sna");
    sylls[104] = JSTR("スネ", "sne");
    sylls[105] = JSTR("スニック", "snik");
    sylls[106] = JSTR("スノ", "sno");
    sylls[107] = JSTR("ソ", "so");
    sylls[108] = JSTR("ソル", "sol");
    sylls[109] = JSTR("スリ", "sri");
    sylls[110] = JSTR("スタ", "sta");
    sylls[111] = JSTR("サン", "sun");
    sylls[112] = JSTR("タ", "ta");
    sylls[113] = JSTR("タブ", "tab");
    sylls[114] = JSTR("テム", "tem");
    sylls[115] = JSTR("ザー", "ther");
    sylls[116] = JSTR("ティ", "ti");
    sylls[117] = JSTR("トックス", "tox");
    sylls[118] = JSTR("トロール", "trol");
    sylls[119] = JSTR("チュー", "tue");
    sylls[120] = JSTR("ターズ", "turs");
    sylls[121] = JSTR("ウ", "u");
    sylls[122] = JSTR("ウルク", "ulk");
    sylls[123] = JSTR("ウム", "um");
    sylls[124] = JSTR("ウン", "un");
    sylls[125] = JSTR("ウニ", "uni");
    sylls[126] = JSTR("アー", "ur");
    sylls[127] = JSTR("ヴァル", "val");
    sylls[128] = JSTR("ヴィヴ", "viv");
    sylls[129] = JSTR("ヴライ", "vly");
    sylls[130] = JSTR("ヴォム", "vom");
    sylls[131] = JSTR("ワー", "wah");
    sylls[132] = JSTR("ウェド", "wed");
    sylls[133] = JSTR("ワーグ", "werg");
    sylls[134] = JSTR("ウェックス", "wex");
    sylls[135] = JSTR("ホン", "whon");
    sylls[136] = JSTR("ウン", "wun");
    sylls[137] = JSTR("クソー", "xo");
    sylls[138] = JSTR("イ", "y");
    sylls[139] = JSTR("ヨット", "yot");
    sylls[140] = JSTR("ユ", "yu");
    sylls[141] = JSTR("ザント", "zant");
    sylls[142] = JSTR("ゼブ", "zeb");
    sylls[143] = JSTR("ジム", "zim");
    sylls[144] = JSTR("ゾック", "zok");
    sylls[145] = JSTR("ゾン", "zon");
    sylls[146] = JSTR("ズム", "zum");
    wood[0] = JSTR("アボカド", "avocado wood");
    wood[1] = JSTR("バルサ", "balsa");
    wood[2] = JSTR("竹", "bamboo");
    wood[3] = JSTR("バニヤン", "banyan");
    wood[4] = JSTR("白樺", "birch");
    wood[5] = JSTR("杉", "cedar");
    wood[6] = JSTR("桜", "cherry");
    wood[7] = JSTR("辰砂", "cinnibar");
    wood[8] = JSTR("糸杉", "cypress");
    wood[9] = JSTR("ハナミズキ", "dogwood");
    wood[10] = JSTR("流木", "driftwood");
    wood[11] = JSTR("黒檀", "ebony");
    wood[12] = JSTR("楡", "elm");
    wood[13] = JSTR("ユーカリ", "eucalyptus");
    wood[14] = JSTR("堕落", "fall");
    wood[15] = JSTR("ツガ", "hemlock");
    wood[16] = JSTR("ヒイラギ", "holly");
    wood[17] = JSTR("鉄樹", "ironwood");
    wood[18] = JSTR("ククイノキ", "kukui wood");
    wood[19] = JSTR("マホガニー", "mahogany");
    wood[20] = JSTR("マンザニータ", "manzanita");
    wood[21] = JSTR("楓", "maple");
    wood[22] = JSTR("樫", "oaken");
    wood[23] = JSTR("柿", "persimmon wood");
    wood[24] = JSTR("ピーカン", "pecan");
    wood[25] = JSTR("松", "pine");
    wood[26] = JSTR("ポプラ", "poplar");
    wood[27] = JSTR("アメリカ杉", "redwood");
    wood[28] = JSTR("紫檀", "rosewood");
    wood[29] = JSTR("トウヒ", "spruce");
    wood[30] = JSTR("チーク", "teak");
    wood[31] = JSTR("胡桃", "walnut");
    wood[32] = JSTR("ゼブラウッド", "zebrawood");
    metal[0] = JSTR("アルミニウム", "aluminum");
    metal[1] = JSTR("ベリリウム", "beryllium");
    metal[2] = JSTR("骨", "bone");
    metal[3] = JSTR("真ちゅう", "brass");
    metal[4] = JSTR("青銅", "bronze");
    metal[5] = JSTR("銅", "copper");
    metal[6] = JSTR("琥珀金", "electrum");
    metal[7] = JSTR("金", "gold");
    metal[8] = JSTR("鉄", "iron");
    metal[9] = JSTR("鉛", "lead");
    metal[10] = JSTR("マグネシウム", "magnesium");
    metal[11] = JSTR("水銀", "mercury");
    metal[12] = JSTR("ニッケル", "nickel");
    metal[13] = JSTR("ピューター", "pewter");
    metal[14] = JSTR("プラチナ", "platinum");
    metal[15] = JSTR("鋼鉄", "steel");
    metal[16] = JSTR("銀", "silver");
    metal[17] = JSTR("シリコン", "silicon");
    metal[18] = JSTR("すず", "tin");
    metal[19] = JSTR("チタン", "titanium");
    metal[20] = JSTR("タングステン", "tungsten");
    metal[21] = JSTR("亜鉛", "zinc");
    stones[0].st_name = JSTR("めのう", "agate");
    stones[1].st_name = JSTR("アレキサンドライト", "alexandrite");
    stones[2].st_name = JSTR("紫水晶", "amethyst");
    stones[3].st_name = JSTR("カーネリアン", "carnelian");
    stones[4].st_name = JSTR("ダイヤ", "diamond");
    stones[5].st_name = JSTR("エメラルド", "emerald");
    stones[6].st_name = JSTR("ゲルマニウム", "germanium");
    stones[7].st_name = JSTR("御影石", "granite");
    stones[8].st_name = JSTR("ざくろ石", "garnet");
    stones[9].st_name = JSTR("ひすい", "jade");
    stones[10].st_name = JSTR("クリプトナイト", "kryptonite");
    stones[11].st_name = JSTR("るり", "lapis lazuli");
    stones[12].st_name = JSTR("月長石", "moonstone");
    stones[13].st_name = JSTR("黒曜石", "obsidian");
    stones[14].st_name = JSTR("オニキス", "onyx");
    stones[15].st_name = JSTR("オパール", "opal");
    stones[16].st_name = JSTR("真珠", "pearl");
    stones[17].st_name = JSTR("ペリドット", "peridot");
    stones[18].st_name = JSTR("ルビー", "ruby");
    stones[19].st_name = JSTR("サファイア", "sapphire");
    stones[20].st_name = JSTR("安タンタル石", "stibotantalite");
    stones[21].st_name = JSTR("虎目石", "tiger eye");
    stones[22].st_name = JSTR("トパーズ", "topaz");
    stones[23].st_name = JSTR("トルコ石", "turquoise");
    stones[24].st_name = JSTR("ターフェアイト", "taaffeite");
    stones[25].st_name = JSTR("ジルコン", "zircon");

    jrogue_reapply_color_indexes(pot_index, ring_index, stick_is_staff, stick_index);
}
