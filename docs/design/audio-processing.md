# 音声認識と再接続

音声を受け取る処理とネットワーク通信を分離しています。通信の待ち時間を OBS の音声処理に持ち込まないためです。

## 取得と変換

[AudioCapture](../../src/audio-capture.cpp) はミュート中の入力を破棄します。各チャンネルを平均してモノラル化し、[キュー](../../src/spsc-queue.h) に渡します。空きがないときに新しいフレームを捨てるため、混雑時に音声の一部が欠ける場合があります。

[通信スレッド](../../src/realtime-session.cpp) で [PcmConverter](../../src/pcm-converter.cpp) を使って 24 kHz のモノラル PCM16 に変換し、100 ms 分ずつ送信します。[接続要求](../../src/core/prompts.cpp) の音声形式もこの変換に合わせます。

## 字幕の途中表示と確定

[RealtimeClient](../../src/realtime-client.cpp) が WebSocket でイベントを受け取ります。接続時に音声認識の言語に応じた指示文と語句を送ります。発話の境界を決めるのはサーバーの音声区間検出です。検出言語を使って翻訳先を切り替える処理はありません。

[CaptionRouter](../../src/core/caption-router.cpp) は発話ごとに差分を連結し、確定原文で置き換えます。[TurnTracker](../../src/core/turn-tracker.cpp) が発話の順序を管理します。確定通知の到着順が前後しても、生成側に発話順で原文を渡します。

## 再接続

切断時に未確定の発話と待機中の音声を捨てます。開始時の設定と生成中の処理を維持し、発話の連番を引き継ぎます。連番を戻すと再接続後の翻訳が古い結果として破棄されるためです。

[再試行の規則](../../src/core/retry-policy.h) と [待機時間の計算](../../src/core/retry-policy.cpp) で最大 5 回まで再接続します。[開始要求のエラー判定](../../src/core/session-error.h) で認証や設定の問題を区別します。

[単体テスト](../../tests/core-tests.cpp) の `router_accumulates_deltas_and_ignores_older`、`sequences_continue_after_reset`、`retry_policy` が差分、連番、再試行の境界を検証します。音声の認識精度と接続の復旧には実際の接続での確認が必要です。
