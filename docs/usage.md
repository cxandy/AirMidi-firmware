# AirMidi 使用说明

面向使用者的中文说明：接线、开关机、三路无线开关与 Setup、按键与 LED、网页和手机设置、固件更新、烧录与排障。
英文总览见 [README](../README.md)，设计与实现细节见 [docs/design/](design/)；本文不重复那些内容。

## 1. 盒子能做什么

AirMidi 是一个 MIDI 路由器：把 TRS（DIN）MIDI、BLE MIDI、USB MIDI、Wi-Fi 网络 MIDI（Network MIDI 2.0 与
RTP-MIDI）和 ESP-NOW 连在一起，任何输入都可以送到任何输出。它由网页、手机 App 或面板设置，固件可以在线更新。

## 2. 型号与硬件

固件按板子分成六个构建目标，选错固件会启动失败或外设不对：

| 构建目标 | 适用硬件 | TRS | USB MIDI | 电池 | 按键 / LED |
|---|---|---|---|---|---|
| `c6` | 接收板 rev A + XIAO ESP32-C6 | 有（Type A） | 无，USB 只作串口控制台 | 有 | 单键 + 单灯 |
| `s3` | 接收板 rev A + XIAO ESP32-S3 | 有（Type A） | 有 | 有 | 单键 + 单灯 |
| `s3b` | 接收板 rev B + XIAO ESP32-S3 | 有（Type A） | 有 | 有 | 四键面板（BLE / NET / STP / PWR） |
| `s3c` | 接收板 rev C（S3 模块焊在板上） | 有（Type A） | 有 | 有 | 四键面板 |
| `s3kit` | ESP32-S3-DevKitC-1 开发板 | 无（可自己接到 GPIO17/18） | 有 | 无 | BOOT 键；无状态灯 |
| `s3direct` | 裸 ESP32-S3（WROOM-1-N16R8）自制板 | 有（A/B 可切） | 有 | 无 | BOOT 键 + 蓝色单灯 |

release 目前提供 `c6`、`s3`、`s3b`、`s3kit`、`s3direct` 五个镜像；`s3c` 只有源码里的板级目标，还没有对应镜像。

### 2.1 接收板 rev A / rev B（`c6` / `s3` / `s3b`）

- 3.5 mm TRS 插座：Type A 接法，OUT 在 TIP，IN 经光耦隔离。用 Type B 设备时加一根 A/B 交叉线。
- USB-C：供电、充电、烧录；S3 版同时提供 USB MIDI 和串口控制台，C6 版只有串口控制台。
- 电池：Li-ion 电芯，USB-C 充电，电源开关控制整机。电量低时 LED 三闪；电芯耗尽会自动 All Notes Off 后
  深度睡眠：rev A 要拨一次电源开关，rev B 按住 PWR 1 秒。
- rev A 顶面是一个按键和一颗 LED；rev B 换成四键面板，每个键上面一盏灯，MIDI 输入改用 H11L1。

### 2.2 接收板 rev C（`s3c`）

S3 模块直接焊在板上的 SMT 版本：一个 USB-C，MIDI 输入同样用 H11L1，面板与 rev B 相同（四键四灯）。
目前只有源码构建目标，release 尚未提供镜像。

### 2.3 s3direct 裸板

裸 ESP32-S3（WROOM-1-N16R8）直出 TRS 的小板：一颗蓝色 LED、一个 BOOT 按钮、一个 USB-C、两个 DC 电源座（并联）、一个 3.5 mm TRS。

**供电**
- DC 输入：两个 5.5/2.1 mm 金属壳 DC 母座并联，9–12 V，任意一个都可以接电源，正负极不限（板内桥堆整流）。两个座是同一电气节点，只能接一路电源。
- 可作电源直通：把电钢/键盘原装电源插入其中一个座，另一个座用附带的双公头 DC 线接回电钢/键盘即可，输出极性与输入保持一致，不需要额外电源。
- 也可以只用 USB-C 供电（电脑/充电器）；一般不需要同时接，同时连接时也不会损坏设备。
- 没有电池，status 页不显示电量块。
- DC 直通标称 1.5 A；整机典型约 60 mA，Wi-Fi 峰值约 300 mA。

**USB-C（原生 USB，S3 直连）**
- 用来供电、烧录、USB MIDI 和 USB 串口控制台。
- 电脑上会看到一个 USB MIDI 设备（名字就是盒子名称）和一个串口。

**USB host（外接键盘 / 电钢）**

- 用 C 转 A 的 OTG 转接线，把 class-compliant 的 USB MIDI 键盘或电钢接到这个 USB-C 口，盒子就当 host 用。
- 开机自动识别：1 秒内有设备枚举到就进 host；没有就回到 USB MIDI 设备模式（电脑上又有 MIDI 设备和串口）。
- 网页 settings 页的 `usb role` 可以指定本次开机的角色：选 `usb host` 时不再探测、插着等设备自己出来（启动慢的
  键盘也行），选 `usb device` 直接跳过探测。**只对这一次开机有效**，断电再上电后回到自动识别。
