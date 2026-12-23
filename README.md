# Cyber Tank

基于 ASCII Aquarium 的桌面电子鱼缸，使用 AI VOX（ESP32-S3）开发板和 3D 打印外壳。

[AI VOX 固件](firmware/AI_VOX/) · [开发板资料](doc/) · [开发优化计划](doc/development-plan.md) · [全部外壳版本](hardware/) · [V4.3 装配说明](hardware/FlatV4_3/README.md)

![V4.3 外壳预览](hardware/FlatV4_3/preview.png)

## AI-VOX3 新版 PCB

使用 [V4.6 打印包](hardware/FlatV4_6/Duet_V4_6.zip) 和 [免螺丝装配说明](hardware/FlatV4_6/README.md)。当前固件按 [厂商 AI-VOX3 原理图及 Arduino 示例](https://github.com/nulllaborg/esp32-s3-audio-dev-board/tree/main) 编译，仅适用新版。

| 信号 | 旧固件 GPIO | AI-VOX3 GPIO |
|---|---|---|
| BOOT / A / B | 0 / 40 / 42 | 0 / 46 / 45 |
| LCD CS / DC / SCK / MOSI | 15 / 12 / 16 / 17 | 15 / 14 / 17 / 21 |
| LCD 背光 / RST | 11 / 21 | 16 / 无独立复位 |
| 麦克风 BCLK / WS / 数据输入 | 5 / 2 / 4 | 10 / 8 / 9 |
| ES8311 MCLK / SCL / SDA | 无 | 11 / 12 / 13 |
| GY-291 / ADXL345 I²C SDA / SCL | — | 5 / 6 |

Power 为硬件电源与复位键。GPIO7 是播放数据输出，当前只采音。首次上电检查显示、按键和声音测试模式，确认敲击阈值适合新麦克风。

## 打印 V4.3 外壳（旧板）

下载 [Duet_V4_3.zip](hardware/FlatV4_3/Duet_V4_3.zip)，或分别取用下面的两个零件。

- 上盖选 [02_BackDown.stl](hardware/FlatV4_3/02_BackDown.stl)。`02_Integrated` 是同一件的另一种打印朝向，二选一即可。
- 下盖选 [03_Duet.stl](hardware/FlatV4_3/03_Duet.stl)。先试装空壳，再安装开发板和玻璃。不要混用 V4.2 零件。

重新生成模型可运行 `uv run hardware/FlatV4_3/build.py`。脚本会读取相邻的 `FlatV4_1` 目录，请保留两个版本的相对位置。

## 编译 AI VOX 固件

安装 Arduino CLI 和 ESP32 开发板支持包（本地版本 3.3.7），确保系统提供 Bash、curl、shasum 和 unzip。在项目根目录运行：

```sh
bash firmware/AI_VOX/build.sh
```

脚本会下载并校验 TFT_eSPI 2.5.43 和厂商 ES8311 驱动，应用项目的屏幕配置，编译结果写入 `firmware/AI_VOX/build/`。此步骤不会烧录开发板。

## 上游来源

[firmware/ASCII-Aquarium](firmware/ASCII-Aquarium/) 保存了 [POWER-PILL/ASCII-Aquarium 的 ea7d01b 快照](https://github.com/POWER-PILL/ASCII-Aquarium/tree/ea7d01b33e04c1af5149996f84414aa44f9c0e38)，含原版源码、说明和预编译固件。AI VOX 请使用本项目的 [AI_VOX.ino](firmware/AI_VOX/AI_VOX.ino)。

## 交互与主题

开机后先保持设备静止约 2 秒，让加速度传感器建立静止基线。GY-291（ADXL345）使用 I²C，模块 SDA 接 AI-VOX3 JP1/JACK4 的 IO5，SCL 接 IO6，SDO 接 GND，CS 接 VCC。模块供电请按所用 GY-291 板载稳压/电平转换规格连接。

- **敲 2 下**：投食。两下间隔小于半秒，停顿半秒后生效。
- **敲 3 下**：增加一条鱼，从鱼缸顶部落入水中后加入鱼群；鱼缸最多 36 条，满缸时不再增加。
- **连续敲 5 下**：鱼缸与声音测试模式双向切换。相邻敲击间隔小于半秒，第五下立即切换。测试模式下不执行鱼缸操作。
- **平放摇动**：设备处于正常平放状态时，连续摇动约 1 秒就切换到下一个鱼缸主题。拿起旋转、侧放或倒置时摇动不会切换主题。
- **倒置鱼缸**：鱼受到反向重力影响，向屏幕顶部游/落去。持续倒置满 3 秒后清空所有鱼；恢复正放后可通过口哨重新加鱼。
- **吹口哨**：增加一条鱼，从画面中上方出现，最多 36 条。长口哨只触发一次，停至少半秒再吹。
- **吹气超过 2 秒**：切换当前主题的配色或背景。短暂的检测空隙不计时，超过 200 毫秒的中断会重新计时。持续吹气只切换一次。

进入声音测试模式后请安静约 2 秒，等待底噪校准完成。测试画面会同时显示加速度计连接状态和 X/Y/Z 原始读数。退出时保留鱼群、主题和配色。测试页还显示当前重力朝向（X+/X−、Y+/Y−、Z+/Z−）、敲击次数、摇晃频率与持续时间，以及 FLAT、INVERTED 或 ANGLE 状态。这里的六个面使用传感器坐标轴表示，避免因安装方向不同造成物理方向误标。当前安装方向下，Z− 为正放，Z+ 为倒置。

主题顺序为 `ASCII Classic`、`Neon Matrix`、`Tropical Reef`、`Deep Abyss`。ASCII Classic 使用本地标准鱼群，不启动蓝牙扫描；经典主题沿用原有背景循环。点阵主题、热带主题和深海主题各自提供 3 组配色预置。主题和预置会保存到设备，下次启动继续使用。

![主题预览](doc/concepts/presets.png)

### ASCII Classic · 蓝牙鱼群

仅在 ASCII 游戏模式启动 BLE 主动扫描（同时接收扫描响应中的设备名）。首次进入立即开始，之后每 20 秒启动一轮，每轮 5 秒；等待期间保留上一轮鱼群。每轮按广播地址和地址类型去重，同一地址取最强 RSSI，降序保留前 36 个，成功扫描为空则显示 0 条鱼。扫描失败时保留旧鱼群。只在内存中临时处理地址，不连接设备、不保存广播内容。BLE 广播地址可能轮换，一条鱼对应一个当轮观测地址，不保证对应一台物理设备。

[RadioFish.h](firmware/AI_VOX/RadioFish.h) 中 `limit` 为编译时鱼数上限（1–100，默认 36），`intervalMs` 为刷新周期，`scanSeconds` 为扫描时长。RSSI 以 −85、−75、−65、−55、−45 dBm 为分界，依次对应 18、24、30、36、72、96 像素宽的字符鱼。串口 `BLE fish: 数量/上限` 用于核对每轮结果。

ASCII 模式下口哨不加鱼，长摇只清空蓝牙鱼群并等待 20 秒后重新扫描。其他主题仍共用手动鱼群，保留原来的口哨加鱼、长摇清空和断电记忆。

每轮按前 512 个去重地址统计厂商（0xFF 小端编号），不受 36 条展示上限影响。缺少编号时，广播名以 `ihealth.` 开头且有后缀的设备归入 iHealth 组（忽略大小写），名牌保留原名。至少两台且数量居前三的厂商按编号分配独立颜色，同数时编号小的优先，其余使用杂色。超过 512 个地址仍参与信号排名，串口 seen 带 + 表示统计截断。

RSSI 前 5 名优先显示可打印 ASCII 广播名（完整名优先，其次缩写），中文或疑似编码串回退到厂商英文简称，两者都没有则留空。编号代表广播数据所属公司，不一定是整机品牌。名牌左右镜像，第一名金色，其余白色。串口只输出汇总。

厂商表来自 Bluetooth SIG Company Identifiers，安装 PyYAML 后运行 `python3 tools/company_names.py` 更新，再重新编译。仅保留 Fusion Pixel 12px 的 ASCII 字形，授权见 [fonts](firmware/AI_VOX/fonts/)。

## Web 管理与蓝牙配网

AI-VOX3 使用新版固件后，上电即广播 `CyberTank-xxxx`，不需要操作按键。浏览器打开 `/setup`，输入配网密码并选择鱼缸，按系统提示输入屏幕上的六位配对码，再写入 2.4 GHz Wi-Fi。密码经蓝牙直接发送给设备。断开后自动恢复广播。

仅更新 Wi-Fi 会保留原有绑定。绑定远程管理还需配置设备可访问的 WSS 服务和管理员密钥。设备主动连接，接收每台鱼缸独立的主题和交互配置。详见 [启动与配网说明](web/README.md)。
