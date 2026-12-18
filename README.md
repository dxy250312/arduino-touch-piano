# Arduino 触摸钢琴

在 240 × 320 的 ST7789 彩屏上弹奏 C4 到 C5 的八个音。触摸琴键时显示唱名和频率。带蜂鸣器的版本可录下最多 50 个音符，按录入顺序回放，也可以清空重录。

| 示例 | 用途 |
| --- | --- |
| [TouchPiano](TouchPiano/TouchPiano.ino) | 用无源蜂鸣器发声，启动时播放提示音 |
| [TouchPianoDisplay](TouchPianoDisplay/TouchPianoDisplay.ino) | 只测试触摸和界面，无需蜂鸣器 |

## 接线

| 模块 | Arduino 引脚 |
| --- | --- |
| ST7789 CS、DC、BL | D10、D7、D9 |
| XPT2046 CS、IRQ | D4、D3 |
| 屏幕和触摸控制器 | 共用硬件 SPI 总线，分开片选 |
| 无源蜂鸣器信号 | A0，仅发声版使用 |

屏幕复位脚配置为 -1，按模块说明连接硬件复位。确认供电、逻辑电平与驱动电流，必要时使用电平转换和外置驱动，所有模块共地。

## 运行

1. 在 Arduino IDE 的库管理器中安装 Adafruit GFX Library、Adafruit ST7735 and ST7789 Library、Adafruit BusIO 和 XPT2046_Touchscreen。
2. 单独打开一个示例，选择实际开发板和串口后编译上传。串口监视器使用 115200 波特。
3. 如果点击和琴键位置不符，检查旋转方向，再根据屏幕四角触摸原始值调整 `rawMinX`、`rawMaxX`、`rawMinY`、`rawMaxY`。

[MIT 许可证](LICENSE) 适用于示例代码。外部库按各自许可使用。
