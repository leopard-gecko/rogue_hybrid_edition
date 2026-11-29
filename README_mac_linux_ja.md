# Rogue Hybrid Edition 108 — macOS / Linux版

Rogue Hybrid EditionはRogue 5.4.5 JECを基礎に、DOS版Rogue 1.48の要素、Rogue 5.2風の怪物ルール、Clone III風の表示機能を組み合わせた派生版です。**オリジナル版という別の実行ファイルは配布しません。**

## ビルドに必要なもの

macOSではCコンパイラ（未導入なら `xcode-select --install`）を使用します。LinuxおよびRaspberry Pi OSではCコンパイラ、`make`、`pkg-config`、ワイド文字対応ncurses開発パッケージが必要です。

Debian / Ubuntu / Raspberry Pi OSの例：

```sh
sudo apt update
sudo apt install build-essential pkg-config libncurses-dev
```

Fedoraの例：`sudo dnf install gcc make pkgconf-pkg-config ncurses-devel`。

## ビルドと起動

```sh
make
./rogue
```

必要に応じて、簡易設定スクリプトを使用できます。

```sh
./configure
make
```

ビルド時の実行名を `roguehe` にする場合：

```sh
make PROGRAM=roguehe
./roguehe
```

`PROGRAM=` と `PROG=` の両方を受け付けます。初期のセーブ・スコア名は実行ファイル名に連動し、上記の例では `roguehe.save` / `roguehe.scr` になります。`SAVEFILE=`、`SCOREFILE=`、`FILEDIR=` でも設定できます。

インストールは任意です。必要なら `sudo make install`、アンインストールは `sudo make uninstall` を使用してください。`./configure --prefix=... --program=...` も利用できます。

## 言語とゲーム設定

起動時の表示言語は `ROGUEOPTS` の `language=ja` / `language=en` で指定し、ゲーム中は `o` コマンドの言語項目から切り替えられます。

```sh
ROGUEOPTS='language=ja,name=ブルー・ミーニー,monster=52' ./rogue
```

怪物ルールは `monster=54`（5.4系、既定）、`monster=148`（DOS 1.48系）、`monster=52`（5.2系）から**新規ゲーム開始時**に選択します。ゲーム中には変更できず、選択したルールはセーブデータに保存されます。

40文字マクロは `M` で設定、`x` で実行します。`o` で一般のオプション変更、`v` でバージョンと怪物ルールを確認できます。

**注意：** `ROGUEOPTS='...' ./rogue` は、その起動時に既存の `ROGUEOPTS` 全体を置き換えます。既存の `name=` などを引き継ぐには、新しい指定へ明示的に含めてください。

## 保存・終了・スコア

`S` はセーブして終了、`Q` はゲーム終了です。既定のセーブから再開するには `./rogue -r`、スコア一覧だけを表示するには `./rogue -s` を使用します。再開成功時には、読み込んだセーブファイルは削除される仕様です。

## 案内書・ライセンス

- [日本語案内書（HTML）](rogue_ja.html) / [テキスト](rogue_ja.txt)
- [英語案内書（HTML）](rogue_en.html) / [テキスト](rogue_en.txt)
- [LICENSE.TXT](LICENSE.TXT)

ビルド変数、`configure` の引数、manページのインストール先、ゲームシステムの細部は [README_ja.txt](README_ja.txt) を参照してください。