- host 模式下这个口不再是 USB 设备：没有串口控制台，日志和设置都走网页；只认 MIDI 1.0 类设备，一个设备有多个
  MIDI 口时只用第一个；换角色要重启盒子（网页上会先确认）。
- 运行中拔掉再插会自动重新识别。推荐用 C 转 A 的 OTG 转接线；板子会给 USB 口供电但不做 CC/ID 角色协商，C-to-C 直连 USB-C 键盘多数情况下可用。不要用 C-to-C 线接电脑。
- 只有单向端点的设备（例如只有 MIDI OUT 的硬音源）也能用，但手头没有这类设备，没测过。

**TRS / 按钮 / LED**

- TRS MIDI：3.5 mm 一进一出。MIDI OUT 的 A/B 在网页 settings 页的 `midi out` 里切换，立即生效（只有 `s3direct` 有这个选项）；MIDI IN 兼容 Type A/B 输入，所以 OUT 只能手动选。
- LED：一颗蓝色状态灯；按钮：BOOT 按钮（行为与单键板一致，见 §5.1）。
- 没有电池、没有面板四键。
- 引脚/接线等 DIY 信息见 [docs/design/board-and-settings.md](design/board-and-settings.md)。
- Wi-Fi 发射功率可在网页 settings 页调节（低 / 中 / 高），立即生效。
### 2.4 s3kit 开发板

ESP32-S3-DevKitC-1 自己当第二台盒子：板载 RGB 灯未使用，没有 TRS 插座，也没有电池。TRS 可以自己接到
GPIO17（TX）和 GPIO18（RX）；USB MIDI 与控制台走开发板上标着 USB 的原生口。Wi-Fi 同样限制在 15 dBm。

## 3. 开机与默认状态

上电或拨开电源开关后，盒子按上次保存的三路开关状态启动（出厂：蓝牙开、网络关、ESP-NOW 关，和以前的 Play
一样）。名字默认是 `airmidi-` 加 MAC 地址后两个字节（例如 `airmidi-1234`），这个名字同时用于 BLE 广播、mDNS
主机名 `<名字>.local`、USB MIDI 设备名和 Setup 热点。

空闲时单灯每秒短闪一下，表示 BLE 还没有连接——这是正常待机状态。四键面板则是 BLE 灯每秒短闪。

要用 BLE MIDI，在电脑或手机的蓝牙 MIDI 设置里选择盒子名即可，不需要配对码；最多两台主机可以同时连入，
盒子自己还可以主动去连一台 BLE 设备（见第 8 节）。

S3 板子插上电脑会看到两个东西：一个 USB MIDI 设备（名字就是盒子名）和一个串口（控制台，115200，8N1；
USB CDC 实际上不看波特率）。C6 只有串口。

上电或按一次复位键后的 2 分钟内，BLE 配置服务对手机开放配对窗口（见 §5.3）。

## 4. 三路无线开关与 Setup

盒子有三路互相独立的无线开关，网页 status 页上就是三个方块；设置页不再有模式选择器。出厂状态：蓝牙开、网络关、
ESP-NOW 关，和以前的 Play 一样。

| 开关 | 默认 | 打开时 | 关闭时 | 改变后 |
|---|---|---|---|---|
| 蓝牙 | 开 | BLE MIDI（可同时连两台主机，盒子也能主动去连一台外设）、手机 App 的配置服务、配对 | 没有 BLE，最省电 | 重启约 3 秒 |
| 网络 | 关 | 加入已保存的 2.4 GHz Wi-Fi：网页、Network MIDI 2.0、RTP-MIDI、在线升级；ESP-NOW 也共用这张网卡 | 断开 Wi-Fi（ESP-NOW 开着时射频仍会为它打开） | 立即，不重启 |
| ESP-NOW | 关 | 和同组的盒子直连，见第 10 节 | 关掉 | 重启约 3 秒 |

蓝牙和网络可以同时开，但 BLE 与 Wi-Fi 共用射频，网络 MIDI 的延迟会变差（实测约 +16 ms）。要最低延迟，就把
用不上的那一路关掉。

**Setup 不是第四个开关**，而是一个临时动作：打开盒子自己的开放热点（SSID 就是盒子名，2.4 GHz 信道 1，最多
2 台设备），强制蓝牙开着以便手机配对，并且暂不加入家里的 Wi-Fi、不跑 Network MIDI/RTP-MIDI；ESP-NOW 照常
工作，只是会跟着热点停在信道 1。网页在 `http://192.168.4.1`。Setup 期间在 status 页改的蓝牙/网络开关会保存，
离开 Setup 后生效；ESP-NOW 开关一改就重启，在 Setup 里也一样。

**怎么改开关**（效果相同）：

- 网页 status 页的三个开关；Setup 用下面的 `setup access point` / `leave setup`；
- 单键板（rev A / `s3kit` / `s3direct`）：长按 2–8 秒后松开，在 Play 与 Network 两个预设之间切换；在 Setup 下
  长按只离开 Setup，回到原来的开关状态；按住满 8 秒进入 Setup；
