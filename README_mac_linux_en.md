# Rogue Hybrid Edition 108 — macOS / Linux

Rogue Hybrid Edition is a derivative based on Rogue 5.4.5 JEC, combining elements modeled on DOS Rogue 1.48, Rogue 5.2-style monster rules, and selected Clone III-style display features. **There is no separately distributed “original edition.”**

## Requirements

On macOS, use a C compiler (`xcode-select --install` if command-line tools are missing). On Linux and Raspberry Pi OS, install a C compiler, `make`, `pkg-config`, and wide-character ncurses development headers.

On Debian / Ubuntu / Raspberry Pi OS:

```sh
sudo apt update
sudo apt install build-essential pkg-config libncurses-dev
```

On Fedora: `sudo dnf install gcc make pkgconf-pkg-config ncurses-devel`.

## Build and launch

```sh
make
./rogue
```

An optional lightweight configuration script is available:

```sh
./configure
make
```

To name the executable `roguehe`:

```sh
make PROGRAM=roguehe
./roguehe
```

`PROGRAM=` and `PROG=` are both supported. The default save/score names follow the program name (`roguehe.save` / `roguehe.scr` in this example). `SAVEFILE=`, `SCOREFILE=`, and `FILEDIR=` can override the paths.

Installation is optional: `sudo make install` and `sudo make uninstall`. Configuration options include `./configure --prefix=... --program=...`.

## Language and options

Use `ROGUEOPTS` with `language=ja` or `language=en` for the initial language. The `o` command switches languages during play.

```sh
ROGUEOPTS='language=ja,name=Blue-Meanie,monster=52' ./rogue
```

Choose monster rules at the start of a **new game**: `monster=54` (default, Rogue 5.4 family), `monster=148` (DOS 1.48), or `monster=52` (Rogue 5.2). The selected rules are saved and retained on restore.

Press `M` to define a 40-character macro and `x` to run it. Press `o` to edit options and `v` to inspect the version and active monster rules.

**Note:** `ROGUEOPTS='...' ./rogue` replaces the existing environment setting for that invocation. Include any previous `name=` and other options explicitly if you want to keep them.

## Save, quit, and scores

Use `S` to save and quit, or `Q` to quit. Start from the default save file with `./rogue -r`, or print scores with `./rogue -s`. Successfully restored save files are removed by design.

## Guides and license

- [Japanese guide (HTML)](rogue_ja.html) / [text](rogue_ja.txt)
- [English guide (HTML)](rogue_en.html) / [text](rogue_en.txt)
- [LICENSE.TXT](LICENSE.TXT)

See [README_en.txt](README_en.txt) for the full set of build variables, `configure` options, man-page installation paths, and detailed game differences.
