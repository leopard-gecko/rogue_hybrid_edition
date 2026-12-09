# Rogue Hybrid Edition — Prepare release

ゲーム本体は **Hybrid Edition** と表示します。ゲーム内に配布番号は表示せず、
GitHub Release のタグ `v001`・`v002`・`v003` … で配布を管理します。
公開済みの `v001` / `v002` とそのファイルは変更しません。

## GitHub の Web 画面から

1. 修正したソースを `main` に反映します。
2. **Actions → Prepare release → Run workflow** を選択します。
3. `tag_name` に未使用の3桁タグ（例：`v003`）を入力します。
4. `target_commit` は通常空欄にします。特定のコミットを指定する場合だけ40桁の SHA を入力します。
5. `test_mode` を有効にすると、ビルドと配布物の生成のみを検証し、タグや Release は作りません。
6. すべてのビルドと検査が通った場合、新しいタグと下書き Release が作られます。
   内容を確認後、**Publish release** で公開してください。

`vNNN` タグを push した場合も、通常の Build ワークフローから下書き Release が作成されます。
既存タグと既存 Release の上書きは行いません。

## 配布物

| 種別 | GitHub Release に添付する名前 |
| --- | --- |
| ソース | `rogue_hybrid_edition-src.tar.gz` |
| Windows | `rogue_hybrid_edition_win.zip` |

名前は各リリースで共通ですが、GitHub 上の URL はタグごとに異なります。
ソースの展開先は `rogue_hybrid_edition/` です。
Windows ZIP には `Rogue Hybrid Edition/roguehe.exe` 1本と、日英のREADME・案内書・ライセンスを収録します。

GitHub Actions の通常ビルド Artifact は、Windows 配布ZIPを一度展開してからアップロードするため、ダウンロード後に二重ZIPになりません。
Release には元の ZIP ファイルを直接添付します。

## Homebrew Formula

Formula `roguehe.rb` は、今回作成したソースアーカイブの SHA-256 を使って自動生成します。
`v003` は `version "0.003"`、`v004` は `version "0.004"` とします。
以前のFormulaからの更新をHomebrewが正しく認識できるよう、
`version_scheme 1` を指定します。`revision` は使用しません。

Formula はActionsのArtifactから取り出し、**下書きReleaseを公開した後**に
別リポジトリ `homebrew-game` へ反映してください。
テストモードで生成したFormulaは検証用であり、公開用には使用しません。

## GitHub Actions の権限

Release 作成のジョブには `contents: write` を指定しています。
リポジトリ／組織の Actions 設定で GitHub Actions が必要な権限を使用できるか確認してください。
