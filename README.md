# Rogue Hybrid Edition

**Rogue Hybrid Edition 108**

Rogueは、1980年頃に誕生した、文字や記号で描かれた迷宮を探索するコンピューターRPGです。プレイヤーは怪物と戦い、さまざまな道具を使いながら、迷宮の奥に隠された「イェンダーの魔除け」を探します。いわゆる「ローグライクゲーム」の元祖です。

**Rogue Hybrid Edition** は、**Rogue 5.4.5 JEC** を基礎として、DOS版Rogue 1.48を参考にした巻き物・水薬・画面演出、Rogue 5.4・Rogue 5.2・DOS版の怪物ルールを選択できるシステム、Rogue Clone IIIを参考にした表示機能など、さまざまなRogueのバージョンを組み合わせた独自の派生版です。

*Rogue is a classic computer RPG dating from around 1980. Players explore character-based dungeons, fight monsters, use items, and seek the Amulet of Yendor. It is the origin of the roguelike genre.*

***Rogue Hybrid Edition** is an original derivative based on **Rogue 5.4.5 JEC**, combining elements from various versions of Rogue: scrolls, potions, and visual effects inspired by DOS Rogue 1.48; a system for choosing among Rogue 5.4, Rogue 5.2, and DOS-version monster rules; and display features inspired by Rogue Clone III.*

## 主な特徴 / Main features

- 日本語・英語の切り替え、UTF-8での名前入力、カラー表示。  
  *Japanese/English language switching, UTF-8 names, and color display.*
- ゲーム開始時に怪物ルールを選択：`monster=54`（既定）、`monster=148`、`monster=52`。  
  *Selectable monster rules on starting a new game; the chosen rules are saved with the game.*
- DOS 1.48風のカーテン演出、巻き物、投げた水薬の効果、40文字マクロ。  
  *DOS 1.48-inspired curtains, scrolls, thrown-potion effects and a 40-character macro.*
- Clone III風のスコア表示・メッセージ履歴と、現代の端末に合わせた描画。  
  *Clone III-inspired score display and message history, adapted for modern terminals.*

## 対応環境とREADME / Platforms and documentation

macOS、Linux（Raspberry Pi OSを含む環境向けのビルド手順）、Windows 10 / 11向けのソースとビルド方法を用意しています。具体的な前提条件・起動方法・セーブ処理は次のREADMEをご覧ください。

*Build instructions are provided for macOS, Linux (including Raspberry Pi OS environments), and Windows 10/11. Choose the platform and language below.*

| 対象OS / Platform | 日本語 | English |
| --- | --- | --- |
| macOS / Linux / Raspberry Pi OS | [README（日本語）](README_mac_linux_ja.md) | [README (English)](README_mac_linux_en.md) |
| Windows 10 / 11 | [README（日本語）](README_windows_ja.md) | [README (English)](README_windows_en.md) |

macOS/Linuxでは基本的に `make`、WindowsではMSYS2 UCRT64を使用します。Windows配布ZIPには `roguehe.exe` **1本**と日英の案内書・ライセンスを同梱します。

*Normally use `make` on macOS/Linux and MSYS2 UCRT64 on Windows. The Windows binary archive contains only `roguehe.exe`, together with guides and license information.*

より詳しいソース・設定の説明は [README_ja.txt](README_ja.txt) / [README_en.txt](README_en.txt) と [WINDOWS.md](WINDOWS.md) にあります。

## 【運命の洞窟】への案内書 / A Guide to the Dungeons of Doom

操作、アイテム、メッセージ、各種オプションについては、日英の案内書を同梱しています。HTML版はブラウザーで、TXT版は等幅フォントのテキスト表示で閲覧できます。

*Japanese and English guides cover controls, items, messages, and options. Both HTML and plain-text formats are included.*

| 言語 / Language | HTML | TXT |
| --- | --- | --- |
| 日本語 | [rogue_ja.html](rogue_ja.html) | [rogue_ja.txt](rogue_ja.txt) |
| English | [rogue_en.html](rogue_en.html) | [rogue_en.txt](rogue_en.txt) |

## 著作権・ライセンス / Copyright and license

元のRogue、第三者のコード、Rogue 5.4.5pから受け継いだ機能、JEC/Hybridの追加・変更部分については [LICENSE.TXT](LICENSE.TXT) をご覧ください。元のライセンス条項は維持しています。

*See [LICENSE.TXT](LICENSE.TXT) for the original Rogue and third-party notices, acknowledgments of Rogue 5.4.5p, and the terms for JEC/Hybrid contributions. Existing license terms are preserved.*

## リリース準備 / Preparing releases

GitHub Actionsの **Prepare release** から、新しいタグを指定してソースとWindows配布ZIPを作成できます。詳しい操作、既存タグを保護するテストモード、Homebrew Formulaの取り扱いは [RELEASING.md](RELEASING.md) をご覧ください。

*Use the **Prepare release** GitHub Actions workflow to build source and Windows archives for a new tag. See [RELEASING.md](RELEASING.md) for browser-only steps, test mode, and Homebrew Formula generation.*
