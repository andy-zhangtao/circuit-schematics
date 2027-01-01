# 跑豆 Rev D · 电气验证与投板检查表

2027-01-01 · [电路与接口定义](../README.md) · [改版依据](schematic-review-34bf164.md) · [本轮网表](../netlist.csv)

**结论：Rev D 电气连接复验通过；过放恢复只在允许充电的简化保护板模型通过。** 没有实物测试，不支持电池热插拔，不放行投板。Rev C 记录见 `b4d70a3`，折叠的 Rev B 记录只作追溯。

## 已执行

- [x] 嘉立创 EDA 专业版 V4.1.128 新建本地工程 `running-bean-revd-erc`，P1 输入与充电、P2 MCU 与传感存储、P3 电池与电源、P4 接口与灯、P5 贴芯温控。分开 P2 搭接的电源短线并逐一标注 NC 后，`sch_Drc.check(true, false, true)` 返回 `[]`，**0 错误 / 0 警告**。
- [x] `sch_Netlist.getNetlist('Protel2')` 导出 95 个位号、51 网、256 个连接引脚，与设计逐脚比对差异为零。[独立网络段](../tests/erc-protel2.txt)不含器件属性。BOM 展开 92 个位号，J1 在校验工程拆为 J1A/B/C/D，U10 两单元共用封装。U2 EP=11，U3 EP=9；Q1–5 G/S/D=1/2/3，D5 和 LED K/A=1/2。
- [x] 24 个 NC：U1 的 4、8、9、10、15、18、25、28、29、30、31、36、38、40、41、42、43；U5 的 9、10、11；U6 的 7；J2 的 3、4；U9 的 1（FB 默认门限）。
- [x] 从仓库根执行 `python3 running-bean/tests/check.py`（Python 3、ngspice）：BOM/网络段、J1 几何、输入余量、温控角点和充放电模型五项通过。脚本不启动 EDA；改线后须重新导出，不得从 CSV 反向生成基准。
- [x] 工厂派生版 `running-bean-revd-evt1`（6 页）`sch_Drc.check(true, false, true)` 返回 `[]`，**0 错误 / 0 警告**，70 网 / 321 脚。`python3 running-bean/tests/check.py` 追加 4 项 EVT1 检查：113 位号 / 装配 BOM（含 RT1 线束装配项）/ 网表快照逐脚一致、`design.py` 再生一致、J3/J4/J5/J6/SW1 与监测网络、原理图导出及自检 HEX。详见 [EVT1 工厂测试板](../evt1/README.md)。

## 简化模型结果与限制

[reverse.cir](../tests/reverse.cir) 用同一 4.2 V 行为源，按 BAT 电压给 7/10.17/50.85 mA，假定温度已许可。通用 MOS、假设电容、理想开关，无真实芯片检测时序、容量、温升或保护板控制逻辑。

- 2.4 V 虚拟电芯、放电断开、包端有 100 kΩ 夹具下拉且保留单向充电通路：Rev C 约 −10 nA，Rev D 约 +10.14 mA。没有强行闭合保护开关。双向隔离对照约 2 pA。该电压仅为仿真刺激，不是实际电芯可恢复下限。
- −4.2 V 串 10 Ω 反接：两种上电顺序稳态约 8.40 µA。无外电冷反接 BAT 约 −20 mV。先供电后反接仍有约 **0.83 A 瞬态峰值**，高度依赖夹具阻抗、电容和时间步长，不是实物预测或允许值。
- 正接 3.7 V、模拟负载 5 mA：约 +45.85 mA，撤去输入后约 −5.00 mA。预偏置后接 2.7 V 模型为 +10.17 mA，不能视作支持热插拔。
- 温控按分压电阻 ±1%、RT1 阻值 ±3% 假设、3.2/3.4 V 及比较器 33 mV 筛查（8 mV 失调加整段 25 mV 迟滞）。10/17.96 kΩ 允许，5.3/27.28 kΩ、断线与短路禁止。仅是静态筛查，不含上电、封装热阻及温漂保证。输入按指定钳位值做静态计算，不是浪涌仿真。

## 定版前必须关闭

