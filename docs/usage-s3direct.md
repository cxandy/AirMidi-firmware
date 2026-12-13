# AirMidi Direct 用户说明书

## 1. 产品简介

AirMidi Direct 是一款小型 MIDI 路由设备，可以连接传统 MIDI 乐器、USB MIDI 键盘、电脑及无线 MIDI 设备，实现不同 MIDI 接口之间的数据传输。

设备支持：

- **TRS MIDI**：3.5 mm MIDI IN 和 MIDI OUT。
- **USB MIDI**：连接电脑作为 USB MIDI 设备，或连接 USB MIDI 键盘作为 USB 主机。
- **BLE MIDI**：通过蓝牙连接手机、平板和电脑。
- **Network MIDI**：通过 Wi-Fi 使用 Network MIDI 2.0 和 RTP-MIDI。
- **ESP-NOW**：两台或多台 AirMidi 设备之间直接无线传输 MIDI。
- **网页控制**：通过浏览器管理设备、设置参数和使用 MIDI 控制面板。
- **固件升级**：支持网页上传固件和在线检查更新。

AirMidi Direct 可以将不同接口的 MIDI 输入路由到其他可用输出，不需要电脑或额外的 MIDI 合并器。

## 2. 产品规格

| 项目 | 规格 |
|---|---|
| 产品型号 | AirMidi Direct |
| 主控 | ESP32-S3-WROOM-1-N16R8 |
| 尺寸 | 约 55 × 33 × 13 mm |
| 重量 | 约 20 g |
| USB 接口 | USB-C |
| MIDI 输入 | 3.5 mm TRS MIDI IN |
| MIDI 输出 | 3.5 mm TRS MIDI OUT |
| MIDI OUT 接法 | Type A / Type B，可设置 |
| MIDI IN 兼容性 | Type A / Type B |
| 无线连接 | BLE MIDI、Wi-Fi、ESP-NOW |
| Wi-Fi 频段 | 2.4 GHz |
| Wi-Fi 发射功率 | 中档，约 15 dBm |
| DC 电源接口 | 5.5 × 2.1 mm，两个并联接口 |
| DC 输入电压 | 9–12 V |
| 电池 | 不内置电池 |
| 状态指示 | 蓝色 LED |
| 操作按键 | 按钮 |
| IO / GPIO（DIY） | TRS TIP=GPIO14，TRS RING=GPIO15（OUT A/B 软件切换）；TRS IN=GPIO21（6N137 输入）；LED=GPIO48（高电平点亮）；按钮=GPIO0（BOOT） |

**包装内容**

- AirMidi Direct 设备
- 双公头 DC 连接线

DC 电源适配器、USB 线及其他 MIDI 转接线不包含在产品内。

## 3. 接口与供电

### 3.1 USB-C 接口

USB-C 接口有两种工作方式：

**USB Device 模式**

将 AirMidi Direct 连接到电脑：

- 电脑会识别出 USB MIDI 设备。
- 同时提供 USB 串口控制台。
- USB-C 可以为 AirMidi Direct 供电。

**USB Host 模式**

将 USB MIDI 键盘或电钢琴连接到 AirMidi Direct：

- AirMidi Direct 作为 USB 主机识别外接 MIDI 设备。
- USB-C 接口不再作为电脑 USB MIDI 设备使用。
- 此模式下必须通过 DC 接口为 AirMidi Direct 提供 9–12 V 电源。

推荐使用 USB-C 转 USB-A OTG 转接线连接 USB MIDI 键盘。C-to-C 直连 USB-C 键盘多数情况下可用，但设备不进行 USB-C 角色协商，不能保证所有键盘都兼容。不要使用 C-to-C 线将 AirMidi Direct 连接到电脑。

### 3.2 DC 电源接口

设备有两个 5.5 × 2.1 mm DC 母座，内部并联。

- 任意一个接口都可以接入 9–12 V 直流电源。
- 两个接口可以用于电源直通。
- 两个接口只能接入一路电源，不能同时连接两个独立电源。
- DC 输入不区分正负极性。
- 直通输出保持输入电源的原始极性。

**电源直通示例**

如果需要同时给 AirMidi Direct 和键盘供电：

1. 将键盘原装电源适配器插入 AirMidi Direct 的一个 DC 接口。
2. 使用随附的双公头 DC 线，将另一个 DC 接口连接到键盘的电源输入。
3. 键盘和 AirMidi Direct 即可共用这一路电源。

使用电源直通时，必须确认电源适配器的电压、极性和额定电流符合键盘或电钢琴的要求。不要仅根据接口尺寸判断电源是否兼容。

