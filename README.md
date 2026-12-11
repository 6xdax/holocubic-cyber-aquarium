# HoloCubic 赛博鱼缸（Cyber Aquarium）

[English README](README.en.md) · [GitHub 项目主页](https://github.com/6xdax/holocubic-cyber-aquarium)

给 HoloCubic 和 ESP32 小屏做的开源像素鱼缸。刷入独立固件后，开机直接进入鱼缸。小鱼会自己游动、进食、长大和繁殖，摇一摇就能喂食。

**HoloCubic Cyber Aquarium** is an open-source virtual aquarium for the ESP32-PICO-D4, with a 240 × 240 ST7789 display, MPU6050 motion controls and a USB browser mirror.

<img src="docs/images/benthic-reef.png" width="240" alt="鱼在礁石旁巡游，翡翠蟹、清洁虾和马蹄螺沿着缸底活动。"> <img src="docs/images/fish-picker.png" width="240" alt="选鱼界面显示人字蝶鱼的像素外观、名字和缸内数量。">

[更多运行截图和回归结果](docs/runtime.md) · [生态循环演示视频（MP4）](https://raw.githubusercontent.com/6xdax/holocubic-cyber-aquarium/main/docs/media/aquarium-demo.mp4)

## 最新动图

三张动图均为独立像素版固件的 240 × 240 离屏画面，摇动和倾斜由模拟输入触发。

| 礁间巡游 | 摇一摇喂食 | 倾斜选鱼并添加 |
| :---: | :---: | :---: |
| ![鱼在礁石间巡游，底栖动物在缸底活动](docs/media/aquarium-reef-swim.gif) | ![摇动触发投食，饲料从水面落下](docs/media/aquarium-shake-feeding.gif) | ![倾斜打开选鱼窗口，切换并添加鱼](docs/media/aquarium-tilt-picker.gif) |

## 鱼缸里有什么

- 13 种像素鱼，有各自的体型、成长速度和寿命。饱了的鱼会继续游，饿鱼才会找饲料。
- 饲料会沉底，落底后约 28 秒消失。缺食的鱼按食性刮藻、吃珊瑚或捕食小鱼。鱼群变少后，藻和珊瑚会加速恢复，礁缝会补入新的鱼苗。鱼苗进食、长大和繁殖，形成下一轮循环。
- 高低错落的礁石、水草和珊瑚。龙魂金火柴的金色长触手会随水摆动。鱼会游过礁石前后，鱼身随游向连续俯仰。平游多在水平上下 20° 内，最大倾角为 45°。气泡从缸底随机冒出，边上浮边变大，在水面消散。
- 藻和软珊瑚被啃到最低会留约 2% 的附着基部，再慢慢长回来。缸底有翡翠蟹、清洁虾和马蹄螺，会沿后方礁石上下攀爬，也会回沙地觅食。
- 选鱼时能看外观预览。右倾 10 秒重置鱼缸，从 13 种鱼里随机挑 4 种，各放一条。鱼、造景和缸底动物的状态会保存到板载 Flash。
- 用 USB 数据线把小屏画面同步到电脑浏览器，保留 240 × 240 原生分辨率和 RGB565 色彩。

[查看鱼、藻、软珊瑚和底栖动物的属性表](docs/ecology.md)

## 硬件和操作

适用于 HoloCubic AIO 常见的 **ESP32-PICO-D4 + ST7789 240 × 240 + MPU6050** 组合。鱼缸可以离线运行，不需要内存卡。上电校准时请把设备放平。

| 动作 | 效果 |
| --- | --- |
| 摇一摇 | 喂食 |
| 左倾 | 打开选鱼菜单 |
| 选鱼时左倾或右倾 | 保持倾斜可逐条循环预览 |
| 添加鱼种 | 按选鱼窗口的提示倾斜设备，加入一条当前鱼种。全缸最多 10 条 |
| 关闭选鱼后持续右倾 10 秒 | 倒计时归零后重置鱼缸，提前扶正可取消 |

## 编译和烧录

安装 [PlatformIO](https://platformio.org/install)，然后在仓库根目录编译和烧录。

```sh
pio run -e holocubic
pio run -e holocubic -t upload
```

也可以在 VS Code 的 PlatformIO 工具栏使用 **Build** 和 **Upload**。默认按带分光棱镜的 HoloCubic 设置屏幕方向，可在 [board_config.h](include/board_config.h) 调整。编译结果在 `.pio/build/holocubic/firmware.bin`。

## 在浏览器看小屏

用 USB 数据线连接电脑，关闭占用串口的监视器，再运行下面的命令。

```powershell
python -m pip install -r tools/requirements.txt
python tools/screen_mirror_usb.py --port COM3
```

把 `COM3` 换成实际端口。Linux 上常见的是 `/dev/ttyUSB0`。程序会打开 [本机预览页](http://127.0.0.1:8765/)，按 **Ctrl+C** 退出。

需要无线预览时，将 [wifi_credentials.example.h](include/wifi_credentials.example.h) 复制为 `include/wifi_credentials.h`，填入自己的 2.4 GHz Wi‑Fi 再编译。电脑和鱼缸连到同一局域网后，打开 [cyber-aquarium.local:8082](http://cyber-aquarium.local:8082/)，或在 115200 波特率的串口日志查看 `Screen mirror` 后的 IP 地址。

## 来源和许可证

赛博养鱼功能来自 [6xdax/HoloCubic_AIO](https://github.com/6xdax/HoloCubic_AIO)，独立版沿用原项目的 [GPL-3.0 许可证](LICENSE)。感谢 [ClimbSnail/HoloCubic_AIO](https://github.com/ClimbSnail/HoloCubic_AIO) 的固件框架和 [peng-zhihui/HoloCubic](https://github.com/peng-zhihui/HoloCubic) 的原始硬件设计。第三方依赖及字库见 [来源说明](docs/credits.md)。
