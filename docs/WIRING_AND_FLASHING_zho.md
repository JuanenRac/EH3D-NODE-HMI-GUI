# EH3D-NODE-HMI-GUI: 接线与烧录指南

[English](WIRING_AND_FLASHING.md) · [Español](WIRING_AND_FLASHING_spa.md) · [Deutsch](WIRING_AND_FLASHING_deu.md) · [Français](WIRING_AND_FLASHING_fra.md) · [Italiano](WIRING_AND_FLASHING_ita.md) · [日本語](WIRING_AND_FLASHING_jpn.md) · **中文** · [Português](WIRING_AND_FLASHING_por.md)

[用户手册](USER_MANUAL_zho.md)

> **这里描述的内容从未在任何电路板、模组或机器上试过。** 所有信息都来自源代码、其配置和已发布的文件。请用你的电路板原理图和万用表核对每个引脚，取下刀具，并把手放在电源总开关旁。以上任何内容都不是安全系统。

*本译文未经母语者审校，以英文页面为准。*

用于 CNC、激光机或贴片机的通用 10.1 英寸触摸屏，是 EH3D-SERVER 的客户端。

## 1. 所需物品

- Guition JC8012P4A1C 模组（ESP32-P4，10.1 英寸，新面板版本）。
- 一根 USB 数据线和一台装有 Python 的电脑。可选 microSD 卡。

## 2. 电路板与供电

**请先检查芯片版本。** 发布镜像的头部声明 ESP32-P4 版本 **v3.1 到 v3.99**；使用旧芯片（v1.x）的模组无法运行它。以下命令显示版本：

```powershell
py -m esptool --chip esp32p4 -p COM5 flash_id
```

通过模组的 USB 插座供电。所需电流和电池接口的用法未经核实。

## 3. 接线：输入与输出

显示、触摸和声音已在模组内部接好，只需添加可选的停止输入。引脚来自厂商示例，未经验证：

| 信号 | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| 显示屏复位 | 27 |
| 触摸复位 / 中断 | 22 / 21 |
| 背光 (HMI_BACKLIGHT_GPIO) | 23 |
| 功放使能 (HMI_AMP_GPIO) | 20 |
| 停止输入 (HMI_HW_STOP_GPIO) | -1 |

**网络。** 该模组没有以太网口（厂家原理图中没有），唯一的连接方式是其 ESP32-C6 的 Wi-Fi。板型 `p4` 的镜像会连接到在屏幕上（设置中的 `Wi-Fi: 设置`）或串口控制台上（`wifi set "名称" "密码"`、`wifi status`、`wifi forget`）指定的 Wi-Fi 网络。该镜像可以编译，但从未在模组上运行过。密码未加密地保存在屏幕的闪存中，绝不写入 `hmi.cfg`。

## 4. 物理急停

发布镜像以 `HMI_HW_STOP_GPIO = -1` 编译：**没有接入急停**，因此在 `hw_stop_required = on`（默认）时屏幕拒绝控制机器。要读取按钮，需从当前源码编译：

1. `idf.py set-target esp32p4`，再运行 `idf.py menuconfig`，菜单 `EH3D HMI`：设置 `HMI_HW_STOP_GPIO`。模组排针上哪个引脚空闲尚不清楚：请查其原理图。
2. 在该引脚与地之间接**常闭（NC）**触点（引脚带上拉）。
3. `idf.py build`，然后 `idf.py -p COM5 flash`。
4. 测试：回路闭合时确认；拔掉一根线（立即停止，拒绝移动）；拔线状态下重启（仍保持停止）。

- 0.2.1 及更早版本把触点按常**开**读取，断线无法发现。从 0.2.2 起按常闭读取。
- 使用常开按钮时设置 `hw_stop_normally_open = on`；此时无法检测断线。
- 屏幕不属于急停回路：按钮必须自行切断驱动。

## 5. 烧录固件

