# USBゲームパッドの導入とDeltaの設定

[v2.1.0のリリース](https://github.com/otitbridge/snes-controller-uiapduino/releases/tag/v2.1.0)から `uiap-gamepads-v2.1.0.zip` をダウンロードし、展開したフォルダーをターミナルで開きます。macOSとPython 3を使用します。

## SNES版

電源は5V、CLOCKは端子7、LATCHは8、DATAは9です。[SNES配線表](wiring.md#接続表)

## N64版

**SNES版の端子7は5VのCLOCK出力です。基板からコントローラーとSNES配線を外してN64版を書き込んでください。** 書き込み後、USBを外してN64の電源を3.3V、GNDをGND、DATAを端子7へ接続し、DATAと3.3Vの間に1 kΩを入れます。[N64配線表](development/n64-joybus.md#配線)

## 初回導入

展開したフォルダーでBINのハッシュを照合し、書き込みツールを準備します。

```sh
shasum -a 256 -c SHA256SUMS
bash scripts/setup_uiapflash.sh .local/arduino-data/packages/UIAP_HID/tools/uiapflash/1.0.0
```

コントローラーを外し、RESETを押したままMacへUSBを挿して直後に離します。使用する版を選んで次を実行します。SFC版は `sfc`、N64版は `n64` を指定します。

```sh
python3 scripts/flash_n64_usb_update.py install --controller sfc
```

照合後にUSBを外し、選んだコントローラーを配線します。

## 次回からの更新

同じコントローラーのA＋B＋STARTだけを先に押してMacへUSBを挿し、約3秒保持して離します。`UIAP Gamepad Update` が現れたら、更新する版の配布フォルダーで次を実行します。N64版は末尾を `n64` にします。

```sh
python3 scripts/flash_n64_usb_update.py update --controller sfc
```

## iPhoneで使う

全ボタンを離し、N64の3Dスティックは中央に置きます。RESETを押さずにデータ通信対応のUSBケーブルでiPhoneへ接続します。Deltaで **Settings → Controllers → Player 1** を開き、SNES版は **SNES Switch Wired**、N64版は **N64 Switch Wired** を選択します。

N64版はDeltaのN64標準割り当てで動作します。物理3Dスティックの傾きは左スティック、黄色のCボタン4方向は右スティックの各方向として届きます。[N64実機試験](development/n64-joybus.md)

旧版 `v1.0.0` の導入とキー設定は[SNES USBキーボードの手順](getting-started-keyboard.md)を参照してください。