- [ ] **P0 电池端。** 选定带同口充电恢复、危险深放禁充的保护板并取得电芯规格。用可吸收电流的隔离限流模拟器配实际保护板，测过放断开后直接入座、慢上电、低温解除、重复掉电、高温漏电。记录电芯侧及 J2 电流、Q2/Q3/Q4 栅源电压、TP5/6/8、预充至正常充电转换；不允许过早大电流、持续锁断或绕过保护。独立夹具验证冷反接和预偏置反接，25°C、4.2 V 下拟以 ≤12 µA 初筛稳态，另核脉宽、能量、SOA、负压和温升。不得反插、故意过放真实锂电池。
- [ ] **P0 温控。** 电阻箱替代 RT1，双向扫阈值，覆盖开短路、异常温度冷启动、掉电、慢启动和恢复，监测 TP4、Q5.G、TS/MR、STAT 和实际充电电流。禁止区内包括涓流必须停止；正常温度恢复不得清安全超时。核实 3V3 上电时序与 Q5 关断漏电，贴芯后用独立测温对照，验证电芯规格和灌胶热滞后。探头不贴、脱落或旧 TP4 治具接入均不放行。
- [ ] **U3 与充电路径。** U3.3 在 BAT_PROT，不在约 4.5 V 的 SYS。4.2 V ±0.5% 只给出正常调节上界 4.221 V，不保证拔插波形。J2 开路、保护板切断、休眠和启动时观察 TP5、TP6、STAT1/2；U3 工作期间应在 2.5–4.5 V 内，低于下限不得信任读数，超上限需停测整改。缺电池和输入欠压均不得报满。
- [ ] **充电与热。** 用模拟器先验证设定、终止及故障指示。再在电芯规格确认、外部监温、有人值守下记录实际充电全程；测电池支路、SYS 电流、四灯与 BLE 峰值、截止和再充。验证预充 <90 min、快充阶段在 360 min 超时前完成，覆盖老化、低端输入和温度边界。超时不自动重试、不短接计时器、不直接加大充电电流。
- [ ] **输入保护。** 在无电芯、独立限流夹具测 4.75 V 弱源、5.05–5.25 V 正常带载、12 V 冷插及阶跃，核对 5.8–6.4 V 断开。分别测 TP9/7、Q1 VGS/VDS、D2 回流、AI0 与 TP2，检查反向尖峰、掉电残压和 ADC 反灌。按目标脉冲实测 U9 IN/VCC/EN 距 36 V、Q1 |VDS| 距 30 V、|VGS| 距 12 V 的余量，不能把极限当工作点。核对 10 µF 输入电容偏压、浪涌电流、F1 耐量和座端限流，超限立即停测。
- [ ] **封装与触点。** 校验工程 J1A–D、TP1–9 为通用 `Test-Point-0.5mm` 电气替身，**不能直接用作生产封装**。按[装配图](j1-contact-layout.svg)落实四个 Ø1.5 mm 金触点和 Ø1.0 mm 测试盘，均无锡膏。验证镜像、两键先行、绝缘磁铁、地先接后断、斜插和失位先断电。用无源连续性夹具先验证，禁止用带电电源针扫过 SWD。验证低速烧录和目标断电高阻。核对 U2 散热焊盘、SMA 空间、J2 线序和所有极性，再导出生产网表并重跑 ERC/PCB DRC。

## 首板验证

- [ ] 测 BLE、LED、Flash 同时工作时 U7 端压，擦写全过程 >2.7 V 并留误差余量；断电可恢复。按五豆错峰实测 30 h 和 5 分钟同步，检查 104 Hz 时间戳、重采样、掉帧及漂移。
- [ ] 核对 Y1 三件套 DNP，验证天线净空、I²C、双击唤醒、腰豆通气及其余四颗的传感器孔保护。无电芯测温时不允许无人值守充电。

---

<details>
<summary>历史：Rev B ERC / 静态检查表（已被 Rev C 替代）</summary>

- 日期：2026-12-30
- 状态：保护子电路（29 器件）和整板 66 器件均已在 EasyEDA 专业版测试工程跑通 ERC/网表（均 0 error / 0 warning，见 [eda-run-result.md](eda-run-result.md)）；尚未画 PCB。
- 关联：[schematic.svg](../schematic.svg)、[netlist.csv](../netlist.csv)、[bom.csv](../bom.csv)、[eda-run-result.md](eda-run-result.md)

## 1. 电源与保护

