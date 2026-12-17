# 提示符徽章 · 四层板固件

CH32V203C8T6 驱动两颗 HT16K33A，每颗控制 16×8 半屏，共 256 颗红色 LED。两路软件 I²C 分别使用 PB6/PB7、PB10/PB11（SCL/SDA）。LSM6DS3TR-C 通过 SPI 提供倾斜数据。

## 从源码构建

使用 Python 3 和 xPack RISC-V GCC 15.2，工具链 bin 加入 PATH 后运行 python build.py。基于 ch32fun 7aa092b39a60824f7926e0b2a02f4453c1709628，许可见 LICENSE。12 MHz HSE，96 MHz 主频，双路软件 I2C，SPI 加速度计。尚未上板。

```sh
python build.py
```

在仓库根目录运行。生成用于调试的 badge.elf 和用于烧录的 badge.bin、badge.hex。badge.ld 是自动生成的链接脚本。

## 烧录与启动

使用 WCH-LinkE 的 RISC-V 模式连接 J2，依次为 3V3、SWDIO、SWCLK、GND。确认排针 1 脚标记。USB 给板供电时避免调试器同时输出电源。选择 CH32V203C8T6，从用户 Flash 起始处烧录 badge.bin。BOOT 保持松开，按 RESET 启动。

## 显示与按键

USB CDC 配置成功后显示闪烁提示符。无数据充电器供电时长按 MODE 约一秒开启或关闭低亮度显示。短按依次切换提示符、滚字、倾斜光点、逐点测试。IMU 无应答时倾斜模式退回逐点。USB 已配置时长按调亮并循环。设置保存在 RAM。

## USB CDC 命令

串口终端每条命令回车，建议间隔 100 ms。输入 HELLO WORLD 或其他英文数字（最多 64 字符，自动大写，支持空格及 ! - .）。/0 至 /3 切换模式，+0 至 +9 设亮度，? 查询状态。IMU=6a 和 DISPLAY=3 表示读到传感器及两屏均应答。+0 是最低亮度。USB 挂起时关闭显示，尚未验证整板挂起电流。沿用 ch32fun 示例 VID/PID，仅供原型开发。

## 依赖和许可

采用 [MIT 许可证](LICENSE)。随仓库提供的 lib 和 USB 实现基于 [ch32fun](https://github.com/cnlohr/ch32fun/tree/7aa092b39a60824f7926e0b2a02f4453c1709628)，保留上游版权声明与各文件许可。