USB-C 和 DC 电源可以同时连接，但通常没有必要。

### 3.3 TRS MIDI 接口

设备提供：

- 一个 3.5 mm TRS MIDI IN。
- 一个 3.5 mm TRS MIDI OUT。

MIDI IN 兼容 Type A 和 Type B 设备。

MIDI OUT 出厂默认设置为 Type A。如果连接的设备需要 Type B，可以在网页 Settings 页面中切换为 Type B，修改后立即生效。

## 4. 开机与默认状态

设备上电后，会按照保存的无线开关状态启动。

出厂默认状态：

| 功能 | 默认状态 |
|---|---|
| Bluetooth（蓝牙） | 开启 |
| Network（网络） | 关闭 |
| ESP-NOW | 关闭 |

设备默认名称为 `airmidi-` 加 MAC 地址最后两个字节，例如：

`airmidi-1234`

该名称同时用于蓝牙广播、USB MIDI 设备名称、Setup 热点名称以及局域网访问地址。

### 4.1 蓝牙 MIDI

打开手机、平板或电脑的蓝牙 MIDI 设置，选择 AirMidi Direct 的设备名称即可连接。

- 最多允许两台主机同时连接。
- 不需要输入配对码。
- 设备还可以主动连接一台 BLE MIDI 键盘或控制器。

### 4.2 USB MIDI

在 USB Device 模式下，将设备连接到电脑，电脑会识别出：

- 一个 USB MIDI 设备。
- 一个 USB 串口。

如果电脑没有识别出 USB MIDI 设备，请检查设备是否处于 USB Host 模式。

## 5. 按键与 LED 指示灯

### 5.1 按钮

AirMidi Direct 使用一个按钮，主要操作如下：

| 操作 | 功能 |
|---|---|
| 短按 | 重新扫描 TRS MIDI 设备，刷新 MIDI-CI 设备信息 |
| 双击 | 发送 All Notes Off，停止可能卡住的音符 |
| 长按约 2 秒后松开 | 在 Play 和 Network 两种预设之间切换 |
| 持续按住约 8 秒 | 进入 Setup 模式 |

注意：

- 长按约 2 秒后松开即可切换预设，不要继续按住到 8 秒。
- 在 Setup 模式下，长按后松开用于退出 Setup，并恢复进入 Setup 前保存的开关状态。
- 持续按住达到约 8 秒时，会直接进入 Setup，不需要松开按钮。
- 短按不是手机蓝牙配对操作。

### 5.2 LED 状态说明

设备只有一颗蓝色状态灯。

| LED 状态 | 含义 |
|---|---|
| 每秒短闪一次 | 没有 BLE 连接 |
| 常亮，MIDI 经过时短暂熄灭 | BLE 已连接 |
| 每秒闪烁两次 | 网络已开启，正在连接 Wi-Fi |
| 每隔约 1.5 秒双闪 | Setup 热点已开启 |

LED 同一时间只显示优先级最高的状态。Setup 和 Wi-Fi 连接状态会优先于普通 BLE 状态显示。

每秒闪烁一次通常是正常待机状态，不代表设备故障。

## 6. 三种无线功能

设备提供三个独立的无线开关：

### 6.1 Bluetooth

开启后：

- 提供 BLE MIDI。
- 支持手机 App 配置。
- 支持连接 BLE MIDI 键盘或控制器。

关闭后，BLE 功能停止，可以减少无线功能带来的功耗。

修改蓝牙开关后，设备需要重启，通常约 3 秒。

### 6.2 Network

开启后，设备连接已经保存的 2.4 GHz Wi-Fi 网络，并提供：

- 网页管理界面。
- Network MIDI 2.0。
- RTP-MIDI。
- 在线固件更新。

关闭后，设备断开 Wi-Fi 网络连接。

Network 开关改变后立即生效，不需要重启，但当前网络 MIDI 会话会断开。

### 6.3 ESP-NOW

ESP-NOW 用于两台或多台 AirMidi 设备之间直接传输 MIDI，不需要经过无线路由器。

使用方法：

1. 在两台设备上分别打开网页 Settings 页面。
2. 设置相同的 ESP-NOW 分组名称。
3. 在两台设备的 Status 页面分别开启 ESP-NOW。

出厂默认分组名称为：

`airmidi`

如果没有修改过分组名称，两台设备使用默认设置即可。

最多支持 4 台设备。ESP-NOW 开关改变后需要重启，通常约 3 秒。

### 6.4 Play 与 Network 预设

按键切换的两个预设如下：

