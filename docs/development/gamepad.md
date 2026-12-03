# USBゲームパッドの最小実装（実験）

`feature/usb-gamepad` ブランチで、UIAPduino V1.4向けのUSB HIDゲームパッドを検証します。
**現在はユーザー指示により実験を停止しています。** 到達点・比較表・基板の状態・未解決事項は [中断時点まとめ](gamepad-status.md) を参照してください。現在の予備基板はDPad・Home比較版で、MacのGameControllerで認識・入力を確認済みですが、iPadでは未認識です。

この文書は最初の2軸＋8ボタンの基準版を扱います。後続の [通信処理候補](gamepad-transport.md)、[DPad・Home比較版](gamepad-dpad.md) の結果とは分けて読みます。以下の試験順序は当時の計画で、再開指示ではありません。

通常版は引き続き `sfc-keyboard` です。各試作は別スケッチ・別コアコピー・別ビルド先を使い、既存キーボード版の合格結果やU04／D09の扱いをゲームパッド版へ引き継ぎません。

## 今回の範囲

- キーボード／マウスを含めない、単一のGame Padインターフェース。
- 2軸＋8ボタン、3バイトのInput Report。Report IDなし。
- 全解放を維持する `neutral` と、ジャンパ線／スイッチで入力する `manual`。
- 完成した状態だけをUSB割り込みに公開し、保持中も毎回のIN要求へ同じ状態を返す。
- interface 0の `GET_REPORT(Input)` へ、要求長を上限3バイトに制限して応答する。

SFCシリアル入力の接続、ゲーム内の割り当て、振動、アナログスティックの実配線は今回の範囲に含めません。
`manual` でもUSB上は2軸＋8ボタンを宣言しますが、実際に変化するのはX軸の正方向とボタン1だけです。

## ビルドとテスト

