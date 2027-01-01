# EH3D-NODE-HMI-GUI: ユーザーマニュアル

[English](USER_MANUAL.md) · [Español](USER_MANUAL_spa.md) · [Deutsch](USER_MANUAL_deu.md) · [Français](USER_MANUAL_fra.md) · [Italiano](USER_MANUAL_ita.md) · **日本語** · [中文](USER_MANUAL_zho.md) · [Português](USER_MANUAL_por.md)

**[配線と書き込みのガイド](WIRING_AND_FLASHING_jpn.md)**

CNC、レーザー、ピックアンドプレース機向けの汎用 10.1 インチタッチ画面（Guition JC8012P4A1C、ESP32-P4）です。EH3D-SERVER のクライアントで Bungard 画面と同じコードを使い、`machine_kind` と設定プロファイルで表示が決まります。スピンドルと目視確認は CNC のみで、画面がレーザーを照射したりピックアンドプレースのヘッドを始動することはありません。

状況: ルールは PC 上の模擬サーバーでテストされ、イメージはビルドできます。**モジュールへの書き込みも実行も、実際のサーバーや機械との通信も一度もしていません。**

## 配線

**以下のピンと接続はすべてコードで定義されている値です。実際の基板で確認されたものは一つもありません。未確認として扱い、基板の回路図とテスターで確認してください。**

ピンはモジュールメーカーのデモ（新パネル版）に基づきます。任意の停止入力を除き、画面と機械は配線しません。

| 信号 | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| LCD reset | 27 |
| Touch reset / INT | 22 / 21 |
| Backlight (HMI_BACKLIGHT_GPIO) | 23 |
| Amplifier (HMI_AMP_GPIO) | 20 |
| Stop (HMI_HW_STOP_GPIO) | -1 |

- 停止入力: 出荷時は GND への**常時閉**接点です（プルアップ）。押下または断線で停止します。常時開ボタンでは `hw_stop_normally_open = on` にしますが、断線は検出されません。0.2.1 以前のリリースは常時開として読みます。0.2.2 以降は常時閉として読みます。駆動を遮断するボタンは、画面に依存しない別の回路にしてください。
- GSL3680 タッチコントローラのモジュールには、利用者が用意するテーブルが必要です。`python tools/gsl3680_table.py` で `gsl3680.fw` に変換し、カードか config パーティションに置きます。配布はしていません。

## 初期設定

1. リリースのイメージを使うか、`idf.py set-target esp32p4` と `idf.py build` でビルドします。
2. menuconfig で `HMI_HW_STOP_GPIO` を設定します。`hw_stop_required = on`（初期値）でピンがないと、画面は機械の制御を拒否します。
3. `hmi.cfg.example` を `hmi.cfg` にコピーし、`config` パーティションに書き込みます。コメントは独立した行にします。このパーティションを書くツールはリポジトリにありません。
4. `server_host` と `token`、または `server_user` と `server_password` を設定します。HTTPS の場合は `server_tls = on` と `server_pin`。 `.local` で終わる名前には HTTPS が必要です：[証明書](WIRING_AND_FLASHING_jpn.md)を参照してください。
5. microSD にジョブファイル（と任意の音声）を入れます。
6. `machine_kind`（`cnc`、`laser`、`pnp`）を設定し、必要なら `profiles/bungard.cfg` などのプロファイルを追記します。

**ネットワーク。** このモジュールには Ethernet ポートがありません（メーカーの回路図にありません）。接続手段は ESP32-C6 の Wi-Fi だけです。ボード `p4` のイメージは、画面（設定の `Wi-Fi: 設定`）またはシリアルコンソール（`wifi set "名前" "パスワード"`、`wifi status`、`wifi forget`）で指定した Wi-Fi に接続します。このイメージはビルドできますが、実モジュールで動かしたことはありません。パスワードは画面のフラッシュに暗号化せずに保存され、`hmi.cfg` には書きません。

## 画面

| ページ | 意味 |
|---|---|
| 機械とステーション | `poll_s` 秒ごとにサーバーから読む機器一覧。 |
| ジョブ | カードのファイル、選択中のファイル、テーブルに対するサイズ、待機ジョブとして送信。 |
| 機械 | 開始、一時停止、停止、進捗。CNC ではジョブカード、工具バー、手動移動も。ピックアンドプレースでは、ヘッドノード、ディスペンサー、アクチュエーターも読み取り専用で表示します。 |
| 設定 | 言語、音声、明るさ、`hmi.cfg` の値、サーバー設定（有効化しない限り参照のみ）。 |
| ビューア | まだ空のカードです。 |

上部バーはリンク状態を示し、古いデータに印を付けます。移動やスピンドルの指令はカウントダウン付きの確認を開きます。使えない `hmi.cfg` の行はバーの下に表示されます。

## インターフェース

