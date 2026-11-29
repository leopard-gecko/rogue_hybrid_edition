Rogue Hybrid Edition 108 — Windows版
======================================

Rogueは、文字や記号で描かれた迷宮を探索するコンピューターRPGです。
Rogue Hybrid Editionは、Rogue 5.4.5を基礎にDOS 1.48、5.2などの
怪物ルールや演出を取り入れた派生版です。

■ 起動するファイル

  @PROGRAM@.exe            Rogue Hybrid Edition（日本語・英語の自動選択）

Windows TerminalまたはConsoleHostで起動できます。ダブルクリック起動では
80×24文字の画面を使用します。既存のターミナルで起動した場合は端末サイズを
変更しません。Hybrid Editionに別のオリジナル版はありません。

■ 操作の基本

  h j k l / 矢印キー    移動
  o                   オプション変更（表示する言語など）
  v                   バージョン・現在の怪物ルール確認
  S                   セーブして終了
  Q                   ゲームの終了

詳しい操作方法は同梱の日本語案内書 rogue_ja.txt / rogue_ja.html を参照。

■ セーブとスコア

  既定のセーブファイル: @SAVEFILE@
  既定のスコアファイル: @SCOREFILE@

保存したゲームはコマンドラインで「@PROGRAM@.exe -r」を指定して再開
できます。ファイルがない場合は、その旨を表示して終了します。
終了時のスコアは正常に画面へ表示されます。

■ 設定

ROGUEOPTSで language=ja / language=en、name=プレイヤー名、
monster=54 / monster=148 / monster=52 などを指定できます。
monster= はゲーム開始時のみ指定でき、保存後の再開でも維持されます。
設定済みのROGUEOPTSをコマンド行で再指定すると、その起動時だけ設定全体が
置き換わる点に注意してください。

■ 同梱ファイル

  README_ja.txt / README_en.txt      Windows版の説明
  rogue_ja.txt / rogue_en.txt        案内書（テキスト）
  rogue_ja.html / rogue_en.html      案内書（HTML）
  LICENSE.TXT                        ライセンス

著作権・ライセンスについては LICENSE.TXT をご覧ください。
