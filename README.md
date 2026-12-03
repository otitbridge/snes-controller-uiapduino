# UIAPduinoで使うSNES・N64有線USBゲームパッド

UIAPduino V1.4を使って、純正のSNES（スーパーファミコン／SFC）またはN64コントローラーでiPhoneのDeltaを操作できます。最新版のファームウェアはどちらもUSBゲームパッド専用です。使うコントローラーに合わせて1本を選び、基板に書き込みます。

| コントローラー | ビルド済みBINの配布予定名 | Deltaのプレイヤー1に表示される名前 | 配線・書き込み |
| --- | --- | --- | --- |
| SNES／SFC | `uiapduino-v1.4-snes-gamepad.bin` | `SNES Switch Wired` | [SNESの配線](docs/wiring.md#接続表)・[導入手順](docs/getting-started.md#snes版) |
| N64 | `uiapduino-v1.4-n64-gamepad.bin` | `N64 Switch Wired` | [N64の配線](docs/development/n64-joybus.md#配線)・[導入手順](docs/getting-started.md#n64版) |

ゲームパッド版のBINは公開準備中です。現在はmacOSでソースからビルドできます。[ビルド・書き込み・Delta設定](docs/getting-started.md)

## コントローラーの入力をブラウザで確認する

SFC版では赤いAを押して離すと、図で押下と解放を確認できます。十字キーを含む12入力に対応しています。[SFCゲームパッド入力テストを開く](https://otitbridge.github.io/snes-controller-uiapduino/sfc/)

ゲームパッド版を接続したiPhoneのSafariでテスト画面を開き、青いAボタンを押して離します。N64の図でボタンの押下と解放を、3Dスティックの位置とX・Yの数値で傾きを確認できます。[N64入力テストを開く](https://otitbridge.github.io/snes-controller-uiapduino/n64/)

## 実機で確認したこと

- **SNES／SFC**では、Macで12入力すべての押下と解放を確認しました。iPhoneのDeltaでは、GBAタイトルで十字キーとA・Bが動作しました。SNESタイトルでのX・Y・L・R・SELECT・STARTの確認は保留です。[SNES版の検証記録](docs/development/gamepad-powera.md)
- **N64**では、iPhoneで14入力の押下・解放と、3Dスティックの浅い傾き・深い傾き・中央復帰を確認しました。DeltaのN64標準設定で『スマブラ』の攻撃、しゃがみ、Cボタン4方向でのジャンプ、STARTでの一時停止・再開を確認済みです。[N64版の検証記録](docs/development/n64-joybus.md)

## 旧版のSNES USBキーボード

旧版 `v1.0.0` は、SNESの12入力をUSB HIDキーボードのキーとして送ります。この版を使う場合は、リリースから `snes-controller-uiapduino-v1.0.0.zip` を取得してください。[v1.0.0をダウンロード](https://github.com/otitbridge/snes-controller-uiapduino/releases/tag/v1.0.0)・[旧版の書き込み手順](releases/v1.0.0/README.md)・[キー割り当て](docs/sfc-keyboard.md#キー割り当て)

[資料の一覧](docs/publication.md)・[ライセンス](LICENSE)
