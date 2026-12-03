# USBゲームパッドの導入とDeltaの設定

対象は初期5V設定のUIAPduino V1.4です。macOSで、使用するコントローラー用のファームウェアを1本書き込みます。ビルド済みゲームパッド版の公開までは、このリポジトリのルートで次のコマンドを実行し、続いてSNES版またはN64版の手順へ進んでください。[開発環境](build.md#開発環境)

```sh
bash scripts/setup_arduino.sh
```

## SNES版

```sh
bash scripts/build_gamepad.sh sfc powera
gamepad_bin=.local/build/gamepad-powera-sfc/snes_controller.ino.bin
```

配布予定名は `uiapduino-v1.4-snes-gamepad.bin` です。電源は5V、CLOCKは端子7、LATCHは8、DATAは9を使います。GNDを含む5本の接続先を確認し、下の手順で書き込んでください。[SNES配線表](wiring.md#接続表)

## N64版

```sh
bash scripts/build_gamepad.sh n64 powera
gamepad_bin=.local/build/gamepad-powera-n64/n64_probe.ino.bin
```

配布予定名は `uiapduino-v1.4-n64-gamepad.bin` です。**SNES版の端子7は5VのCLOCK出力です。N64コントローラーとSNES用の配線を外し、先にN64版を書き込んでください。** N64版の書き込み後、USBを外して、N64の電源を3.3V、GNDをGND、DATAを端子7へ接続し、DATAと3.3Vの間に1 kΩの抵抗を入れます。[N64の配線](development/n64-joybus.md#配線)

## 基板への書き込み

1. USBを外し、コントローラーを外した基板のRESETを押しながらMacにUSB接続します。挿した直後にRESETを離します。
2. 上で `gamepad_bin` を設定したターミナルで次を実行します。書き込みモードの基板が1台で、製品名が `32V003`、識別値が `1209:B803` であることを確認します。

   ```sh
   flash_tool=.local/arduino-data/packages/UIAP_HID/tools/uiapflash/1.0.0/uiapflash
   "$flash_tool" --list
   shasum -a 256 "$gamepad_bin"
   ```

3. ハッシュを[実機確認済みBINの一覧](../releases/README.md#ゲームパッド版の配布対象)と照合してから書き込みます。

   ```sh
   "$flash_tool" --verbose --flash-size 16384 "$gamepad_bin"
   ```

4. 読み戻し照合と書き込みの完了を確認し、USBを外します。選んだ版の配線表に従い、対応するコントローラーを接続します。

## iPhoneで使う

全ボタンを離し、N64の3Dスティックは中央に置きます。RESETを押さずにデータ通信対応のUSBケーブルでiPhoneへ接続します。Deltaで **Settings → Controllers → Player 1** を開き、SNES版は **SNES Switch Wired**、N64版は **N64 Switch Wired** を選択します。

N64版はDeltaのN64標準割り当てで動作します。物理3Dスティックの傾きは左スティック、黄色のCボタン4方向は右スティックの各方向として届きます。[N64実機試験](development/n64-joybus.md)

旧版 `v1.0.0` の導入とキー設定は[SNES USBキーボードの手順](getting-started-keyboard.md)を参照してください。
