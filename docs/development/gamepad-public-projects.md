# Apple端末向けUSBゲームパッドの公開プロジェクト調査

調査日：2026-11-11。公開ソース、設定ファイル、作者の説明、Issueの動作報告を比較した記録です。参考プロジェクトの実機追試は行っていません。

**ユーザー合意により、UIAPduinoのキーボード版を完成品として維持し、ゲームパッド版は保留を続けます。** 通常版の「完成」は合意した確認範囲を指し、[未確認の範囲と既知の問題](../known-issues.md) は残ります。今回の調査を理由に、実装・書き込み・実機試験や診断アプリの導入を再開しません。

## 結論

GP2040-CEには、PS4・SwitchモードでiPadの有線USB接続が動作したとの具体的な報告があります。一方、その成功条件は今回のUIAPduinoとは異なり、移植後の互換性を保証するものではありません。

- GP2040-CEはRP2040のFull-Speed USBを使用します。今回のUIAPduinoはCH32V003とrv003usbによるLow-Speed USBです。
- 成功報告に対応するモードは、市販コントローラーの機器識別情報と入力形式を使用しています。独自の識別情報を持つ汎用HIDゲームパッド全般の成功例とは区別します。
- DIY Portrait-Mode GamepadはGP2040-CEを採用した製作例です。別の独自Apple対応ファームが公開されているわけではありません。
- Apple端末がLow-Speed USBを拒否している、機器識別情報だけ変えれば認識される、高価な認証部品が必須である、という結論は今回の資料からは出せません。

## GP2040-CEの動作報告

