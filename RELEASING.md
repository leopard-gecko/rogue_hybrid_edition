# Rogue Hybrid Edition — Prepare release

Rogue Hybrid Editionのゲーム本体の版数 `108` と、GitHub Releaseの配布番号 `v001`・`v002`・`v003` … は別です。既存の `v001` / `v002` は書き換えません。

## GitHubのWeb画面から

1. 変更を `main` に反映します。
2. **Actions → Prepare release → Run workflow** を開きます。通常はブランチ `main` を選択します。
3. `tag_name` に未使用の3桁のタグ（例：`v003`）を入力します。
4. `target_commit` は空欄なら選択ブランチのHEADを使用します。特定のコミットをリリースする場合のみ40桁のSHAを入力します。
5. 既存タグの動作確認には `test_mode` を有効にします。タグもReleaseも作成しません。通常の公開準備では無効のまま実行してください。
6. ビルド・配布物検査の成功後にタグと**下書きRelease**を作成します。配布物とタイトルを確認してからGitHubの **Publish release** を押してください。

## 自動で作成されるもの

- ソース：`rogue_hybrid_edition-003.tar.gz`（内部フォルダ名は `rogue_hybrid_edition_108`）
- Windows：`roguehe-windows-003.zip`（フォルダ `Rogue Hybrid Edition` 内に `roguehe.exe` 1本）
- macOS / Linux / Windows のActionsビルドArtifact
- Homebrew用 `roguehe.rb`（実際に生成したソースアーカイブのSHA-256を記載）

Buildワークフローは通常のpush / PR / 手動ビルドに加え、`vNNN` タグをpushした場合も下書きReleaseを作成します。既存のタグ／Releaseは上書きしません。

GitHub ActionsのArtifactはダウンロード時にZIPになります。Windowsの通常ビルドArtifactは**展開済みフォルダ**をアップロードして二重ZIPを避けます。一方、下書きReleaseには `make dist.win` で作成した**元のZIPそのもの**を添付します。

Homebrew FormulaのArtifactは下書きReleaseを**公開してから** `homebrew-game` に反映してください。`test_mode` で生成したFormulaは確認用であり、既存Release用の正式なSHA-256とは一致しないことがあります。

## 必要なリポジトリ設定

GitHubの **Settings → Actions → General → Workflow permissions** で、Release作成に必要な権限を許可してください。ワークフロー内の`draft` / `release`ジョブは `contents: write` を要求します。組織・リポジトリの設定が優先される場合は、その設定も確認してください。
