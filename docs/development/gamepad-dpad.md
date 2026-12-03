# DPad・Home記述子の比較版

2026-11-11、[Apple側の認識条件調査](gamepad-apple-admission.md) をもとに、`feature/usb-gamepad` に作成した比較版です。Apple端末での認識を検証するための実験であり、MFi認証やApple対応を宣言するものではありません。

**書き込み・読み戻しが完了し、MacのGameControllerで1台として認識されました。現在の予備基板は`gamepad-dpad-manual`です。** Macのジャンパ線による単独・同時入力と部分解放は確認済みです（短い再押下の観測あり）。iPadOS 26.5／Delta 2.0.1ではDelta一覧に表示されず、システム設定のゲームコントローラ項目もありません。

次の切り分けは [iPadの独立診断アプリ](gamepad-ipad-investigation.md) でGameControllerの列挙を確認することです。署名なしビルド済み、実機確認は未実施です。診断アプリの導入はユーザー判断で保留しています。

## 比較条件

[通信処理候補](gamepad-transport.md) の機器ID・製品名・3バイト転送・EP1の10ms間隔を維持します。`uiapusb.c` と `rv003usb.c/.S/.h` は通信処理候補と同一です。変更するのはHIDレポート記述子、対応する入力APIと試験スケッチです。

| バイト | 内容 |
| --- | --- |
| 0 | bit 0=上、1=下、2=左、3=右。上位4bitは0 |
| 1 | bit 0=Consumer AC Home。上位7bitは0 |
| 2 | bit 0〜7=Button 1〜8 |

Game PadのApplication Collection内で、方向はGeneric DesktopのDPad Up／Down／Left／Rightとして宣言します。X／Y軸やHat Switchは宣言しません。Report ID、Output、Featureレポートはありません。

入力API `uiapgamepad_dpad_set(directions, buttons, home)` はパディングを0にし、既存の3バイト送信処理へ渡します。内部の旧軸用setterを直接呼ぶとこの記述子に合わない値を生成できるため、比較版のスケッチでは専用APIを使います。

## 予備基板の手動入力

**SFC未接続の予備UIAPduino専用です。** 各端子をGNDにつなぐと押下、開放すると解放になります。5Vにはつなぎません。

| 端子 | GPIO | 操作 |
| --- | --- | --- |
| 7 | PC5 | Button 1 |
| 8 | PC6 | DPad右 |
| 9 | PC7 | Home |

すべてINPUT_PULLUPで、信号を出力しません。Homeは追加の試験入力です。既存の7・8の試験に9の配線は必要ありません。起動時にも入力を読み、接続前からの保持を最初の状態へ反映します。ソフトウェアのデバウンスは追加していません。
この手動スケッチで操作できるのは上記3入力です。他方向・他ボタンはAPIとホストテストで検証し、SFCからの実入力は未実装です。

## ビルド・ホスト検証

```sh
bash scripts/build_gamepad.sh manual dpad
python3 tests/test_gamepad_dpad.py
SNES_HOST_SANITIZERS=1 python3 tests/test_gamepad_dpad.py
```

全解放固定版は第1引数を`neutral`にします。基準版・通信処理候補と別のコアコピー、キャッシュ、出力先を使用します。

- パッチ：`patches/uiap-1.2.15-gamepad-dpad.patch`（基準版・通信処理パッチの後に適用）
- コア：`.local/gamepad-dpad-arduino-data/`
- BIN：`.local/build/gamepad-dpad-manual/gamepad_dpad_probe.ino.bin`

手動版BINは4,772バイト、CLIのFlash表示は4,612バイト、静的RAMは168バイトです。
記述子を実際にコンパイルしてUsage・ビット位置・パディング・エンドポイントを検証しました。専用API、3入力の全状態遷移、保持・部分解放・起動時保持、既存のACK再送・idle・control要求のテストは通常実行とASan／UBSanで合格しました。基準版のゲームパッドテストも合格しています。

## 実機確認

書き込み・認識の結果は [証跡](../evidence/gamepad-dpad-2026-11-11.json) に記録します。ホストテストの合格と、Mac／iPadでのGameController認識・実操作の合格は区別します。

初回の書き込みは1,408バイト地点でFeature Report受信エラーとなり、直後のUSB列挙では基板を確認できませんでした。原因は未確定です。本人の再接続後、同一BINで再試行し、パディング込み4,800バイトの読み戻し一致、アプリ起動、同じUSB接続位置への列挙を確認しました。ブートローダは書き換えていません。

