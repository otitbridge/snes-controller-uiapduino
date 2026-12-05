# UIAPduinoで使うSNES・N64有線USBゲームパッド

UIAPduino V1.4を使って、純正のSNES（スーパーファミコン／SFC）またはN64コントローラーでiPhoneのDeltaを操作できます。最新版のファームウェアはどちらもUSBゲームパッド専用です。使うコントローラーに合わせて1本を選び、基板に書き込みます。

**v2.1.0** はSFC・N64両方のビルド済みBINを同梱しています。各基板が固有のUSBシリアル番号を生成します。初回は基板のRESETを使用し、次回からはA＋B＋STARTを押したままMacへUSB接続して更新できます。[配布ZIP](https://github.com/otitbridge/snes-controller-uiapduino/releases/download/v2.1.0/uiap-gamepads-v2.1.0.zip)・[配線と初回導入](docs/getting-started.md)

## コントローラーの入力をブラウザで確認する

SFC版では赤いAを押して離すと、図で押下と解放を確認できます。十字キーを含む12入力に対応しています。[SFCゲームパッド入力テストを開く](https://otitbridge.github.io/snes-controller-uiapduino/sfc/)

ゲームパッド版を接続したiPhoneのSafariでテスト画面を開き、青いAボタンを押して離します。N64の図でボタンの押下と解放を、3Dスティックの位置とX・Yの数値で傾きを確認できます。[N64入力テストを開く](https://otitbridge.github.io/snes-controller-uiapduino/n64/)

## 実機で確認したこと

- **v2.1.0の複数台接続**では、同じSFC版BINを書き込んだ2台とN64版1台をiPhoneが同時に検出し、DeltaでPlayer 1・2・3を独立して操作できました。[3台での検証記録](docs/validation.md)

- **SNES／SFCの更新対応版**は公開入力テスターで動作確認済みです。従来のゲームパッド版では、Macで12入力すべての押下と解放を確認しました。iPhoneのDeltaでは、GBAタイトルで十字キーとA・Bが動作しました。SNESタイトルでのX・Y・L・R・SELECT・STARTの確認は保留です。[SNES版の検証記録](docs/development/gamepad-powera.md)
- **N64の更新対応版**はiPhoneのDeltaで『マリオカート64』と『スマブラ』の実ゲームを確認しました。従来版では、iPhoneで14入力の押下・解放と、3Dスティックの浅い傾き・深い傾き・中央復帰を確認しました。DeltaのN64標準設定で『スマブラ』の攻撃、しゃがみ、Cボタン4方向でのジャンプ、STARTでの一時停止・再開を確認済みです。[N64版の検証記録](docs/development/n64-joybus.md)

## 旧版のSNES USBキーボード

旧版 `v1.0.0` は、SNESの12入力をUSB HIDキーボードのキーとして送ります。この版を使う場合は、リリースから `snes-controller-uiapduino-v1.0.0.zip` を取得してください。[v1.0.0をダウンロード](https://github.com/otitbridge/snes-controller-uiapduino/releases/tag/v1.0.0)・[旧版の書き込み手順](releases/v1.0.0/README.md)・[キー割り当て](docs/sfc-keyboard.md#キー割り当て)

[資料の一覧](docs/publication.md)・[ライセンス](LICENSE)