- 四键面板：BLE 键点按 = Play 预设，NET 键点按 = Network 预设，STP 键 = Setup（再点一次回到原状态）；
- 串口控制台 `P` / `N` / `S`（`S` 进 Setup，`P` 或 `N` 离开）；
- 手机 App 的盒子页面。

预设只是同时拨动几个开关：

| 预设 | 蓝牙 | 网络 | ESP-NOW | Setup |
|---|---|---|---|---|
| Play | 开 | 关 | 不动 | 关 |
| Network | 关 | 开 | 不动 | 关 |
| Setup | 不动（强制开） | 不动（暂不加入） | 不动（照常） | 开 |

所以按键和预设仍可能因为蓝牙变化而重启，网页上的单个开关只动自己那一项。进出 Setup 不会动 ESP-NOW，也不会
因此额外重启。

改动会立即保存。重启时 BLE、Wi-Fi、ESP-NOW 都停约 3 秒，正在响的音可能中断；网络开关不重启，但会断开当前的
网络 MIDI 会话，从网页切时页面通常也会断开。怕现场出问题，切换前先双击按键发送 All Notes Off。

## 5. 按键

### 5.1 单键（rev A / `s3kit` / `s3direct`）

| 操作 | 动作 |
|---|---|
| 短按（不到 2 秒，且 300 ms 内没有第二下） | 重新扫描 TRS 上的 MIDI-CI 设备（刷新网页 play 页的控件） |
| 双击（两次短按，第二下在 300 ms 内） | All Notes Off：对所有输出发送 panic，止住卡住的音 |
| 长按 2–8 秒后松开 | Play 预设 ↔ Network 预设；在 Setup 下只离开 Setup，回到原来的开关状态 |
| 按住满 8 秒（不松手，到点即触发） | 进入 Setup |

单键的短按**不负责**给手机开配对窗口；配对窗口的规则见 §5.3。`s3kit` 没有灯，`s3direct` 只有一颗单色灯，
扫描结果去网页 play 页或控制台看。

长按到 8 秒时 Setup 会立刻触发，不等到松手；已经进入 Setup 后再松手不会再切一次。

### 5.2 四键面板（rev B / rev C）

| 键 | 点按 | 按住 2 秒（松开才生效；到 2 秒时该键的灯常亮，表示可以松手） |
|---|---|---|
| BLE（蓝） | 进入 Play 预设（蓝牙开、网络关） | 打开手机配对窗口（2 分钟） |
| NET（绿） | 进入 Network 预设（网络开、蓝牙关） | 检查 GitHub 上的新版本，有就安装 |
| STP（黄） | 进入 Setup；再点一次回到进入前的开关状态 | 重新扫描 TRS 上的 MIDI-CI 设备 |
| PWR（橙红） | 四盏灯变成电池条，显示 3 秒 | 关机（深度睡眠）；再按住 PWR 1 秒开机 |

任何键快速点两下：All Notes Off（在第二下按下时发送，比单键板更早）。面板没有“按住 8 秒”的手势。

按住一个需要另一路无线的键时，盒子会先拨到对应的预设（蓝牙变化时先重启），再执行这个动作。只想开网络而不动
蓝牙时，用网页或 App 上的单个开关，不要用 NET 键的预设。PWR 从睡眠里唤醒盒子时，那次按住只用于开机，不会
顺带触发别的功能；松开后再按才有效。

### 5.3 手机配对窗口

BLE 配置服务只认受信任的手机（最多 4 台）。手机在窗口打开时使用服务，就会加入受信任列表；不在列表里会收到
ATT 错误 0x08，App 会解释该怎么做。窗口在这些时候打开：

- Setup 期间：一直开着（Setup 强制蓝牙）；
- 上电或按一次复位键后的 2 分钟（盒子自己重启不算，例如切开关、进出 Setup 或改设置引起的重启）；
- 已受信任的手机在 App 里点“再加一台手机”（`POST /api/phones/window`），开 2 分钟；
- 四键面板按住 BLE 键 2 秒，开 2 分钟。

限时窗口一次只给一台新手机：新手机加入受信任列表后窗口就关闭；上电窗口在已受信任的手机连上后也会提前关闭
（所以 BLE 灯不会一直闪）。在 App 里可以“忘掉全部手机”。网页上目前没有受信任手机列表，Setup 热点和局域网
网页本身仍然是开放的。
蓝牙开关关着时配置服务没起来（Network 预设默认关蓝牙）；要配对先打开蓝牙，或进 Setup。

## 6. LED 灯语

### 6.1 单灯（rev A / `s3direct`）

单灯只看图案，不看颜色；`s3kit` 没有灯。

| 图案 | 含义 |
|---|---|
| 每秒短闪一下（亮 0.1 秒） | 没有 BLE 连接（蓝牙开着就是广播待连；蓝牙关着时没有别的图案，也这样显示） |
| 常亮，MIDI 经过时暗 40 ms | BLE 已连接，像心跳 |
| 2 Hz 闪 | 网络开着：正在连 Wi-Fi |
| 每 1.5 秒双闪 | Setup：热点已开 |
| 每 2 秒三闪 | 电量低（只有带电池的板） |

