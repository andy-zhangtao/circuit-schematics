# 跑豆 Rev B 历史记录 · EasyEDA 专业版运行结果

> 本文及其中的 BOM、网表对照只针对 `34bf164`。当前 Rev C 已改用 BQ25185，见[本轮 ERC 与电气验证记录](erc-checklist.md)。不要用下列测试夹具或接线生成 Rev C PCB。

- 日期：2026-12-31
- 工具：嘉立创 EDA 专业版 V4.1.128（半离线模式 `HALF_OFFLINE`）
- 工程：本地工程 `running-bean-protection`（保护子电路，P1）和 `running-bean-board-erc2`（整板，P1/P3/P4/P5）
- 运行内容：保护子电路与整板原理图 ERC、Protel2 网表导出、仿真网表/模型可用性检查

## 1. 覆盖范围与测试夹具

本工程只覆盖输入保护、OVP、电池反接保护、充电和 SWD 钳位子电路，共 **29 个器件**，不是整板 66 器件（不含 J1 结构焊盘和 TP1 测试点）全量原理图。

为了跑 ERC，测试工程中使用以下夹具替代品，**不在跑豆 BOM 中**：

| 位号 | 测试工程器件 | 用途 |
| --- | --- | --- |
| J1_TEST | XH2.54-4（C9900012082） | 代替 4 触点磁吸焊盘 J1：1 SWDIO_PAD、2 VBUS_5V、3 GND、4 SWCLK_PAD |
| J2_TEST | A2502-WV02（C9900002556） | 代替电池连接器 J2：1 BAT_RAW、2 GND |
| J3_TEST | A2502-WV02（C9900002556） | 代替 nRF52840 侧 SWD 端点：1 SWDIO_MCU、2 SWCLK_MCU |
| R_LOAD | 10k（C25804） | TP4054 输出/负载占位，不在 BOM |

除上述夹具外，其余器件的 LCSC 编号、型号和封装与 `bom.csv` 一致。

## 2. 器件与脚位核对

| 位号 | 型号 | LCSC | 封装 | 符号脚位 / 网表连接 |
| --- | --- | --- | --- | --- |
| U8 | MCP1703T-5002E/DB | C622648 | SOT-223-3 | 1 VIN=VBUS_SAFE，2 GND，3 VOUT=VBUS_IN，4 GND(tab) |
| U9 | NCP361SNT1G | C233714 | TSOP-5-1.5mm | 1 IN=VBUS_PROT，2 GND，3 EN#=GND，4 FLAG#=OVP_FLAG，5 OUT=VBUS_SAFE；内部 PMOS OVP，5.675V typ 阈值，600mA max |
| R_FLAG | 100k | C25803 | R0603 | 1 OVP_FLAG，2 VBUS_SAFE；NCP361 FLAG# 开漏上拉 |
| C_OVP_IN | 1µF 50V | C15849 | C0603 | 1 VBUS_PROT，2 GND；靠近 U9 IN |
| C_OVP_OUT | 1µF 50V | C15849 | C0603 | 1 VBUS_SAFE，2 GND；靠近 U9 OUT |
| Q1 | AO3401A | C15127 | SOT-23 | 1 G=Q1_GATE，2 S=VBUS_PROT，3 D=VBUS_FUSED |
| D5 | BZT52C10 | C707140 | SOD-123 | 1 阴极=VBUS_PROT（Q1 S / OVP 输入），2 阳极=Q1_GATE（Q1 G）；Q1 G-S 10V 钳位 |
| Q2 | AO3401A | C15127 | SOT-23 | 1 G=Q2_GATE，2 S=BAT_PROT，3 D=BAT_RAW |
| D3 | BAT54S | C7420333 | SOT-23 | 1 阳极=GND，2 阴极=+3V3，3 公共端=SWDIO_PAD |
| D4 | BAT54S | C7420333 | SOT-23 | 1 阳极=GND，2 阴极=+3V3，3 公共端=SWCLK_PAD |
| F1 | 0603L020/12XR | C7472525 | F0603 | 1 VBUS_5V，2 VBUS_FUSED |
| D2 | PESD5V0S1BL,315 | C84374 | SOD-882 | 1 VBUS_SAFE，2 GND；接在 OVP 输出，保护 U8 输入 |
| U2 | TP4054 | C382138 | SOT-23-5 | 1 CHRG，2 GND，3 BAT_PROT，4 VBUS_IN，5 PROG |
| C_U8_IN | 10µF 25V | C15850 | C0805 | 1 VBUS_SAFE，2 GND |
| C_U8_OUT1 | 10µF 16V | C1713 | C0805 | 1 VBUS_IN，2 GND |
| C_U8_OUT2 | 100nF 50V | C307348 | C0603 | 1 VBUS_IN，2 GND |
| C_U2_BAT | 10µF 16V | C1713 | C0805 | 1 BAT_PROT，2 GND |
| C_U2_VCC1 | 10µF 16V | C1713 | C0805 | 1 VBUS_IN，2 GND |
| C_U2_VCC2 | 100nF 50V | C307348 | C0603 | 1 VBUS_IN，2 GND |
| R_PROG | 20k | C4184 | R0603 | 1 PROG，2 GND；设置约 50mA 充电电流 |
| R_G1 / R_G2 / R_CHRG | 100k | C25803 | R0603 | R_G1：1 Q1_GATE、2 GND；R_G2：1 Q2_GATE、2 GND；R_CHRG：1 +3V3、2 CHRG |
| R_SWDIO / R_SWCLK | 100Ω | C22775 | R0603 | R_SWDIO：1 SWDIO_PAD、2 SWDIO_MCU；R_SWCLK：1 SWCLK_PAD、2 SWCLK_MCU |

