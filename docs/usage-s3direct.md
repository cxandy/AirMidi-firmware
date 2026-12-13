# AirMidi Direct（s3direct）使用说明书

本说明书只针对 **AirMidi Direct（`s3direct`）** 这块裸板版本。它是一台独立工作的 MIDI 路由器：TRS MIDI、USB MIDI、BLE MIDI、Wi-Fi 上的网络 MIDI、RTP-MIDI 和 ESP-NOW 可以互通；网页和手机 App 用来配置，不参与实时 MIDI 转发。

> 状态：草稿，供发布前审阅。对外发布前请以最终审定版本为准。

## 1. 你拿到的是什么

- 主控：ESP32-S3（WROOM-1-N16R8）
- 接口：1 个 USB-C、2 个 5.5/2.1 mm DC 座（并联）、2 个 3.5 mm TRS MIDI
- 按键：1 个按钮
- 指示灯：1 颗蓝色 LED
- 无电池

出厂/默认状态：蓝牙开、网络关、ESP-NOW 关。名字默认为 `airmidi-` 加 MAC 后两字节（例如 `airmidi-1234`），这个名字同时用于 BLE 广播、网页地址 `<名字>.local`、USB MIDI 设备名和 Setup 热点名。

## 2. 供电与安全

**可以这样供电（任选其一）：**

- **DC 座**：两个 5.5/2.1 mm 金属壳 DC 座并联，输入 **9–12 V**。
- **USB-C**：电脑或 USB 充电器供电。

**DC 使用规则（重要）：**

- **DC 输入**：两个 5.5/2.1 mm 金属壳 DC 母座并联，9–12 V，任意一个都可以接电源，正负极不限（板内桥堆整流）。
- **只能接一路电源**：两个座是同一电气节点。
- **可作电源直通**：把电钢/键盘原装电源插入其中一个座，另一个座用附带的双公头 DC 线接回电钢/键盘即可，输出极性与输入保持一致——不需要额外电源。
- DC 直通标称 1.5 A；整机典型约 60 mA，Wi-Fi 峰值约 300 mA。

**USB 与 DC 同时接：**

- 一般不需要同时接；同时连接时也不会损坏设备。

**其他：**

- 没有电池，所以 status 页不显示电量块。
- Wi-Fi 发射功率可在网页 settings 里调节（低 / 中 / 高），立即生效。

## 3. 接口说明

### 3.1 USB-C（原生 USB）

USB-C 用于供电、烧录、USB MIDI 和 USB 串口控制台。

正常作为 USB 设备模式时，电脑会看到：

- 一个 USB MIDI 设备（名字就是盒子名称）
- 一个串口（控制台）

### 3.2 USB Host（外接 USB MIDI 键盘/电钢）

`s3direct` 可以把这个 USB-C 口当作 USB Host，用来接 class-compliant 的 USB MIDI 键盘/电钢。

**怎么接：**

1. 推荐用 **C 转 A 的 OTG 转接线**。板子会给 USB 口供电但不做 CC/ID 角色协商；C-to-C 直连 USB-C 键盘多数情况下可用。不要用 C-to-C 线接电脑。
2. 把键盘/电钢的 USB 线接到 OTG 的 A 口。
3. 给板子上电。

**识别方式：**

- **自动识别（默认）**：开机后 1 秒内如果枚举到 USB MIDI 设备，就进入 host 模式；没识别到就回到 USB 设备模式（电脑上又会出现 MIDI 设备和串口）。
- **手动指定（本次开机）**：在网页 settings 页的 `usb role` 里选择 `usb host` 或 `usb device`。切换会先确认，确认后重启；**只对这一次开机有效**，断电再上电后回到自动识别。

**使用注意：**

- 选 `usb host` 时不会再做 1 秒探测，盒子会一直等设备出现，适合启动慢的键盘。
- host 模式下这个 USB-C 口不再是给电脑用的设备：**没有串口控制台**，日志和设置请走网页。
- 只支持 **MIDI 1.0 类** USB MIDI 设备。
- 一个设备有多个 MIDI 端口时，只使用第一个。
- 已经在 host 模式下，拔掉再插会自动重新识别。如果开机 1 秒内没检测到设备，盒子已经回到 USB 设备模式；这时再插键盘不会被发现，要选 `usb host`（重启后本次开机一直等），或断电再上电重新自动识别。
- 如果 host 模式下网页也打不开（盒子没连 Wi-Fi），不插键盘断电再上电，就会回到自动识别的 USB 设备模式。
- 只有单向端点的设备（例如只有 MIDI OUT 的硬音源）理论上可用，但未做实机验证。

