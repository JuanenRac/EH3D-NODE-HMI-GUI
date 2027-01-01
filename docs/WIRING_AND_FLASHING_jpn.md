# EH3D-NODE-HMI-GUI: 配線と書き込みのガイド

[English](WIRING_AND_FLASHING.md) · [Español](WIRING_AND_FLASHING_spa.md) · [Deutsch](WIRING_AND_FLASHING_deu.md) · [Français](WIRING_AND_FLASHING_fra.md) · [Italiano](WIRING_AND_FLASHING_ita.md) · **日本語** · [中文](WIRING_AND_FLASHING_zho.md) · [Português](WIRING_AND_FLASHING_por.md)

[ユーザーマニュアル](USER_MANUAL_jpn.md)

> **ここに書かれていることは、基板、モジュール、機械のいずれでも試していません。** すべてソースコード、その設定、公開ファイルに基づきます。各ピンは基板の回路図とテスターで確認し、工具を外し、主電源スイッチに手を添えてください。これらは安全装置ではありません。

*ネイティブによる確認を受けていない翻訳です。正本は英語版です。*

CNC、レーザー、ピックアンドプレース機向けの汎用 10.1 インチタッチ画面で、EH3D-SERVER のクライアントです。

## 1. 必要なもの

- Guition JC8012P4A1C モジュール（ESP32-P4、10.1 インチ、新パネル版）。
- データ通信対応の USB ケーブルと Python が入ったコンピューター。任意で microSD カード。

## 2. 基板と電源

**最初にチップのリビジョンを確認してください。** 公開イメージのヘッダーは ESP32-P4 リビジョン **v3.1〜v3.99** を指定しています。古いチップ（v1.x）のモジュールでは実行できません。次のコマンドでリビジョンが表示されます:

```powershell
py -m esptool --chip esp32p4 -p COM5 flash_id
```

モジュールの USB ソケットから給電します。必要な電流とバッテリー端子の使い方は未確認です。

## 3. 配線: 入力と出力

画面、タッチ、音声はモジュール内で配線済みで、追加するのは任意の停止入力だけです。ピンはメーカーのデモによるもので未検証です:

| 信号 | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| 画面リセット | 27 |
| タッチのリセット / 割り込み | 22 / 21 |
| バックライト (HMI_BACKLIGHT_GPIO) | 23 |
| アンプ有効化 (HMI_AMP_GPIO) | 20 |
| 停止入力 (HMI_HW_STOP_GPIO) | -1 |

**ネットワーク。** このモジュールには Ethernet ポートがありません（メーカーの回路図にありません）。接続手段は ESP32-C6 の Wi-Fi だけです。ボード `p4` のイメージは、画面（設定の `Wi-Fi: 設定`）またはシリアルコンソール（`wifi set "名前" "パスワード"`、`wifi status`、`wifi forget`）で指定した Wi-Fi に接続します。このイメージはビルドできますが、実モジュールで動かしたことはありません。パスワードは画面のフラッシュに暗号化せずに保存され、`hmi.cfg` には書きません。

## 4. 物理停止

公開イメージは `HMI_HW_STOP_GPIO = -1` でビルドされています。**停止は配線されない**ため、`hw_stop_required = on`（初期値）では画面は機械の制御を拒否します。ボタンを読むには現在のソースからビルドします:

1. `idf.py set-target esp32p4`、次に `idf.py menuconfig` のメニュー `EH3D HMI` で `HMI_HW_STOP_GPIO` を設定します。モジュールのヘッダーのどのピンが空いているかは不明です。回路図を確認してください。
2. そのピンと GND の間に **常時閉（NC）** 接点を配線します（ピンはプルアップされます）。
3. `idf.py build` の後 `idf.py -p COM5 flash`。
4. 試験: ループを閉じて確認操作し、線を外す（即停止、移動は拒否）。線を外したまま再起動（停止のまま）。

- 0.2.1 以前のリリースは接点を常時**開**として読むため、断線が検出されません。0.2.2 以降は常時閉として読みます。
- NO ボタンの場合は `hw_stop_normally_open = on` にします。この場合、断線は検出されません。
- 画面は停止回路の一部ではありません。ボタンはそれ自体で駆動部を遮断する必要があります。

## 5. ファームウェアの書き込み