| 检查项 | 期望 | 状态 |
| --- | --- | --- |
| J1 触点布局 | 1 SWDIO (0,0) / 2 VBUS (5,0) / 3 GND (5,3.5) / 4 SWCLK (2.5,6) mm；不对称布局，见 docs/j1-contact-layout.svg | 已定义；结构待确认 |
| 磁吸反插 | 绕包围盒中心 (2.5,3.0) 180° 旋转后无焊盘重合（最近中心距 2.5mm）；M1 N (-3,0.5) / M2 S (8,3) 非对称磁铁，色块按 2×2mm 比例绘制；外壳在 (2.5,3.0) 做 Ø2mm 定位柱/孔强制旋转中心；pogo pin 按布局图布置 | 已定义；定位柱/外壳/公差待结构确认 |
| VBUS 输入保护 | J1.2 → F1 PTC 200mA/12V → Q1 P-MOS（D5 10V G-S 钳位）→ VBUS_PROT → U9 NCP361 OVP（IN=VBUS_PROT / OUT=VBUS_SAFE / EN#=GND / FLAG#=OVP_FLAG，R_FLAG 100k 上拉到 VBUS_SAFE；C_OVP_IN/C_OVP_OUT 1µF/50V）→ VBUS_SAFE → D2 5V ESD → U8 MCP1703T-5002E/DB 5V LDO → VBUS_IN → TP4054 | 已画入；5V 压差、12V 误插 OVP、FLAG#、D2/D5 钳位和温升待实测；14V 持续超出 F1 12V 额定 |
| Q1/Q2 方向 | AO3401A SOT-23 pin1=G / pin2=S / pin3=D；体二极管 D→S；Q1 G 经 R_G1 100k、Q2 G 经 R_G2 100k 到 GND；Q1 G-S 并 D5 BZT52C10（pin1 阴极=VBUS_PROT（Q1 S / OVP 输入），pin2 阳极=Q1_GATE） | 符号脚位已在 EasyEDA 保护子电路工程核对；PCB 封装待复核 |
| TP4054 VCC | 4.0–6.0V（绝对最大 7V）；U8 输出最高 5V；首板实测 VBUS_PROT、VBUS_SAFE、VBUS_IN（50mA 时 ≥4.0V，建议 ≥4.3–4.4V）、PTC 压降、U8 压差/温升和充电电流 | 待实测 |
| 电池反接保护 | J2.1 BAT_RAW → Q2 P-MOS → BAT_PROT → U2.3/U3.2/U3.3/U4.3 | 已画入原理图/网表 |
| 电池保护板 | 外购电池必须带保护板；PCB 丝印标 + / - | 待电池样品确认 |
| VBUS_DET | VBUS_IN 100k/100k 分压 + 100nF → U1.7 AI0；ADC 阈值建议 1.5V | 已改，不用数字 GPIO |
| 低压截止 | 实测 XC6206 压差和 W25Q 2.7V 最低电压；必要时固件提前截止或换 LDO | 待首板测试 |

## 2. 器件引脚与去耦

| 器件 | 检查项 | 状态 |
| --- | --- | --- |
| U1 E73-2G4M08S1C | 19/23 接 +3V3；5/21/24/27 接 GND；VBS=GND、DCH=NC；去耦 C_M1 10µF + C_M2 100nF | 已在整板工程 ERC 核对；未用脚已加 no-connect |
| U2 TP4054 | 1 CHRG、2 GND、3 BAT、4 VCC=VBUS_IN、5 PROG；VCC 10µF+100nF，BAT 10µF；Rprog 20kΩ（约 50mA） | 已画 |
| D5 BZT52C10 | Q1 G-S 10V 稳压管，SOD-123；pin1 阴极=VBUS_PROT（Q1 S / OVP 输入），pin2 阳极=Q1_GATE（Q1 G）；12V 输入时把 Q1 VGS 限制在约 −10V | 符号/网表已在 EasyEDA 保护子电路工程核对；PCB 封装待复核 |
| U9 NCP361SNT1G | TSOP-5-1.5mm：1 IN=VBUS_PROT、2 GND、3 EN#=GND、4 FLAG#=OVP_FLAG（R_FLAG 100k 上拉到 VBUS_SAFE）、5 OUT=VBUS_SAFE；C_OVP_IN/C_OVP_OUT 1µF/50V 靠近 U9 | 符号/网表已在 EasyEDA 保护子电路工程核对；PCB 封装待复核 |
| U3 MAX17048 | 1 CTG=GND、2 CELL=BAT_PROT、3 VDD=BAT_PROT、4 GND、5 ALRT、6 QSTRT=GND、7 SCL、8 SDA、EP=GND；VDD 100nF | 已画 |
| U4 XC6206 | 1 VSS=GND、2 VOUT=+3V3、3 VIN=BAT_PROT；输入 10µF，输出 10µF + 100nF | 已画 |
| U8 MCP1703T-5002E/DB | SOT-223-3：1 VIN=VBUS_SAFE、2 GND、3 VOUT=VBUS_IN、4 GND(tab)；输入 C_U8_IN 10µF/25V（接 VBUS_SAFE），输出 C_U8_OUT1 10µF + C_U8_OUT2 100nF，均靠近 U8；按 LCEDA 符号核对 | 符号/网表已在 EasyEDA 保护子电路工程核对；PCB 封装待复核 |
| U5 LSM6DS3TR-C | 1/2/3 GND；4 INT1；5 VDDIO；6/7 GND；8 VDD；9 INT2=NC；10/11 NC；12 CS=+3V3；13 SCL；14 SDA；VDD/VDDIO 100nF | 已画 |
| U6 SPL07-003 | 1 VDDIO、2 SCL、3 GND、4 SDA、5 SDO=GND、6 CSB=+3V3、7 NC、8/9 GND、10 VDD；VDD 100nF+1µF | 已画；封装必须为 SMD-10P 2.0×2.0mm |
| U7 W25Q128JVSIQ | 1 /CS、2 DO、3 /WP、4 GND、5 DI、6 CLK、7 /HOLD、8 VCC；WP/HOLD/CS 10k 上拉；VCC 100nF+1µF | 已画 |
| Y1 32.768kHz | XL1/XL2；C_X1/C_X2 22pF；首板拆模块确认是否内置；内置则 Y1/C_X1/C_X2 DNP | 待首板确认 |