### 3.3 TRS MIDI（3.5 mm）

- **MIDI OUT 的 A/B**：在网页 settings 页的 `midi out` 里切换，立即生效（仅 `s3direct` 有此选项）。
  - Type A：数据在 TIP，电源在 RING
  - Type B：数据在 RING，电源在 TIP
- **MIDI IN**：兼容 Type A/B 输入（固件分不出收到的是哪种），所以 OUT 只能手动选择。

> 引脚/接线等 DIY 信息见 [docs/design/board-and-settings.md](design/board-and-settings.md)。

## 4. 开机与 LED

上电后，盒子按上次保存的设置启动；LED 先常亮，随后进入下面的图案。

| 现象 | 含义 |
|---|---|
| 每秒短闪一下（亮 0.1 秒） | 没有 BLE 连接；蓝牙开着就是广播待连，蓝牙关着也这样显示 |
| 常亮，MIDI 经过时暗 40 ms | BLE 已连接 |
| 2 Hz 闪（亮 0.25 秒、灭 0.25 秒） | 网络开着，正在连 Wi-Fi |
| 每 1.5 秒双闪 | Setup：热点已开 |

按优先级从高到低：Setup、正在连 Wi-Fi、BLE 已连接、BLE 未连接；同时只显示一个。

## 5. 按钮

`s3direct` 只有一个 BOOT 按钮：

| 操作 | 作用 |
|---|---|
| 短按 | 让 TRS 上的设备重新报一次 MIDI-CI（设备需支持） |
| 双击 | 发 panic：All Sound Off / All Notes Off，并关延音 |
| 长按 2–8 秒后松开 | 在 Play / Network 预设之间切换 |
| 长按 8 秒 | 进入 Setup（盒子开自己的热点） |
| Setup 里长按 2–8 秒后松开 | 离开 Setup，回到原来的开关状态 |

说明：切换预设可能因为蓝牙开关变化而重启；重启时 MIDI 会短暂停止几秒。

## 6. 第一次配网（推荐流程）

1. **进入 Setup**：长按按钮 8 秒。盒子会打开自己的 Wi-Fi 热点（热点名就是盒子名，格式如 `airmidi-xxxxxx`；开放网络，2.4 GHz）。
2. 手机/电脑连接这个热点。
3. 一般会自动弹出设置页面；如果没有自动打开，在浏览器里访问 `http://192.168.4.1`，进入 **wifi** 页。
4. 点 `scan` 扫描附近网络，点结果填入 SSID，再输入密码；也可以手动输入。点 `+` 后盒子会先试连，**成功才保存**。
   - 只支持 2.4 GHz Wi-Fi。
   - 不支持企业认证（802.1X）。
5. 试连成功后页面会提示已保存，但会**留在 Setup**。离开 Setup 请点页面里的 `leave setup and use wi-fi`，确认后热点关闭、当前页面会断开。
6. 手机/电脑切回自己的 Wi-Fi，打开：`http://airmidi-xxxxxx.local`（按你盒子的实际名字）。

补充：

- Setup 热点没有外网，只用于配置。
- 如果网络开关已经开着，wifi 页不能扫描（盒子正占用 Wi-Fi）；可先保存网络，或进入 Setup 再扫描。
- status 页也有 `leave setup`，但它只退出 Setup，不会顺手打开网络开关；如果网络开关本来是关的，退出后热点会断开，盒子也不会连上家里 Wi-Fi。

## 7. 网页能做什么

浏览器打开 `http://airmidi-xxxxxx.local`（按你盒子的实际名字）。Setup 里也可以打开 `http://192.168.4.1`。

| 页面 | 主要用途 |
|---|---|
| status | 看端口流量、信号、三个无线开关、Setup 入口、运行信息 |
| play | 网页演奏面板（MIDI-CI 控件/通用推子/打击垫） |
| settings | 盒子名、SysEx 超时、BLE 设备、ESP-NOW 分组；s3direct 还有 MIDI OUT A/B、USB 角色、Wi-Fi 发射功率 |
| wifi | 保存/删除 Wi-Fi、扫描、试连、离开 Setup |
| update | 查看固件信息、上传固件、在线检查更新、下载/删除崩溃转储 |

设置页里和 s3direct 相关的重点项：

| 项目 | 说明 |
|---|---|
| midi out | `type a` / `type b`，立即生效 |
| usb role | `usb host` / `usb device`；切换会先确认，换角色时重启；只对本次开机有效 |
| wifi tx | 低 / 中 / 高；立即生效 |

网页上的危险/中断性操作会先在页面里问一句；再点一次同一个控件可收起确认条。

