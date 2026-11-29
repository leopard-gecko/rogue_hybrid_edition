Rogue Hybrid Edition 108 — Windows Edition
===========================================

Rogue is a classic text-based dungeon exploration RPG. Rogue Hybrid Edition
combines Rogue 5.4.5 with selected DOS 1.48 and Rogue 5.2 monster rules and
screen effects.

STARTING THE GAME

  @PROGRAM@.exe            Rogue Hybrid Edition (automatic language selection)

Double-click the executable to launch a Windows Terminal / ConsoleHost
session sized for an 80x24 dungeon. Running from an existing terminal will not
resize that terminal. Hybrid Edition has no separate original edition.

BASIC KEYS

  h j k l / arrow keys    Move
  o                     Change options (including language)
  v                     Display version / selected monster rules
  S                     Save and quit
  Q                     Quit

For the full guide, see rogue_en.txt or rogue_en.html.

SAVE AND SCORE FILES

  Default save file:  @SAVEFILE@
  Default score file: @SCOREFILE@

To restore a saved game from the command line, run "@PROGRAM@.exe -r".
If there is no saved game, an error is shown and the game exits cleanly.

OPTIONS

ROGUEOPTS accepts language=ja / language=en, name=your-name, and monster=54 /
monster=148 / monster=52. Monster rules are chosen when a new game starts and
are preserved by save/restore. Assigning ROGUEOPTS on the launch command line
replaces its existing value for that invocation; include any previous options
you want to keep.

INCLUDED FILES

  README_ja.txt / README_en.txt      Windows release notes
  rogue_ja.txt / rogue_en.txt        Text guides
  rogue_ja.html / rogue_en.html      HTML guides
  LICENSE.TXT                        License terms

See LICENSE.TXT for copyright and license details.