画面は API を提供しません。機器一覧、ジョブ、停止のために EH3D-SERVER（ポート 18200）を呼びます。主なリクエスト:

```text
POST /auth/login
POST /work/machines/{id}/jog
GET  /api/v1/settings/contract
GET  /api/v1/settings/values
```

## 設定

`hmi.cfg` に 1 行 `key = value`。誤った値は報告され、安全な初期値のままになります。全キーと範囲は `hmi.cfg.example`。

| キー | 初期値 | 意味 |
|---|---|---|
| `machine_kind` | `cnc` | `cnc`、`laser`、`pnp`。 |
| `language / theme` | `en / forge` | 言語とテーマ。 |
| `orientation` | `auto` | `auto`、`landscape`、`portrait`（傾きセンサー対応までは `auto` は横向き）。 |
| `brightness_percent / idle_dim_s` | `80 / 120` | 明るさと減光。 |
| `server_host / server_port` | `— / 18200` | サーバー。空欄：何も制御しません。TLS なしはプライベートアドレスのみ。`.local` の名前には TLS が必要です。 |
| `server_tls / server_pin` | `off / —` | 公開鍵を固定した HTTPS。 |
| `server_plain_local` | `off` | On：`.local` の名前への平文 HTTP（トークンは暗号化されずに流れます）。 |
| `server_machine` | — | サーバー上の機械。 |
| `token` | — | トークン（書き込み専用）。 |
| `server_user / server_password` | — | アプリ `hmi` としてログイン。二段階認証が有効な場合、画面はテンキーで 6 桁のコードを尋ねます（`login_without_code` のステーションでは尋ねません。復旧コードはここでは入力できません）。 |
| `server_station_key` | — | ステーションキー。開始を機械前で行ったものと扱います。 |
| `confirm_moves / confirm_timeout_ms` | `on / 8000` | 移動とスピンドルの確認。 |
| `jog_max_mm` | `20` | ジョグの最大距離（mm）。 |
| `jog_send` | `off` | 手動移動をサーバーに送る。 |
| `spindle_max_rpm / spindle_rpm / spindle_over` | `24000 / 12000 / clip` | 最高回転数（0 は禁止）、要求値、`clip` か `refuse`。 |
| `drill_format` | `ask` | 形式を宣言しない穴あけファイルの形式。 |
| `hw_stop_required` | `on` | 停止入力の配線を必須にする。 |
| `hw_stop_gpio` | `-1` | 停止ボタンの GPIO（2..5、28..33、46..53）。`-1`: イメージのビルド時に選んだピン。このピンの一覧は未確認です。実際の基板で、モジュールの回路図と照らして確認してください。 |
| `hw_stop_normally_open` | `off` | 停止ボタンの接点が常時閉ではなく常時開。 |
| `link_idle_ms / stale_after_s` | `3000 / 15` | リンクの無通信とデータの古さ。 |
| `stop_retries / stop_retry_ms` | `10 / 1000` | 届かなかった停止の再試行。 |
| `settings_write / settings_write_keys` | `off / —` | サーバー設定の変更を許可（管理者）。 |
| `voice_alerts / voice_orders / voice_confirm` | `on / off / off` | 音声案内、音声指令、口頭の「はい」。 |
| `jog_block_running / jog_limits / jog_safe_z` | `on / on / on` | ジョブ中は移動禁止、限界、先に Z を上げる。 |
| `jog_board_z_mm` | `0` | 原点より下の基板面の深さ。0 なら Z は手動で動きません。 |
| `rack_places / rack_check` | `1-14 / on` | 工具交換の位置と確認。 |
| `table_width_mm / table_depth_mm` | `0 / 0` | テーブルの寸法。0：サーバーの値。 |
| `server_timeout_s / server_retries` | `15 / 2` | 1回の試行時間と、通信失敗後の再試行回数。 |
| `tool_bar / rack_chain / stage_window` | `on / on / on` | 作業カード、ツールバーの連結、プログラム間の画面。 |
| `clock_utc_offset_min` | `0` | 終了時刻のUTCからの分。 |
| `volume_percent` | `60` | 通知の音量。 |
| `sound_finish / sound_tool_change / sound_stage` | `off / off / off` | 通知：作業終了、工具交換、穴あけ終了。 |
| `sound_check_ok / sound_check_bad` | `off / off` | 目視検査の通知。 |
| `jog_steps / jog_step / jog_continuous` | `0.01, 0.1, 1, 10, 50 / 1 / off` | 手動移動の刻み、最初の値、矢印の長押し。 |
| `jog_speed_slow / jog_speed_medium / jog_speed_fast / jog_speed` | `300 / 1200 / 3000 / medium` | 手動移動の速度（mm/分）。 |
| `jog_chunk_mm / jog_clearance_mm / jog_below_board_mm` | `2 / 5 / 0` | 長押しの区間、基板を越える高さ、基板より下の深さ（mm）。 |
| `settings_contract / settings_poll_s` | `on / 600` | サーバーの設定を読む。 |
| `settings_values / settings_values_poll_s / settings_block_running` | `on / 30 / on` | その簡易表示。作業中は変更不可。 |
| `theme`, `idle_dim_s`, `link_idle_ms`, `voice_alerts`, `mic_gain_percent`, `server_mdns` | — | 読み込みますが、**まだ効果はありません**。画面は暗くなりません。 |