| 预设 | Bluetooth | Network | ESP-NOW |
|---|---|---|---|
| Play | 开 | 关 | 保持原状态 |
| Network | 关 | 开 | 保持原状态 |

预设会同时改变蓝牙和网络开关。如果蓝牙状态发生变化，设备需要重启。

如果只想打开或关闭其中一个功能，建议在网页 Status 页面单独操作对应开关。

## 7. Setup 模式与 Wi-Fi 配置

Setup 是设备的临时配置模式，用于连接手机或电脑并设置 Wi-Fi。

进入 Setup 后：

- 设备会开启自己的 Wi-Fi 热点。
- 热点名称就是设备名称。
- 热点使用 2.4 GHz，最多允许两台设备连接。
- 蓝牙会被强制开启，方便手机连接和配置。
- 设备暂时不会加入家庭 Wi-Fi。
- ESP-NOW 仍然可以工作。

### 7.1 进入 Setup

可以通过以下方式进入：

- 长按按钮约 8 秒。
- 如果网页仍然可以访问，在 Status 页面点击 `setup access point`。

进入后，使用手机或电脑连接设备自己的开放 Wi-Fi 热点。

### 7.2 打开配置网页

连接热点后，在浏览器中打开：

`http://192.168.4.1`

如果手机没有自动弹出配置页面，请手动输入上述地址。

Setup 热点没有互联网连接，只用于设备配置。

### 7.3 配置家庭 Wi-Fi

1. 进入网页的 Wi-Fi 页面。
2. 点击 `scan` 扫描附近的 Wi-Fi 网络。
3. 选择需要连接的网络，输入密码。
4. 点击 `+` 添加网络。

也可以手动输入 Wi-Fi 名称（SSID）和密码。

设备会先尝试连接该网络，连接成功后才会保存网络信息。连接失败时，不会用错误密码覆盖已有的保存记录。

支持的网络：

- 2.4 GHz Wi-Fi。
- 开放网络。
- WPA2 类网络。

不支持企业认证 802.1X 网络。

设备最多保存 5 个 Wi-Fi 网络。

**重要：添加 Wi-Fi 成功后，设备不会自动退出 Setup。**

连接成功后，网页会提示网络已经保存，设备仍然停留在 Setup 模式。

### 7.4 退出 Setup 并连接家庭 Wi-Fi

要正式退出 Setup 并使用刚才保存的 Wi-Fi：

1. 在 Wi-Fi 页面找到 `leave setup and use wi-fi`。
2. 点击该选项。
3. 按提示确认。

确认后，设备会退出 Setup，并同时打开 Network 开关，尝试连接已保存的 Wi-Fi。

如果蓝牙开关状态随之发生变化，设备还会重启一次。

也可以通过其他方式退出 Setup，但需要注意：

- `leave setup`：只退出 Setup，不会自动打开 Network。
- `leave setup and use wi-fi`：退出 Setup，并打开 Network。
- 按钮长按后松开：退出 Setup，恢复进入 Setup 前保存的开关状态。
- Network 预设：打开 Network，同时关闭 Bluetooth。

如果只使用 Status 页面上的 `leave setup`，而 Network 仍然关闭，网页会随热点关闭而断开。这是正常现象。

退出 Setup 后，通常可以通过以下地址访问网页：

`http://airmidi-1234.local`

其中 `airmidi-1234` 应替换为设备实际名称。

也可以在路由器管理页面中查找设备获得的 IP 地址。

**注意：** Setup 期间尝试连接家庭 Wi-Fi 时，设备热点可能随之切换 Wi-Fi 信道，手机或电脑的浏览器连接可能短暂中断。重新连接设备热点即可。

## 8. 网页管理界面

设备提供网页管理界面，无需安装电脑软件即可完成常用设置。

### 8.1 访问网页

Setup 模式：

`http://192.168.4.1`

正常连接家庭 Wi-Fi 后：

`http://设备名称.local`

例如：

`http://airmidi-1234.local`

如果 Windows 无法通过 `.local` 地址访问，可以在路由器中查看设备 IP 地址，然后直接使用 IP 地址访问。

Network 关闭时，设备的 Wi-Fi 不工作，无法通过局域网访问网页。此时可以进入 Setup，或者先通过其他可用方式打开 Network。

### 8.2 Status 页面

Status 页面主要显示：

- 设备运行状态。
- MIDI 各接口的数据活动。
- Wi-Fi 状态。
- Bluetooth、Network 和 ESP-NOW 三个开关。
- Setup 入口。
- 设备运行信息。

可以在这里单独开启或关闭三个无线功能。

### 8.3 Play 页面

