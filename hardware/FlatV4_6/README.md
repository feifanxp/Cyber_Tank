# 双鱼 V4.6 · AI-VOX3

保留 V4.5 的签名、玻璃座和 60 × 56 × 64 mm 外形。下盖选 03_Duet.stl（凹字）或 03_Freeman.3mf（双色），上盖选 02_BackDown.stl 或 02_Integrated.stl（同件不同朝向）。请成套打印。

PCB 56 × 40 mm，孔距 48 × 32 mm。四个 Ø6.6 mm 支座顶面距底 20.4 mm；Ø4.8 mm 定位柱高 2 mm，末端 0.4 mm 倒角，配 Ø5 mm 孔。板厚按 1.6 mm，上盖留 0.7 mm 深避空。柱负责定位，合盖后限位，不用螺丝。按元件面 USB 在左、BOOT 在上看，Power 孔沿板边下移 1.5 mm，中心距板上沿 8.8 mm。先试装确认四孔自然落座、按键回弹、排针及线束不顶壳，再合盖。尚未实物试打。

项目根目录运行 `uv run hardware/FlatV4_6/build.py`，依赖 FlatV4_1 原始 STL 和 FlatV4_5/parts.py。
