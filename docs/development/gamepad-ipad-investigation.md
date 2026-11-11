# iPadでゲームパッドが列挙されない問題の切り分け

2026-11-11、DPad・Home比較版はMacのGameControllerで列挙・入力を確認できましたが、iPad Air（M2）／iPadOS 26.5／Delta 2.0.1ではDelta一覧に出ず、設定のゲームコントローラ項目もありません。[実機報告](../evidence/gamepad-dpad-ipad-discovery-2026-11-11.json)

## 公開資料から確認できたこと

- Deltaの参照ソースでは、`GCController.controllers()` と接続通知から機器を追加しています。`MFiGameController` の生成にExtendedプロファイル必須の条件はありません。[ExternalGameControllerManager](https://github.com/rileytestut/DeltaCore/blob/869042a5699b19df3cf9f3369a950737ff818149/DeltaCore/Game%20Controllers/ExternalGameControllerManager.swift)
- 入力の変換には `physicalInputProfile.buttons` と `dpads` を使用しています。「ExtendedでないからDeltaの一覧に出ない」とする根拠は、このコードからは得られません。[MFiGameController](https://github.com/rileytestut/DeltaCore/blob/869042a5699b19df3cf9f3369a950737ff818149/DeltaCore/Game%20Controllers/MFi/MFiGameController.swift)
- 上記の固定コミットは公開Delta 2.0の依存ソースです。配布されたDelta 2.0.1のバイナリーと完全に一致することは確認していません。
- プロファイルは階層を持つため、Macで `microGamepad != nil` だっただけではMicro専用とは言えません。既存診断ではStandardの `gamepad` を測定していません。[Appleのプロファイル説明](https://github.com/apple/game-porting-toolkit/blob/main/game-porting-skills/skills/using-game-controller/reference/profile-based-input.md)
- Appleの旧設計資料には単体コントローラーとExtendedの説明がありますが、現在のiPadOSが任意のUSB HIDを受け入れる条件の証明には使いません。[旧Game Controller Programming Guide](https://developer.apple.com/library/archive/documentation/ServicesDiscovery/Conceptual/GameControllerPG/Introduction/Introduction.html)

MacでのAPI上の製品分類がMFiだったことは、MFi認証取得を意味しません。また、iPadの設定項目がないことだけではUSB列挙失敗と判定できません。原因は未確定です。

## 次の比較（ユーザー判断で保留）

2026-11-11、ユーザーは診断アプリの導入を保留し、その後、実験全体の一時停止と整理・コミットを指示しました。[中断時点まとめ](gamepad-status.md) を参照してください。ソースとビルド記録は保存し、再開の指示があるまで署名設定・実機導入・診断実行は進めません。以下は再開時の手順です。

ファームの軸やボタンを追加する前に、iPadの独立したアプリからGameControllerの列挙を調べます。[診断アプリと実行手順](../../tools/ios-gamecontroller-probe/README.md) を用意し、署名なしの実機向けビルドを確認しました。署名・iPadへのインストール・実行は未実施です。現在の予備基板のファームは変更していません。

UIAPduinoが列挙されればDelta側の取り扱いとの差を調べます。0台なら独立アプリでも未列挙という観測を追加できますが、USB列挙の成否、OSの認識条件、診断アプリ側の問題の切り分けは残ります。対応市販コントローラーは手元にないため陽性対照は未実施です。

[調査・ビルド証跡](../evidence/gamepad-ipad-investigation-2026-11-11.json)