[Issue #1076](https://github.com/OpenStickCommunity/GP2040-CE/issues/1076) の投稿者は、次の条件でXInputモードは認識されず、PS4・Switchモードは動作すると報告しています。

| 項目 | 報告された条件 |
| --- | --- |
| ファーム | GP2040-CE v0.7.9、Haute42COSMOX向けUF2 |
| 機器 | Haute42 COSMOX／Haute Board Mini |
| 接続 | iPadへUSB-C接続 |
| OS・アプリ | iPadOS 17.5.1、Safari |

開発側も [iPad ProのXbox Cloud StreamingでPS4・Switch・キーボードモードが動作した](https://github.com/OpenStickCommunity/GP2040-CE/issues/1076#issuecomment-2182886746) と回答しています。ただし、同回答の端末世代・OS版は明記されていません。今回のiPad Air（M2）／iPadOS 26.5／Delta 2.0.1での検証報告ではありません。

当時の開発側は [iOSを公式サポート対象外と説明](https://github.com/OpenStickCommunity/GP2040-CE/issues/1076#issuecomment-2183285622) しています。動作報告を全Apple端末への互換性保証として扱いません。同コメントにある2024年当時のXbox有線接続の説明も、現在のOS全般へ適用しません。

## 動作報告に対応する実装

v0.7.9の参照コミットは `985ae1a64cd1b3e56ac8c955f50f4fcb488fedfc` です。調査時のmain（`0cc9061d2352e4b9fe7b069d4e9698c10c8ff0a0`）も比較しましたが、以下は成功報告と同じv0.7.9を基準にしています。

| 項目 | Switchモード | PS4モード |
| --- | --- | --- |
| 機器識別情報 | HORI POKKEN CONTROLLER、VID:PID `0F0D:0092` | Razer Panthera相当、VID:PID `1532:0401` |
| 入力レポート | 8バイト：ボタン、Hat、4軸、追加1バイト | 64バイト：Report ID、軸、ボタン、タッチパッド領域など |
| USB構成 | Full-Speed、EP0と割り込みエンドポイントの最大パケット64バイト | Full-Speed、EP0と割り込みINの最大パケット64バイト |
| 比較上の特徴 | 入力形式が小さい。ただしUSB設定全体はLow-Speed用ではない | 入力データとFeature要求等の処理が多く、移植の負担が大きい |

出典：[Switch記述子](https://github.com/OpenStickCommunity/GP2040-CE/blob/985ae1a64cd1b3e56ac8c955f50f4fcb488fedfc/headers/drivers/switch/SwitchDescriptors.h)、[PS4記述子](https://github.com/OpenStickCommunity/GP2040-CE/blob/985ae1a64cd1b3e56ac8c955f50f4fcb488fedfc/headers/drivers/ps4/PS4Descriptors.h)、[TinyUSB設定](https://github.com/OpenStickCommunity/GP2040-CE/blob/985ae1a64cd1b3e56ac8c955f50f4fcb488fedfc/headers/tusb_config.h)。

ここでいうSwitchモードはSwitch Proモードとは別です。また、8バイトの入力レポートと64バイトのエンドポイント最大パケットサイズは別の値です。表の識別情報を採用すればApple端末で動作する、と実証したものではありません。

PS4ゲーム機向けの認証処理の存在から、iPadでも同じ認証が必要とは推定しません。公開Issueには、Apple側で認識される理由やUSBの全通信記録はありません。

## DIY Portrait-Mode Gamepad

[作者の製作記事](https://hackaday.io/project/202928-diy-portrait-mode-gamepad) は、独自のiOS対応ファームで苦戦して中断した後、GP2040-CEを見つけて製作を完成させたと説明しています。RP2040を使い、スマートフォンへUSB-Cで直結する構成です。

[公開リポジトリ](https://github.com/CoretechR/DIY-Portrait-Mode-Gamepad/tree/3940a253a87cd3607a82163249f9c42fd051a8c7) の参照コミットは `3940a253a87cd3607a82163249f9c42fd051a8c7` です。主な公開物は基板・筐体データとGP2040-CEの設定で、独立したゲームパッドファームのソースやUF2は収録されていません。

[設定ファイル](https://github.com/CoretechR/DIY-Portrait-Mode-Gamepad/blob/3940a253a87cd3607a82163249f9c42fd051a8c7/GP2040%20Config/gp2040ce_backup.gp2040) とGP2040-CEの [モード定義](https://github.com/OpenStickCommunity/GP2040-CE/blob/0cc9061d2352e4b9fe7b069d4e9698c10c8ff0a0/proto/enums.proto) を照合すると、既定の `inputMode: 0` はXInput、起動時のB1設定はSwitch、B4設定はPS4です。設定が存在することと、作者がiPhoneで成功した際にそのモードを選んでいたことは別です。成功時のモード・OS・ファーム版は確定できません。

[部品表](https://github.com/CoretechR/DIY-Portrait-Mode-Gamepad/blob/3940a253a87cd3607a82163249f9c42fd051a8c7/PCB/USB-C%20Gamepad/production/bom.csv) にはRP2040、外付けFlash、電源・USB保護部品等があり、専用認証ICは記載されていません。ただし、これだけでApple対応全般の認証要否や、市販製品の価格の理由を判断することはできません。

## UIAPduinoへ適用する際の制約

今回使用する [rv003usb](https://github.com/cnlohr/rv003usb) はCH32V003上のソフトウェアLow-Speed USBです。割り込み転送の最大パケットサイズはLow-Speedで8バイト、Full-Speedで64バイトです。[MicrosoftのUSB転送資料](https://learn.microsoft.com/en-us/windows-hardware/drivers/usbcon/how-to-send-a-usb-interrupt-transfer--uwp-app-)

Switch形式の入力8バイトはLow-Speedの1パケットに収まりますが、GP2040-CEの記述子・EP0・エンドポイント・制御要求処理をそのままコピーすることはできません。通信設定を変更した場合や、現在の独自識別情報を維持した場合のApple側の取り扱いも未検証です。

PS4形式はさらに転送と制御要求の検討が必要です。64バイトという理由だけで実装不可能とは断定しませんが、現行のUIAPduino構成へ直接移植できる実装ではありません。単純な分割送信で互換性が得られるとも確認していません。

## 採用する方針

2026-11-11、調査結果を踏まえ、ユーザーは次の方針に同意しました。

- 通常の `sfc-keyboard`（SELECT→Tab）を完成品として維持する。
- ゲームパッド版は `feature/usb-gamepad` に成果物を保存し、保留を継続する。iPadでの未認識は未解決のままとする。
- 予備基板は既存の `gamepad-dpad-manual` のまま。通常版への戻し書き込みも今回の作業には含めない。
- iPad診断アプリの導入も保留を継続する。

将来再開する場合、Apple対応の再現を優先するならRP2040＋GP2040-CEの既知モードを比較対象とする案があります。UIAPduinoを維持するならSwitch形式8バイトは研究候補ですが、成功が見込める移植として扱いません。いずれも今回採用した実装計画ではなく、新たな方針決定が必要です。

現在の実機状態と未解決事項は [中断時点まとめ](gamepad-status.md) を参照してください。
