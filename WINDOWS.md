# Rogue Hybrid Edition 108 — Windows版のビルドと配布

## 実装範囲

- MSYS2 UCRT64 / PDCursesMod のVTバックエンドでの日本語・英語表示。
- Explorerから直接起動した場合の80×24自動リサイズ。シェル起動時は端末サイズを変更しない。
- UTF-8入力、Unicodeファイル名でのセーブ・再開・スコア記録。
- カラー256色とRGB床色、カーソル復元・ちらつき対策、カーテン演出。
- Windows Terminal / ConsoleHost / UCRT64(mintty)のスコア表示。
- セーブファイルがない状態の `-r` は、エラー表示後に正常な後始末で終了。
- 怪物ルール `monster=54`, `monster=148`, `monster=52` を保存・再開時も維持。

ゲームルール、セーブ形式、配布番号108は変更していません。

## 開発環境とビルド

MSYS2 **UCRT64**シェルで次をインストールします。

```sh
pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-pdcurses zip
make check-tools
make clean && make
```

通常の `make` は `rogue.exe` を作ります。`make PROGRAM=roguehe` で実行
ファイル名を指定できます。`make original` は開発者向けに既定オプションを
切り替えて同一名で再ビルドする互換ターゲットであり、別の「Hybrid原典版」では
ありません。Windows配布用ZIPにはその設定版を含めません。ビルド後は、
ダブルクリックとUCRT64の両方から起動・セーブ・スコア表示を確認してください。

## 配布ZIPの作成

```sh
make dist.win
```

`rogue_hybrid_edition_108_win.zip` を作成します。展開すると
`Rogue Hybrid Edition` フォルダが1つでき、その中に次を収めます。

- `roguehe.exe`: Rogue Hybrid Edition（起動言語は自動判定）
- `README_ja.txt`, `README_en.txt`: Windows配布版の操作説明
- `LICENSE.TXT`, `rogue_ja.txt`, `rogue_en.txt`, `rogue_ja.html`, `rogue_en.html`

配布用実行ファイルの既定の保存名・スコア名は **`roguehe.save` / `roguehe.scr`** です。
Hybrid Editionに別のオリジナル版はないため、配布用EXEは1本だけビルドします。
配布物には開発用ソース・一時テスト・段階別メモ・オブジェクトを含めません。
ZIPの内側にZIPは入りません。

`make dist.win PROGRAM=example`（または `PROG=example`）で
EXE名・保存名・スコア名・ZIP名を変更できます。配布用では `FILEDIR` 等の
ローカルビルド設定を使用せず、同じフォルダのデータファイルを既定とします。

通常の `make` と `make original` は引き続き使用できます。

## Windows実機での確認

1. ダブルクリック起動ではカーテンが滑らかに上下し、迷宮は80×24に収まること。
2. UCRT64、Windows Terminal、ConsoleHostで日本語とスコアが崩れないこと。
3. 床が暗い青色になり、スコアの強調色とカーソル復元が正常なこと。
4. 3種類の怪物ルールで、セーブと再開が正常なこと。
5. セーブがない状態で `roguehe.exe -r` を起動すると、Assertionなしに終了すること。
6. 配布ZIPを展開し、MSYS2のPATHに依存しない起動が可能なこと。

`ROGUEOPTS='...' ./rogue.exe` の形式は、既存のROGUEOPTSをその起動時だけ
**丸ごと置換**します。設定済みの `name=` などを維持する場合は、連結または
新しい値への明示が必要です。

## GitHub Actions（第7段階）

`.github/workflows/build.yml` に自動ビルドを設定しています。
`main` へのpush、pull request、およびActions画面からの手動実行で起動します。

- Linux x64 / arm64（Ubuntu 24.04）、macOS Intel / Apple Silicon：
  `roguehe` を1本ビルドし、実行ファイルと日英README、LICENSEをArtifact化します。
- Windows（windows-2025、MSYS2 UCRT64 / PDCursesMod VT）：
  `make dist.win` で `rogue_hybrid_edition_108_win.zip` を1個作成します。
  そのZIPを展開した `Rogue Hybrid Edition` フォルダをArtifactとして保存します。
  `roguehe.exe` は1本だけで、`roguehe_original.exe` は作成しません。

GitHub ActionsのArtifact自体がZIPになるため、`make dist.win` で作成した
ZIPをそのままArtifactへアップロードすると二重ZIPになります。
本ワークフローでは展開後のフォルダをアップロードし、ダウンロード時に
**1回だけ展開すれば使える構成**にしています。WindowsジョブではZIPの
完全性、収録ファイル数（8個）、EXE数（1個）、二重ZIPの不在を確認します。

移植中の不具合追跡用モック・単体テスト・段階別テスト用コードは第6段階で撤去し、
`make check` はありません。CIで行うのはビルドと配布物の構造確認であり、
対話的な操作・画面表示・カーソル色を自動検証するものではありません。
Windows実機での確認が引き続き必要です。

GitHub Actionsで作成したUnix版は、実行環境によってcursesライブラリ等の
動的リンク依存があることに注意してください。Windows版もCIが成功した後、
UCRT64をインストールしていないWindows端末でダブルクリック起動を確認してください。