[最新リリース](https://github.com/JuanenRac/EH3D-NODE-HMI-GUI/releases/latest)から `eh3d-node-hmi-gui-0.2.1-p4-complete.bin` と `eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256` を同じフォルダーにダウンロードします（執筆時点は 0.2.1。最新のファイル名を使ってください）。

PowerShell でダウンロードを確認します。2 つの値が一致しない場合、そのファイルは使わないでください。

```powershell
(Get-FileHash .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256
```

esptool を入れ、データ通信対応の USB ケーブルで接続し、デバイスマネージャーでポートを調べます（`COM5` は例です）。ポートが現れない場合は BOOT を押したまま RESET を押し、BOOT を離します。書き込む前に `flash_id` が応答することを確認します。

```powershell
py -m pip install esptool
py -m esptool --chip esp32p4 -p COM5 flash_id
py -m esptool --chip esp32p4 -p COM5 write_flash 0x0 eh3d-node-hmi-gui-0.2.1-p4-complete.bin
```

完全イメージはアドレス `0x0` に書き込みます。画面が保存していた内容は消えます（`0xC20000` の設定パーティションは残ります）。`-app.bin` はネットワーク経由の更新用ですが、この画面にはまだその機能がありません。

`.sig` はリリースの署名です。ファームウェアには自身の更新機能がなく、署名は検証されません。ケーブル書き込みでも検証されないため、SHA-256 を確認してください。

設定: ESP-IDF の SPIFFS 生成ツールで `hmi.cfg` を設定パーティションに書き込みます（ESP-IDF が必要。この方法は未検証です）:

```powershell
mkdir cfg
Copy-Item hmi.cfg.example cfg\hmi.cfg
notepad cfg\hmi.cfg
py $env:IDF_PATH\components\spiffs\spiffsgen.py 0x100000 cfg config.bin
py -m esptool --chip esp32p4 -p COM5 write_flash 0xC20000 config.bin
```

`hmi.cfg` のコメントは単独の行に書きます。`config.bin` にはトークンやパスワードが入るので共有しないでください。GSL3680 タッチのモジュールは `gsl3680.fw`（配布していないメーカーのテーブルから `python tools/gsl3680_table.py` で作成）もカードか `cfg` フォルダーに必要です。

`machine_kind` を `cnc`、`laser`、`pnp` のいずれかにします。Bungard 機では `profiles/bungard.cfg` の行を追加します。

### HTTPS：証明書

**次のバージョンから、`.local` で終わる `server_host` には HTTPS が必要です。** その名前を TLS なしで設定した画面は、更新後、停止ボタンを含めてサーバーと通信しなくなります。pin を設定する（またはプライベートアドレスを書くか、`server_plain_local = on` にする）まで続きます。ハードウェア停止を手元に置いてください。この手順は実際のモジュールでは試していません。

1. サーバーのコンピューターの EH3D-SERVER フォルダーで証明書を作り、前に HTTPS プロキシを置きます（詳細は EH3D-SERVER の `docs/DEPLOY.md`。自分の名前とアドレスを指定してください）。再読み込みの前に `/etc/caddy/Caddyfile` を同じ名前とアドレスに直します。スクリプトは**鍵の pin**（44 文字）を表示します：

```bash
sudo apt install caddy
sudo sh deploy/eh3d-cert.sh cm5.local 192.0.2.10
sudo cp deploy/Caddyfile.example /etc/caddy/Caddyfile
sudo systemctl reload caddy
```

2. `server.cfg` に `tls_cert_file = /etc/eh3d-server/eh3d.crt` と書き、サーバーを再起動します。Studio のセキュリティページ（鍵）にも pin が表示されます。
3. 画面の `hmi.cfg` に次を書きます：

```text
server_host = cm5.local
server_port = 443
server_tls = on
server_pin = <pin>
```

4. 上のコマンドで `hmi.cfg` を設定パーティションに書き込み（イメージはパーティション全体を置き換えます。モジュールに必要なら `gsl3680.fw` も同じフォルダーに入れてください）、画面を再起動します。

使えない行は上部バーの下に表示されます。証明書を更新しても鍵は同じなので、pin は変わりません。

## 6. 初回起動

1. モジュールに電源を入れます。画面が点灯するはずです。`hmi.cfg` がなければ安全な初期値で動きます。
2. 使えない `hmi.cfg` の行は上部バーの下に表示されます。
3. ページに触れてタッチを確認します。言語は `hmi.cfg` で選びます。
4. シリアルログの警告を確認します（115200 ボー）。どのソケットから出るかは未確認です。

## 7. 確認方法

- 画面が点灯し、ファームウェア版を表示し、タッチに反応します。
- microSD カードがあればジョブファイルが一覧表示されます。
- ログに `the display does not start` や `no sound` がないこと。
- 停止が未配線なら、機械への指令はすべて拒否されます。
- 設定ファイルはリポジトリのコピーを使いコンピューターで検査できます:

```powershell
python tools/selftest.py --cfg hmi.cfg
```

## 8. 分かっていないこと

- モジュールのヘッダーの空きピン、アンプのピン、コンソールのソケット。
- バックライトとタッチのピンが手元の個体に合うか、どのタッチコントローラーが載っているか。
- `p4` イメージの Wi-Fi が動くかどうか（ESP32-C6 の出荷時ファームウェアとの組み合わせ、microSD カードと同時に使う場合）。
