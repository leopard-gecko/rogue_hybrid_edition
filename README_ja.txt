Rogue Hybrid Edition

このソースツリーは、単一の実行ファイル "rogue" をビルドします。

この版の正式名称は "Rogue Hybrid Edition" です。

GitHub向けの概要は README.md にまとめています。OS別の案内は
README_mac_linux_ja.md / README_windows_ja.md を参照してください。

このハイブリッド版は Rogue 5.4.5 JEC を基礎に、DOS 1.48 の巻き物・
怪物・画面演出、Rogue 5.2 の怪物ルール、Clone III のスコア画面などの
要素を取り込んだものです。UTF-8 の日本語／英語メッセージ、カラー表示、
macOS/Linux 向けのビルド機能など、5.4.5 JEC 側の機能は維持しています。

ビルド
------

このソースツリーは、同梱されている Makefile をそのまま使用できます。
また、Linux などで環境に合わせた設定を先に行いたい場合のために、
軽量な configure スクリプトも用意しています。この configure は
Autoconf で生成されたものではなく、Makefile が読み込む config.mk を
作成するだけです。Makefile や config.h は生成しません。

macOS では、C コンパイラがまだ使えない場合は Xcode command line tools を
インストールしてください。

Linux では、C コンパイラ、make、pkg-config、および ncurses の
ワイド文字対応開発パッケージをインストールしてください。パッケージ名は
ディストリビューションによって異なりますが、代表的な例は以下の通りです。

    Debian / Ubuntu / Raspberry Pi OS: build-essential pkg-config libncurses-dev
    Fedora:                            gcc make pkg-config ncurses-devel
    Arch Linux:                        base-devel pkg-config ncurses
    Alpine Linux:                      build-base pkgconf ncurses-dev

インストールコマンドの例:

    macOS:
        xcode-select --install

    Debian / Ubuntu / Raspberry Pi OS:
        sudo apt update
        sudo apt install build-essential pkg-config libncurses-dev

    Fedora:
        sudo dnf install gcc make pkgconf-pkg-config ncurses-devel

    Arch Linux:
        sudo pacman -S --needed base-devel pkgconf ncurses

    Alpine Linux:
        sudo apk add build-base pkgconf ncurses-dev

通常は以下だけでビルドできます。

    make

configure を使う場合は、以下のように実行します。

    ./configure
    make

configure は、pkg-config、ncursesw-config、-lncursesw、-lncurses、-lcurses
の順に curses / ncurses を検出し、結果を config.mk に保存します。
config.mk は Makefile から自動的に読み込まれます。

標準のビルドでは、次の実行ファイルが作られます。

    ./rogue

標準のビルドでは、カラー表示などを有効にしたオプション既定値を使用します。

    color
    passgo
    noextchars
    nocursor

Rogue 本来に近いオプション既定値で、かつ英語を既定言語にする場合は
make original を使用します。巻き物の仕様と識別の巻き物1種類化は、
どのビルドでも共通です。

ローカル環境に合わせた設定は、make のコマンドラインから指定できます。例:

    make CC=clang
    make CFLAGS="-O2" LDFLAGS="..." LIBS="-lncursesw"

configure を使う場合は、代表的には以下のように指定できます。

    ./configure --program=jrogue
    ./configure --prefix=/usr --program=jrogue
    ./configure --default-language=ja
    ./configure --ja-man-style=mac
    ./configure --with-curses-libs="-lncursesw"

configure で作成された config.mk と config.log を削除するには、以下を
使用します。

    make distclean

Windowsでのビルドと配布
----------------------

WindowsではMSYS2 UCRT64とPDCursesMod VT版を使用します。通常のmakeでは
rogue.exeを作成します。ビルド環境、Windows固有の画面制御と配布方法は
WINDOWS.mdを参照してください。

    make check-tools
    make clean && make
    make dist.win

