# 資料の案内

## USBゲームパッド版

| 知りたいこと | 資料 |
| --- | --- |
| SNES用・N64用ファームの選び方 | [README](../README.md) |
| 配線、書き込み、iPhoneのDelta設定 | [導入手順](getting-started.md) |
| macOSでのビルド | [ビルド詳細](build.md) |
| 配布予定のBINとハッシュ | [ゲームパッド版の配布対象](../releases/README.md#ゲームパッド版の配布対象) |
| SafariでSFCのゲームパッド入力を確認 | [SFC入力テスト](https://otitbridge.github.io/snes-controller-uiapduino/sfc/) |
| SafariでN64の入力を確認 | [N64入力テスト](https://otitbridge.github.io/snes-controller-uiapduino/n64/) |
| 実機で確認した入力とゲーム操作 | [SNES版](development/gamepad-powera.md)・[N64版](development/n64-joybus.md) |

## 旧版のSNES USBキーボード

| 知りたいこと | 資料 |
| --- | --- |
| インストール不要の入力確認 | [ブラウザ試験画面](https://otitbridge.github.io/snes-controller-uiapduino/) |
| 必要な部品と内蔵用の収納構成 | [部品と構成](hardware.md) |
| 5本の配線と端子番号 | [配線](wiring.md) |
| 配布バイナリ、ビルド・Delta設定・内蔵後の確認 | [導入手順](getting-started-keyboard.md) |
| 開発環境、FQBN、書き込み、テスト | [ビルド詳細](build.md) |
| 同時押しの規則、入力確認、USB状態管理 | [ファームウェア仕様](sfc-keyboard.md) |
| 症状への対処と未確認事項 | [既知の問題](known-issues.md) |
| 実際に確認した試験と対象ファーム | [検証結果](validation.md) |

## 開発経緯を調べる方へ

[開発記録の索引](development/README.md) から、失敗・再試験、途中版の切り替え、原因調査、作業引き継ぎに進めます。記録には試行当時の状態が含まれるため、現在の利用手順は上表の資料を参照してください。

[公開JSON](evidence/README.md) は試験条件、結果の抜粋、BINとログのハッシュを記録しています。ブラウザイベント・HID取得・実機操作者の報告・ホストテストを区別しており、元ログ全体は同梱していません。

## 同梱範囲

自作ソース、テスト、補助スクリプト、コアへの管理パッチ、文書、公開用JSONを含みます。[MITライセンス](../LICENSE) と移植元の著作権表示を保持しています。コア・ツール等の依存物には各々のライセンスが適用されます。

`.local/` のツール・ビルド成果物・生ログや、機器固有ログの `docs/evidence/local/` はGit対象外です。ゲームROM・BIOSは同梱していません。[内部配置と完成外観の写真](hardware.md#内蔵用部材と写真) を収録しています。SFC基板の接続点の接写と内蔵加工図は未収録です。組立後の確認結果は製作者報告として記録し、独立した入力ログは同梱していません。

## 旧キーボード版の配布物

[GitHub Releases](https://github.com/otitbridge/snes-controller-uiapduino/releases/tag/v1.0.0)で、通常版BINと導入用ZIPを配布します。ZIPには手順・照合用ハッシュ・書き込みツール取得スクリプト・プロジェクトソース・上流コア・ライセンスを含みます。書き込みツール本体は上流から取得します。

利用者は[配布版の手順](../releases/v1.0.0/README.md)、更新する開発者は[リリース作成手順](../releases/README.md)を参照してください。ローカルのビルド成果物全体をGitへ追加する運用にはしていません。

## 入力確認画面の公開方法

GitHub Pagesのルートには[旧SNESキーボード用の画面](../tests/sfc_keyboard_probe.html)、`/sfc/` には[SFCゲームパッド用の画面](../_site/sfc/index.html)、`/n64/` には[USBゲームパッド用のN64画面](../_site/n64/index.html)を配置します。[単キー診断用](../tests/keyboard_probe.html) は開発資料としてリポジトリ内に残します。

[公開ワークフロー](../.github/workflows/pages.yml) は、SFC画面・N64画面・旧キーボード画面・ワークフローのいずれかを `main` で更新すると、3つの画面を公開します。`build` が配信用ファイルを1回アップロードし、完了後に `deploy` が配信します。配信が失敗したときは60秒待って同じファイルで1回再試行します。

手動で公開する場合は、GitHubの「Actions → Publish controller probes → Run workflow」で `main` を選びます。リポジトリのSettings → Pages → Build and deployment → Sourceは「GitHub Actions」を使用します。[GitHub公式の設定手順](https://docs.github.com/en/pages/getting-started-with-github-pages/using-custom-workflows-with-github-pages) を参照してください。

N64画面はページを前面にしている間、Gamepad APIからボタンと軸を読み取ります。押下と解放を観測した入力の件数はページ内に保持します。

旧キーボード画面の公開版も入力イベントをページ内に保持します。JSONLのダウンロードには試験開始日時・ブラウザ情報・入力イベントを含みます。Pythonのローカル記録サーバーで開いたときだけ、同じMacの `/events` へ自動保存します。直接HTMLファイルを開く場合もブラウザ内での記録とダウンロードを利用できます。
