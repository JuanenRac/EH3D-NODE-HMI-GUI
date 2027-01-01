<!-- =============================================================================
EH3D-NODE-HMI-GUI
Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/EH3D_BANNER.svg" alt="EH3D-NODE-HMI-GUI banner" width="100%">
</p>

# 🖥️ EH3D-NODE-HMI-GUI

<p align="center"><a href="README.md">🇺🇸 English</a> | <a href="README_spa.md">🇪🇸 Español</a> | <a href="README_fra.md">🇫🇷 Français</a> | <a href="README_ita.md">🇮🇹 Italiano</a> | <a href="README_deu.md">🇩🇪 Deutsch</a> | 🇨🇳 <b>中文</b> | <a href="README_jpn.md">🇯🇵 日本語</a> | <a href="README_por.md">🇵🇹 Português</a></p>

### 一块带 ESP32-P4 的 10.1 英寸触摸屏，可独立控制数控机器、激光机或贴片机：与桌面程序相同的界面和流程，支持八种语言，语音提示和语音指令，硬件急停不经过屏幕。

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL%203.0--or--later-blue.svg" alt="GPL 3.0 or later">
  <img src="https://img.shields.io/badge/Stack-C%2B%2B17%20%2B%20ESP--IDF-00599C.svg" alt="C++17 and ESP-IDF">
  <img src="https://img.shields.io/badge/Languages-8-00E5FF.svg" alt="Languages">
  <img src="https://img.shields.io/badge/Version-0.2.5-0f6cbd.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-FFB020.svg" alt="Maturity">
</p>

---

**诚实检查 - 今天实际能运行的内容：** 屏幕的规则用 C++17 编写，并已在计算机上测试：带安全默认值的设置文件、每次移动和每条主轴指令都必须通过的“闸门”（屏幕确认、硬件急停锁存、已就绪的连接）、八种语言的语音指令和提示、各界面的文本、竖屏和横屏布局、microSD 卡的文件，以及 EH3D-SERVER 的客户端（请求、机群的读取，以及一个作业从卡上的文件到结束的流程）。带 LVGL 界面的 ESP-IDF 固件是为 Guition JC8012P4A1C 模块编写的，固件镜像在 GitHub Actions 中编译并随每个版本发布，但**尚未烧录或在模块上运行**；它从未与真实服务器通信，机器本身的动作（点动、回原点）只有在开关 `jog_send`（默认关闭）打开时才发往服务器；与节点的直接连接尚未编写。

---

> **安全状态（safety 与信息安全）：** 这不是安全系统。保护人员和机器的急停是一个硬件按钮，它自行切断驱动，接线独立于本屏幕；屏幕只读取并显示它，在它被按下或未确认期间拒绝移动任何东西。移动或主轴指令需要在屏幕上确认，语音指令始终需要确认，并且语音指令在操作员打开之前处于关闭状态。在整条链路于真实机器上试验之前，请勿用本屏幕运行机器。本项目是独立的：并非由 Bungard Elektronik 或 Guition 制造、认可或支持，产品名称仅用于说明其适用的机器和模块。

## 📋 速览

| | |
|---|---|
| 版本 | `0.2.5` |
| 成熟度 | 脚手架 |
| 测试 | 18 个主机测试程序（共 381034 项检查） |
| 技术栈 | C++17, ESP-IDF 5.5, LVGL 9, ESP32-P4 |
| 真实硬件 | 否：固件尚未烧录或在模块上运行，也未连接任何机器 |