优先级从高到低：电量低、Setup、正在连 Wi-Fi、BLE 已连接、BLE 未连接。同时只显示一个。

### 6.2 四键面板（rev B / rev C）

开机时四盏灯从左到右扫两遍（约 1 秒），先证明灯本身在工作。之后每个键的灯只说自己那一路：

| 灯 | 图案 | 含义 |
|---|---|---|
| BLE（蓝） | 每秒短闪 | BLE 广播中，没有连接 |
| BLE（蓝） | 常亮，MIDI 经过时暗 40 ms | BLE 已连接 |
| BLE（蓝） | 200 ms 周期快闪 | 配对窗口开着（Setup 的长期窗口不算，Setup 由 STP 表示；上电窗口在已受信任手机连上后关闭） |
| BLE（蓝） | 灭 | 蓝牙开关关着 |
| NET（绿） | 500 ms 周期闪 | 正在连 Wi-Fi |
| NET（绿） | 暗亮（约 27%） | 已连上 Wi-Fi，还没有 Network MIDI / RTP-MIDI 会话 |
| NET（绿） | 常亮，MIDI 经过时暗 40 ms | 会话已建立 |
| NET（绿） | 200 ms / 100 ms 周期快闪 | 正在检查更新 / 正在下载安装 |
| NET（绿） | 检查后常亮或三闪 0.8 秒 | 检查完成（有没有新版本都算成功）/ 失败 |
| STP（黄） | 每 1.5 秒双闪 | Setup 热点已开 |
| STP（黄） | 250 ms 周期暗闪 | 正在扫描 MIDI-CI |
| STP（黄） | 扫描后常亮或三闪 0.8 秒 | 找到设备 / 没找到 |
| PWR（橙红） | 常亮 | 已开机 |
| PWR（橙红） | 每 2 秒三闪 | 电量低 |
| PWR（橙红） | 四盏灯组成电池条 | 点按 PWR 后的 3 秒：每盏约 25%，至少亮一盏；没有电池读数时四盏一起闪 |

按住任意键到 2 秒，该键的灯常亮，表示松手就会执行。Setup 时 NET 灯灭，因为热点由 STP 表示；更新时 NET 灯
优先显示进度和结果。蓝牙关着时 BLE 灯灭，不看它。

### 6.3 电池与低电

电量低于 3.5 V 时 PWR 灯（单灯板是主灯）每 2 秒三闪。低于 3.3 V 连续 5 次采样后，盒子先发 All Notes Off，
熄灭灯，进入深度睡眠：单键板要拨一次电源开关才能再开；四键面板按住 PWR 1 秒开机。

网页上显示的是按锂电静置电压估算的百分比，带负载时会偏低。没有电池的板（`s3kit` / `s3direct`）不显示电量块；
带电池的板在电源开关关着、只靠 USB 供电时，电量块显示 `usb`。

## 7. 网页

### 7.1 怎么打开

- **Setup 期间**：手机或电脑连接名为盒子名的**开放热点**（2.4 GHz）。盒子在里面跑了 captive portal：
  所有域名都解析到 192.168.4.1，未知路径返回 302，手机通常会自动弹出配置页。没有自动弹出就手动打开
  `http://192.168.4.1`。
- Windows 不一定会弹：如果这台电脑同时还插着网线、或还连着一个能上网的 Wi-Fi，Windows 的联网探测可能走
  那条路。浏览器打开 `http://www.msftconnecttest.com/redirect` 是空白也不代表盒子坏了——那是 Windows
  的探测地址，没走到盒子就会去微软的页面。直接开 `http://192.168.4.1`。浏览器自己的“安全 DNS”也可能
  绕过盒子的域名解析，IP 地址不受影响。
- **网络开关打开时**：打开 `http://<名字>.local`；IP 地址见 status 页的 `wifi` 一行。Windows 的 mDNS 有时
  不灵，打不开就去路由器里查盒子的 IP。

网络开关关着时 Wi-Fi 是关闭的，所以打不开网页；要配置就先打开网络（用面板、App 或串口），或进 Setup。
Setup 热点最多接 2 台设备，而且没有外网，只用于配置。

### 7.2 页面

| 页面 | 内容 |
|---|---|
| status | 各端口流量表、信号、三个无线开关、Setup 入口、运行信息（带电池的板还有电量块）；Setup 期间顶部还有一块门户卡片（盒子自己的 Wi-Fi 名、`192.168.4.1`、`<名字>.local` 和复制按钮，方便第二台手机加入后直接打开） |
| play | 网页控制面板：按 MIDI-CI 读到的合成器控件、通用推子与打击垫、通道/八度、最后 8 条消息；手机也可以当演奏界面用（WebSocket 传输，实测约 4 ms 到 TRS） |
| settings | 盒子名、SysEx 超时、要连接的 BLE 设备（可扫描选择）、ESP-NOW 分组；`s3direct` 还有 MIDI OUT 接法、USB 角色、Wi-Fi 发射功率 |
| wifi | 已保存的网络（最多 5 个，可删除）、扫描附近网络、手动添加 SSID 和密码；点扫描结果会填入名字并直接到密码框。点 `+` 后：Setup 里先试连，成功才保存，页面留在 Setup；要离开就点下面的 `leave setup and use wi-fi`（会先确认再切）。网络已开着时直接保存，下次找网再试 |
| update | 当前固件信息、上传固件、检查 GitHub 上的新版本并安装、核心转储的下载与删除 |

