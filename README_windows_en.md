# Rogue Hybrid Edition 108 — Windows

Rogue Hybrid Edition for 64-bit Windows 10 / 11. **The binary distribution contains only `roguehe.exe`**; there is no `roguehe_original.exe`.

## Launch from the binary ZIP

Extract `rogue_hybrid_edition_108_win.zip`. The archive contains one `Rogue Hybrid Edition` folder. Double-click `roguehe.exe` to play. The initial display language follows the system locale by default.

Direct launches through Windows Terminal / ConsoleHost request an 80×24 character viewport. Starting the game from an existing shell does not resize that shell.

## Command-line use, saves, and scores

From PowerShell in the extracted folder:

```powershell
.\roguehe.exe
.\roguehe.exe -r
.\roguehe.exe -s
```

`-r` restores the default save file and `-s` prints the score list. Default data filenames are `roguehe.save` and `roguehe.scr`, normally under the working directory. Press `S` to save and quit or `Q` to quit. A successfully restored save file is removed, so make a copy first if you need to keep it.

## Language and monster rules

Use `o` during play for language and other options. `ROGUEOPTS` accepts `language=ja` / `language=en`, `name=...`, and `monster=54` / `monster=148` / `monster=52`. Choose monster rules before starting a new game; they are retained through save/restore.

PowerShell example:

```powershell
$env:ROGUEOPTS = 'language=en,name=Blue-Meanie,monster=148'
.\roguehe.exe
```

That variable applies to the PowerShell process and programs launched from it. For Explorer double-click launching, set `ROGUEOPTS` as a Windows user environment variable instead.

Press `M` to define the 40-character macro, `x` to execute it, and `v` to check the active monster rules.

## Building from source

Use the **UCRT64** environment of [MSYS2](https://www.msys2.org/):

```sh
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pdcurses zip
make check-tools
make clean && make
```

A plain `make` produces `rogue.exe`. Build the distributable ZIP with:

```sh
make dist.win
```

The ZIP contains exactly **one** game EXE (`roguehe.exe`), bilingual readmes/guides, and `LICENSE.TXT`. See [WINDOWS.md](WINDOWS.md) for implementation and release checks.

## Guides and license

[Japanese HTML](rogue_ja.html) / [Japanese text](rogue_ja.txt); [English HTML](rogue_en.html) / [English text](rogue_en.txt); [LICENSE.TXT](LICENSE.TXT). The Windows binary archive uses `README_ja.txt` / `README_en.txt` rather than these Markdown documents.
