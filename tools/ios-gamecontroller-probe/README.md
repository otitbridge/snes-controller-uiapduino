# iPhone／iPad用GameController診断

Deltaを介さず、Appleの `GCController.controllers()` が返す機器と入力を確認する実験用アプリです。通常キーボード版の利用には不要です。

接続台数、製品名、プロファイル、ボタン・軸・方向入力を0.2秒間隔で取得します。状態変化は直近100件をメモリに保持し、「結果をコピー」でJSONをクリップボードへ出力します。短い入力変化をすべて捕捉する測定器ではありません。画面を前面にして使ってください。

ネットワーク通信、ファイル保存、HID書き込み、ファーム変更は行いません。他の接続コントローラーも列挙するため、結果にはそれらの製品名が含まれます。Apple Accountや端末のUDIDは取得しません。

## 確認状況

2026-11-11、ユーザー判断により実機への導入を保留しています。以下の導入・試験手順は再開時のために保存しています。

Xcode 27.2／iPhoneOS SDK 27.2で署名なしの実機向けビルドに成功しました。対応OS下限は16.0です。iPadへの導入・実行・画面確認は未実施です。Standardプロファイルの有無を比較するため、非推奨の `GCController.gamepad` も読み取り、コンパイラー警告が出ます。

## ビルド

リポジトリ直下で実行します。署名なしの成果物は、そのまま実機にインストールできません。

```sh
xcodebuild -project tools/ios-gamecontroller-probe/GameControllerProbe.xcodeproj \
  -scheme GameControllerProbe -configuration Debug -sdk iphoneos \
  -destination 'generic/platform=iOS' \
  -derivedDataPath .local/ios-gamecontroller-probe \
  CODE_SIGNING_ALLOWED=NO build
```

## 実機への導入

1. `GameControllerProbe.xcodeproj` をXcodeで開きます。
2. Targetの `GameControllerProbe` → `Signing & Capabilities` で、自分のTeamを選び、`Automatically manage signing` を有効にします。必要ならXcodeの設定でApple Accountへサインインします。資格情報をチャットやリポジトリに記載する必要はありません。
3. Bundle Identifierが使用できない場合は自分用の値に変更します。Teamや個人用の設定差分は公開コミットから除外してください。
4. ロック解除したiPadをMacへ接続し、必要な信頼確認とDeveloper Modeの有効化を端末で行います。Xcodeの実行先にそのiPadを選び、Runします。
5. アプリの起動を確認したら、iPadをMacから外します。診断アプリを再び前面に表示してください。

署名・端末設定は [Appleの実機実行手順](https://developer.apple.com/documentation/xcode/running-your-app-on-simulated-or-physical-devices) と [Developer Modeの案内](https://developer.apple.com/documentation/xcode/enabling-developer-mode-on-a-device) を参照してください。Personal Teamも選択できます。[Teamの設定](https://help.apple.com/xcode/mac/current/en.lproj/dev23aab79b4.html)

## DPad・Home比較版での試験

1. SFC未接続の予備基板を使用し、「7」「8」「9」のジャンパ線をすべて開放します。ファームは現在の `gamepad-dpad-manual` のままです。
2. 診断アプリで「記録をリセット」を押し、同じUSB-Cケーブルで基板をiPadへ通常接続します。RESETは押しません。画面を前面に保って20秒待ちます。
3. 検出台数を記録します。UIAPduinoが表示された場合は「7」―GNDを約5秒接続して開放、続いて「8」―GNDを約5秒接続して開放し、入力状態を確認します。5Vには接続しません。
4. 「結果をコピー」で記録を取得します。取得後の共有先はユーザーが選びます。最初は検出台数だけの報告でも構いません。

| 結果 | 次の切り分け |
| --- | --- |
| UIAPduinoが列挙され、入力も変わる | 同条件のDeltaとの違いを調査する |
| 列挙されるが入力が変わらない | プロファイル・要素・入力値を調べる |
| 0台 | このアプリのGameController経路でも未列挙。USB列挙の成否やOSが採用しない理由までは確定しない |

市販の対応コントローラーによる陽性対照は未実施です。0台の場合は診断アプリの実機動作も評価対象に残ります。[調査の背景](../../docs/development/gamepad-ipad-investigation.md)