play 页顶部的设备栏还有几个不显眼的按钮：↻ 重新问一次 TRS 上的设备，↑ 上传一份 JSON 控件表，× 删除已上传的
控件表。设备自己的控件只画它能识别的类型；每音控制器、隐藏项和未识别的项不会画出来，页面会提示跳过了多少项。
上传的 JSON 可以是控件数组，也可以是 `{"controls": [...]}`，存在盒子里，重启不丢。

### 7.3 设置项

status 页的三个开关和 Setup 入口、settings 页的几项（`s3direct` 还有 `midi out` 和 `usb role`）、wifi 页和 update 页，
就是全部可以在网页上改的东西。数值可以直接点开输入，回车保存，Esc 放弃：

| 位置 | 项目 | 取值 / 默认 | 作用 | 生效方式 |
|---|---|---|---|---|
| status | 蓝牙 | 开 / 关，默认开 | BLE MIDI、手机 App 的配置服务、配对 | 重启 |
| status | 网络 | 开 / 关，默认关 | 加入已保存的 Wi-Fi，网页、Network MIDI 2.0、RTP-MIDI、在线升级 | 立即，不重启；断开当前的网络会话 |
| status | ESP-NOW | 开 / 关，默认关 | 两台盒子无线直连，见第 10 节 | 重启 |
| status | setup access point | 动作 | 开自己的热点；Setup 期间强制蓝牙、暂不加入 Wi-Fi；ESP-NOW 照常，随热点停在信道 1 | 蓝牙因此变化时重启 |
| settings | 名称 name | 1–31 个字母、数字或 `-`（不能以 `-` 开头结尾），默认 `airmidi-` + MAC 末两字节 | BLE 广播名、`<名字>.local`、USB MIDI 名称、Setup 热点名 | 重启（网页地址随之改变） |
| settings | SysEx 超时 | 50–5000 ms，默认 500 | 一个 SysEx 消息最多占用合并输出的时间；多来源汇聚到同一输出时才需要调 | 重启 |
| settings | ble device | `*`（任意）、广播名或 MAC 地址，默认空（不主动连） | 盒子主动去连的 BLE MIDI 键盘/控制器；右边 ↻ 扫描 5 秒，点列表里的设备即可选定。蓝牙关着时这一项不起作用 | 立即 |
| settings | group | 1–15 个字母、数字或 `-`，默认 `airmidi` | ESP-NOW 分组；两台必须相同 | 重启 |
| settings | midi out（仅 `s3direct`） | `type a` / `type b`，默认 `type a` | TRS OUT 接法：A 数据在 TIP，B 数据在 RING | 立即 |
| settings | usb role（仅 `s3direct`） | `usb host` / `usb device`，默认自动识别 | 本次开机的 USB 角色：host 接 MIDI 键盘/电钢，device 让电脑识别为 MIDI 设备 | 切换会先确认，确认后重启；只对这一次开机有效，断电后回到自动识别 |
| settings | wifi tx | 低 / 中 / 高，默认中 | Wi-Fi 发射功率 | 立即 |
| wifi | 已保存网络 | 最多 5 个，最近添加的排在最前，可点 × 删除 | 网络开关打开时依次尝试的网络 | 立即 |
| wifi | SSID / 密码 | SSID 1–32 字节；密码 0–64 字节，开放网络留空 | 添加要加入的 2.4 GHz 网络 | 先试连，成功才保存；Setup 里成功后留在 Setup，要离开点 `leave setup and use wi-fi`（会先确认）。网络已开着时直接保存，下次找网时再试 |
| update | 固件 | 官方签名的 `.bin` | 上传、在线检查新版本、安装 | 安装后重启 |

设置页的 BLE 扫描只扫 5 秒；找不到设备就再点一次。受信任手机列表只存在于手机 App（和 `api/phones` 接口）里，
网页上没有。wifi 页的扫描只在 Setup 可用：网络开着时盒子正用这张网卡，扫描请求会被拒绝（页面会说明），这时
只能先保存，等进 Setup 再试；网络关着时又打不开网页（除非在 Setup）。

### 7.4 第一次连接家里的 Wi-Fi

1. 进入 Setup：单键板长按 8 秒；四键面板点 STP；如果网页还能打开，也可以点 status 页的 `setup access point`。
   手机或电脑连上盒子的开放热点；
2. 打开 `http://192.168.4.1`，进入 wifi 页：点 `scan` 扫描附近网络，点一个结果会填入名字并直接到密码框；
   也可以手动输入 SSID 和密码，点 `+`。盒子**先试连，成功才保存**，密码错不会覆盖已存列表。只支持 2.4 GHz
   和开放/WPA2 类网络，企业认证（802.1X）不支持。手机 App 也能扫描并试连；