说明：LCEDA 的 BAT54S 符号把 pin1/pin2 显示为 K1/K2、pin3 显示为 A，但网表按 pin number 连接；实际连接 1=GND、2=+3V3、3=SWD，与 BAT54S 手册的“pin1 阳极、pin2 阴极、pin3 公共端”一致。

## 3. ERC 结果

调用：`sch_Drc.check(true, false, true)`

结果：

```json
[]
```

- **0 error**
- **0 warning**

最终已消除单引脚网络、`+3V3` 网络标签离网格、Q1 属性匹配和 U9 FLAG# 悬空警告（FLAG# 经 R_FLAG 100k 上拉到 VBUS_SAFE）。

## 4. 网表结果（Protel2）

调用：`sch_Netlist.getNetlist('Protel2')`，共 18 个网络、72 个引脚，连接与 `netlist.csv` 保护子电路一致：

| 网络 | 引脚 |
| --- | --- |
| VBUS_5V | F1-1 J1_TEST-2 |
| VBUS_FUSED | F1-2 Q1-3 |
| VBUS_PROT | Q1-2 D5-1 U9-1 C_OVP_IN-1 |
| VBUS_SAFE | U9-5 C_OVP_OUT-1 D2-1 U8-1 C_U8_IN-1 R_FLAG-2 |
| VBUS_IN | U8-3 C_U8_OUT1-1 C_U8_OUT2-1 U2-4 R_LOAD-1 C_U2_VCC1-1 C_U2_VCC2-1 |
| GND | D2-2 U8-2 U8-4 C_U8_IN-2 C_U8_OUT1-2 C_U8_OUT2-2 U2-2 R_PROG-2 R_G1-2 D3-1 D4-1 R_LOAD-2 R_G2-2 C_U2_BAT-2 C_U2_VCC1-2 C_U2_VCC2-2 J1_TEST-3 J2_TEST-2 U9-2 U9-3 C_OVP_IN-2 C_OVP_OUT-2 |
| BAT_RAW | Q2-3 J2_TEST-1 |
| BAT_PROT | U2-3 Q2-2 C_U2_BAT-1 |
| CHRG | U2-1 R_CHRG-2 |
| PROG | U2-5 R_PROG-1 |
| Q1_GATE | Q1-1 R_G1-1 D5-2 |
| Q2_GATE | Q2-1 R_G2-1 |
| +3V3 | D3-2 D4-2 R_CHRG-1 |
| SWDIO_PAD | D3-3 R_SWDIO-1 J1_TEST-1 |
| SWDIO_MCU | R_SWDIO-2 J3_TEST-1 |
| SWCLK_PAD | D4-3 R_SWCLK-1 J1_TEST-4 |
| SWCLK_MCU | R_SWCLK-2 J3_TEST-2 |
| OVP_FLAG | U9-4 R_FLAG-1 |

关键确认：

