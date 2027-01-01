# EH3D-NODE-HMI-GUI: 用户手册

[English](USER_MANUAL.md) · [Español](USER_MANUAL_spa.md) · [Deutsch](USER_MANUAL_deu.md) · [Français](USER_MANUAL_fra.md) · [Italiano](USER_MANUAL_ita.md) · [日本語](USER_MANUAL_jpn.md) · **中文** · [Português](USER_MANUAL_por.md)

**[接线与烧录指南](WIRING_AND_FLASHING_zho.md)**

通用 10.1 英寸触摸屏（Guition JC8012P4A1C，ESP32-P4），用于数控机器、激光机或贴片机。它是 EH3D-SERVER 的客户端，与 Bungard 屏幕同一套代码；`machine_kind` 和设置配置文件决定显示内容。只有数控机器有主轴和视觉检查；屏幕从不触发激光，也不启动贴片头。

现状：规则已在电脑上对模拟服务器测试；镜像可编译。**从未写入或在模组上运行，也未与真实服务器或机器通信。**

## 接线

**下列引脚和连接均为代码中定义的值。没有任何一项在真实电路板上核对过：请视为未确认，并对照电路板原理图用万用表核实。**

引脚取自模组厂商示例（新面板版本）。除一个可选的急停输入外，屏幕与机器不接任何线。

| 信号 | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| LCD reset | 27 |
| Touch reset / INT | 22 / 21 |
| Backlight (HMI_BACKLIGHT_GPIO) | 23 |
| Amplifier (HMI_AMP_GPIO) | 20 |
| Stop (HMI_HW_STOP_GPIO) | -1 |

- 停止输入：出厂为对地**常闭**触点（带上拉）：按下或断线即停止。使用常开按钮时设置 `hw_stop_normally_open = on`，此时无法发现断线。0.2.1 及更早的版本按常开读取；从 0.2.2 起按常闭读取。切断驱动的按钮必须是独立于屏幕的单独回路。
- 使用 GSL3680 触摸控制器的模组需要你自备参数表：用 `python tools/gsl3680_table.py` 转成 `gsl3680.fw`，放到存储卡或 config 分区。项目不分发该表。

## 首次设置

1. 使用发布版镜像，或执行 `idf.py set-target esp32p4` 和 `idf.py build` 编译。
2. 在 menuconfig 中设置 `HMI_HW_STOP_GPIO`。`hw_stop_required = on`（默认）且无引脚时，屏幕拒绝控制机器。
3. 把 `hmi.cfg.example` 复制为 `hmi.cfg` 并写入 `config` 分区。注释单独成行。仓库中没有写该分区的工具。
4. 设置 `server_host` 以及 `token`，或 `server_user` 与 `server_password`；HTTPS 需 `server_tls = on` 和 `server_pin`。 以 `.local` 结尾的名称需要 HTTPS：参见[证书](WIRING_AND_FLASHING_zho.md)。
5. microSD 卡存放任务文件（和可选语音）。
6. 设置 `machine_kind`（`cnc`、`laser` 或 `pnp`），适用时追加 `profiles/bungard.cfg` 之类的配置。

**网络。** 该模组没有以太网口（厂家原理图中没有），唯一的连接方式是其 ESP32-C6 的 Wi-Fi。板型 `p4` 的镜像会连接到在屏幕上（设置中的 `Wi-Fi: 设置`）或串口控制台上（`wifi set "名称" "密码"`、`wifi status`、`wifi forget`）指定的 Wi-Fi 网络。该镜像可以编译，但从未在模组上运行过。密码未加密地保存在屏幕的闪存中，绝不写入 `hmi.cfg`。

## 屏幕页面

| 页面 | 含义 |
|---|---|
| 机器和工位 | 每 `poll_s` 秒从服务器读取一次设备列表。 |
| 作业 | 卡上文件、所选文件、与台面尺寸对比、作为等待中任务发送。 |
| 机器 | 开始、暂停、停止、进度；数控机器还有任务卡片、刀具栏和手动移动。贴片机还会以只读方式显示贴装头节点、点胶器和执行器。 |
| 设置 | 语言、语音、亮度、`hmi.cfg` 的值和服务器设置（未启用时只读）。 |
| 查看器 | 目前仍是空卡片。 |

顶栏显示链路状态并标记过期数据。运动或主轴指令会弹出带倒计时的确认。`hmi.cfg` 中无法使用的行显示在顶栏下方。

## 接口

屏幕本身不提供 API。它调用 EH3D-SERVER（端口 18200）读取设备、任务和停机，请求包括：

