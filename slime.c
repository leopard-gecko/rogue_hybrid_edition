/*
 * Code for handling the special properties of the slime.
 * Adapted from the DOS 1.48 logic.
 */

#include <curses.h>
#include "rogue.h"

static coord slimy;

/*
 * new_slime:
 *	Find room for a new slime, following a connected mass if necessary.
 */
static int
new_slime(THING *tp)
{
    int y, x, ty, tx;
    THING *ntp;
    coord sp;
    int ret = FALSE;

    tp->t_flags |= ISFLY;
    ty = tp->t_pos.y;
    tx = tp->t_pos.x;
    if (plop_monster(ty, tx, &sp) == 0)
    {
	for (y = ty - 1; y <= ty + 1; y++)
	    for (x = tx - 1; x <= tx + 1; x++)
	    {
		if (x < 0 || x >= NUMCOLS || y <= 0 || y >= NUMLINES - 1)
		    continue;
		if (winat(y, x) == 'S' && (ntp = moat(y, x)) != NULL)
		{
		    if (on(*ntp, ISFLY))
			continue;
		    if (new_slime(ntp))
		    {
			y = ty + 2;
			x = tx + 2;
		    }
		}
	    }
    }
    else
    {
	ret = TRUE;
	slimy = sp;
    }
    tp->t_flags &= ~ISFLY;
    return ret;
}

/*
 * slime_split:
 *	Split a slime into a free square around its connected mass.
 */
void
slime_split(THING *tp)
{
    THING *nslime;

    if (!new_slime(tp) || (nslime = new_item()) == NULL)
	return;
    msg(JSTR("スライムは分裂した。うへえ！", "The slime divides.  Ick!"));
    new_monster(nslime, 'S', &slimy);
    if (cansee(slimy.y, slimy.x))
    {
	nslime->t_oldch = chat(slimy.y, slimy.x);
	mvaddch2(slimy.y, slimy.x, 'S');
    }
    runto(&slimy);
}
