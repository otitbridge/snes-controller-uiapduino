# SFCゲームパッドの3ボタン更新

UIAPduino V1.4とMacで確認した開発版。初回導入には基板のRESETを使う。以後はSFCのA＋B＋STARTだけを押して更新待機に入れる。常駐するUSB更新コードはN64版と共通。スクリプト名の `n64` はそのままに、引数で `sfc` を指定する。

| 操作 | リポジトリのルートで実行するコマンド |
| --- | --- |
| ビルド | `bash scripts/build_n64_usb_update.sh sfc` |
| 初回導入 | `python3 scripts/flash_n64_usb_update.py install --controller sfc` |
| 2回目以降の更新 | `python3 scripts/flash_n64_usb_update.py update --controller sfc` |

初回はRESETを押したままUSBを挿し、直後に離す。以後はUSBを抜き、A＋B＋STARTを先に押してMacへ挿し、約3秒保持して離す。`UIAP Gamepad Update` が現れたら更新コマンドを実行する。照合後は `SNES Switch Wired` が自動起動する。

## 実機結果（2026-12-05）

未配線の基板に初回導入し、16,256バイトの照合と中立値を確認した。その後SFCを配線し、往復とも基板のRESETを押さずに、内容の異なるBINを転送した。

| 書き換え | 1周目 | 2周目の照合（64バイト境界に整列） |
| --- | --- | --- |
| SFCゲームパッド版 → 中立試験版 | 差分を書き込み | 8,256バイト、全セクタ一致 |
| 中立試験版 → 元のSFCゲームパッド版 | 差分を書き込み | 8,448バイト、全セクタ一致 |

往復とも通信中に一時的な受信長0バイトのメッセージが出たが、照合は完了した。復帰後、Macで物理Aの押下・解放に対応してボタン値が `0000 → 0002 → 0000` に変わった。操作者が公開の[SFC入力テスター](https://otitbridge.github.io/snes-controller-uiapduino/sfc/)でも正常動作を確認した。この往復更新試験では12入力すべての個別照合は行っていない。後続のiPhone実機試験では、USBシリアル番号を分けたSFC 2台をDeltaで独立して操作できた。[複数台接続の検証結果](../validation.md)