3. Setup 里试连成功后，页面提示网络已保存，但**盒子留在 Setup**，不会自己切走。要离开 Setup 就点 wifi 页的
   `leave setup and use wi-fi`（会把网络开关一起打开；蓝牙开关跟着变的话，盒子会顺带重启一次）。确认后热点关闭、
   当前网页断开，页面会先告诉你之后打开 `http://<名字>.local`。也可以点面板上的 NET（Network 预设，会同时关掉
   蓝牙）；status 页的 `leave setup` 只关 Setup，网络开关还关着的话网页会直接断开；
4. 盒子加入网络后，网页地址变成 `http://<名字>.local`；status 页的 `wifi` 一行会显示状态和拿到的 IP。
   打不开就先去路由器里找盒子的 IP。蓝牙和网络同时开着时网络 MIDI 会慢约 16 ms，不需要 BLE 就在 status 页
   把蓝牙关掉（会重启一次）。

Setup 里盒子试连家里的网络时，热点会跟着切换信道，正在用热点的浏览器可能短暂断开——属正常现象，
重新连上即可。网络已开着时添加网络只保存、不试连，下一次盒子找网（重启或网络开关重新打开）时才会用。

### 7.5 手机与网络 MIDI

手机用**网页**（status/play 页）即可，不需要装 App；手机 App 另外提供 BLE 配置和 MPE 演奏界面。手机上没有
系统级的“网络 MIDI”面板，iOS 尤其如此；macOS 26 在 Audio MIDI Setup 里原生支持 Network MIDI 2.0，Windows
可以先用 RTP-MIDI（rtpMIDI），Network MIDI 2.0 要看系统和软件是否支持。盒子只应答别人发来的邀请，不会主动
去连手机；盒子重启后，主机下一次发包时会把上一次的会话接回去（RTP-MIDI 还要等盒子通过 SNTP 拿到时间）。

### 7.6 固件更新

常用方式：

1. **浏览器刷机页（首次安装/救砖，USB）**：打开 https://cxandy.github.io/AirMidi-firmware/ ，用 Chrome / Edge / Firefox（桌面版），USB 连接盒子，按页面提示选择串口并安装。这个页面会写入发布版 factory 镜像（整片写入，已保存的设置/Wi-Fi/BLE 配对会被清掉）。浏览器找不到板子时，按住 BOOT 再插 USB 线，松开后再试。
2. **盒子自己的网页 update 页上传（推荐日常升级，本地文件）**：先下载本机目标对应的 `airmidi-<板>.bin`（s3direct 就是 `airmidi-s3direct.bin`），再在盒子网页的 **update** 页选择该文件并上传。离线也能写，不依赖 OTA 分区空闲状态。
3. **在线检查**：要连互联网，在盒子网页 update 页检查本机目标在 GitHub release 里有没有新版本，有就安装。
4. **按住 NET 超过 2 秒**：箱子必须在 Network 预设，且 Wi-Fi 连上后检查，有新版就直接安装。
5. **BLE 传输**：箱子没接 Wi-Fi 时，电脑用 `tools/hil/ble_ota.py` 推送固件；手机 App 目前没有更新入口。

新固件会先试跑：能开机、BLE、网页、路由都正常才确认，失败或回滚会自动回到旧固件。update 页会显示当前运行的分区、OTA 状态、是否回滚过，以及崩溃后的
内核转储（可下载或删除）。

## 8. 让盒子连接 BLE 设备（central）

在设置页的 BLE 设备里填 `*`（任意 BLE MIDI 设备）或具体名字/地址，盒子会自己扫描并连上。适合没有 USB 口、
但支持 BLE MIDI 的键盘或控制器。连上后数据进入同一个路由器，可以转发到 TRS、USB、Wi-Fi 或 ESP-NOW。

设置立即生效；盒子只主动连一台设备，同时仍然可以让两台主机连进来。蓝牙开关关着时这个功能不工作。要取消，
把 `ble device` 清空即可。

## 9. 手机 App 与桌面 App

仓库里的 Flutter 工程（[app/](../app)）生成 Android 和 macOS 两个 App：

- **Android**：通过 BLE 配置盒子（三路开关、Setup、Wi-Fi 扫描与试连、受信任手机），也可以把手机当 MPE
  演奏界面使用。
  首次配对需要配对窗口（Setup、上电后的 2 分钟、面板 BLE 键，或已受信任手机再开一次）；盒子最多记住 4 台
  受信任手机，App 里可以忘掉全部。
- **macOS**：电脑端口路由，以及一个面向硬件合成器的 MIDI 工作站（DAW），音轨能按 MIDI-CI 读到的控件名和
  当前值工作。

详见 [docs/app.md](app.md)、[docs/desktop.md](desktop.md) 和 [docs/daw.md](daw.md)。

## 10. ESP-NOW：两台盒子当无线 MIDI 线