```text
POST /auth/login
POST /work/machines/{id}/jog
GET  /api/v1/settings/contract
GET  /api/v1/settings/values
```

## 设置

`hmi.cfg` 中每行 `key = value`；错误值会提示并保留安全默认值。`hmi.cfg.example` 列出全部键和范围。

| 键 | 默认值 | 含义 |
|---|---|---|
| `machine_kind` | `cnc` | `cnc`、`laser` 或 `pnp`。 |
| `language / theme` | `en / forge` | 语言和主题。 |
| `orientation` | `auto` | `auto`、`landscape`、`portrait`（在支持倾角传感器前 `auto` 即横屏）。 |
| `brightness_percent / idle_dim_s` | `80 / 120` | 亮度和调暗。 |
| `server_host / server_port` | `— / 18200` | 服务器；留空：不控制任何设备。没有 TLS 时只能用私有地址；`.local` 名称需要 TLS。 |
| `server_tls / server_pin` | `off / —` | 固定公钥的 HTTPS。 |
| `server_plain_local` | `off` | On：对 `.local` 名称使用明文 HTTP（令牌明文传输）。 |
| `server_machine` | — | 服务器上的机器。 |
| `token` | — | 令牌，只写。 |
| `server_user / server_password` | — | 以应用 `hmi` 登录。启用两步验证时，屏幕会用数字键盘要求输入 6 位代码（启用 `login_without_code` 的工位除外；此处无法输入恢复代码）。 |
| `server_station_key` | — | 工位密钥，使启动视为在机器旁操作。 |
| `confirm_moves / confirm_timeout_ms` | `on / 8000` | 运动和主轴需确认。 |
| `jog_max_mm` | `20` | 最长点动距离（mm）。 |
| `jog_send` | `off` | 把手动移动发送给服务器。 |
| `spindle_max_rpm / spindle_rpm / spindle_over` | `24000 / 12000 / clip` | 最高转速（0 为禁止）、请求转速、`clip` 或 `refuse`。 |
| `drill_format` | `ask` | 未声明格式的钻孔文件所用格式。 |
| `hw_stop_required` | `on` | 要求接好急停输入。 |
| `hw_stop_gpio` | `-1` | 停止按钮的 GPIO（2..5、28..33、46..53）；`-1`：编译映像时选定的引脚。该引脚列表尚未确认：请在实物板上对照模块原理图核对。 |
| `hw_stop_normally_open` | `off` | 停止按钮触点为常开而非常闭。 |
| `link_idle_ms / stale_after_s` | `3000 / 15` | 链路空闲与数据时效。 |
| `stop_retries / stop_retry_ms` | `10 / 1000` | 停机指令未送达时的重试。 |
| `settings_write / settings_write_keys` | `off / —` | 允许修改服务器设置（管理员）。 |
| `voice_alerts / voice_orders / voice_confirm` | `on / off / off` | 语音提示、口令、口头确认。 |
| `jog_block_running / jog_limits / jog_safe_z` | `on / on / on` | 任务中禁止移动、限位、先抬 Z。 |
| `jog_board_z_mm` | `0` | 板面低于原点的深度；0 表示 Z 不可手动移动。 |
| `rack_places / rack_check` | `1-14 / on` | 换刀库位置及检查。 |
| `table_width_mm / table_depth_mm` | `0 / 0` | 工作台尺寸；0：使用服务器的值。 |
| `server_timeout_s / server_retries` | `15 / 2` | 单次尝试的时间和网络故障后的重试次数。 |
| `tool_bar / rack_chain / stage_window` | `on / on / on` | 作业卡片、刀库衔接、程序之间的窗口。 |
| `clock_utc_offset_min` | `0` | 结束时间相对 UTC 的分钟数。 |
| `volume_percent` | `60` | 提示音量。 |
| `sound_finish / sound_tool_change / sound_stage` | `off / off / off` | 提示：作业完成、换刀、钻孔结束。 |
| `sound_check_ok / sound_check_bad` | `off / off` | 目视检查的提示。 |
| `jog_steps / jog_step / jog_continuous` | `0.01, 0.1, 1, 10, 50 / 1 / off` | 手动移动的步距、初始步距、长按箭头。 |
| `jog_speed_slow / jog_speed_medium / jog_speed_fast / jog_speed` | `300 / 1200 / 3000 / medium` | 手动移动速度（mm/min）。 |
| `jog_chunk_mm / jog_clearance_mm / jog_below_board_mm` | `2 / 5 / 0` | 长按时每段距离、越过电路板的高度、低于板面的深度（mm）。 |
| `settings_contract / settings_poll_s` | `on / 600` | 读取服务器设置。 |
| `settings_values / settings_values_poll_s / settings_block_running` | `on / 30 / on` | 这些设置的简要视图；作业进行时不可更改。 |
| `theme`, `idle_dim_s`, `link_idle_ms`, `voice_alerts`, `mic_gain_percent`, `server_mdns` | — | 会读取，但**目前没有效果**：屏幕不会变暗。 |