- `VBUS_FUSED` 只连接 `F1-2`、`Q1-3`；Q1 在 OVP 前，反接时保护 U9。
- `VBUS_PROT` 只连接 `Q1-2`、`D5-1`、`U9-1`、`C_OVP_IN-1`；D5 阴极接 Q1 源极 / OVP 输入，阳极接 `Q1_GATE`，12V 输入时把 Q1 VGS 限制在约 −10V。
- `VBUS_SAFE` 连接 `U9-5`、`C_OVP_OUT-1`、`D2-1`、`U8-1`、`C_U8_IN-1`、`R_FLAG-2`；12V 误插时 U9 在约 0.7–1.5µs 内断开，D2/U8 不再承受 12V。
- `U9-2`、`U9-3` 都接 `GND`，EN# 低电平使能；`U9-4` 接 `OVP_FLAG`，由 R_FLAG 100k 上拉到 `VBUS_SAFE`。
- `U8-3` 输出 `VBUS_IN`，接 `U2-4`、`C_U8_OUT1-1`、`C_U8_OUT2-1`、`R_LOAD-1`、`C_U2_VCC1-1`、`C_U2_VCC2-1`。
- `U8-2` 与 `U8-4` 都接 `GND`。
- `D3/D4` 的 pin2 接 `+3V3`，pin1 接 `GND`，pin3 分别接 `SWDIO_PAD` / `SWCLK_PAD`。
- `BAT_PROT` 与 `GND` 未短接，`Q2-2` 接 `BAT_PROT`，`Q2-3` 接 `BAT_RAW`。

## 5. 仿真检查结果

- 当前 EasyEDA 专业版 MCP 的 `eda.sch_Netlist` 只暴露 `getNetlist` / `setNetlist`，没有可用的仿真网表接口；在测试工程 `running-bean-sim` 中也未能取得可运行的仿真网表（返回 null）。
- EasyEDA 本地仿真模型库只有通用模型（`MOS P E`、`Diode`、`Zener`、`Battery`、`Resistor` 等），缺少本设计关键器件的厂商 SPICE 模型：NCP361、MCP1703、AO3401A、PESD5V0S1BL、BAT54S、TP4054、XC6206 等。
- 因此本次 **没有得到 EasyEDA 的 DC/瞬态仿真结果**，不能据此宣称 OVP 阈值/响应、压差、钳位或温升已通过仿真验证。

建议验证方式：

1. 首板按 `README.md` 第 6 节测试项实测：5V 时 `VBUS_PROT`、`VBUS_SAFE`、`VBUS_IN` 和 50mA 充电电流，`VBUS_IN ≥ 4.0V`（建议 ≥4.3–4.4V）、U8 压差；12V 误插时 `VBUS_SAFE≈0V`、`OVP_FLAG` 拉低、D2/U8 不发热，记录 PTC/Q1/U9 温升和 D5 对 Q1 VGS 的钳位（约 −10V）；C_OVP_IN/OUT 与 C_U8_IN/OUT 稳定性。
2. 需要仿真时，用厂商 SPICE 模型在 ngspice 等等效工具中单独搭建保护子电路（至少包含 Q1 体二极管/导通、NCP361 OVP 开关、MCP1703 压差、BAT54S 反向钳位、TP4054 输入电流负载）。
3. D3/D4 的 BAT54S 钳位、断电反向供电和 ESD 能力仍需实测确认；14V 持续误插超出 F1 12V 额定，不纳入本版保证。

## 6. 保护子电路结论

- 保护子电路在 EasyEDA 专业版中 **ERC 0 error / 0 warning**，Protel2 网表与设计网表一致（29 个器件、18 个网络、72 个引脚）。
- 未覆盖：PCB 布局/DRC、封装 3D/装配、热和瞬态仿真。
- 画 PCB 前仍需复核 PCB 封装焊盘脚位；测试夹具 J1_TEST/J2_TEST/J3_TEST/R_LOAD 不应进入 BOM。

## 7. 整板 66 器件 ERC（running-bean-board-erc2）

### 7.1 工程与夹具

- 工程：本地工程 `running-bean-board-erc2`，原理图 `Schematic1`，共 4 页：`P1`（U1 + J1_TEST）、`P3`（22 个器件）、`P4`（21 个电容）、`P5`（22 个器件）；`P2` 为早期单页密集布局失败页，重建时已删除。
- 板载器件：**66 个**（`bom.csv` 68 个位号去掉 J1 结构焊盘和 TP1 测试点）；不含 J1、TP1。
- 测试夹具：`P1` 上放置 `J1_TEST`（XH2.54-4，C9900012082），1=SWDIO_PAD、2=VBUS_5V、3=GND、4=SWCLK_PAD；`Add into BOM=no`、`Convert to PCB=no`，只用于 ERC 闭合 J1 触点网络，不进入 BOM/PCB。
- 整板工程用到的器件库：Q1/Q2 使用 `AO3401A_C15127`（C15127，AOS，SOT-23），U9 使用 `NCP361SNT1G`（C233714），U8 使用 `MCP1703T-5002E/DB`（C622648），其余与 `bom.csv` 一致。

### 7.2 ERC 结果