**跳转到：** [概述](#-概述) · [架构](#-架构) · [快速开始](#-快速开始) · [测试](#-测试) · [结构](#-仓库结构) · [相关项目](#-相关项目)

## 🚦 项目状态

每一行是本仓库的一个部分，灯号表示它今天做到了哪一步。内容依据仓库能够展示的证据（测试、构建、运行），而不是计划。

🟢 已完成并验证 · 🟡 可用，有已知限制 · 🟠 部分完成或尚未验证 · 🔴 未完成或不可用

| 领域 | 状态 | 在这里的含义 |
|---|---|---|
| 软件 | 🟠 | ESP-IDF 工程（ESP32-P4、LVGL 9、独立分区中的设置文件）已编写，已发布的版本附有其镜像；尚未烧录到任何模块。 |
| 测试 | 🟡 | 18 个主机测试程序通过（`ctest`）：共 381034 项检查，涵盖设置文件、闸门、语音指令和提示、键盘、录制的提示音、服务器客户端，以及八种语言的界面文本。 |
| 安全规则 | 🟡 | 每次移动和每条主轴指令都经过闸门：屏幕确认、硬件急停锁存（按钮松开后只能由屏幕上的确认解除）、连接未就绪时不得移动。有测试覆盖；从未配合真实急停按钮试过。 |
| 语音 | 🟡 | 语音指令和提示以八种语言识别和表述，并作为文本测试；未使用任何麦克风或扬声器。 |
| 界面 | 🟠 | 机器、作业（microSD）、机器和工位以及设置界面已编写，支持横屏和竖屏，外观与桌面程序一致；查看标签页仍是空卡片。目前只有布局示意图，没有模块上的截图。 |
| 真实硬件 | 🔴 | 尚无模块运行过此固件，其 EH3D-SERVER 客户端仅在计算机上测试过，也未连接任何机器。 |
| 文档 | 🟡 | 八种语言的 README、设置参考和硬件说明。 |
| 服务器和存储卡 | 🟡 | microSD 卡的文件（列表、安全文件名、类型）、对 EH3D-SERVER 的请求、机群的读取以及作业的流程（以就绪状态发送、通过闸门启动、跟踪、应答换刀）已在计算机上用手写的服务器应答测试；套接字和存储卡驱动从未在模块上运行。 |

## 🎯 概述

* **闸门**：每次移动和每条主轴指令，无论来自触摸还是语音，都经过同一个地方，由它决定执行、要求确认或附带原因地拒绝；停止指令始终放行。
* **设置文件** `hmi.cfg`：每个调好的值（语言、亮度、服务器、安全开关、语音）都是独立分区中一个文件的一行，绝不是代码里的数字；超出范围的值会被报告，并保留安全的默认值。
* **语音**：语音提示（作业完成、换刀、错误、连接丢失、硬件急停）和八种语言的一份简短固定语音指令表；仅用于停止的指令在句子中也能识别，用于移动或转动的指令必须完整说出，并且始终需要确认。
* **界面**：机器（点动、回原点、主轴、开始、停止）、作业、查看、服务器的机器和工位以及设置，顺序和名称与桌面程序一致；停止按钮始终在最上方。
* **电路板与工作台**以及**作业的结束**：在卡上选择钻孔或路径文件时，会把其范围的大小与机器的工作台（服务器报告的行程减去偏移，或 `hmi.cfg` 中的 `table_width_mm` 和 `table_depth_mm`）比较；平放和旋转后都放不下的电路板会在作业页面提示其尺寸和超出的量，但作业仍然允许（超出工作台的内容由服务器拒绝）。被取消或失败的作业会连同服务器给出的原因如实显示，绝不会被当作已完成（不会播放结束提示），并保留下来以便从已完成的孔继续；服务器对要求超过主轴能力的作业所做的备注会在创建作业时显示。
* **模块**：Guition JC8012P4A1C（ESP32-P4，32 MB 外部 RAM，10.1 英寸 800x1280 MIPI-DSI 触摸屏，用于 Wi-Fi 的 ESP32-C6，带扬声器功放的 ES8311 编解码器和 ES7210 麦克风输入）。本机的面板是新款。
* **竖放或横放：** 设置 `orientation`（`auto`、`landscape`、`portrait`）旋转面板的画面：横放（1280 x 800）时作业、平面视图和点动面板分三列排在位置栏上方，竖放（800 x 1280）时叠放；两种情况下触摸都落在被触摸的位置。
* **microSD 与服务器成为一条流程：** 卡上列出钻孔和铣切文件；屏幕把选中的文件作为就绪等待的作业发送给 EH3D-SERVER，操作员通过闸门启动，进度、换刀停顿和结束实时从机群返回，与桌面程序和节点一致。服务器对每个作业的应答会保存在卡上。
* **文件中的刀具与主轴：** 选择文件后，作业页面会显示其内容（刀具、直径，以及每把刀具的孔数或切削数），并为每把刀具提供一个标签：轻点即可关闭或开启，作业将不含该刀具发送到服务器（`skip_tools`）；所有刀具都关闭时不发送任何内容。页面还按服务器的回复显示机器所用主轴（`original` 或 `vfd`）及其转速。已编写并在计算机上测试（`core/job_tools.hpp`）；尚未在模块上看到。
* **关卡遵守主轴上限：** 主轴指令带有它所要求的转速（`spindle_rpm`，即主轴按钮所要求的值），关卡绝不让它超过 `spindle_max_rpm` 与服务器所报告的机器主轴最高转速两者中较小的一个。使用 `spindle_over = clip`（默认）时，要求更高的指令会被降到该转速，屏幕会提示；使用 `refuse` 时则附带原因被拒绝。确认窗口显示主轴实际将得到的转速。已在电脑上编写并测试；尚未在模块上见过。
* **停止的作业可以继续：** 作业离开机器后，屏幕会向服务器询问它是如何结束的；被取消或失败的作业显示为已停止，并给出它已完成的孔（切削）数，按钮会以已完成数作为 `skip` 重新发送同一个文件，因此只会钻孔或铣削其余部分。已关闭的刀具保持关闭，开始仍像其他操作一样经过关卡。已在电脑上编写并测试；尚未在模块上见过。 当服务器响应 `resume-from`（它保存每个作业的请求）时，屏幕向它索取新作业，而不是重新发送文件，因此即使屏幕重启、没有文件，作业也能继续；新作业只是处于就绪状态，页面会显示它接续自哪个作业，由操作员通过闸门启动。较旧的服务器（没有该路由）仍像以前一样使用屏幕保存的文件。
* **先钻孔再铣削：** 先后选择的钻孔文件和铣削文件是同一作业的两个程序：当服务器报告钻孔完成后，会生成铣削作业，并在换刀之后等待操作员开始；作业页面会显示接下来的程序。已在电脑上编写并测试；尚未在模块上见过。

## 🧩 在 EH3D 中的角色

EH3D-NODE-HMI-GUI 是数控机器、激光机或贴片机操作员自己的屏幕（与 EH3D-NODE-BUNGARD-HMI 相同的硬件）：它取代机器旁的电脑，并且和 EH3D-DRILLPRO、EH3D-ROUTEPRO、EH3D-BUNGARD-GUI 一样，是 EH3D-SERVER 的又一个客户端。屏幕从 microSD 卡发送的作业由服务器规划，并且同时出现在桌面程序中；从桌面程序启动的作业会在这里显示进度；服务器通过机器的节点在机器上运行它。屏幕自身的直接动作（点动、回原点）将使用同一个节点，该连接尚未编写。

## 🏛️ 架构

<p align="center">
  <img src="images/architecture.svg" alt="EH3D-NODE-HMI-GUI 的架构：谁在使用、包含什么、依赖什么" width="100%">
</p>

本仓库各部分如何配合：谁与它通信、它包含什么、依赖什么。图由 `docs/architecture.json` 生成，并与代码核对。

## 🖼️ 屏幕截图

<p align="center">
  <img src="images/screenshots/screen-machine.png" alt="machine screen lying down" width="100%">
</p>

<p align="center"><em>横屏的机器界面（英语）：作业、平面视图和点动面板分三列，位置和停止按钮在底栏。这是根据固件文本绘制的布局示意图，不是模块上的截图。</em></p>

<p align="center">
  <img src="images/screenshots/screen-portrait.png" alt="machine screen standing up" width="40%">
</p>

<p align="center"><em>同一界面竖放（德语）：卡片叠放，位置栏留在底部。</em></p>

<p align="center">
  <img src="images/screenshots/screen-card.png" alt="files of the microSD card" width="100%">
</p>

<p align="center"><em>作业页（此处为意大利语）：microSD 卡上的钻孔和铣切文件、选中的文件，以及把它作为就绪等待的作业发送到服务器的按钮。</em></p>

<p align="center">
  <img src="images/screenshots/screen-fleet.png" alt="machines and stations" width="100%">
</p>

<p align="center"><em>机器和工位（此处为葡萄牙语）：服务器的所有机器按工位排列，显示状态和作业进度，与桌面程序所见一致。</em></p>

<p align="center">
  <img src="images/screenshots/screen-confirm.png" alt="confirmation of a move" width="100%">
</p>

<p align="center"><em>移动在执行任何动作之前都要求确认（此处为西班牙语）。</em></p>

<p align="center">
  <img src="images/screenshots/screen-stop.png" alt="hardware stop pressed" width="100%">
</p>

<p align="center"><em>硬件急停已按下：屏幕会提示，将会移动的按钮变暗，并在松开被确认之前拒绝移动任何东西（此处为日语）。</em></p>

## ✨ 功能

* **忘不掉的停止：** 停止按钮始终在最上方并且始终有效；硬件急停会被锁存，只有在按钮松开后在屏幕上确认才能解除。
* **激光的急停未送达时会提示：** 在 `machine_kind = laser` 下，停止按钮会为该机器发送服务器的急停（`POST /work/machines/{id}/emergency-stop`，无论有无作业），并保留取消作业作为早于该路由的服务器的后备；当响应表明急停没有到达机器的控制器（`controller.sent` 为 false）时，屏幕上会以八种语言保留一行红字，直到急停送达，并且会再次尝试急停。已在计算机上编写并测试；尚未在模块上看到。
* **`cnc` 插件的 CNC 机器的停止：** 此类机器在服务器上没有机器停止接口，因此停止按钮发送它的急停（`POST /work/machines/{id}/emergency-stop`）：任务结束，机器保持锁定，直到管理员解除。在第一次读取机群之前，屏幕两种停止都发送。
* **底栏显示 CNC 机器的当前位置（只读）：** 在 `machine_kind = cnc` 下，屏幕每次读取机群时都会读取 `server_machine` 的 `GET /work/machines/{id}/position`，并以 mm 显示工件坐标 X、Y、Z。由此不会移动任何东西。当没有应答、应答不完整或数据过旧时显示短横线，绝不显示旧数值；拒绝回答的服务器只会偶尔再询问。已在计算机上编写并测试；尚未在模块上或对真实服务器验证。
* **暂停、继续与换刀：** 暂停按钮在服务器上保持作业（绝不取消），另有按钮让它继续；换刀时，换好刀后用按钮应答。钻孔或铣切作业会在当前孔或路径结束处暂停，加工头离开工件等待；“继续”让它接着做，主轴停止时会询问两次，每次都有自己的提示语。停止由独立任务发送，发往服务器在机器上显示的作业（包括从桌面启动的），最多重试三次、等待时间很短；按下硬件急停也会发送；若无法发送，屏幕会提示。已在计算机上编写并测试；固件从未在模块上运行。
* **来自存储卡的 G-code 程序：** `.nc`、`.gcode` 或 `.tap` 文件会作为独立的 G-code 作业（绝不与钻孔或铣削文件配对）发送到 EH3D-SERVER 并保持就绪；操作员通过安全门启动，可暂停和继续（服务器可保持 G-code 作业），已停止的作业通过服务器从已完成的行继续。服务器会对照机器检查程序，在不接受 G-code 的机器上会附上原因拒绝。已在计算机上编写并测试；固件从未在模块上运行。继续中的作业在第一次移动前等待时，屏幕会说明：放行后机器会返回停止处，并启动程序原先开着的主轴；当服务器无法自行继续时，屏幕会显示其原因。
* **换刀器刀库栏（规则与检查）：** 在型号为 ATC 的机器上，作业中的每把刀在刀库中分得一个位置（1 至 14，小钻头优先）；只要有刀没有位置、某个位置未定义或两把刀共用一个位置，开始就会被拒绝并给出一句说明（`rack_check`）；作业请求携带这些位置以及钻孔与铣削的衔接（`request_version` 2、`rack_chain`；服务器拒绝时，会不带它们再发一次作业）；后面还有铣削的钻孔是独立的一个阶段，有自己的提示（`sound_stage`）和一行“接下来是铣削”的说明（`stage_window`），而不是作业结束。手动选择位置的窗口目前还不在这块屏幕上。
* **移动前确认：** 移动或主轴指令会显示将要做什么，并在限时内等待一次触摸；新的请求或连接丢失会将其丢弃。
* **八种语言，语音也一样：** 英语、西班牙语、意大利语、德语、法语、欧洲葡萄牙语、中文和日语，覆盖界面、语音提示和语音指令。
* **默认即安全：** 每个安全开关都在设置中有对应项，并从保守位置开始：语音指令关闭、语音确认关闭、确认开启、要求硬件急停。
* **每项设置用合适的键盘：** 数字在了解该设置范围和小数位的数字键盘上输入（箭头每次移动一个单位，超出范围的值不被接受）；文本，如服务器地址或令牌，在带有当前语言按键（变音符、重音、波浪号、软音符）的完整键盘上输入，带单字母大写和符号层；开关和列表不需要键盘。
* **带符号的按钮：** 点动键盘、回零、主轴、暂停、开始、停止以及对问题的回答，都用符号和轴字母代替文字，颜色与桌面程序一致（绿色开始、蓝色暂停、红色停止）。
* **录制的提示：** 作业结束和请求刀具可以由录制的语音说出，语言和性别按设置（`sound_finish = voice:es:f`），来自存储卡的 `voices` 文件夹；录音与 EH3D-BUNGARD-GUI 相同。固件中尚未接上扬声器。
* **重启后继续跟踪作业：** 从操作员启动作业起，屏幕会把作业的标识（作业编号、机器、名称）保存在闪存中；断电或重启后继续跟踪同一个作业，服务器的下一次读数会说明它是否仍在运行、是否在换刀处等待或已结束，取消按钮可放弃跟踪。作业本身保存在服务器中。已在电脑上编写并测试；固件从未在模块上运行过。
* **机器类型：** 设置文件中的 `machine_kind`（`cnc`、`laser` 或 `pnp`）决定屏幕可以下达什么指令。只有数控机器才有主轴按钮，无论其他设置如何，闸门都会拒绝对激光机或贴片机的主轴指令：屏幕绝不会触发激光，也绝不会自行启动贴片头。
* **贴片机的贴装头（只读）：** 当 `machine_kind = pnp` 且设置了 `server_machine` 时，机床页面显示贴装头节点的状态；当 EH3D-SERVER 启用了 `pnp_head_outputs_enabled` 时，还显示点胶器状态和各执行器的百分比。屏幕上没有任何开关它们的按钮。仅在计算机上测试过。
* **屏幕支持 8 种语言：** 屏幕文本（标签页、按钮、闸门的拒绝提示，以及 CNC 机器上的整个质量检查）以英语、西班牙语、意大利语、德语、法语、葡萄牙语（葡萄牙）、中文和日语写在头文件的表中，字体只为屏幕能绘制的字符制作；语言在设置里的滚动列表中选择。语音提示和语音指令使用同样的 8 种语言。这些文本和字体仅在计算机上测试过，没有在真实屏幕上测试。
* **屏幕会说出哪里有问题、哪些数据已过期：** `hmi.cfg` 中无法使用的行会显示在顶栏下方（哪一行、哪个键、原因），而不是被悄悄忽略；启动时会检查服务器（若它在端口上没有响应，默认 `18200`，会给出明确提示）。顶栏显示已连接、无连接或其他服务器；服务器超过 `stale_after_s` 秒未更新时，屏幕上的内容会标记为过期。确认框会倒计时直至自动取消（`confirm_timeout_ms`），并用操作员的语言写出指令；应用的提示是 8 种语言的文本，不再是英文字面量。固件版本显示在标题栏和设置中，并随每个发往服务器的请求放在 `User-Agent` 和 `X-EH3D-Client` 头里。`sdkconfig.defaults` 设置了任务看门狗、主任务栈和栈溢出检查，固件会记录每个任务剩余的栈，`tools/check_firmware_defaults.py` 负责守住这些设置。已在计算机上编写并测试；尚未在模块上运行。
* **质量检查与提示音，仅 CNC 机器：** `machine_kind = cnc` 会增加第六页，显示钻孔头摄像头对加工结果的检查结论（合格、不合格或无法判断）、发现的问题、LED 环形灯、配置档和校准，全部经由 EH3D-SERVER；设置了 `sound_check_ok` 和 `sound_check_bad` 后，屏幕会语音播报结果（蜂鸣声或录制的语音）。激光机或贴片机既没有这一页也没有这些提示音，而作业结束和换刀的提示音在任何类型的机器上都可用。已在计算机上编写并测试；未在真实屏幕上看过。

## 🔒 安全与防护

| 威胁 | 防御 |
|---|---|
| 触摸或语音指令意外移动机器 | 移动需要在屏幕上限时确认；语音指令始终需要确认；只有设置 `voice_confirm` 打开（默认关闭）时，说出的“是”才算确认 |
| 硬件急停被按下时屏幕开始移动 | 硬件急停是锁存的：按下，或松开但未在屏幕上确认时，所有移动和主轴指令都被拒绝，等待中的请求被丢弃；等待确认时按下急停会取消它 |
| 机器尚未就绪 | 连接未就绪、硬件急停输入未接线（`hw_stop_required`，默认开启）或主轴上限为 0 时，什么都不会移动 |
| 把说出的某个词当成指令 | 指令来自每种语言的一份简短固定列表，绝不是自由文本；只是包含指令的词（`stopwatch`）不是指令；语音指令在操作员打开前处于关闭状态 |
| 设置中的输入错误 | 超出范围的值或未知的键会被报告，并保留安全默认值；不会因失误而打开任何开关 |
| 固件或仓库中的机密 | 没有任何机密被编译进去；令牌是其分区中的设置，从不显示也不记录 |

**未设防的部分：** 屏幕不是安全装置，无法切断机器的驱动；这必须由硬件急停自行完成。屏幕从未在模块上运行，因此目前不会移动任何机器：其 EH3D-SERVER 客户端仅在计算机上测试过，其手动移动只有在开关 `jog_send`（默认关闭）打开时才发往服务器，主轴指令尚无连接。语音识别在测试中以文本方式运行；真实的麦克风通路（回声消除、噪声、口音）尚未试过。拿到模块的人可以修改设置文件。

## 🔌 接口

| 接口 | 内容 | 位置 |
|---|---|---|
| 设置文件 | `config` 分区中的 `hmi.cfg`：`键 = 值` 行；见 `hmi.cfg.example` 和上表 | `core/hmi_config.hpp` |
| 硬件急停输入 | 一个 GPIO（menuconfig 中的 `HMI_HW_STOP_GPIO`），带上拉并接地；出厂为常闭触点，因此断线视为按下（常开触点用 `hw_stop_normally_open`） | `main/board_p4.cpp` |
| 触摸屏 | 通过 LVGL 9 驱动 JD9365 800x1280 MIPI-DSI；触摸：GT911，或带有您自备数据表的 GSL3680（docs/HARDWARE.md） | `main/module_p4.c`, `main/ui.cpp` |
| 声音 | 带扬声器功放的 ES8311 编解码器，用于播放；尚无录音功能，因此不启动麦克风 | `main/module_p4.c` |
| microSD | 卡的根目录 `/sdcard`：列出并读取钻孔、铣切、Gerber、DXF 和 ZIP 文件，写入报告；只接受简单文件名 | `core/sdfiles.hpp`, `main/module_p4.c` |
| EH3D-SERVER | 带访问令牌的 HTTP：每 `poll_s` 秒 `GET /api/v1/fleet`，`POST /api/v1/machines/:id/jobs`，`POST /api/v1/jobs/:id/start`，以及 `confirm` 和 `cancel`以应用 `hmi` 登录（`POST /api/v1/auth/login`，使用 `server_user` 和 `server_password`），在登录有效期的最后四分之一续期，收到 401 时忘记令牌；按代码以操作员的语言显示服务器的拒绝原因；读取 `GET /api/v1/work/machines` 并显示插件机器的 `detail`，被锁定或报警的显示为红色。 `GET /api/v1/work/machines/:id/position` (CNC)启用两步验证时，屏幕会用数字键盘要求输入 6 位代码（启用 `login_without_code` 的工位除外；此处无法输入恢复代码）。 | `core/server_link.hpp`, `core/machine_position.hpp`, `main/server_link.cpp` |
| 服务器设置 | 每 `settings_poll_s` 秒 `GET /api/v1/settings/contract`（管理员登录；应答最大 1 MiB）；读不到实时契约时，屏幕以只读方式显示自带的副本；可修改七项设置中的一项（`PUT /api/v1/settings/values`，管理员登录，数字键盘或开/关，并有一次确认提问），默认关闭（见 [docs/SETTINGS_CONTRACT.md](docs/SETTINGS_CONTRACT.md)） | `core/settings_contract.hpp`, `core/settings_page.hpp` |
| 非管理员的当前生效值 | 每 `settings_values_poll_s` 秒 `GET /api/v1/settings/values`，并在 `If-None-Match` 中带上上次应答的 `ETag`（任何登录均可，几 KB，最大 16 KiB；`304` 只需几个字节）；页面用自带副本的文本只读显示这些值，不保留任何机密或电脑路径，并在服务器的 `contract_hash` 与副本的哈希不一致时发出警告 | `core/settings_values.hpp` |

## ⚙️ 配置

所有调整项都是 `hmi.cfg` 中的一行（把 `hmi.cfg.example` 复制到 `config` 分区）；超出范围的值会在日志中报告并保留默认值。下面是默认值；所有安全默认值都是保守的。

| 设置 | 默认 | 范围 | 作用 |
|---|---|---|---|
| `language` | `en` | `en es it de fr pt zh ja` | 屏幕和语音的语言 |
| `confirm_moves` | on | on / off | 移动需要确认：仅在试验台上才关闭 |
| `confirm_timeout_ms` | 8000 | 1000 - 60000 | 确认等待多久 |
| `jog_max_mm` | 20 | 1 - 200 | 屏幕发送的最长单次点动 |
| `jog_send` | off | on / off | 将手动移动面板的移动作为机器的点动发送到服务器（一次一步；按住不放的箭头从不发送） |
| `spindle_max_rpm` | 24000 | 0 - 65535 | 请求的最高主轴转速（0：永不启动主轴） |
| `spindle_rpm` | 12000 | 0 - 65535 | 主轴按钮所要求的转速（0：作业指定的转速）；关卡会把它降到主轴能给出的转速 |
| `spindle_over` | clip | clip / refuse | 要求的转速超过主轴所能给出的：降到其最高转速并提示，或者拒绝 |
| `drill_format` | ask | ask / mils / inch-2.4-tz / inch-2.4-lz / metric-3.3-tz / metric-3.3-lz | 未声明格式的钻孔文件的数值格式，作为作业的 `drill_format` 发送。也可在屏幕设置中选择，保留到下次启动 |
| `hw_stop_required` | on | on / off | 仅当硬件急停输入已接线且松开时才控制机器 |
| `hw_stop_normally_open` | off | on / off | 急停按钮为常开触点（出厂：常闭）；此时无法检测断线 |
| `voice_orders` | off | on / off | 接受语音指令 |
| `voice_confirm` | off | on / off | 把说出的“是”当作移动的确认 |
| `token` | none | 8 - 64 characters | 服务器的访问令牌；只写，从不显示也不记录 |
| `orientation` | `auto` | `auto landscape portrait` | 竖放或横放；`auto` 跟随模块的安装方向 |
| `poll_s` | 3 | 1 - 60 | 屏幕多久向服务器请求一次机群 |
| `server_user` | 无 | 最多 64 个字符 | 屏幕以应用 `hmi` 登录所用的名称；没有它时屏幕使用 `token` |
| `server_password` | 无 | 最多 128 个字符 | 只写，绝不显示或记录；登录需要名称和密码 |
| `server_station_key` | 无 | `eh3dst_...`，最多 128 个字符 | 只写：此屏幕的工位密钥（在 Studio 的安全、工位中登记）；有了它，登录算作在机器上进行，`auth_start_needs_station` 打开时服务器要求这样才能启动作业 |
| `server_timeout_s` | 15 | 1 - 120 | 向服务器发出的一次请求尝试最长可持续多久 |
| `server_retries` | 2 | 0 - 5 | 网络故障后再尝试的次数；创建内容的请求在超时后绝不会发送两次 |
| `server_plain_local` | off | on / off | 对以 `.local` 结尾的名称使用明文 HTTP；off：此类名称需要 `server_tls` 和 `server_pin` |
| `server_mdns` | off | on / off | 在本地网络上查找服务器；此屏幕尚无解析器，地址为 `server_host` |
| `stale_after_s` | 15 | 2 - 3600 | 服务器超过这么多秒未更新时，所显示的数据会标记为过期 |
| `settings_contract` | on | on / off | 不时读取服务器的契约，并在设置页显示其设置（读取不会改变任何内容） |
| `settings_poll_s` | 600 | 30 - 86400 | 再次读取契约的间隔；失败后在此时间后重试，最长不超过五分钟 |
| `settings_values` | on | on / off | 非管理员登录读取当前生效值的精简视图（`GET /api/v1/settings/values`），而不是只显示副本；off：只尝试完整契约 |
| `settings_values_poll_s` | 30 | 5 - 3600 | 精简视图的请求间隔；`ETag` 相同时服务器返回无正文的 `304` |
| `settings_write` | off | on / off | 安全：屏幕可以修改服务器的某项设置（还需要管理员登录，并且该键须在 `settings_write_keys` 中） |
| `settings_write_keys` | none | 最多 32 个键名 | 安全：屏幕可以修改的键，只能是它能发送的七个键之一（`keep_jobs`, `keep_tasks`, `work_keep`, `notifications_keep`, `events_ping_s`, `printer_poll_s`, `tasks_enabled`）；其他任何键都不会被发送；none = 无 |
| `settings_block_running` | on | on / off | 安全：作业运行或等待期间不修改服务器设置 |
| `table_width_mm` | 0 | 0 - 5000 | 机器工作台的宽度，用于放不下的电路板的提示；0 = 服务器给出的值（行程减去偏移） |
| `table_depth_mm` | 0 | 0 - 5000 | 工作台的深度；0 = 服务器给出的值 |

## 🚀 快速开始

主机测试需要 C++17 编译器和 CMake，固件需要 ESP-IDF 5.5.5（模块的 ESP32-P4 目标）。

```bash
build.bat            # the host tests (Windows)  -  ./build.sh on Linux
python -I tools/ci_validate.py
```

每个发布版本都附有在 GitHub Actions 中编译的固件镜像（尚未在任何模块上烧录或试用）；若要自行编译，`idf.py set-target esp32p4 && idf.py build` 生成镜像，名为 `config` 的分区保存 `hmi.cfg`。

## 🧪 测试

主机测试（`build.bat` 或 `./build.sh`，然后 `ctest`）是十八个程序，全部通过：`test_hmi`（3399 项检查）涵盖设置文件、闸门（停止始终放行、硬件急停锁存、确认、超时与时钟回绕、语音规则、开关）、八种语言的语音指令和提示以及界面文本；`test_workflow`（473 项检查）涵盖方向与触摸、卡上的文件（类型、安全文件名、排序）、JSON 读取器、服务器的请求与应答，以及作业从卡到结束的流程。 另有两个程序覆盖键盘（`test_keyboard`，181 项检查：每项设置都有自己的键盘、数字键盘的范围与设置文件一致、小数位、符号、箭头、每种语言的完整键盘、大写、符号层和长度）以及录制的提示（`test_notices`，92 项检查：设置、每种语言和性别的文件）。 另外三个程序：`test_machine`（55 项检查：机器类型、主轴拒绝及各语言的提示句）、`test_quality`（389 项检查：请求、报告的读取、每个发现）和 `test_locales`（8 种语言的文本：每个键在每种语言中都有文本，没有空文本或过长文本，任何文本可能绘制的字符都在生成字体的范围内）。 另一个程序 `test_status`（390 项检查：`hmi.cfg` 的报告、连接状态与数据的新旧、提示、带倒计时的指令以及客户端标识）。 程序 `test_rack`（119 项检查）覆盖换刀器刀库栏：位置、钻孔与铣削的衔接、第二版请求、不做衔接的服务器、开始前等待位置、阶段结束以及刀库栏的设置。 程序 `test_more` 覆盖界面的一些小规则：语言及其回退语言、操作员放在卡上的声音文件、提示、正在运行的作业的记忆、面板的旋转以及卡上的文件。另有 `test_sim`（1824 项检查）让屏幕对着会出故障的模拟服务器运行（无应答、路由器页面、拒绝、503、应答被截断），并包含固定种子的故障风暴。另有一个程序 `test_session`（7896 项检查），涵盖以应用 `hmi` 登录及其在有效期最后四分之一的续期、收到 401 时忘记令牌、重试（创建内容的请求在超时后绝不会发送两次）、连接设置、服务器拒绝代码在表格八种语言中的文本，以及带 detail 的插件机器。另有一个程序 `test_settings`（296442 项检查）覆盖服务器设置：屏幕自带的契约副本（18 组共 183 项设置，每项都有八种语言的文本和屏幕认识的控件）、按服务器的写法写出再由读取实时应答的代码读回的同一副本、屏幕无法理解的文档（只读）、每种类型的控件与检查、谁可以修改什么（默认什么都不能改）、修改的步骤（风险设置问两次，服务器认为比推荐更宽松的值问第三次，绝不通过语音）、按代码区分的服务器应答，以及针对模拟服务器的固定种子故障风暴。同一个程序还覆盖当前生效值的精简视图：服务器写出的应答、对模拟服务器的 `ETag` 与 `304`、契约哈希与副本的比对、绝不保留的机密和路径、被截断、过长、其他模式或恶意的应答、决定读取内容的角色，以及带固定种子的角色与故障风暴。 另有一个程序 `test_touch`（17 项检查）覆盖触摸控制器的数据表和数据包。另有一个程序 `test_screen_net`，覆盖屏幕的网络：使用哪条链路、接受的名称和密码、控制台的 `wifi` 命令、重试等待时间和八种语言的文字。另一个 `test_parity` 涵盖屏幕与桌面程序共有的部分：换刀库、当前工作的卡片、作业的各个阶段、手动移动机器的面板及其设置。最后一个 `test_tls_pin` 用真实的证书链检查 HTTPS 的固定密钥；只在安装了 mbedTLS 的环境中构建，CI 中一定会构建。 此外，`test_server_link` 用 HTTP 客户端的替身运行链路的套接字代码（`main/server_link.cpp`）；它在构建 `test_tls_pin` 的环境中构建，MSVC 下不构建。

屏幕接上硬件当天的自检：`python tools/selftest.py` 按固件的规则检查 `hmi.cfg.example`（或 `--cfg 文件`），并在 18200 端口启动一个玩具服务器，核对其应答是否符合屏幕的预期；加上 `--server 主机:端口` 则只用 GET 向真实服务器提出同样的问题。它不会向硬件发送任何东西。其测试在 CI 中运行（`python -I -m unittest discover -s tools -p "test_*.py"`）。屏幕上的手动步骤见 [docs/HARDWARE_CHECKLIST.md](docs/HARDWARE_CHECKLIST.md)。

## 🏗️ 构建与发布

版本保存在 `eh3d.project.json` 中，每个版本在 [CHANGELOG.md](CHANGELOG.md) 中都有条目。`build.sh` / `build.bat` 编译并运行主机测试，`test.sh` / `test.bat` 运行仓库检查。发布版本的固件镜像由 GitHub Actions 中的 `firmware-build` 工作流编译，并附 SHA-256 和签名发布。

## 🩺 故障排除

| 现象 | 处理方法 |
|---|---|
| 什么都不动，屏幕提示硬件急停已按下或未确认 | 松开按钮，然后按屏幕上的确认按钮：已松开的急停不会自行解除。 |
| 屏幕提示机器未就绪 | 此版本还没有与机器的连接；在连接使其就绪之前，闸门拒绝一切移动。 |
| 屏幕提示硬件急停输入未接线 | 把急停按钮接到 menuconfig 中设置的引脚（`HMI_HW_STOP_GPIO`），或仅在试验台上关闭 `hw_stop_required`。 |
| 语音指令没有反应 | 语音指令默认关闭：设置 `voice_orders = on`。除非 `voice_confirm` 打开，移动或转动类指令需要在屏幕上触摸确认。 |

## 📂 仓库结构

<p align="center">
  <img src="images/repository-structure.svg" alt="EH3D-NODE-HMI-GUI 的仓库结构" width="100%">
</p>

<details>
<summary>目录树的文本版</summary>

```text
EH3D-NODE-HMI-GUI/
├── core/
│   ├── hmi_config.hpp lang.hpp                       设置文件及其安全默认值
│   ├── gate.hpp                                      闸门：确认、急停锁存
│   ├── machine.hpp                                   机器类型
│   ├── voice.hpp                                     八种语言的语音指令和提示
│   ├── orientation.hpp sdfiles.hpp                   竖屏和横屏布局、卡上的文件
│   ├── server_link.hpp workflow.hpp job_memory.hpp   服务器客户端和作业流程
│   ├── machine_position.hpp                          CNC 当前位置（只读）
│   ├── settings_contract.hpp settings_page.hpp       依据服务器契约的服务器设置
│   ├── settings_values.hpp                           精简值视图（含 ETag）
│   ├── job_tools.hpp                                 文件中的刀具和被关闭的刀具
│   ├── rack.hpp stage_notice.hpp                     换刀器刀库栏和阶段提示
│   ├── quality.hpp                                   质量检查和 LED 环形灯
│   ├── gsl3680.hpp                                   触摸数据表和数据包
│   ├── ui_text.hpp keyboard.hpp notices.hpp          文本、键盘与提示
│   ├── locales.hpp locales_gen.hpp font_ranges.hpp   8 种语言与字体范围
│   └── wav.hpp                                       提示的录音和提示音
├── main/
│   ├── app_main.cpp                                  启动、设置、闸门循环
│   ├── ui.cpp ui.hpp                                 LVGL 界面和停止按钮
│   ├── fonts/                                        字体：拉丁到日文
│   ├── board_p4.cpp board.hpp                        模块：显示、声音、急停输入
│   ├── module_p4.c module_p4.h                       模块各部分的驱动
│   ├── touch_gsl3680.cpp                             GSL3680 触摸控制器
│   ├── server_link.cpp server_link.hpp               服务器客户端的套接字
│   └── idf_component.yml Kconfig.projbuild           组件列表和 menuconfig 引脚
├── tests/                                            设置、闸门、语音和界面文本的主机测试
├── locales/                                          8 种语言的名称
├── profiles/                                         其他屏幕的设置配置，例如 Bungard 的配置
├── docs/                                             硬件说明和两幅图的源文件
├── tools/                                            CI 检查、README 检查和绘图工具
├── CMakeLists.txt                                    ESP-IDF 工程
├── partitions.csv                                    带两个槽位的闪存布局
├── hmi.cfg.example                                   每个设置及其默认值和范围
├── sdkconfig.defaults                                ESP32-P4 模块的 ESP-IDF 设置
├── sdkconfig.board.p4                                使用模组 Wi-Fi 的板型配置
├── net/                                              无线：无，或 ESP32-C6（p4）
├── dependencies.lock                                 组件的确切版本
├── images/                                           横幅图以及架构和仓库结构图片
├── .github/                                          CI 与发布工作流、Issue 和 PR 模板
├── build.sh build.bat                                在实时面板中编译并运行主机测试
├── eh3d.project.json                                 清单：版本、角色、成熟度和构建命令
├── CHANGELOG.md                                      每个版本的变更
├── SECURITY.md SUPPORT.md                            如何报告漏洞及在哪里提问
├── CONTRIBUTING.md CODE_OF_CONDUCT.md LICENSE        参与贡献、行为准则和许可证
└── bump_manifest_version.py                          清单的版本工具
```

</details>

## 🗺️ 路线图与已知限制

**目前已知的限制**

* 尚无任何内容在模块上运行：固件可以编译，但尚未烧录或试用；面板时序和初始化命令为 JD9365 驱动的默认值，可能需要使用本面板自己的参数。
* 屏幕只能通过 EH3D-SERVER 的作业到达机器；它的手动移动（点动、回原点、已保存的位置）先经过闸门，只有在开关 `jog_send` 打开（默认关闭）时，才会作为机器的点动发往服务器，每次一个轴；按住不放的箭头从不发送，中途失败的移动会让屏幕忘记刀头的位置。主轴指令尚无连接。服务器客户端和存储卡从未在模块上运行。
* 急停、背光和功放的引脚必须对照本机原理图核实。触摸为 GT911，或带有您自行提供的数据表（本项目不分发）的 GSL3680；两者都尚未在模块上试过。
* 语音识别器和扬声器尚未进入固件；指令和提示以文本方式测试。
* 桌面程序的逻辑（格式、控制器、机群）没有复用：界面遵循桌面程序，但规则用 C++ 重写。

**下一步**

* 编译固件并启动模块：显示、触摸和声音。
* 编写与 EH3D-SERVER 和节点的连接，并补全界面的其他标签页。
* 加入语音识别器和扬声器，并配合回声消除试验。
* 接上真实的急停按钮，并在机器上试验锁存。

## 🌍 语言

README 和文本提供英语、西班牙语、法语、意大利语、德语、汉语、日语和欧洲葡萄牙语版本。

## 🔗 相关项目

* [EH3D-DRILLPRO](https://github.com/JuanenRac/EH3D-DRILLPRO): 界面所遵循的桌面程序
* [EH3D-ROUTEPRO](https://github.com/JuanenRac/EH3D-ROUTEPRO): 铣切程序；共享机器文件和协议库
* [EH3D-SERVER](https://github.com/JuanenRac/EH3D-SERVER): 家族的中心：运行所有客户端的作业
* [EH3D-NODE-BUNGARD](https://github.com/JuanenRac/EH3D-NODE-BUNGARD): 机器控制单元串口上的节点
* [EH3D-COMMON](https://github.com/JuanenRac/EH3D-COMMON): 家族的公共部分（格式、控制器、机群、主题）

## 📚 文档

* 设置：`hmi.cfg.example` 列出每个键及其默认值和范围。
* 硬件：模块的引脚以及厂商演示附带的说明，见 `docs/HARDWARE.md`。
* 屏幕上的服务器设置，它可以修改什么、绝不做什么：`docs/SETTINGS_CONTRACT.md`。
* [更新日志](CHANGELOG.md)

## 🤝 参与贡献与社区

* 提交 pull request 之前请运行主机测试（`./build.sh` 或 `build.bat`）和 `python -I tools/ci_validate.py`：必须全部通过。参见 [CONTRIBUTING.md](CONTRIBUTING.md) 和[行为准则](CODE_OF_CONDUCT.md)。
* README 有八种语言：文本改动要在八个文件中同时进行，两幅图由 `tools/make_architecture.py` 和 `tools/make_structure.py` 根据 `docs/architecture.json` 和 `docs/structure.json` 绘制。
* 任何让屏幕能够移动机器的改动，都必须有覆盖它的闸门测试，以及在硬件上观察结果的记录。
* 请私下报告漏洞：[SECURITY.md](SECURITY.md)。问题、想法和报告：electrohobby3d@gmail.com（[SUPPORT.md](SUPPORT.md)）。

## 👤 作者

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## 📜 许可证

软件：GPL-3.0-or-later。见 [LICENSE](LICENSE)。套件的硬件设计使用 CERN OHL-S。
