# Rogue Hybrid Edition 108 — Windows版

Windows 10 / 11（64ビット）向けのRogue Hybrid Editionです。**配布版の実行ファイルは `roguehe.exe` 1本だけ**で、`roguehe_original.exe` はありません。

## 配布ZIPから起動する

`rogue_hybrid_edition_108_win.zip` を展開すると、`Rogue Hybrid Edition` フォルダーができます。その中の `roguehe.exe` をダブルクリックしてください。通常は日本語・英語をOSの設定に応じて選択します。

Windows Terminal / ConsoleHostでの直接起動では80×24文字へ調整する処理が働きます。既に開いているターミナルから起動した場合は、端末サイズを変更しません。

## ターミナルからの起動と保存

PowerShellで展開先フォルダーを開いた場合：

```powershell
.\roguehe.exe
.\roguehe.exe -r
.\roguehe.exe -s
```

`-r` は既定のセーブデータから再開、`-s` はスコア一覧の表示です。既定のファイルは `roguehe.save` / `roguehe.scr` で、通常は起動時の作業フォルダーに置かれます。`S` でセーブして終了、`Q` でゲームを終了します。再開に成功すると元のセーブファイルは削除されるので、必要なら事前にコピーしてください。

## 言語と怪物ルール

ゲーム中の `o` で表示言語などを変更できます。開始時の `ROGUEOPTS` は `language=ja` / `language=en`、`name=...`、`monster=54` / `monster=148` / `monster=52` に対応します。怪物ルールは新規ゲーム開始時の選択で、再開後も維持されます。

PowerShellで起動する例：

```powershell
$env:ROGUEOPTS = 'language=ja,name=ブルー・ミーニー,monster=52'
.\roguehe.exe
```

この設定はPowerShellのプロセス内と、そこから起動したゲームに適用されます。Explorerからのダブルクリックで同じ設定を使う場合は、Windowsのユーザー環境変数として `ROGUEOPTS` を設定してください。

ゲーム中の `M` で40文字マクロを設定、`x` で実行、`v` で怪物ルールを確認できます。

## ソースからビルドする場合

[MSYS2](https://www.msys2.org/) の **UCRT64** シェルで：

```sh
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pdcurses zip
make check-tools
make clean && make
```

通常の `make` は `rogue.exe` を作ります。配布用ZIPを生成するときだけ次を実行します。

```sh
make dist.win
```

その際は `roguehe.exe` **1本**と日英README・案内書・`LICENSE.TXT` がZIPに収録されます。Windows配布手順と確認項目の詳細は [WINDOWS.md](WINDOWS.md) を参照してください。

## 同梱案内書とライセンス

[rogue_ja.html](rogue_ja.html) / [rogue_ja.txt](rogue_ja.txt)（日本語）、[rogue_en.html](rogue_en.html) / [rogue_en.txt](rogue_en.txt)（英語）、[LICENSE.TXT](LICENSE.TXT)。配布ZIPには、このMarkdownではなくWindows用の `README_ja.txt` / `README_en.txt` が入ります。
