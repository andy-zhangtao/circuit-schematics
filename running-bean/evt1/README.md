# 跑豆 EVT1 · 工厂测试板

2027-01-01 · 基于 [Rev D](../README.md) 的派生工程验证/工厂测试板。**不是最终 5 颗跑豆的量产版本**，不改产品需求；用于验证测试接口、供电选择、NTC 线束和工厂自检流程。

[原理图 PDF（6 页）](schematic.pdf) · [PCB 预览 PDF](pcb-preview.pdf) · [PCB 制造导出](manufacturing/README.md) · [装配 BOM](bom.csv) · [逻辑器件表](parts.csv) · [逐脚网表](nets.csv) · [EasyEDA 网表快照](erc-protel2.txt) · [生成脚本](design.py) · [工厂自检固件](factory-test/README.md) · [Rev D 设计](../README.md) · [Rev D 验证检查表](../docs/erc-checklist.md)

## 原理图

| 页 | 内容 | 导出 |
|---|---|---|
| P1 | 输入保护、Q1、U9 OVP、U2 充电与状态 | [SVG](schematic-p1.svg) · [PNG](schematic-p1.png) |
| P2 | U1 主控、IMU/气压计/Flash、晶振与去耦 | [SVG](schematic-p2.svg) · [PNG](schematic-p2.png) |
| P3 | 电池接口、反接/过放恢复、U3/U4、TP5–TP9 | [SVG](schematic-p3.svg) · [PNG](schematic-p3.png) |
| P4 | J1 磁吸触点、SWD 钳位、LED、TP1–TP3 | [SVG](schematic-p4.svg) · [PNG](schematic-p4.png) |
| P5 | U10 温控窗口、Q5、J4 NTC 线束接口、TP4 | [SVG](schematic-p5.svg) · [PNG](schematic-p5.png) |
| P6 | EVT1 扩展：J3 USB-C、SW1、J5 SWD、J6 监测、采样电阻 | [SVG](schematic-p6.svg) · [PNG](schematic-p6.png) |

`schematic.pdf` 是 EasyEDA 导出的 6 页合并 PDF（为减小仓库体积做了字体子集化压缩）；`schematic-p1` 至 `schematic-p6` 是 EasyEDA 原始逐页 SVG/PNG 导出。与 Rev D 的 5 页相比，EVT1 多出 P6。

## 相对 Rev D 的改动

| 项目 | Rev D | EVT1 |
|---|---|---|
| 贴芯 NTC | RT1 在 PCB 上，手工引线 | 移除 PCB 上的 RT1 贴装，改 J4 2P PH 2.0 接口；RT1 103AT-2 线束作为板外装配项列入 BOM |
| USB-C 供电 | 无 | J3 6P USB-C，仅 5V，A5/B5 各经 5.1k 到 GND（CC1/CC2） |
| 5V 来源选择 | J1.2 直接进 F1 | SW1 选择 J3 的 `USB_5V` 或 J1 的 `DOCK_5V` 进入 `VBUS_5V` |
| SWD 接口 | 仅 J1 触点和测试点 | 增加 J5 2×5 1.27mm SWD 排针，保留 J1 |
| 电流/状态监测 | 无 | R_BAT/R_SYS/R_3V3 三个 100mΩ 串联采样，J6 2×7 排针经 1k 隔离监测 |
| 逻辑器件/网络 | 92 件 / 51 网 / 256 脚 | **113 件 / 70 网 / 321 脚**（另含 1 个板外 RT1 NTC 线束装配项） |

输入保护、反接/过放恢复、充电器配置、温控阈值等电气设计与 [Rev D](../README.md) 相同；Rev D 文档中的限制和未验证项全部继续适用。

### EVT1 新增接口与注意