Play 页面是网页 MIDI 控制面板，提供：

- MIDI-CI 设备控件。
- 通用推子和打击垫。
- MIDI 通道与八度设置。
- 最近的 MIDI 消息记录。

手机浏览器也可以打开 Play 页面，将手机作为简单的 MIDI 演奏控制界面。

### 8.4 Settings 页面

Settings 页面提供设备的常用参数设置：

| 设置项 | 说明 |
|---|---|
| Name | 修改设备名称 |
| SysEx Timeout | 设置 SysEx 消息超时时间 |
| BLE Device | 设置设备主动连接的 BLE MIDI 键盘或控制器 |
| Group | 设置 ESP-NOW 分组名称 |
| MIDI OUT | 设置 TRS MIDI OUT 为 Type A 或 Type B |
| USB Role | 设置 USB Host 或 USB Device 角色 |
| Wi-Fi TX | Wi-Fi 发射功率设置 |

部分设置修改后需要重启，网页会根据设置项目提示生效方式。

Wi-Fi 发射功率出厂设置为中档，约 15 dBm。

### 8.5 Wi-Fi 页面

Wi-Fi 页面可以：

- 扫描附近 Wi-Fi 网络。
- 添加 Wi-Fi 网络。
- 查看已经保存的网络。
- 删除不再使用的网络。

最多保存 5 个网络。

扫描附近网络的功能只在 Setup 模式下可用。设备正常连接 Wi-Fi 并开启 Network 时，不能同时进行 Wi-Fi 扫描。

### 8.6 Update 页面

Update 页面提供：

- 查看当前固件版本。
- 上传本地固件文件。
- 检查 GitHub 上是否有新版本。
- 下载并安装新版本。
- 查看、下载或删除设备核心转储文件。

## 9. USB Host 模式

AirMidi Direct 可以直接连接支持 USB MIDI 1.0 的键盘或电钢琴，不需要额外的 USB MIDI 转换器。

### 9.1 自动识别

默认 USB 角色为自动识别：

- 开机后约 1 秒内，如果检测到 USB MIDI 设备，就进入 USB Host 模式。
- 如果没有检测到外接设备，就进入 USB Device 模式。
- 运行过程中拔掉 USB 设备再重新插入，设备会自动重新识别。

### 9.2 手动指定 USB 角色

如果 USB MIDI 键盘启动较慢，自动识别可能无法及时检测到。

可以通过网页 Settings 页面设置 `usb role`：

- `usb host`：跳过自动检测，启动后等待外接 USB MIDI 设备。
- `usb device`：跳过自动检测，直接作为 USB MIDI 设备连接电脑。

修改后需要确认并重启。该设置只对本次开机有效，断电重新上电后恢复自动识别。

### 9.3 兼容性说明

- 仅支持 USB MIDI 1.0 类设备。
- 不需要专用驱动的标准 USB MIDI 设备优先。
- 如果一个设备提供多个 MIDI 端口，目前只使用第一个 MIDI 端口。
- 只有单向 MIDI 端点的设备理论上也可以使用，但尚未完成这类设备的实际测试。

### 9.4 Host 模式供电与连接

使用 USB Host 模式时：

1. 使用 USB-C 转 USB-A OTG 转接线连接 USB MIDI 键盘。
2. 使用 9–12 V DC 电源给 AirMidi Direct 供电。
3. 启动设备并等待 USB MIDI 键盘被识别。

Host 模式下，USB-C 接口连接的是外接键盘，不是电脑供电接口。必须使用 DC 接口为 AirMidi Direct 供电。

此时 USB-C 不再向电脑提供 USB MIDI 设备和串口功能。

## 10. 手机与 BLE MIDI

AirMidi Direct 可以通过 BLE MIDI 连接手机、平板和电脑。

蓝牙配置服务采用受信任手机机制，首次使用手机 App 配置时，需要在配对窗口开放期间连接设备。

配对窗口开放的情况包括：

- 设备进入 Setup 期间。
- 设备上电或手动复位后的 2 分钟内。
- 已受信任的手机通过 App 请求开放新的手机配对窗口。

最多可以保存 4 台受信任手机。

如果手机 App 提示没有权限，请先进入 Setup，或者重新上电后尽快连接。

如果不需要使用 BLE MIDI，可以关闭 Bluetooth，以减少无线功能带来的功耗。

## 11. 固件更新与恢复

AirMidi Direct 支持网页升级和 USB 恢复。

### 11.1 网页在线升级

设备连接互联网后：

1. 打开设备网页。
2. 进入 Update 页面。
3. 检查 GitHub 是否有新版本。
4. 如果有新版本，按照页面提示安装。

