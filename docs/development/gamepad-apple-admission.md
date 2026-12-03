# Apple側のゲームパッド認識条件の調査

2026-11-11、通信処理候補でもMacのGameControllerとiPadのDeltaに表示されなかったため、HID記述子とApple側の機器判定を調べました。**原因は未確定ですが、次の比較対象は通信処理ではなく、方向入力とHome入力の宣言です。** この調査ではファームを書き換えていません。

## 確認できたこと

### Apple公開コードと現行記述子の違い

[Apple公開のIOHIDEventDriver.cpp](https://github.com/apple-oss-distributions/IOHIDFamily/blob/main/IOHIDFamily/IOHIDEventDriver.cpp) の取得時点のコードを読みました。

| 確認箇所 | 公開コードの処理 | 現行の2軸＋8ボタン版 |
| --- | --- | --- |
| `checkGameControllerElement` | Game Pad／Joystick配下の入力Usageと属性を分類 | Game Pad、X／Y、Button 1〜8を宣言 |
| `processGameControllerElements` | Button 1〜8とDPadの上下左右4 Usageを確認 | 8ボタンはあるが、方向はX／Y軸であり、DPadの4 Usageはない |
| `parseGameControllerElement` | Consumer AC Homeを検出すると内部フラグを設定 | AC Homeはない |
| `handleGameControllerReport` | 上記の内部フラグを条件にイベントを処理 | この公開コードの経路では条件を満たさない構成 |

この処理にはMFi判定に関するコメントがありますが、記述子を合わせることとMFi認証を取得することは別です。また、公開ソースが今回のmacOS／iPadOSの実行バイナリと一致するか、今回の機器がこの経路で処理されたかは確認できていません。**DPadやHomeを追加すればApple端末で使える、と保証する資料ではありません。**

### Macに搭載された機器対応データベース

macOS 26.7.1のGameController用MobileAssetにある2つの`Info.plist`を読み取りました。

| バンドル | 版 | Devices件数 | UIAPのVendorIDに一致する登録 |
| --- | --- | ---: | --- |
| GameControllers-Custom.bundle | 18.5.2 | 61 | 0件 |
| GameControllers-SDL.bundle | 18.5.2 | 148 | 0件 |

各登録にはVendorID・ProductID・VersionNumber等の照合条件があります。今回のVID/PID `1209:D004`、bcdDevice `0100`に一致する登録はありませんでした。

ただし、調べた2バンドルが全認識経路を網羅するとは限りません。「このデータベースにない機器はすべて使用不能」とは結論しません。iPad内の対応情報も取得していません。

### Macの既存ログ

通信処理候補の書き込み後、15:16:09.881（日本時間）の`gamecontrollerd`に、`UIAPduino Gamepad Probe`、VID/PID `1209:D004`を対応機器判定の対象とした記録がありました。USB HID機器が判定処理まで届いたことを示します。

15:16:08〜15:16:40の取得範囲では、この機器についての明示的な対応／非対応の最終判定や拒否理由は得られませんでした。判定開始の文面を「対応済み」と解釈しません。診断アプリの実測は従来どおりIOHID 1台／GameController 0台です。

## 次に行う比較

方向をX／Yだけで表す構成から、**DPadの上下左右4 Usage＋8ボタン＋Consumer AC Home**を持つ比較用記述子へ変更する案に絞ります。これは公開コードを根拠とした検証仮説です。後続の[比較版](gamepad-dpad.md) で実装・ビルド・ホスト検証を行いました。書き込み・認識の状態はリンク先の証跡を参照してください。

1. 通信処理候補を基準に、記述子と対応する入力レポートを別ビルドで用意する。機器IDとUSB通信処理を同時に変更しない。
2. 入力のビット位置、全解放、同時入力、部分解放をホスト上で検証し、既存BINを保持する。Homeの宣言だけで機能実装済みとせず、入力生成と検証方法も用意する。
3. MacでHID要素の列挙とGameControllerの認識を比較する。iPadでの認識は独立した結果として確認する。
4. 認識しなければ、その結果を残して認識経路を再評価する。SFC統合は互換性の確認後とする。

市販機のIDへの置き換えやMacの対応データベース変更は比較方法に含めません。通常キーボード版への変更もありません。この調査時点では予備基板は`gamepad-transport-manual`でした。後続の[DPad・Home比較版](gamepad-dpad.md) を書き込み、MacのGameControllerで認識を確認しました。

[調査証跡](../evidence/gamepad-apple-admission-2026-11-11.json) に、取得元・照合値・確認できなかった範囲を記録しています。