## 安全与停机行为

- 停止、暂停和查询始终放行。屏幕、语音或输入触发的停止会锁定，须在按钮松开后在屏幕上确认。
- 停止有独立任务并会重试（`stop_retries`）；送不到时屏幕会提示。**经网络停机可能失败：请用硬件按钮。**
- 屏幕对停止的提示以服务器的回答为准：已发送、没有可停止的内容、被拒绝或未送达。请求被接受并不证明机床已经停下。只要无法确认停止已送达，红色提示行就一直保留。
- 停止也会作废在屏幕上等待的指令：停止之前下达、尚未发送（链路忙）的开始、继续或“已换刀”不会发送，屏幕会说明。如果其中某条已经在发送途中，停止会在它之后再发送一次。
- 未启用 TLS 的连接（`server_tls = off`，出厂设置）在顶部固定显示一个标记：眼睛图标和 `HTTP`。令牌和密码会以明文在局域网中传输。
- 设置页在版本下方显示屏幕的可用内存；每次打开该页时重新读取。
- 服务器说明只是模型（没有任何实物运动）的机器，在它是本屏幕所用机器期间，顶部显示一个 `S` 标记。
- 运动和主轴需确认；口令一律需确认，且口令默认关闭。
- 未接急停输入（且 `hw_stop_required` 开启）时不能控制机器。
- 按住方向键从不发送；移动中途失败后屏幕不再认定当前位置。
- 只有开启 `settings_write`、键在列表中且为管理员时才能改服务器设置；语音永远不行。
- **本屏幕不是安全系统。**

## 错误代码

屏幕拒绝指令的原因（按界面语言显示）：

| 代码 | 含义 |
|---|---|
| `HardwareStop` | 急停按下或未确认。 |
| `NoHardwareStop` | 未接急停输入。 |
| `NotArmed` | 机器未就绪。 |
| `VoiceOrdersOff` | 口令已关闭。 |
| `SpindleDisabled` | `spindle_max_rpm = 0`。 |
| `NoSpindleHere` | 该类机器没有主轴。 |
| `SpindleTooFast` | 超过主轴上限且 `spindle_over = refuse`。 |
| `JobRunning` | 任务运行中：禁止手动移动。 |

屏幕认识服务器错误码时以所选语言显示；`hmi.cfg` 问题会指出行、键和原因。

## 故障排除

| 现象 | 检查或处理 |
|---|---|
| 屏幕亮但无触摸。 | GSL3680 模组缺少 `gsl3680.fw`；查看日志。用错面板的表会导致位置错误。 |
| 无法连接。 | 查看设置中的 Wi-Fi 行（见首次设置）；再查 `server_host`、端口、局域网地址规则、公钥指纹。 |
| 所有移动都被拒绝。 | 查看原因：通常是缺急停引脚或未就绪。 |
| 某设置似乎无效。 | 查看顶栏下方提示；值后面不要写 `#` 注释。 |
| 服务器设置只读。 | 需要具备 `admin:policy` 的管理员，并在本机和服务器开启 `settings_write`。 |
| 钻孔文件被拒绝。 | 设置 `drill_format`；文件未声明数字格式。 |
| 数据标记为过期。 | 服务器已超过 `stale_after_s` 未更新，请检查。 |

## 限制

- 从卡读取的文件最大 512 KB。
- 固件中没有语音识别和扬声器通路。
- 与机器节点的直连和主轴指令尚未编写。
- 无倾角传感器；查看器为空。
- 该镜像的 Wi-Fi 从未在模组上试过，也没有以太网。
- 本屏幕配合 `profiles/bungard.cfg` 能否替代 Bungard 屏幕，尚未在面板上试过。

## 未在硬件上验证

显示、触摸、声音、存储卡、急停输入、网络、服务器连接、升级与回退：均未在模组上运行过。

按 HARDWARE_CHECKLIST.md 执行；`python tools/selftest.py` 无需硬件即可检查 `hmi.cfg`。