从[最新版本](https://github.com/JuanenRac/EH3D-NODE-HMI-GUI/releases/latest)下载 `eh3d-node-hmi-gui-0.2.1-p4-complete.bin` 和 `eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256` 到同一文件夹（撰写时为 0.2.1，请使用最新的文件名）。

在 PowerShell 中校验下载。两个值必须一致，否则不要使用该文件。

```powershell
(Get-FileHash .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256
```

安装 esptool，用 USB 数据线连接电路板，在设备管理器中找到端口（`COM5` 仅为示例）。如果端口未出现，按住 BOOT，按一下 RESET，再松开 BOOT。写入前 `flash_id` 必须有响应。

```powershell
py -m pip install esptool
py -m esptool --chip esp32p4 -p COM5 flash_id
py -m esptool --chip esp32p4 -p COM5 write_flash 0x0 eh3d-node-hmi-gui-0.2.1-p4-complete.bin
```

完整镜像写入地址 `0x0`；会清除屏幕已保存的内容（不含 `0xC20000` 处的设置分区）。`-app.bin` 用于网络升级，而本屏幕目前还不支持。

`.sig` 文件是发布版本的签名。固件没有自身升级功能，不会校验它们，数据线烧录也不会，因此请核对 SHA-256。

设置：用 ESP-IDF 的 SPIFFS 生成工具把 `hmi.cfg` 写入设置分区（需要安装 ESP-IDF；此方法未经试验）：

```powershell
mkdir cfg
Copy-Item hmi.cfg.example cfg\hmi.cfg
notepad cfg\hmi.cfg
py $env:IDF_PATH\components\spiffs\spiffsgen.py 0x100000 cfg config.bin
py -m esptool --chip esp32p4 -p COM5 write_flash 0xC20000 config.bin
```

`hmi.cfg` 中的注释须单独成行。`config.bin` 含有你的令牌或密码：不要分享。使用 GSL3680 触摸芯片的模组还需要在卡上或 `cfg` 文件夹中放 `gsl3680.fw`（用 `python tools/gsl3680_table.py` 从厂商表格生成，本项目不分发该表格）。

把 `machine_kind` 设为 `cnc`、`laser` 或 `pnp`；Bungard 机器请追加 `profiles/bungard.cfg` 中的行。

### HTTPS：证书

**从下一个版本起，以 `.local` 结尾的 `server_host` 需要 HTTPS。** 用此类名称且未开启 TLS 的屏幕，更新后将不再与服务器通信（停止按钮也一样），直到填入 pin（或改写为私有地址，或设置 `server_plain_local = on`）。请把硬件急停放在手边。这些步骤未在真实模块上试过。

1. 在服务器电脑上的 EH3D-SERVER 目录中生成证书，并在前面放置 HTTPS 代理（详见 EH3D-SERVER 的 `docs/DEPLOY.md`；填写自己的名称和地址）。重新加载前，用相同的名称和地址修改 `/etc/caddy/Caddyfile`。脚本会打印**密钥的 pin**（44 个字符）：

```bash
sudo apt install caddy
sudo sh deploy/eh3d-cert.sh cm5.local 192.0.2.10
sudo cp deploy/Caddyfile.example /etc/caddy/Caddyfile
sudo systemctl reload caddy
```

2. 在 `server.cfg` 中写入 `tls_cert_file = /etc/eh3d-server/eh3d.crt` 并重启服务器。Studio 的安全页面（密钥）也会显示 pin。
3. 在屏幕的 `hmi.cfg` 中写入：

```text
server_host = cm5.local
server_port = 443
server_tls = on
server_pin = <pin>
```

4. 用上面的命令把 `hmi.cfg` 写入设置分区（镜像会替换整个分区：如果模块需要，把 `gsl3680.fw` 放在同一目录），然后重启屏幕。

无法使用的行会显示在顶部栏下方。证书续期保留密钥，因此 pin 不变。

## 6. 首次启动

1. 给模组上电。屏幕应点亮；没有 `hmi.cfg` 时使用安全默认值。
2. `hmi.cfg` 中无法使用的行会显示在顶栏下方。
3. 点触页面检查触摸；语言在 `hmi.cfg` 中选择。
4. 查看串口日志中的警告（115200 波特）。日志从模组哪个插座输出尚未确认。

## 7. 如何检查

- 屏幕点亮，显示固件版本并响应触摸。
- 插入 microSD 卡时会列出任务文件。
- 日志中没有 `the display does not start` 或 `no sound`。
- 未接急停时，所有发给机器的指令都会被拒绝。
- 设置文件可在电脑上、仓库副本中检查：

```powershell
python tools/selftest.py --cfg hmi.cfg
```

## 8. 尚不清楚的内容

- 模组排针的空闲引脚、功放引脚和控制台插座。
- 背光和触摸引脚是否与你的个体一致，以及用的是哪款触摸芯片。
- `p4` 镜像的 Wi-Fi 是否可用：配合 ESP32-C6 出厂固件，以及同时使用 microSD 卡时。