两台（最多 4 台）盒子打开 status 页的 ESP-NOW 开关、使用同一个分组，即可不经路由器互发 MIDI。盒子会自己
找到对方的 Wi-Fi 信道；距离和穿墙能力按 Wi-Fi 计。分组名在设置页改，只能用字母、数字和 `-`。

网页开关和控制台 `E` 都能开关（会重启）。没有按键手势；四键面板的灯也不显示 ESP-NOW 状态，去 status 页看
`esp-now` 那一行的信道、Peer 和丢包计数。

网络关着时 Wi-Fi 本来关闭，开着 ESP-NOW 时射频会为它打开，耗电会增加。Setup 的热点在信道 1，ESP-NOW 会跟着
停在这个信道上继续收发，不再四处找信道；离开 Setup 后恢复到原来的找信道方式。进出 Setup 不会因此重启。一台盒子
5 秒收不到某个 peer 的 hello，就认为那条链路断了。

## 11. USB 烧录（首次安装或救砖）

OTA 更新不需要这些步骤；只有第一次烧录、换板子或盒子起不来时才用。每个 release 提供：

- `airmidi-<板>.bin`：OTA 上传用的镜像；
- `airmidi-<板>-usb-flash.zip`：USB 首次烧录用的整包，含 bootloader、分区表、`ota_data_initial.bin`、
  `airmidi.bin` 和 `flash_args`；
- `airmidi-<板>-factory.bin`：合并好的整片镜像，写到 `0x0` 即可，浏览器安装页用的就是它。

### 11.1 浏览器安装

打开 <https://cxandy.github.io/AirMidi-firmware/>，用桌面版 Chrome、Edge 或 Firefox（需要 HTTPS，手机浏览器
不行），选择板子，按提示连接 USB。找不到板子时按住 BOOT 再插 USB，然后松开。这个页面会擦除整片 flash，
包括设置、Wi-Fi 和 BLE 配对；装完是出厂状态。

### 11.2 esptool

用板子的 USB 口连电脑，进入下载模式（按住 BOOT 再复位，或使用 esptool 的自动复位），解压 zip 后在该目录执行：

```sh
esptool.py --chip esp32c6 -p <端口> write_flash @flash_args   # 接收板 C6
esptool.py --chip esp32s3 -p <端口> write_flash @flash_args   # 接收板 S3 / S3B / S3C / s3kit / s3direct
```

`c6` 请用 `esp32c6`，其余 S3 板子用 `esp32s3`；不要给 C6 烧 S3 的镜像（反之亦然）。`s3kit` 请用开发板上
标着 USB 的原生口：只有它提供 USB MIDI 和控制台。

### 11.3 s3direct

1. 用控制台命令 `B` 让盒子重启进 ROM 下载模式：应用串口会消失，出现一个新的串口。也可以用 esptool 的默认
   复位（`--before default-reset`）进入；
2. 在解压后的目录里执行上面对应的 `write_flash @flash_args`；
3. 烧完复位，应用串口重新出现，COM 号可能又变了一个。

几个已知的坑：

- **在这块 Windows 机器上用 pyserial 手工拉 DTR/RTS 没有成功触发下载模式**，建议用 `B` 或 esptool 自带复位；
- `B` 依赖应用正在运行而且控制台可用；如果应用没起来，按住 BOOT 键再上电/复位；
- **CI 构建的 artifact 里没有 `ota_data_initial.bin`**（release 的 zip 里有）。用 CI artifact 烧录时，先擦掉
  otadata 再烧其余三个文件，引导器就会回到 `ota_0`：

  ```sh
  esptool.py --chip esp32s3 -p <端口> erase-region 0xf000 0x2000
  esptool.py --chip esp32s3 -p <端口> write-flash 0x0 bootloader/bootloader.bin \
      0x8000 partition_table/partition-table.bin 0x20000 airmidi.bin
  ```

## 12. 串口控制台（维护用）

S3 板子的控制台与 USB MIDI 共用同一根 USB 线；C6 板子的控制台是 USB Serial/JTAG。打开串口后直接按键，
不用回车：

| 键 | 作用 |
|---|---|
| `s` | 打印各端口计数、BLE 状态、ESP-NOW、电量、模式（由开关推导）、Wi-Fi 状态、堆内存 |
| `i` | 当前运行的分区、OTA 状态、是否回滚过、最近一次崩溃的核心转储 |
| `P` / `N` / `S` | 切到 Play / Network 预设（也会离开 Setup），或进入 Setup |
| `d` / `D` | 重新扫描 TRS 设备（`D` 强制重新读全部 MIDI-CI 信息） |
| `E` | 打开/关闭 ESP-NOW（会重启） |
| `B` | 重启进 ROM 下载模式（仅 S3，用于烧录） |
| `0`–`2` | 电源/频率档位，用于测量功耗（`2` 之后需要手动复位） |
| `m` | 测试钩子：向总线注入一串音符，供硬件在环测试用 |

## 13. 常见问题

**LED 每秒闪一下，是不是没连上？**
不是故障：蓝牙开着、“闪一下”就是待机（BLE 未连接）。BLE 连上后会变成常亮、MIDI 经过时暗一下。四键面板看
BLE 灯；蓝牙关着时单灯也会慢闪，那只是“没有 BLE 连接”。

