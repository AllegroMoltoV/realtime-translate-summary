# リアルタイム字幕・翻訳・要約の文書

配信の準備とビルドの手順を [README](../README.md) にまとめています。

## 画面と用語

| 目的 | 参照先 |
| --- | --- |
| 日英のラベルと用語の意味を調べる | [用語集](term/glossary.md) |
| 設定、表示先、エラー時の動作を確認する | [画面仕様](design/user-interface.md) |

## プラグインの改造

- [全体構成と変更箇所](design/architecture.md) で、処理の分担、設定の保存先、言語を追加する際の影響範囲を確認できます。
- [音声認識と再接続](design/audio-processing.md) で、音声から確定原文を得るまでの流れを説明します。
- [翻訳と概要](design/text-generation.md) で、生成要求、表示順、更新間隔、文字数の制約を説明します。

## 初回リリース時の調査と検証

各記録には当時のモデル、言語設定、検証環境が記載されています。

| 内容 | 報告 | 記録 |
| --- | --- | --- |
| API と依存ライブラリ | [事前調査](reports/2026-11-10-preflight-investigation.md) | — |
| 音声入力から表示まで | [動作確認](reports/2026-11-10-stage1-verification.md) | [OBS ログ](logs/2026-11-10-stage1-verify-obs-log-excerpt.txt) |
| 翻訳と概要のモデル | [品質比較](reports/2026-11-10-model-comparison.md) | [標準の評価](logs/2026-11-10-model-eval/)、[追加評価](logs/2026-11-10-model-eval-low/)、[OBS ログ](logs/2026-11-10-stage3-verify-obs-log-excerpt.txt) |
| 導入と画面操作 | [利用者レビュー](reports/2026-11-10-stage4-user-review.md) | — |
| 再接続と長時間の利用 | [障害時の動作](reports/2026-11-10-stage5-reconnect.md) | [OBS ログ](logs/2026-11-10-stage5-reconnect-obs-log-excerpt.txt) |