make dist.winでは、Hybrid Editionの配布用実行ファイルroguehe.exeを
1本だけビルドし、配布用ZIPを1つ作成します。Hybrid Editionに
オリジナル版はなく、roguehe_original.exeは作成・同梱しません。
配布ZIPにはWindows用README、LICENSE、日英の案内書を同梱します。

移植中に作成した不具合追跡用テストは撤去しました。現在make checkは
提供していません。Windows実機での動作確認はWINDOWS.mdを参照。

GitHub Actionsによる自動ビルド
----------------------------

.github/workflows/build.yml でLinux（x64/arm64）、macOS（Intel/Apple Silicon）、
Windows（UCRT64）をビルドします。Hybrid Editionの実行ファイルは各環境で
1本のみです。Windowsジョブではmake dist.winで配布ZIPを作り、
展開したRogue Hybrid EditionフォルダをArtifactとしてアップロードします。
GitHub Actions側がZIP形式で配布するため、ZIPが二重にならない方式です。
CIはビルドと配布物の確認が中心で、実機の画面表示・操作の検証は含みません。

ROGUEOPTSを起動コマンドの前に直接指定すると、既存の設定をその起動だけ
丸ごと置き換えます。既存のname=などを維持したい場合は、新しい
ROGUEOPTSに含めるか、既存の値に追記してください。

言語選択
--------

言語設定は ROGUEOPTS とゲーム中のオプション画面に集約されています。

起動時に言語を指定するには、ROGUEOPTS の language オプションを使用します。

    ROGUEOPTS="language=ja" ./rogue
    ROGUEOPTS="language=en" ./rogue
    ROGUEOPTS="language=auto" ./rogue

language=ja は日本語、language=en は英語です。language=auto は起動時の
初期言語を LC_ALL、LC_MESSAGES、LANG の順に確認して決定する内部的な
自動判定モードです。日本語ロケールでは日本語、それ以外では英語になります。

ROGUEOPTS の language 指定がない場合は、ビルド時の既定言語を使用します。
通常の make は auto、make japanese は日本語、make english は英語を既定に
します。make original は Rogue 本来寄りのオプション既定値を使用し、
言語は英語を既定にします。

configure を使用する場合は、次のように既定言語を指定できます。

    ./configure --default-language=auto
    ./configure --default-language=ja
    ./configure --default-language=en

ビルド時の既定値にかかわらず、ROGUEOPTS の language=ja/en/auto が
起動時には優先されます。auto は初期言語決定専用で、ゲーム中の選択肢には
表示されません。

プレイ中は o コマンドの「表示する言語」で、日本語は J、英語は E を
押して切り替えます。ユーザーが入力した名前や呼び名は UTF-8 文字列として
保持されます。

標準ビルドの既定値は、カラー表示、passgo、識別の巻き物を1種類にする
設定を有効にし、拡張文字は無効、通常プレイ中のカーソルは非表示にします。

怪物ルールの選択
------------------

怪物ルールは、ゲーム開始時の ROGUEOPTS でのみ選択できます。ゲーム中に
変更することはできませんが、現在の設定は v コマンドの英語表記のバージョン表示と、
オプション設定画面の最後の読み取り専用行で確認できます。既定値は monster=54 です。

    ROGUEOPTS=monster=54 ./rogue
    ROGUEOPTS=monster=148 ./rogue
    ROGUEOPTS=monster=52 ./rogue

monster=54 は、怪物の種類、特殊能力、行動、能力値、出現階、徘徊条件、
経験値を Rogue 5.4 仕様にします。monster=148 は同じ範囲を DOS 1.48
仕様にし、monster=52 は Rogue 5.2 仕様にします。怪物の色も、各モードで
選ばれる怪物の種類に合わせて切り替わります。マップ、視界、画面表示、
および浮遊・幻覚・怪物探知などプレイヤー状態との相互作用は、怪物の設定に
かかわらず Hybrid Edition／Rogue 5.4 方式です。怪物の能力値、特殊能力、
移動速度、攻撃内容だけが各怪物ルールに従います。他の初期設定と
組み合わせる場合はカンマで区切ります。

    ROGUEOPTS="monster=148,color,passgo" ./rogue