Macが取得したHIDレポート記述子は、ビルドした比較版と一致しました。前面診断アプリでは接続通知があり、1秒間隔の10回すべてでIOHID 1台／GameController 1台でした。製品名は`UIAPduino Gamepad Probe`、`microGamepad`は有効、`extendedGamepad`は無効でした。この認識確認時点では値の変化は未確認でした。後続の実入力試験は次節に記録しています。

APIが返す製品カテゴリは`MFi`でした。これはmacOS内部の分類文字列の観測であり、この自作基板がMFi認証済みという意味ではありません。DPadとHomeを同時に変更したため、認識改善に各要素が単独で必要だったかも未確定です。

### Macの実入力試験

2026-11-11、SFC未接続の予備基板で端子7・8・9を順にGNDへ接続しました。USB生レポートではButton 1を4.667304秒、右を8.060306秒、Homeを7.661314秒保持し、各回の解放を確認しました。GameControllerの5秒ごとの状態取得でも、それぞれButton A・Direction Pad Right・Button Menuの押下状態と最終全解放を確認できました。ただし値変更コールバックは通知されなかったため、この記録からGC側の正確な押下時間や各回の中間解放時刻を算出しません。

続く試験では、記録側に100ms間隔の状態比較を追加しました。GameControllerとUSBの両方で同時入力・部分解放・全解放・Homeの押下／解放を確認しています。右の保持は合計32.905314秒で、途中の右解放はありませんでした。案内した「部分解放後35秒以上」は満たしておらず、Button 1の解放安定後は24.811375秒でした。合格とした30秒以上の保持は右の合計時間です。

Button 1の開放付近0.159589秒の間に短い再押下が1回あり、USBとGameControllerの両方に現れました。ジャンパ線の接触による可能性はありますが、原因は確定していません。右の保持には影響せず、最後は全解放でした。結果は観測事項付きの合格として保存し、記録プロセスは正常終了しています。

[入力試験の証跡](../evidence/gamepad-dpad-input-2026-11-11.json) に生レポート、GC状態、時間の実測、記録方法の違いを保存しました。iPad／Deltaでの認識比較は次節に記録しています。

### Macの入力記録方法

`python3 scripts/read_gamecontroller.py` は専用のローカル診断アプリを起動し、製品名が`UIAPduino Gamepad Probe`の1台について、GameControllerのボタン値・押下状態・軸値を最大10分記録します。値変更コールバックに加え100ms間隔で状態を比較し、変化があれば記録します。5秒ごとの状態も記録します。同名の対象が複数あれば終了します。

返信時の画面切り替えによる取りこぼしを避けるため、この診断プロセス内だけで`GCController.shouldMonitorBackgroundEvents`を有効にしています。各記録には前面状態とこの設定を含めます。Deltaのバックグラウンド入力動作を検証するものではありません。SIGTERM／SIGINTで終了記録を出し、停止できます。

USB側との比較には`read_gamepad_hid.c`を`-DUIAP_DPAD_REPORT`付きでビルドします。この構成では生レポートを`dpad`・`home`・`buttons`として記録し、パディングの不正値も検出します。マクロなしの既存軸用構成は維持しています。いずれも読み取り専用で、USB出力やファームの書き換えは行いません。


### iPad／Deltaの認識比較

同じ比較版をiPad Air（M2）へ通常接続し、本人からDeltaのControllers → Player 1に新しい機器が表示されないとの報告がありました。続く別の質問でも、設定 → 一般に「ゲームコントローラ」項目自体がないとの回答でした。今回の環境はiPadOS 26.5／Delta 2.0.1で変更なしと改めて確認しています。

Macでの認識と実入力は改善しましたが、iPad／Deltaでの互換性は確認できていません。iPadでのUSB列挙ログはなく、Delta固有の問題とも、USB列挙失敗とも断定しません。割り当て・ゲーム内操作には進んでいません。[iPad比較の証跡](../evidence/gamepad-dpad-ipad-discovery-2026-11-11.json) を参照してください。

次工程はmacOSとiPadOSの認識経路・プロファイル条件の差の調査です。同じBINの抜き差しを繰り返さず、SFC統合は互換性の確認後とします。
