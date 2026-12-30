# circuit-schematics
电子硬件电路原理图

- [human-presence-led-light](human-presence-led-light/)：人体存在感应灯。NodeMCU ESP-32S 读取 LD2420-P 的人体存在状态，按停留时间调节 ES2812 4×4 RGB 灯板亮度；外部 5V 电源经 Type-C 给这块板供电。
- [running-bean](running-bean/)：跑豆（Running Bean）多节点运动传感硬件。5 颗同板同 BOM，nRF52840 + 6 轴 IMU + 气压计 + 16MB Flash + 电量计，4 触点磁吸充电/调试；当前为 Rev B 原理图初稿、BOM、网表和 ERC 静态检查表。
