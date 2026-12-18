# Cyber Tank

基于 ASCII Aquarium 的桌面电子鱼缸，使用 AI VOX（ESP32-S3）开发板和 3D 打印外壳。

[AI VOX 固件](firmware/AI_VOX/) · [开发板资料](doc/) · [全部外壳版本](hardware/) · [V4.3 装配说明](hardware/FlatV4_3/README.md)

![V4.3 外壳预览](hardware/FlatV4_3/preview.png)

## 打印 V4.3 外壳

下载 [Duet_V4_3.zip](hardware/FlatV4_3/Duet_V4_3.zip)，或分别取用下面的两个零件。

- 上盖选 [02_BackDown.stl](hardware/FlatV4_3/02_BackDown.stl)。`02_Integrated` 是同一件的另一种打印朝向，二选一即可。
- 下盖选 [03_Duet.stl](hardware/FlatV4_3/03_Duet.stl)。先试装空壳，再安装开发板和玻璃。不要混用 V4.2 零件。

重新生成模型可运行 `uv run hardware/FlatV4_3/build.py`。脚本会读取相邻的 `FlatV4_1` 目录，请保留两个版本的相对位置。

## 编译 AI VOX 固件

安装 Arduino CLI 和 ESP32 开发板支持包（本地版本 3.3.7），确保系统提供 Bash、curl、shasum 和 unzip。在项目根目录运行：

```sh
bash firmware/AI_VOX/build.sh
```

脚本会下载并校验 TFT_eSPI 2.5.43，应用项目的屏幕配置，编译结果写入 `firmware/AI_VOX/build/`。此步骤不会烧录开发板。

## 上游来源

[firmware/ASCII-Aquarium](firmware/ASCII-Aquarium/) 保存了 [POWER-PILL/ASCII-Aquarium 的 ea7d01b 快照](https://github.com/POWER-PILL/ASCII-Aquarium/tree/ea7d01b33e04c1af5149996f84414aa44f9c0e38)，含原版源码、说明和预编译固件。AI VOX 请使用本项目的 [AI_VOX.ino](firmware/AI_VOX/AI_VOX.ino)。

## 交互与主题

开机后先保持安静约 2 秒。水银开关接 GND 和 GPIO6，不能接 5V。

- **敲 2 下**：投食。两下间隔小于半秒，停顿半秒后生效。
- **连续敲 5 下**：鱼缸与声音测试模式双向切换。相邻敲击间隔小于半秒，第五下立即切换。测试模式下不执行鱼缸操作。
- **短摇**：停止约 0.6 秒后切换主题。
- **连续晃动超过 5 秒**：清空鱼群、其他生物和鱼食，不切换主题。保留配色，鱼数保存为 0。静置约 2 秒后可吹口哨重新加鱼。晃动信号中断 0.6 秒会结束本次手势。
- **吹口哨**：增加一条鱼，从画面中上方出现，最多 36 条。长口哨只触发一次，停至少半秒再吹。
- **吹气超过 2 秒**：切换当前主题的配色或背景。短暂的检测空隙不计时，超过 200 毫秒的中断会重新计时。持续吹气只切换一次。

进入声音测试模式后请安静约 2 秒，等待底噪校准完成。退出时保留鱼群、主题和配色。

主题顺序为 `ASCII Classic`、`Neon Matrix`、`Tropical Reef`、`Deep Abyss`。经典主题沿用原有背景循环。点阵主题、热带主题和深海主题各自提供 3 组配色预置。主题和预置会保存到设备，下次启动继续使用。

![主题预览](doc/concepts/presets.png)