- **J4 NTC 线束**：1 `NTC_SENSE`，2 `GND`。103AT-2 线束（RT1）已列入 [bom.csv](bom.csv)，由 103AT-2（C5346323）加 JST PH 2.0 2P 插头（PHR-2 + 2× SPH-002T-P0.5S，或预端接 PH2.0 2P 线束）组成，建议线长 100mm；感温头绝缘贴电芯大面。注意嘉立创标准 SMT 只贴 PCB 上的 J4，不会自动压接/预插这条板外线束，详见下文“开箱即用交付边界”。TP4 仍为 `NTC_SENSE` 高阻测试点，禁止旧治具驱动；感温线开短路、冷热启动、Q5 延迟和热滞后仍须按 Rev D 检查表实测。
- **J3 USB-C**：A9/B9 `USB_5V`，A5 `CC1`、B5 `CC2` 经 R_CC1/R_CC2 5.1k 下拉，A12/B12/7(EH) `GND`。只支持 5V 受电，无 USB 数据；USB 源仍须限流。不要接 12V 或 USB-PD 高压。
- **SW1 电源选择**：1 `USB_5V`（J3），2 `VBUS_5V`（F1 输入），3 `DOCK_5V`（J1.2）。一次只选一个 5V 来源；切换前断开外部输入，禁止 USB 与磁吸座同时接入。
- **J5 SWD**：1 `+3V3`（仅作调试器 VTref，**不是供电输入**），2 `SWDIO_PAD`，3/5/9 `GND`，4 `SWCLK_PAD`，10 `RST`，6/7/8 NC。不要通过 J5 给板子供电；工厂烧录治具按[自检固件说明](factory-test/README.md)用 TP2 作 VTref、TP3 作 GND，目标无电时保持高阻。
- **J6 监测排针**：1–12 分别经 R_T1–R_T12 1k 串到下表网络，13/14 `GND`。**只能高阻测量，严禁驱动**（尤其 I2C、STAT、TEMP_OK、ALRT，不得外加强上拉/下拉或信号源）。

| J6 脚 | 网络 | 串联电阻 | J6 脚 | 网络 | 串联电阻 |
|---|---|---|---|---|---|
| 1 | `PACK_P` | R_T1 1k | 7 | `STAT1` | R_T7 1k |
| 2 | `BAT_RAW` | R_T2 1k | 8 | `STAT2` | R_T8 1k |
| 3 | `SYS_OUT` | R_T3 1k | 9 | `I2C_SCL` | R_T9 1k |
| 4 | `SYS` | R_T4 1k | 10 | `I2C_SDA` | R_T10 1k |
| 5 | `LDO_OUT` | R_T5 1k | 11 | `TEMP_OK` | R_T11 1k |
| 6 | `+3V3` | R_T6 1k | 12 | `ALRT` | R_T12 1k |

- **串联采样电阻**：R_BAT 串在 `PACK_P`→`BAT_RAW`，R_SYS 串在 `SYS_OUT`→`SYS`，R_3V3 串在 `LDO_OUT`→`+3V3`，均为 100mΩ 0805。50mA 时压降约 5mV，测量请用高阻电压表/差分探头并计入压降，禁止短路；R_SYS/R_3V3 的压降会影响后级余量，实测时确认 U4 输入和 +3V3 仍够用。

## 装配 BOM

- [bom.csv](bom.csv)：113 个 PCB 逻辑位号 + 1 个板外 NTC 线束装配项 `RT1`，合并为 50 条装配行；`Assembly` 列区分 `SMT`、`PCB only (no part)` 和 `Harness / off-board (mates J4)`。
- `J1` 与 `TP1`–`TP9` 是 PCB 铜焊盘/测试点，**不贴件、不开钢网、不采购**；`Y1/C_X1/C_X2` 仍按 Rev D 要求先确认 E73 模块内部是否有 32.768kHz 晶振再决定贴装。
- `RT1` 是板外 NTC 线束装配项，不在 [parts.csv](parts.csv)/[nets.csv](nets.csv) 的 PCB 连接关系中；其线束组成如下：