升级完成后设备会自动重启。

### 11.2 上传本地固件

也可以先下载对应型号的固件文件，再通过网页 Update 页面上传。

AirMidi Direct 对应的固件文件名称为：

`airmidi-s3direct.bin`

上传前请确认固件型号正确，不要使用其他硬件型号的固件。

### 11.3 USB 恢复或首次安装

如果设备无法正常启动，或者需要重新安装完整固件，可以使用浏览器刷机页面：

<https://cxandy.github.io/AirMidi-firmware/>

建议使用桌面版 Chrome、Edge 或 Firefox。

操作步骤：

1. 使用 USB 线连接 AirMidi Direct 和电脑。
2. 打开上述刷机页面。
3. 根据页面提示选择设备串口。
4. 按照提示完成固件安装。

如果浏览器无法识别设备，可以按住 BOOT 按钮，再插入 USB 线，然后松开 BOOT 按钮并重新尝试。

**注意：USB 恢复会擦除设备存储内容。**

包括：

- 已保存的设备设置。
- Wi-Fi 网络信息。
- BLE 配对信息。

恢复完成后，需要重新进行初始配置。

## 12. 常见问题

**Q1：LED 每秒闪一下，是不是设备没有连接成功？**

不是故障。这表示没有 BLE 连接，是正常待机状态。

**Q2：手机没有自动弹出 Setup 配置页面怎么办？**

连接设备的 Setup 热点后，手动打开：

`http://192.168.4.1`

**Q3：为什么 Wi-Fi 添加成功后，设备没有自动退出 Setup？**

这是正常设计。添加网络成功只代表网络信息已经保存。需要在 Wi-Fi 页面点击 `leave setup and use wi-fi`，确认后才会退出 Setup 并开启 Network。

**Q4：为什么退出 Setup 后网页无法访问？**

如果使用的是 Status 页面中的 `leave setup`，它只关闭 Setup，不会自动开启 Network。请重新进入 Setup，或通过其他方式开启 Network。

**Q5：为什么无法连接 5 GHz Wi-Fi？**

AirMidi Direct 只支持 2.4 GHz Wi-Fi，不支持 5 GHz 网络。

**Q6：为什么 Wi-Fi 扫描功能不可用？**

Wi-Fi 扫描只在 Setup 模式下提供。正常连接 Wi-Fi 时，设备正在使用无线网络，不能同时扫描附近网络。

**Q7：电脑为什么无法识别 USB MIDI？**

请检查设备是否处于 USB Host 模式。如果设备正在连接 USB MIDI 键盘，USB-C 不再作为电脑 USB MIDI 设备使用。

可以在 Settings 页面将 USB Role 设置为 `usb device`，或者断电重新上电，让设备恢复自动识别。

**Q8：USB MIDI 键盘连接后没有反应怎么办？**

请确认：

- 键盘支持 USB MIDI 1.0。
- 使用正确的 OTG 转接线。
- AirMidi Direct 已通过 DC 接口接入 9–12 V 电源。
- 键盘已正常启动。

如果键盘启动较慢，可以在 Settings 页面将 USB Role 设置为 `usb host`，让设备启动后持续等待键盘。

**Q9：MIDI OUT 接到设备后没有声音怎么办？**

请检查连接设备需要的 TRS MIDI 接法。

AirMidi Direct 的 MIDI OUT 出厂默认 Type A。如果外接设备使用 Type B，请在网页 Settings 页面将 MIDI OUT 切换为 Type B。

MIDI IN 同时兼容 Type A 和 Type B。

**Q10：为什么两个 ESP-NOW 设备无法互相传输 MIDI？**

请检查：

- 两台设备都已开启 ESP-NOW。
- 两台设备使用相同的 Group 分组名称。
- 两台设备均已正常启动。

出厂默认分组名称为 `airmidi`。修改分组名称后，需要重启设备。

**Q11：双击按钮有什么作用？**

双击会发送 All Notes Off，用于停止可能卡住的音符。

**Q12：设备是否可以使用电池？**

AirMidi Direct 没有内置电池，需要通过 USB-C 或 DC 接口供电。USB Host 模式下必须使用 DC 电源供电。

---

## 13. 技术支持

项目主页：

<https://github.com/cxandy/AirMidi-firmware>

固件安装页面：

<https://cxandy.github.io/AirMidi-firmware/>

如果遇到无法解决的问题，请提供设备固件版本、连接方式、外接 MIDI 设备型号以及网页 Status 页显示的信息，以便进一步排查。