## 安全と停止時の動作

- 停止、一時停止、情報表示は常に通ります。画面・音声・入力からの停止は、ボタンを戻して画面で確認するまで保持されます。
- 停止は専用タスクで再試行されます（`stop_retries`）。届けられなければ画面が知らせます。**ネットワーク経由の停止は失敗し得ます。ハードウェアボタンを使ってください。**
- 停止について画面が伝えるのはサーバーの回答です：送信済み、停止するものなし、拒否、未達。要求が受け付けられても、機械が止まった証明にはなりません。停止が届いたと確認できない間は赤い行が残ります。
- 停止は、画面で待っていた指示も取り消します。停止より前に出してまだ送っていない開始、再開、「工具交換済み」（通信が使用中だった場合）は送られず、画面にそう表示されます。すでに送信中だった場合は、その後で停止をもう一度送ります。
- TLS なしの接続（`server_tls = off`、初期設定）では、上部に目のアイコンと `HTTP` の固定表示が出ます。トークンとパスワードはローカルネットワーク上を平文で流れます。
- 設定では、バージョンの下に画面の空きメモリが表示されます。ページを開くたびに読み直します。
- サーバーがモデルだけ（実際には何も動かない）と示す機械が、この画面の機械である間は、上部に `S` の表示が 1 つ出ます。
- 移動とスピンドルは確認が必要です。音声指令は常に確認し、初期状態では無効です。
- 停止入力が配線されていないと（`hw_stop_required` 有効時）機械を制御できません。
- 矢印の長押しは送信されません。移動が途中で失敗すると、画面は現在位置を忘れます。
- サーバー設定の変更には `settings_write`、一覧にあるキー、管理者が必要です。音声では変更できません。
- **この画面は安全システムではありません。**

## エラーコード

画面が指令を拒否する理由（翻訳して表示）:

| コード | 意味 |
|---|---|
| `HardwareStop` | 停止が押されているか未確認。 |
| `NoHardwareStop` | 停止入力が未配線。 |
| `NotArmed` | 機械がアームされていない。 |
| `VoiceOrdersOff` | 音声指令が無効。 |
| `SpindleDisabled` | `spindle_max_rpm = 0`。 |
| `NoSpindleHere` | この種類の機械にはスピンドルがありません。 |
| `SpindleTooFast` | スピンドルの上限超過かつ `spindle_over = refuse`。 |
| `JobRunning` | ジョブ実行中: 手動移動は不可。 |

サーバーの拒否は、コードがわかる場合は選んだ言語で表示されます。`hmi.cfg` の問題は行・キー・理由を示します。

## トラブルシューティング

| 症状 | 確認・対処 |
|---|---|
| 画面は点くがタッチが効かない。 | GSL3680 モジュールに `gsl3680.fw` がありません。ログを確認します。別パネルのテーブルは位置がずれます。 |
| 接続できない。 | 設定の Wi-Fi の行が何を示すかを確認し（初期設定を参照）、次に `server_host`、ポート、ローカルアドレス規則、ピンを確認します。 |
| 移動がすべて拒否される。 | 理由を読みます。多くは停止ピンの欠如かアーム未実施です。 |
| 設定が無視されているように見える。 | バー下の行を読みます。値の後に `#` コメントを書かないでください。 |
| サーバー設定が参照のみ。 | `admin:policy` を持つ管理者と、本機とサーバー双方の `settings_write` が必要です。 |
| 穴あけファイルが拒否される。 | `drill_format` を設定します。ファイルに数値形式の宣言がありません。 |
| データが古いと表示される。 | サーバーが `stale_after_s` 以上更新していません。確認してください。 |

## 制限事項

- カードから読むファイルは最大 512 KB。
- 音声認識とスピーカー経路はファームウェアにありません。
- 機械ノードへの直接接続とスピンドル指令は未実装です。
- 傾きセンサーなし。ビューアは空です。
- このイメージの Wi-Fi は実モジュールで未検証です。Ethernet はありません。
- この画面と `profiles/bungard.cfg` が Bungard 画面の代わりになることは、パネル上で未検証です。

## 実機で未確認

表示、タッチ、音、カード、停止入力、ネットワーク、サーバー接続、更新とロールバック: どれもモジュール上で動かしたことはありません。

HARDWARE_CHECKLIST.md に従ってください。`python tools/selftest.py` はハードウェアなしで `hmi.cfg` を検査します。