## 3. 信号与网络

| 检查项 | 期望 | 状态 |
| --- | --- | --- |
| I2C 地址 | MAX17048 0x36、LSM6DS3TR-C 0x6A、SPL07-003 0x76，无冲突 | 已核对 |
| I2C 上拉 | SDA/SCL 各 4.7k 到 +3V3 | 已画 |
| SWD | J1.1/4 经 100Ω 到 U1.37/39；D3/D4 BAT54S 轨钳位：pin1=GND、pin2=+3V3、pin3=SWD，约 -0.3V / VDD+0.4V max；非 IEC ESD 管；断电烧录可能反向供电 | 已画；ESD/信号完整性/反向供电待实测 |
| Flash SPI | CS/SCK/MOSI/MISO 对应 U1.32/33/34/35；CS/WP/HOLD 10k 上拉 | 已画 |
| LED | 4 路各 330Ω 限流，绿色 0603 C7470862，Vf 2.3–2.8V，约 1.5–3.0mA/路 | 已定；导光柱亮度首板确认 |
| 未用引脚 | U1 未用引脚悬空（含 P0.15/pin28、P0.17/pin30）；U5 INT2/10/11 NC；U6.7 NC；U7 无未用 | 已标注 |
| 网络名一致性 | `VBUS_5V`、`VBUS_FUSED`、`VBUS_PROT`、`VBUS_SAFE`、`VBUS_IN`、`OVP_FLAG`、`BAT_RAW`、`BAT_PROT`、`+3V3`、`GND` 在原理图/网表/BOM 中一致；`R_VBUS2.2` 已接 GND | 已检查 |

## 4. EasyEDA 工程运行情况与仍需完成项

- 保护子电路（29 器件）已在 `running-bean-protection` 测试工程跑通 ERC/网表（0 error / 0 warning，18 网络 / 72 引脚），结果见 [eda-run-result.md](eda-run-result.md)。
- 整板 66 器件已在 `running-bean-board-erc2` 测试工程（4 页：P1/P3/P4/P5）跑通 ERC/网表（0 error / 0 warning，40 网络 / 197 引脚），与 `netlist.csv` 排除 J1、TP1 后逐脚一致；J1_TEST 为 ERC 夹具，不在 BOM/PCB。
- 整板工程已给 24 个有意悬空引脚加 no-connect 标记：U1 4/6/8/9/10/15/18/25/28/29/30/31/36/38/40/41/42/43，U5 9/10/11，U6 7，J2 3/4。U5.9 INT2 当前不用，后续如需第二路中断要改接；J2.3/4 若结构要求固定脚接地应在画 PCB 前改接 GND。
- 在整板工程中复核 Q1/Q2 P-MOS 的 G/S/D 脚位（SOT-23 pin1=G / pin2=S / pin3=D）和体二极管 D→S；复核 U8 SOT-223-3（1=VIN / 2=GND / 3=VOUT / 4=GND tab）、U9 TSOP-5（1=IN / 2=GND / 3=EN# / 4=FLAG# / 5=OUT）、D3/D4 SOT-23（1=阳极 / 2=阴极 / 3=公共端）和 D5 SOD-123（1=阴极 / 2=阳极）方向；画 PCB 时再核对封装焊盘。
- 核对 Y1/C_X1/C_X2 的封装和负载电容。
- 核对 J1 不对称触点、M1/M2 磁极、外壳 Ø2mm 定位柱/孔、开孔和公差；核对天线净空、电池/磁铁位置。
- 生成 PCB 前完成首板专项测试计划：电池反接、低压截止、Q1 后 VBUS_PROT、U9 后 VBUS_SAFE、U8 后 VBUS_IN（50mA ≥4.0V，建议 ≥4.3–4.4V）、U9 OVP 5V 压降与 12V 误插（VBUS_SAFE≈0V、OVP_FLAG 低、D2/U8/PTC/U9 温升）、D5 对 Q1 VGS 的钳位（12V 时约 −10V）、C_OVP_IN/OUT 与 C_U8_IN/OUT 稳定性、D3/D4 BAT54S 钳位与断电反向供电、32.768kHz 内置确认、LED 亮度、磁吸反插、无电池仅 USB 供电。

</details>