调用：`sch_Drc.check(true, false, true)`（检查全部页）

结果：

```json
[]
```

- **0 error**
- **0 warning**

已消除的警告及处理方式：

| 原警告 | 原因 | 处理 |
| --- | --- | --- |
| `warn/SHOWDANDLING` | 整板工程不含 J1，`VBUS_5V` 只剩 F1.1 单引脚 | 加 `J1_TEST` 夹具（pin2 接 `VBUS_5V`） |
| `warn/NETOBJECTONGRID` ×2 | D3/D4 的 BAT54S pin2（`+3V3`）符号脚位 x=336/556，网络标签落在 306/526 非 5 网格 | 删除旧标签，在 x=340/560 重新放置 `+3V3` 标签并用短线接回 pin2 |
| `warn/ATTRMATCHCODE` | Q1/Q2 原用 `AO3401A_P` 器件，缺少与 C15127 匹配的厂商/型号属性 | 替换为 `AO3401A_C15127` 器件并恢复 G/S/D 标签 |
| `warn/CHECKFLOATPIN`（24 引脚） | 未用引脚/机械脚未加无连接标记 | 给下列 24 个有意悬空引脚加 EasyEDA no-connect 标记 |

24 个有意 no-connect 引脚：

- U1：4、6、8、9、10、15、18、25、28、29、30、31、36、38、40、41、42、43（其中 29/31 为 D-/D+，25 为 DCH，41/43 为 NF1/NF2；整板不使用 USB/NFC，DCH 按模块侧不接）
- U5：9（INT2）、10、11（NC）
- U6：7（NC）
- J2：3、4（连接器机械固定脚）

说明：U5.9 INT2 当前不用，若后续需要第二路中断/唤醒，应在改板时取消 no-connect 并接入 MCU；J2.3/4 若结构要求固定脚接 GND，应在画 PCB 前改接 GND。

### 7.3 网表结果（Protel2）

调用：`sch_Netlist.getNetlist('Protel2')`，共 **40 个网络、197 个引脚**（J1_TEST 因 `Convert to PCB=no` 不出现在 PCB 网表）。与 `netlist.csv` 对比：`netlist.csv` 含 J1（4 引脚）和 TP1（1 引脚），排除 J1、TP1 后 40 个网络、197 个引脚逐脚一致。