| 项目 | 规格 |
|---|---|
| 传感器 | Semitec 103AT-2，10kΩ ±1%，B25/85 3435K，LCSC `C5346323` |
| 板端插座 | J4 JST PH 2.0 2P 立贴（已在 PCB BOM 中） |
| 线束插头 | JST PHR-2 胶壳 + 2× SPH-002T-P0.5S 端子（或等价预端接 PH2.0 2P 线束） |
| 线序/线长 | J4.1 → NTC 一脚，J4.2 → NTC 另一脚（NTC 无极性）；建议线长 100mm |
| 装配属性 | 板外线束总成，与 J4 配套；标准 SMT 不压接、不预插 |

### 开箱即用交付边界

- 嘉立创标准 PCBA/SMT 只处理 PCB 上的贴片/插件元件；J4 本身可正常 SMT，但 RT1 的 103AT-2 引线与 PH2.0 2P 插头压接、线束总成和预插 J4 属于线束加工/手工装配，标准 SMT 报价通常不包含，也不会因为 BOM 里多了一行就自动交付。
- 要在嘉立创体系内做到“开箱即用”，下单前需向嘉立创客服/嘉立创FA 确认线束加工或代采预端接 PH2.0 2P 线束，并明确要求随板发货、预插 J4（或至少随箱附带，用户免焊免压接直接插入 J4）。若只能单独购买线束，则板子到货后需自行把预端接线束插入 J4。
- 若必须一次标准 SMT 下单、完全不接受手工线束，建议另做一版把 NTC 改为 PCB 上 SMD 10k NTC（B25/85≈3435K）的板级验证版本；但它只能验证板级温控电路，不能替代贴芯 NTC 对电芯表面温度和线束开短路的验证。
- [parts.csv](parts.csv) 与 [nets.csv](nets.csv) 由 [design.py](design.py) 从 Rev D 的 `bom.csv`/`netlist.csv` 派生：

```bash
python3 running-bean/evt1/design.py
```

## 工厂自检固件

[factory-test/README.md](factory-test/README.md) 说明裸机 `evt1.hex` 的烧录和 LED 判读：上电四灯流水，随后 LED1/2/3 分别表示 LSM6DS3、SPL07-003、W25Q128 的 ID 读取通过，LED4 为结果窗常亮。该固件不测充电电流、磁吸座、Flash 写入或蓝牙；反接、深放恢复等仍须按 Rev D 专项测试。

## 验证与导出记录

- EasyEDA 专业版本地工程 `running-bean-revd-evt1`，6 页原理图；`sch_Drc.check(true, false, true)` 结果为 **0 错误 / 0 警告**，70 网 / 321 脚。
- [erc-protel2.txt](erc-protel2.txt) 是从该工程导出的 Protel2 独立网络段；`python3 running-bean/tests/check.py` 会逐脚比对 [nets.csv](nets.csv)、[parts.csv](parts.csv)、[bom.csv](bom.csv) 和该快照，并校验 EVT1 新增接口与导出文件。
- EasyEDA PCB 工程 `PCB1`：96×76mm 4 层台式验证板，4 个 Ø3.2mm 安装孔；113 个逻辑位号（J1 在 PCB 中拆为 J1A–J1D，共 116 个器件图形）、70 网，已与 `nets.csv` 逐脚比对 0 缺失 / 0 不一致；`eda.pcb_Drc.check(true, false, true)` 为 0 违规、飞线 0。`J1` 四个铜焊盘已改为 Ø1.5mm，`TP1`–`TP9` 改为 Ø1.0mm，均不开钢网；U1 天线端顶部禁布区已下延到 y=74.65mm 并重新铺铜。
- PCB 仍是 **EVT1 工厂测试板**，不是 38–39×29×12mm 产品外壳内的最终板；Gerber、BOM、CPL 已导出到 [manufacturing/](manufacturing/README.md)，但下单前仍需确认 4 层叠层/设计规则（当前规则名仍为 Two Layers Board 模板）、U1 下方走线与天线射频净空、连接器/测试点机械位置。结构装配、保护板/电芯实测和温控动态测试仍未完成；不能因 ERC 0/0 或 PCB DRC 0 就放行量产或 IP67 验证。