## 8. 蓝牙、网络 MIDI、ESP-NOW

三路无线开关相互独立（status 页三个开关）：

- **蓝牙**：BLE MIDI（可连主机，也可让盒子主动连一台 BLE 设备）。开关会重启。
- **网络**：加入已保存的 2.4 GHz Wi-Fi 后提供网页、Network MIDI 2.0、RTP-MIDI、在线升级。开关立即生效。
- **ESP-NOW**：两台 AirMidi 之间低延迟直连。开关会重启。

注意：

- 蓝牙和 Wi-Fi 共用射频，同时开时网络 MIDI 延迟会变差（实测约 +16 ms）。
- 两台盒子 ESP-NOW 要能互通，分组名必须相同（默认相同，要分开请自行修改），且两台都要支持 ESP-NOW。
- BLE 配对（手机 App 配置）需要配对窗口：进入 Setup、上电后 2 分钟内、或已受信任手机在 App 里再开窗口。

## 9. 固件更新

推荐方式（有网页时）：

1. 打开盒子网页的 **update** 页。
2. 上传对应 `s3direct` 的官方签名 `.bin` 文件（`airmidi-s3direct.bin`），或在有外网时使用在线检查。

也可以用浏览器刷机页做首次安装/救砖（USB，会整片写入，已保存设置/Wi-Fi/BLE 配对会被清掉）：

- https://cxandy.github.io/AirMidi-firmware/

注意：

- 更新后盒子会重启并自检，失败会自动回滚到旧固件。

## 10. 常见问题

**Q: DC 电源正负极有要求吗？**  
A: 没有。两个 DC 母座内部有桥堆整流，正负极不限；但只能接一路 9–12 V 电源，不能把两个电源同时接到两个座上。

**Q: 两个 DC 座能同时接两个电源吗？**  
A: 不能。两个座并联、同一电气节点，只能接一路电源。可以一进一出做直通，但不能两路同时供电。

**Q: 插了 USB 键盘没反应？**  
A: 确认键盘是 class-compliant USB MIDI 1.0 设备。推荐用 C 转 A 的 OTG 转接线；C-to-C 直连 USB-C 键盘多数情况下可用。让键盘在开机前接好，断电再上电后会自动识别；键盘启动慢就选 `usb host`，盒子会一直等它。

**Q: 电脑看不到盒子的 USB MIDI / 串口了？**  
A: 盒子可能处于 USB host 模式。切回 `usb device`（会重启），或断电后不接键盘直接上电。

**Q: MIDI OUT 接反了/没声音？**  
A: 在 settings 里切换 `midi out` 的 Type A / Type B（立即生效）。MIDI IN 不需要选 A/B。

**Q: LED 每秒闪一下是不是坏了？**  
A: 不是。蓝牙未连接时每秒短闪是正常待机。

**Q: 带电池吗？**  
A: 没有电池。可用 USB-C 或 DC 供电。

**Q: 打不开网页？**  
A: 确认手机/电脑和盒子在同一网络；Setup 模式下请连盒子热点并打开 `http://192.168.4.1`。网络模式下打开 `http://airmidi-xxxxxx.local`（按你盒子的实际名字），打不开就看路由器里盒子的 IP。

## 11. 规格摘要

| 项目 | 规格 |
|---|---|
| 型号 | AirMidi Direct（s3direct） |
| 主控 | ESP32-S3 WROOM-1-N16R8 |
| 供电 | DC 9–12 V（5.5/2.1 mm ×2，并联，正负不限）或 USB-C 5 V |
| DC 直通 | 标称 1.5 A |
| 功耗（参考） | 典型约 60 mA；Wi-Fi 峰值约 300 mA |
| USB | 原生 USB：USB MIDI 设备 / CDC 串口；也可作 USB Host（MIDI 1.0） |
| TRS MIDI | 3.5 mm TRS，OUT 支持 Type A/B 切换，IN 兼容 A/B 输入 |
| 无线 | BLE MIDI、Wi-Fi（2.4 GHz）、Network MIDI 2.0 / RTP-MIDI、ESP-NOW |
| 指示灯/按键 | 蓝色 LED ×1，按钮 ×1 |
| 电池 | 无 |
| 尺寸/重量 | 约 55 × 33 × 13 mm / 约 20 g |
| IO / GPIO（DIY） | TRS TIP=GPIO14，TRS RING=GPIO15（OUT A/B 软件切换）；TRS IN=GPIO21（6N137 输入）；LED=GPIO48（高电平点亮）；按钮=GPIO0（BOOT） |