[既存の開発環境](../build.md#macosで環境を準備する) を準備し、プロジェクトのルートで実行します。

```sh
bash scripts/build_gamepad.sh neutral
bash scripts/build_gamepad.sh manual
python3 tests/test_gamepad.py
SNES_HOST_SANITIZERS=1 python3 tests/test_gamepad.py
```

引数を省略すると `neutral` になります。ビルドスクリプトは書き込みを実行しません。

| 項目 | 場所・設定 |
| --- | --- |
| スケッチ | `firmware/gamepad_probe/gamepad_probe.ino` |
| コア準備 | `scripts/prepare_gamepad_core.py` |
| パッチ | `patches/uiap-1.2.15-gamepad.patch` |
| 派生コア | `.local/gamepad-arduino-data/` |
| CLI設定 | `.local/gamepad-arduino-cli.yaml` |
| 適用ハッシュ | `.local/gamepad-core-manifest.json` |
| 成果物 | `.local/build/gamepad-neutral/`、`.local/build/gamepad-manual/` |
| ボード設定 | V1.4、48MHz HSI、`usb=gamepad`、UARTなし、`-Os -flto` |

パッチは未改変の `UIAP_HID:ch32v@1.2.15` を検証して専用コピーへ適用します。
変更は `boards.txt`、`uiapusb.c/.h`、`usb_config.h` の4ファイルです。
USB-CのCC制御、USBピン、ブートローダ、`rv003usb.c/.S` は変更しません。
キーボード用パッチとの重ね掛けは行いません。

## USB形式

| 項目 | 値 |
| --- | --- |
| Usage Page / Usage | Generic Desktop `0x01` / Game Pad `0x05` |
| Collection | Application |
| Interface | 0、HID、Subclass 0、Protocol 0（非Boot） |
| Interrupt IN | EP1（`0x81`）、最大3バイト、10ms |
| byte 0 | X、符号付き8ビット、−127〜127、中立0 |
| byte 1 | Y、符号付き8ビット、−127〜127、中立0 |
| byte 2 | bit 0〜7＝ボタン1〜8、押下1／解放0 |

APIは `uiapgamepad_set(int8_t x, int8_t y, uint8_t buttons)` です。−128は−127へ制限します。
メインループだけから呼び、USB転送完了やアプリへの到達を示す戻り値はありません。
3バイト配列を二重化し、書き終えてから公開索引を切り替えます。割り込み禁止は追加しません。
GET_REPORTでは別の3バイト配列へコピーし、その後メインループが更新してもcontrol応答が変わらないようにします。

識別は上流の開発用 `1209:D004` を継承し、製品文字列を `UIAPduino Gamepad Probe`、
シリアル文字列を固定値 `GPTEST000`、`bcdDevice` を `0x0100` としています。
これは専用PIDの取得や個体固有シリアルの付与ではありません。キーボード版とVID/PIDが同じなので、
試験では予備基板1台だけを接続し、製品文字列とHID Usageも確認します。ホスト側の識別キャッシュの影響も未確認です。

Output／Feature Reportは宣言せず、未対応の要求は上流同様の空応答です。
SET_IDLE／GET_IDLE、USB要求全体の適合性、STALL応答の改善は追加していません。
非公開のFeature Reportによる再起動は無効化し、書き込みモードへの移行には既存のRESET操作を使います。
USB/HID認証済みや規格全体への完全適合を意味する試作ではありません。

## 次の実機試験に使う配線

**予備のUIAPduinoを使い、USBを抜いた状態で配線します。SFCの5本は接続しません。**
電圧設定は既存と同じV1.4・5Vのままです。

| `manual` の入力 | 操作 | 出力 |
| --- | --- | --- |
| 基板表示「7」（PC5） | GNDへ接続／開放 | ボタン1押下／解放 |
| 基板表示「8」（PC6） | GNDへ接続／開放 | X=127（右）／X=0 |
| 両方 | 同時接続／一方だけ開放 | 同時入力／部分解放 |

両端子はINPUT_PULLUPで使用します。まずは1本のジャンパ線で1入力ずつ確認できます。
チャタリング除去はまだ追加していないため、ジャンパ線の接触中の細かな変化は別に扱います。
キーボード用の公開試験ページはゲームパッド入力を表示しません。

次の順序で進めます。

1. `neutral` を書き込んでMacでGame Padとして列挙されるか確認する（完了。GPIO配線は未検証）。
2. `manual` で押下・保持・解放・部分解放を確認する（単独入力・同時入力・部分解放は確認済み。開放付近の短い入切は観測事項あり）。
3. iPhone／iPadのDeltaでコントローラーとして選択・割り当てできるか確認する（初回は一覧に表示されないとの本人報告。OS側の認識を切り分け中）。
4. 認識を確認できたら既存のSFC読み取りを統合し、全入力と再接続・長時間動作を検証する。

## ソフトウェア上の検証結果

| 構成 | BIN | CLIのFlash表示 | 静的RAM |
| --- | ---: | ---: | ---: |
| gamepad-neutral | 2,884バイト | 2,724バイト | 116バイト |
| gamepad-manual | 4,096バイト | 3,936バイト | 136バイト |

ホストテストは実際の派生コアの記述子・状態更新・IN・GET_REPORT処理と、元コアの要求ルーティングを使います。
記述子の長さ・Game Pad分類・3バイト形式、軸65,536通り、ボタン256通り、割り込み時の状態整合性、
control応答の保持、通常／手動スケッチを通常構成とASan／UBSanで確認しました。
ホストでELF用のsection属性だけを除去して記述子を検査し、ターゲット向けビルドでは元の属性を使います。
これらはUSB電気信号・タイミングや端末側の認識の検証ではありません。

既存ホストテストも合格し、`sfc-keyboard` の再ビルドは実機確認済みBINとSHA-256が一致しました。
成果物・ソースのハッシュと実施範囲は [最小実装の証跡](../evidence/gamepad-minimal-2026-11-11.json) に保存しています。

## 全解放版の実機確認

2026-11-11、`1209:B803`／`32V003`／`bcdDevice=0x0141` の1台へ全解放版2,884バイトを
書き込み、パディング込み2,944バイトの読み戻し一致とアプリ起動を確認しました。
Macでは `UIAPduino Gamepad Probe`、Usage Page=1／Usage=5（Game Pad）、Input Report最大3バイトとして認識されています。
非排他的なIOHIDManager取得を10秒間実行し、1,266件すべてがX=0／Y=0／ボタン全解放で、不正レポートは0件でした。
これはUSB HIDの認識・受信確認であり、GameControllerフレームワークやDeltaでの認識確認ではありません。
[書き込み・認識の証跡](../evidence/gamepad-neutral-upload-2026-11-11.json) を参照してください。

Macでの入力取得は次のコマンドです。対象は `1209:D004` かつGame Padの1台に限定し、書き込みやRESETは行いません。

```sh
clang -std=c11 -Wall -Wextra -Werror scripts/read_gamepad_hid.c \
  -framework IOKit -framework CoreFoundation -o .local/bin/read_gamepad_hid
.local/bin/read_gamepad_hid 10
```

引数は1〜600秒です。OSから渡されたレポートをJSONLへ出力します。USB線上の全パケットの記録ではありません。

## 手動入力版への切り替え

2026-11-11、手動入力版4,096バイトを書き込み、全4,096バイトの読み戻し一致・起動・MacでのGame Pad認識を確認しました。
起動後の5秒間で631件の入力レポートを受信し、すべてX=0／Y=0／ボタン全解放、不正レポートは0件でした。
この取得中に指定したジャンパ線操作は行っておらず、押下・保持・解放の合格とは扱いません。
この時点での未確認項目は、後続の手動入力試験結果と区別します。
[手動版の書き込み記録](../evidence/gamepad-manual-upload-2026-11-11.json) を参照してください。

## 手動入力の単独操作試験

2026-11-11、SFC未接続の予備基板で、本人がジャンパ線を操作しました。
USBは通常接続のまま、MacのIOHIDManagerで非排他的に記録しています。

| 操作 | ホストでの保持時間 | 結果 |
| --- | ---: | --- |
| 「7」―GNDを接続→開放 | 6.360184秒 | ボタン1を保持し、開放後は全解放 |
| 「8」―GNDを接続→開放 | 7.311866秒 | X=127を保持し、開放後はX=0・全解放 |

全7,529件のレポートで不正データは0件でした。指定した2回の押下・解放以外の状態変化はなく、
Y軸と他のボタンは中立・解放のままでした。保持時間はホストの状態変化の受信時刻から計算した値で、電気的な測定値ではありません。
単独入力を各1回確認した結果です。この時点では同時入力・部分解放は未確認で、後続試験を次節に記録しています。30秒以上の保持・Delta操作は引き続き未確認です。
取得は操作完了後に停止しました。[手動入力の証跡](../evidence/gamepad-manual-input-2026-11-11.json) を参照してください。

## 同時入力・部分解放試験

2026-11-11、同じ手動入力版で、本人が「7」「8」をGNDへ順に接続し、「7」だけ開放した後、「8」も開放しました。

| 状態 | ホストでの保持時間 | 結果 |
| --- | ---: | --- |
| ボタン1＋右方向 | 13.273187秒 | 両入力を保持 |
| ボタン1の解放が安定した後の右方向のみ | 7.104729秒 | 右を保持し、最後に全解放へ復帰 |

右方向は同時入力開始から最終解放まで20.625315秒途切れませんでした。全11,167件で不正レポートは0件です。
ただし、「7」の開放付近の0.247399秒間にボタン1の短い再押下が3回ありました。ジャンパ線の接触・再接触による可能性がありますが、電気的測定による原因確定はしていません。
ファームにチャタリング除去は追加していません。この観測を残したうえで、同時保持・右を残した部分解放・最終全解放の確認は合格とします。
取得は操作完了後に停止しています。[同時入力の証跡](../evidence/gamepad-manual-combined-2026-11-11.json) を参照してください。

## Deltaでの初回認識確認

2026-11-11、iPhoneへ接続しDeltaの Controllers → Player 1 を確認する手順に対し、
本人から「表示されません」と報告されました。ゲームパッドの選択・割り当て・ゲーム内操作には進めていません。
今回のOSはiOS 26.6.2、Deltaは1.7.3と本人から報告されました。iPhoneの型番は今回再申告されていないため、過去の試験から補完しません。
接続したまま「設定」→「一般」を確認した結果、「ゲームコントローラ」の項目自体がないとの本人報告も得ています。

MacのUSB HID認識と、iPhone上でゲームコントローラーとして利用できるかは別の確認です。
現段階では、iPhone側のUSB列挙状況・GameController対応・Delta側の扱いを切り分けられておらず、原因は未確定です。
続いて同じ基板・ケーブルをiPad Air（M2）で試す手順に対し、「ゲームコントローラーは見当たりません」と報告されました。
iPadOS 26.5／Delta 2.0.1のままであることも本人が確認しています。Delta一覧と設定画面をまとめて質問したため、回答が各画面のどちらを指すかは個別には確定していません。
設定項目の不在だけでUSB列挙の失敗までは断定しません。Apple端末での互換性の確認は未合格のままです。
SFC全入力の統合より先にこの互換性を確認します。この初回認識試験ではファームを変更していません。
[Delta認識の証跡](../evidence/gamepad-delta-discovery-2026-11-11.json) を参照してください。

Appleの [GameControllerの説明](https://developer.apple.com/documentation/gamecontroller/discovering-game-controllers) は、MFi・ゲーム機用・プラットフォーム固有のコントローラーへの対応を扱っています。
[入力プロファイルの資料](https://github.com/apple/game-porting-toolkit/blob/main/game-porting-skills/skills/using-game-controller/reference/profile-based-input.md) もAPIから見える操作系の構成を説明するもので、任意のUSB HID機器の認識を保証する資料ではありません。
今回のファームはGeneric Desktop／Game Padの2軸＋8ボタンを宣言していますが、Macで確認したのはIOHIDによる受信までです。
MacのGameController APIとの比較は次節のとおり実施しました。Macでの結果をiOSの結果へ直接転用はしません。
認識失敗の原因を確定する前に、入力数の変更・VID/PIDの変更・再書き込みを繰り返すことは避けます。
MFiが一律に必須、またはDelta側の不具合であるとは、今回の結果から結論しません。

## MacのGameControllerとの比較

2026-11-11、macOS 26.7.1で接続済みの手動入力版を調べました。
AppKitアプリを前面に表示し、GameControllerの接続通知を登録したうえで、メインイベントループから1秒間隔で10回確認しました。
全10回で、対象のIOHID機器は1台、`GCController.controllers()` は0台でした。アプリが前面であることも各回に記録しています。
再実行でも同じ結果となり、診断アプリは終了しています。ファームウェアは変更していません。

これは、このMacでUSB HID列挙とGameController列挙の結果が異なることを示します。
Apple端末で見当たらない問題をDeltaの割り当て画面だけの問題とは扱いませんが、iPhone／iPadで同じ原因かは未確認です。
比較用の市販コントローラーは手元にないとの本人回答があり、診断アプリが対応機器を検出できる陽性対照は未実施です。

再現にはXcodeの開発ツールを使い、プロジェクトのルートで次を実行します。
小さなウィンドウが約10秒間開き、JSONLを標準出力へ出します。操作や抜き差しは不要です。

```sh
python3 scripts/inspect_gamecontroller.py
```

診断はIOHIDの対象数とGameController一覧を読み取るだけで、HID機器のオープン・占有・書き込みを行いません。
一覧には他の接続済みゲームコントローラーの製品名やプロファイルも含まれます。個体シリアルは取得しません。
[比較の証跡](../evidence/gamepad-gamecontroller-discovery-2026-11-11.json) に方法・結果・制約を保存しています。

### 公開仕様との比較と次の調査

Appleには [HID製品カテゴリ](https://developer.apple.com/documentation/gamecontroller/gcproductcategoryhid) がありますが、この定数だけで任意のHID記述子の認識条件は分かりません。
[アクセサリ設計資料](https://developer.apple.com/accessories/Accessory-Design-Guidelines.pdf) のR32 Update 1（2026-10-30）、54章・320〜321ページでは、入力変化時のレポート送信、宣言した操作系と実入力の対応、USB HID 1.11への適合が求められています。

現行試作には次の確認・改善候補があります。いずれも今回の未認識の原因と確定したものではありません。

- 変化がなくても毎回IN要求へ同じレポートを返す方式。変化時送信を検討する際は、USBの再送・ACKとHIDのidle要求を含めて設計する必要があります。
- SET_IDLE／GET_IDLEや未対応control要求の扱い。現行コアの空応答で十分とは見なしません。
- 宣言は2軸＋8ボタンですが、手動試験で変化させるのはX正方向とボタン1のみです。入力数を増やすだけでAppleのプロファイルに認識される保証はありません。

control応答と送信方式を見直した [比較候補](gamepad-transport.md) を作成し、ビルド・ホストテストを完了しました。記述子の変更は含めていません。
現行のMacで受信できるBINを基準として保持し、Apple側の認識が確認できるまではSFC統合へ進めません。

## 参照資料

- [UIAPduino V1.4メーカー資料](https://www.uiap.jp/uiapduino/pro-micro/ch32v003/v1dot4)
- [採用コアの固定参照点](https://github.com/tarosay/arduino_core_ch32/tree/9471a150c9837c9055ef62ef759a1a593eddf1b1)：今回のパッチの適用元。既存の著作権・ライセンスを保持。
- [rv003usb demo_gamepad](https://github.com/cnlohr/rv003usb/tree/master/demo_gamepad)：2軸＋8ボタンの先行例。今回の記述子はApplication Collectionと10ms間隔で新たに記述し、サンプルのバイナリは使用しない。
- [CH32V003-USB-Joystick](https://github.com/wagiminator/CH32V003-USB-Joystick)：同じMCUでの実装例。コードの取り込みなし。
- [USB HID 1.11](https://www.usb.org/sites/default/files/hid1_11.pdf)：記述子とGET_REPORTの参照。
- [Delta公式のコントローラー説明](https://faq.deltaemulator.com/using-delta/controllers)：自作ゲームパッドの互換性を保証する資料ではない。