**手机 App 说没有权限（ATT 0x08）？**
手机还不在受信任列表里。进 Setup、给盒子上电/复位，或在四键面板上按住 BLE 键 2 秒，再让 App 连；已受信任的
手机可以在 App 里再开 2 分钟窗口。

**短按为什么没有打开配对窗口？**
单键板的短按是 MIDI-CI 扫描，不负责配对。配对窗口见 §5.3。

**打不开网页？**
网络开关关着时 Wi-Fi 关闭。打开网络（面板 NET 键、单键长按、App 或串口），或者进 Setup。

**三个开关都关掉会怎样？**
盒子仍然是有线 MIDI 接口（TRS，S3 还有 USB），但不广播 BLE、不开网页、App 也连不上。要改回来：四键面板按
BLE/NET，单键板长按 2–8 秒切到 Play 预设、按住 8 秒进 Setup，或用串口 `P` / `N` / `S`。Setup 不依赖这三个
开关，总能打开热点。

**Setup 里改了开关，为什么没反应？**
Setup 强制蓝牙、暂不加入家里的 Wi-Fi；蓝牙和网络开关只保存，离开 Setup 后才生效，蓝牙因此变化时会重启一次。
ESP-NOW 不受 Setup 影响，开关它总是立即重启生效。

**为什么改蓝牙、ESP-NOW 要重启，改网络不用？**
BLE 协议栈和 ESP-NOW 的任务在启动时建立，名字、分组和 SysEx 超时也一样；加入或离开 Wi-Fi 可以随时做。网络
开关不会重启盒子，但会断开当前的网络 MIDI 会话。

**连上 Setup 热点没有自动弹出配置页？**
手动打开 `http://192.168.4.1`。iOS 对无法验证的门户有时不自动弹；Windows 如果同时还插着网线或连着另一个
能上网的 Wi-Fi，探测可能走那条路。浏览器打开 `http://www.msftconnecttest.com/redirect` 一直是空白也不用
管，那是 Windows 自己的探测地址，不代表盒子没起来；IP 地址不经过域名解析，直接开 `192.168.4.1` 最可靠。

**家里 Wi-Fi 连不上？**
确认是 2.4 GHz、密码正确、不是企业认证网络；5 GHz 的 SSID 盒子收不到。网页在 Setup 里可以扫描并试连；
网络开着时扫描会被拒绝，只能先保存，进 Setup 再试。盒子最多保存 5 个网络，最近添加的先试。

**改了名字以后网页打不开了？**
地址跟着名字变：`http://<新名字>.local`；Setup 热点名也变了。

**面板 NET 灯按住检查后三闪？**
没连上 Wi-Fi（30 秒内），或者检查/下载失败。先确认网络开关开着、status 页的 `wifi` 已连上并能上网。

**USB 键盘插上没反应？**（`s3direct`）
确认键盘是 class-compliant 的 USB MIDI 1.0 设备。推荐用 C 转 A 的 OTG 转接线；C-to-C 直连 USB-C 键盘多数情况下可用，但不要用 C-to-C 线接电脑。盒子上电时会自动识别；开机后再插也会重认。如果想让盒子一直等键盘（键盘启动慢），到 settings 页把 `usb role` 选成 `usb host`，确认后盒子会重启并在这个模式下等着。host 模式下这个 USB-C 口不再是给电脑用的 MIDI 设备/串口；一个设备有多个 MIDI 口时只用第一个。

**电脑上看不到盒子的 USB MIDI / 串口了？**（`s3direct`）
盒子可能在 USB host 模式（接键盘那一侧）。到网页 settings 页把 `usb role` 切回 `usb device`，或直接断电再上电（自动识别模式下没插键盘就会回到 device）。

**s3direct 状态页没有电量块？**
这块没有电池，属正常；`s3kit` 也一样。电量块只在带电池的板子上显示。

**烧录后找不到串口？**
烧录会让 USB 重新枚举，COM 号会变；重新插拔或看设备管理器。

**升级失败或盒子反复重启？**
新固件自检不通过会自动回滚到旧版本。若两个分区都坏了，用第 11 节的 USB 烧录恢复。

## 14. 相关文档

- [README](../README.md)：项目总览、构建、测试
- [docs/design/board-and-settings.md](design/board-and-settings.md)：板级引脚表与设置存储
- [docs/design/webui.md](design/webui.md)：网页与 Setup 门户
- [docs/design/config-over-ble.md](design/config-over-ble.md)：BLE 配置服务与受信任手机
- [docs/design/ota.md](design/ota.md)：分区、签名、自检与回滚
- [docs/design/transports.md](design/transports.md)：TRS/BLE/按键与 LED 的实现
- [docs/design/testing.md](design/testing.md)：硬件在环测试与工具
- [docs/app.md](app.md) / [docs/desktop.md](desktop.md)：手机与桌面 App
- [hardware/](../hardware)：PCB、外壳与 rev A/B 的修订记录