| 网络 | 引脚数 | 引脚 |
| --- | --- | --- |
| VBUS_5V | 1 | F1.1（J1.2 由 J1_TEST.2 闭合） |
| VBUS_FUSED | 2 | F1.2 Q1.3 |
| VBUS_PROT | 4 | Q1.2 D5.1 U9.1 C_OVP_IN.1 |
| VBUS_SAFE | 6 | U9.5 C_OVP_OUT.1 D2.1 U8.1 C_U8_IN.1 R_FLAG.2 |
| VBUS_IN | 7 | U8.3 U2.4 R_VBUS1.1 C_U2_VCC1.1 C_U2_VCC2.1 C_U8_OUT1.1 C_U8_OUT2.1 |
| BAT_RAW | 2 | J2.1 Q2.3 |
| BAT_PROT | 8 | Q2.2 U2.3 C_U2_BAT.1 U3.2 U3.3 C_U3_VDD.1 U4.3 C_U4_IN.1 |
| +3V3 | 31 | D3.2 D4.2 U1.19 U1.23 C_M1.1 C_M2.1 U4.2 C_U4_OUT1.1 C_U4_OUT2.1 U5.5 C_U5_VDDIO.1 U5.8 C_U5_VDD.1 U5.12 U6.1 C_U6_VDDIO.1 U6.6 U6.10 C_U6_VDD2.1 C_U6_VDD1.1 U7.8 C_U7_VCC1.1 C_U7_VCC2.1 R_CHRG.1 R_ALRT.1 R_RST.1 R_I2C1.1 R_I2C2.1 R_CS.1 R_WP.1 R_HOLD.1 |
| GND | 60 | D2.2 D3.1 D4.1 U1.5 U1.21 U1.24 U1.27 U2.2 C_U2_VCC1.2 C_U2_VCC2.2 C_U2_BAT.2 U3.1 U3.4 U3.6 U3.9(EP) C_U3_VDD.2 U4.1 C_U4_IN.2 U8.2 U8.4 C_U4_OUT1.2 C_U4_OUT2.2 C_M1.2 C_M2.2 C_U8_IN.2 C_U8_OUT1.2 C_U8_OUT2.2 U5.1 U5.2 U5.3 U5.6 U5.7 C_U5_VDDIO.2 C_U5_VDD.2 U6.3 U6.5 U6.8 U6.9 C_U6_VDDIO.2 C_U6_VDD2.2 C_U6_VDD1.2 U7.4 C_U7_VCC1.2 C_U7_VCC2.2 R_G1.2 R_G2.2 R_PROG.2 R_VBUS2.2 C_VBUS_DET.2 C_X1.2 C_X2.2 LED1.1(K) LED2.1(K) LED3.1(K) LED4.1(K) U9.2 U9.3 C_OVP_IN.2 C_OVP_OUT.2 J2.2 |
| VBUS_DET | 4 | U1.7 R_VBUS1.2 R_VBUS2.1 C_VBUS_DET.1 |
| I2C_SDA | 5 | U1.12 U3.8 U5.14 U6.4 R_I2C1.2 |
| I2C_SCL | 5 | U1.14 U3.7 U5.13 U6.2 R_I2C2.2 |
| XTAL1 | 3 | U1.11 Y1.1 C_X1.1 |
| XTAL2 | 3 | U1.13 Y1.2 C_X2.1 |
| CHRG | 3 | U2.1 U1.2 R_CHRG.2 |
| ALRT | 3 | U3.5 U1.22 R_ALRT.2 |
| RST | 2 | U1.26 R_RST.2（TP1.1 不在整板工程） |
| IMU_INT1 | 2 | U5.4 U1.17 |
| FLASH_CS | 3 | U1.32 U7.1 R_CS.2 |
| FLASH_WP | 2 | U7.3 R_WP.2 |
| FLASH_HOLD | 2 | U7.7 R_HOLD.2 |
| FLASH_SCK | 2 | U1.33 U7.6 |
| FLASH_MOSI | 2 | U1.34 U7.5 |
| FLASH_MISO | 2 | U1.35 U7.2 |
| SWDIO_PAD | 2 | D3.3 R_SWDIO.1（J1.1 由 J1_TEST.1 闭合） |
| SWDIO | 2 | R_SWDIO.2 U1.37 |
| SWCLK_PAD | 2 | D4.3 R_SWCLK.1（J1.4 由 J1_TEST.4 闭合） |
| SWCLK | 2 | R_SWCLK.2 U1.39 |
| LED1 | 2 | U1.16 R_LED1.1 |
| LED2 | 2 | U1.20 R_LED2.1 |
| LED3 | 2 | U1.3 R_LED3.1 |
| LED4 | 2 | U1.1 R_LED4.1 |
| LED1_A | 2 | R_LED1.2 LED1.2 |
| LED2_A | 2 | R_LED2.2 LED2.2 |
| LED3_A | 2 | R_LED3.2 LED3.2 |
| LED4_A | 2 | R_LED4.2 LED4.2 |
| Q1_GATE | 3 | Q1.1 D5.2 R_G1.1 |
| Q2_GATE | 2 | Q2.1 R_G2.1 |
| OVP_FLAG | 2 | U9.4 R_FLAG.1 |
| PROG | 2 | U2.5 R_PROG.1 |

关键确认：

- 整板 66 器件网络与 `netlist.csv` 一致；`VBUS_SAFE` 仍只连接 U9.5、C_OVP_OUT.1、D2.1、U8.1、C_U8_IN.1、R_FLAG.2，OVP 在 D2/U8 之前。
- `GND` 共 60 引脚，U9.2/U9.3 都在 GND，C_OVP_IN/C_OVP_OUT 地回流已接；没有把 `+3V3`、`BAT_PROT`、`VBUS_IN` 等网络误合并。
- `BAT_PROT` 与 `GND` 未短接，Q2.2 接 `BAT_PROT`、Q2.3 接 `BAT_RAW`。
- 整板工程中 Q1/Q2 脚位按 SOT-23 pin1=G、pin2=S、pin3=D 核对；U8 pin4（tab）接 GND，U9 pin3（EN#）接 GND，D3/D4 pin2 接 `+3V3`。

### 7.4 整板结论与未覆盖项

- 整板 66 器件原理图在 EasyEDA 专业版中 **ERC 0 error / 0 warning**，Protel2 网表 40 网络 / 197 引脚，与 `netlist.csv`（排除 J1、TP1）一致。
- 仍未覆盖：PCB 布局/DRC、封装焊盘与 3D/装配核对、热和瞬态仿真、首板实测。
- 本工程只验证原理图连通性；J1_TEST 是 ERC 夹具，不在 BOM/PCB。画 PCB 前仍需在 PCB 工程中复核封装脚位，并保留 U1 未用脚、U5 INT2/NC、U6 NC、J2 机械脚的 no-connect/接法决定。