選択した怪物ルールはセーブデータに保存され、再開時にも維持されます。

マクロ機能
----------

DOS 1.48 の40文字マクロを、ファンクションキーを使わない操作で利用できます。
M でマクロを定義・変更し、x で実行します。実行キー x は自己呼び出しを
防ぐため、入力したマクロから自動的に取り除かれます。マクロの定義と実行
キーそのものはターンを消費せず、マクロ内の各コマンドが通常どおり処理されます。

初期値は v（バージョン表示）です。新規ゲームの初期値は ROGUEOPTS の
macro で指定できます。ゲーム中はoのオプション画面にあるmacro欄からも、
Mコマンドと同じ40文字制限で設定できます。

    ROGUEOPTS="macro=10s,monster=52" ./rogue

マクロはセーブデータに保存されます。マクロを保存していない旧版セーブでは、
起動時の ROGUEOPTS=macro の値、指定がなければ v が使用されます。

プログラム名とデータファイル名
------------------------------

実行ファイル名は、ビルド時に PROGRAM で変更できます。PROG も別名として
使えます。PROGRAM と PROG を同時に指定した場合は PROGRAM が優先されます。
既定では、セーブファイルとスコアファイルの名前も PROGRAM に
連動します。それぞれのファイル名は個別に上書きすることもできます。

例:

    make PROGRAM=jrogue
    make PROG=jrogue

configure を使う場合は、--program を使用します。

    ./configure --program=jrogue

この場合、実行ファイルは jrogue として作られ、プレイ時のデータファイルは
以下になります。

    jrogue.save
    jrogue.scr

2つのデータファイルを同じディレクトリに置く場合は、FILEDIR または
--file-dir を指定します。指定したディレクトリは make install 時に自動作成
されます。インストールせずに使用する場合は、事前に作成してください。

    make PROGRAM=jrogue FILEDIR=$HOME/.local/share/rogue
    ./configure --program=jrogue --file-dir=$HOME/.local/share/rogue

この場合、データファイルは以下になります。

    ~/.local/share/rogue/jrogue.save
    ~/.local/share/rogue/jrogue.scr

ファイル名を個別に指定することもできます。個別指定は FILEDIR より優先されます。

    make PROGRAM=jrogue SAVEFILE=my.save SCOREFILE=my.scr
    ./configure --program=jrogue --save-file=my.save --score-file=my.scr

インストール
------------

インストールは任意です。実行ファイル、英語版／日本語版のマニュアルページ、同梱文書を
/usr/local 以下にインストールするには、以下を使用します。

    sudo make install

パッケージ作成や一時的なインストール先を指定するために、DESTDIR と
prefix を使用できます。例:

    make install DESTDIR=/tmp/rogue-stage prefix=/usr

configure を使う場合は、インストール先を先に config.mk に保存できます。

    ./configure --prefix=/usr --program=jrogue
    make
    make install DESTDIR=/tmp/rogue-stage

アンインストールするには、同じインストール先の指定で以下を使用します。

    sudo make uninstall

素の make install では、日本語 man ページを Linux 向けの ja/man6 と、
macOS 向けの ja_JP.UTF-8/man6・ja.UTF-8/man6 にインストールします。
configure を使う場合は、--ja-man-style=auto によりOSに応じた場所が選ばれます。
必要に応じて --ja-man-style=linux、mac、all、none も指定できます。

make install は *.scr、*.save ファイルを作成・インストールしません。
これらはプレイ時のデータファイルであり、実行時のセーブファイル／
スコアファイル設定に従ってゲームが作成・使用します。

ファイル
--------

標準のセーブファイル:

    $(PROGRAM).save、通常は rogue.save

標準のスコアファイル:

    $(PROGRAM).scr、通常は rogue.scr

文書
----

ソースツリーには、以下のユーザー向け文書が含まれています。

    rogue_ja.txt     日本語プレーンテキスト解説書
    rogue_en.txt     Rogue 5.4.4 に基づき、このソースに合わせて更新した英語プレーンテキスト解説書
    rogue_ja.html    日本語 HTML 解説書
    rogue_en.html    英語 HTML 解説書
    rogue.6.en.in    英語版 man ページのテンプレート
    rogue.6.ja.in    日本語版 man ページのテンプレート

README_ja.txt は、ビルド、パッケージング、実行時の言語切り替えに関する
日本語の説明です。英語版は README_en.txt に分けています。

Rogue 5.4.5 JECからの主な変更点
------------------------------------

このハイブリッド版では、主に以下の変更を加えています。

    ・巻き物を DOS 1.48 の15種類と出現率に変更し、各効果も1.48仕様にした
    ・魔法の地図は新しく判明した地形を強調表示し、隠されたわなは公開しない仕様にした
    ・vorpalize weaponを追加し、対象怪物、戦闘ボーナス、初回の閃光、
      1回の振りかざし効果を1.48仕様にした
    ・識別の巻き物を1種類に固定した
    ・flush、seefloor、inven、idscrlをオプションから削除した
    ・tombstoneオプションを削除し、死亡時は常に墓石を表示するようにした
    ・terse有効時も、投擲物と魔法のミサイルの飛翔を一コマずつ表示するようにした
    ・地下2階へ到達するまでは、
      プレイヤーが通常戦闘で受けるダメージを端数切り上げで半減するDOS
      1.48由来の処理を、全怪物設定に共通するHybrid Edition仕様として採用した
    ・落とし戸から落ちた際の運判定、1d8ダメージ、落下による死亡を1.48仕様にした
    ・投擲時に水薬も選択でき、命中時に1.48由来の特殊効果が発生するようにした
    ・幻覚をおこす水薬を怪物に投げた場合は、
      頭が混乱する水薬とまったく同じ効果とメッセージになり、
      怪物が通常の混乱状態になるようにした
    ・空中に浮きあがる水薬を怪物に投げると、
      魔法への抵抗に応じて2〜4ターンまたは5〜10ターン浮遊し、アイテム拾得、
      金貨追跡、盗難を行わず、
      浮遊中のハエトリグサ／菫の大キノコはプレイヤーを拘束できないようにした
    ・体が動かなくなる水薬（7%）とのどをうるおす水薬（1%）を追加し、
      既存14種を比率に応じて合計92%へ再配分した
    ・DOS 1.48の拡張文字を移植し、
      extchars / noextcharsで切り替え可能にした（既定はnoextchars）
    ・拡張文字の有無にかかわらず、配色は5.4系の設定を維持した
    ・extchars有効時の部屋の壁を256色248、部屋のドアを256色173で表示するようにした
    ・extchars有効時は階段を反転表示にし、
      通路上の怪物とプレイヤーを単純な反転表示にした
    ・新規ゲーム開始時とセーブ再開時の案内をDOS 1.48方式にし、
      terseの有無に応じた「運命の洞窟へようこそ／おかえり」メッセージと、
      読み込み前の「〜から再開しています...」を表示するようにした
    ・ゲーム開始時のカーテン、階層移動時の画面収縮、
      死亡時のカーテン表示をDOS 1.48と同じ35ms刻みのアニメーションにした
    ・階層移動時の収縮枠も、extchars設定にかかわらずUTF-8では同じUnicode罫線、
      非UTF-8ではcurses ACSで描くようにした
    ・オプション画面で拡張文字などを切り替えて戻った際、
      ステータス行が消えることがある再描画不具合を修正した
    ・死亡アニメーション後の墓標は5.4系の形状、文字配置、配色を維持した
    ・巻き物を読んだ時と水薬を飲んだ時は呼び名を尋ねず、
      その種類の正式名称をただちに確定するようにした
    ・スコア画面をClone IIIと同じ配置にし、
      通常のゲーム終了後はスコア一覧を端末画面に残さないようにした
    ・スコア画面の色を調整し、
      「最 高 得 点 者」は今回の添付画像の黄色に近い色（256色 221）、
      「順位    得点   名前」は style に近い色（256色 114）、
      反転表示は type に近い色（256色 153）にした
    ・ROGUEOPTS専用の monster=54 / monster=148 / monster=52 を追加し、怪物の種類、
      特殊能力、行動、能力値、出現階、徘徊条件、
      経験値を各版の仕様へまとめて切り替えられるようにした（既定はmonster=54）
    ・monster=148では、DOS 1.48のスライムの距離依存移動と分裂、氷の怪物の凍気攻撃、
      各怪物の能力・行動・出現条件を移植した
    ・monster=52では、Rogue 5.2の巨大アリ、浮遊する目、菫の大キノコ、ミミック、
      紫の巨虫など26種類と、それぞれの特殊能力・行動・能力・出現条件を移植した
    ・DOS 1.48の40文字マクロをMで定義、xで実行する形で移植し、ROGUEOPTS、
      オプション画面、セーブ／復元に対応した
    ・魔法探知で有益／中立な品を$、
      呪われた／有害な品を+で示すDOS 1.48の善悪表示を移植した
    ・Ctrl-Pで直近5件を新しい順に巡回できるClone III風メッセージ履歴を追加し、
      セーブ／復元に対応した
    ・持ち物をすべて落とした後、最初の床上アイテムを拾うと床上品一覧と持ち物一覧が
      連結され、表示や拾得処理が破損する不具合を修正した
    ・「/」コマンドの画面記号一覧を、プレイヤー、地形、階段・わな、
      アイテム、魔法、怪物の順に整理した
    ・怪物の炎や凍気が反射して、同じターンに行動予定だった別の怪物、または
      発射した怪物自身を倒した際、解放済みの怪物データを参照して異常終了する
      不具合を修正した
    ・持ち物選択中に種類記号で一覧を絞り込めるClone III風フィルターを追加した
    ・持ちものを使うコマンドでは、
      DOS 1.48と同じく対象品だけの選択リストと選択メッセージを表示し、
      表示方式は5.4系のダンジョン画面への一時上書きを維持した。
      リスト外の持ちもの文字も入力でき、
      各コマンドは5.4系と同じ適否判定とエラーメッセージを行う
    ・DOS 1.48の「打撃のつえ」を別種類として追加し、
      通常の近接打撃と5%の強打を移植した
    ・打撃のつえの出現率を9%とし、
      既存14種類の相対的な出現率をなるべく保って合計100%に再配分した
    ・スコアごとに記録時の怪物ルールセットを保存し、
      後から設定を変更しても死亡原因の怪物名が変わらないようにした
      （スコアファイル形式を更新）
    ・monster=148／52で種類が変わる怪物にモード別の配色を追加し、
      1.48の氷の怪物・スライム・ウル＝ヴァイルと、5.2の巨大アリ、浮遊する目、
      菫の大キノコなどを固有色で表示するようにした
    ・言語設定を5.4.5日英版と同じ方式に整理し、起動時の指定をROGUEOPTSの
      language=ja / language=en / language=auto に統一した。autoは初期言語の
      自動判定専用とし、ゲーム中はJ/Eの2択、make originalは英語既定とした
    ・rogue_ja.html / rogue_ja.txt の内容を配布サイトのHybrid Edition版案内書に統一した
    ・巻き物を読んだ時のメッセージ処理をDOS 1.48に合わせて整理し、
      terse時の短縮表示を日本語・英語で統一し、食糧発見成功時の表示も
      通常のメッセージ行へ戻した。怪物殺し武器の閃光も幻覚状態ではなく
      terse設定に従うよう修正した
