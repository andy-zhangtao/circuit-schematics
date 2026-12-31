# 跑豆（Running Bean）原理图初稿 Rev B

- 状态：Rev B 原理图初稿；已补网表和 ERC 静态检查表；保护子电路（29 器件）和整板 66 器件均已在 EasyEDA 专业版跑通 ERC/网表（均 0 error / 0 warning，见 [docs/eda-run-result.md](docs/eda-run-result.md)），尚未画 PCB
- 日期：2026-12-30
- 依据：[docs/requirements-and-decisions.md](docs/requirements-and-decisions.md)
- 原理图：[schematic.svg](schematic.svg) · [schematic.pdf](schematic.pdf) · [schematic.png](schematic.png) · J1 触点布局：[docs/j1-contact-layout.svg](docs/j1-contact-layout.svg)
- BOM：[bom.csv](bom.csv) · 网表：[netlist.csv](netlist.csv) · ERC 检查：[docs/erc-checklist.md](docs/erc-checklist.md) · EasyEDA 运行结果：[docs/eda-run-result.md](docs/eda-run-result.md)

## 1. 方案摘要

- 5 颗豆子同板同 BOM；2 颗下肢（鞋/大腿）+ 2 颗手臂 + 1 颗腰。
- 只有腰豆使用气压计；5 颗都贴 SPL07-003，其他 4 颗灌胶时保护传感器孔。
- 主控：E73-2G4M08S1C（nRF52840，陶瓷天线）。
- IMU：LSM6DS3TR-C；气压计：SPL07-003；存储：W25Q128JVSIQ 16MB。
- 充电：TP4054，Rprog 20kΩ / 约 50mA（首板默认；实测 `VBUS_IN` 余量后再决定是否改 10kΩ/100mA）；电量计：MAX17048G+T10。
- 稳压：XC6206P332MR-G，3.3V。
- 电池：1S 3.7V 250mAh 带保护板，兼容 502030；1.25mm 2P 端子线。
- 指示：4 颗绿色 0603 LED（C7470862，Vf 2.3–2.8V）+ 330Ω 限流 + 分段导光柱/导光条，显示 4 格电量；精确百分比看 App。
- 接口：4 触点磁吸 PCB 镀金焊盘，采用**不对称触点布局**（1 SWDIO / 2 VBUS / 3 GND / 4 SWCLK）+ 非对称磁铁；详见 [docs/j1-contact-layout.svg](docs/j1-contact-layout.svg)。
- 输入保护：F1 PTC 200mA/12V → Q1 P-MOS 反接保护（D5 10V G-S 钳位）→ U9 NCP361 OVP → D2 5V ESD → U8 MCP1703T-5002E/DB 5V LDO → `VBUS_IN` → TP4054。
- 电池反接保护：Q2 P-MOS，`BAT_RAW` → Q2 → `BAT_PROT` → TP4054 BAT、MAX17048、XC6206。
- 无马达、无按键、无霍尔；IMU 双击唤醒，连续敲击 5 次复位。

## 2. 总体框图

```text
J1 4 触点磁吸焊盘（不对称布局）
  1 SWDIO_PAD ─ D3 BAT54S 轨钳位 ─ R 100Ω ─ SWDIO (U1.37)
  2 VBUS_5V ─ F1 PTC ─ Q1 P-MOS ─ VBUS_PROT ─ U9 NCP361 OVP ─ VBUS_SAFE ─ D2 ESD ─ U8 5V LDO ─ VBUS_IN ─ U2 TP4054
  3 GND
  4 SWCLK_PAD ─ D4 BAT54S 轨钳位 ─ R 100Ω ─ SWCLK (U1.39)

J2 1.25mm 2P 电池
  1 BAT_RAW ─ Q2 P-MOS（反接保护）─ BAT_PROT ─ U2.3 BAT
                                               ├─ U3 MAX17048（电量计）
                                               └─ U4 XC6206 ─ +3V3
  2 GND

+3V3 ─ U1 E73-2G4M08S1C（nRF52840）
       ├─ Y1 32.768kHz 外接晶振（首板拆模块确认；若模块内置则 DNP）
       ├─ U5 LSM6DS3TR-C（I2C 0x6A，INT1 → P1.09）
       ├─ U6 SPL07-003（I2C 0x76，仅腰豆使用）
       ├─ U7 W25Q128JVSIQ（SPI 16MB）
       ├─ U3 MAX17048（I2C 0x36，ALRT → P0.07）
       ├─ 4 颗 LED（P0.08 / P0.12 / P0.03 / P1.11）
       └─ VBUS_DET（AI0 ADC，建议阈值 1.5V）、CHRG（P1.10）、RST（TP）
```

## 3. 引脚与网络

### 3.1 J1：4 触点磁吸 PCB 镀金焊盘（不对称布局）

| 触点 | 网络 | 连接 |
|---|---|---|
| 1 | `SWDIO_PAD` | D3 BAT54S（pin1 GND / pin2 +3V3 / pin3 SWDIO）轨钳位；R_SWDIO 100Ω → U1.37 SWD |
| 2 | `VBUS_5V` | F1 PTC → Q1 AO3401A P-MOS（D5 10V G-S 钳位）→ `VBUS_PROT` → U9 NCP361 OVP（5.675V）→ `VBUS_SAFE` → D2 PESD5V0S1BL ESD → U8 MCP1703T-5002E/DB 5V LDO → `VBUS_IN` → U2.4 |
| 3 | `GND` | 公共地 |
| 4 | `SWCLK_PAD` | D4 BAT54S（pin1 GND / pin2 +3V3 / pin3 SWCLK）轨钳位；R_SWCLK 100Ω → U1.39 SWC |

- 触点不再排成一条直线：1 SWDIO (0,0)、2 VBUS (5,0)、3 GND (5,3.5)、4 SWCLK (2.5,6.0) mm，焊盘 Ø1.5mm 镀金。
- 以触点包围盒中心 (2.5,3.0) 为 180° 旋转中心：1′–4′ 均不落在任一实际焊盘上，最近中心距 2.5mm；因此反插时 5V 不会进 SWCLK，也不会把 VBUS/GND 对上。
- 磁铁 M1 N (-3.0,0.5)、M2 S (8.0,3.0) 非对称布置，充电座磁铁用相反极性；按 2×2mm 磁铁、边与坐标轴平行计算：距最近焊盘中心 3.04mm，最近边到焊盘边缘约 1.25mm，最近角点到焊盘边缘约 1.31mm；按对角线保守估算约 0.88mm。外壳需在旋转中心 (2.5,3.0) 做 Ø2mm 定位柱/孔，强制充电座与豆子的旋转中心；不做定位则 2.5mm 间隙不成立。磁铁尺寸/高度、定位柱、外壳避让和公差仍需结构确认。
- 充电座 pogo pin 必须按 [docs/j1-contact-layout.svg](docs/j1-contact-layout.svg) 的坐标布置，不能改成等距一排；外壳 Ø2mm 定位柱/孔、开孔和公差仍需结构确认。
- 触点镀金、O 型圈密封；触点区不灌胶。
- 4-pin 磁吸不是跨品牌通用标准；配套专用充电座，充电座输入可用 USB-C/普通 5V。
- Q1：AO3401A（C15127，SOT-23 pin1=G / pin2=S / pin3=D），D=`VBUS_FUSED`，S=`VBUS_PROT`（U9 OVP 输入），G 经 R_G1 100kΩ 到 GND；体二极管 D→S（阳极 D、阴极 S）；反接时 Q1 先挡住，保护后级 U9；符号脚位已在 EasyEDA 保护子电路工程中核对，PCB 封装焊盘仍需复核。
- D5：BZT52C10（C707140，SOD-123，10V 稳压管）跨接 Q1 G-S：阴极接 `VBUS_PROT`（Q1 S / OVP 输入），阳极接 `Q1_GATE`（Q1 G）；正常 5V 时截止，12V 故障时把 Q1 VGS 钳在约 −10V，避免超过 AO3401A 的 ±12V 绝对最大；12V 时稳压管电流约 20µA，功耗约 0.2mW。
- D2：PESD5V0S1BL（C84374）5V ESD；钳位 10V max @1A / 14V max @12A；现在接在 `VBUS_SAFE`（U9 OVP 输出），只保护 U8 输入，12V 误插时由 U9 先断开，D2 不再承受 12V。
- U9：NCP361SNT1G（C233714，TSOP-5-1.5mm，pin1=IN / pin2=GND / pin3=EN# / pin4=FLAG# / pin5=OUT），内部 PMOS + 过流/过温保护；输入 1.2–20V（绝对最大 21V），OVP 阈值 5.43–5.9V（typ 5.675V，迟滞 100mV），UVLO 2.85–3.15V，输出 600mA max，过流限流 550–950mA，关断时间 0.7–1.5µs，Iq 20–35µA；EN# 接 GND，FLAG# 经 R_FLAG 100k 上拉到 `VBUS_SAFE`（低有效故障指示）。正常 5V 导通，12V 时在约 1.5µs 内断开 OUT，D2/U8 不再承受 12V。C_OVP_IN/C_OVP_OUT 1µF/50V 0603（C15849）靠近 U9。
- U8：MCP1703T-5002E/DB（C622648，SOT-223-3，pin1=VIN=`VBUS_SAFE` / pin2=GND / pin3=VOUT=`VBUS_IN` / pin4=GND(tab)，按 LCEDA 符号核对），5V/250mA、输入 16V、Iq 2µA、陶瓷 1–22µF 稳定、dropout 330mV typ / 650mV max @250mA、θJA 62°C/W；输入 C_U8_IN 10µF/25V（接 `VBUS_SAFE`），输出 C_U8_OUT1 10µF + C_U8_OUT2 100nF，均靠近 U8。
- D3/D4：BAT54S（C7420333，SOT-23，pin1=阳极接 GND / pin2=阴极接 +3V3 / pin3=公共端接 SWD），Vf max 0.4V@10mA，把 SWD 钳在约 -0.3V / VDD+0.4V max；不能保证 nRF52840 VDD+0.3V 绝对最大，也不是 IEC ESD 二极管；设备断电时调试器可能经 BAT54S 向 +3V3 反向供电，烧录需确认。
- F1：0603L020/12XR（C7472525）PTC 200mA/12V；首板需实测 `VBUS_PROT`、`VBUS_SAFE`、`VBUS_IN` 电压、50mA 下 U8 压差和 U8 温升；PTC 额定 12V，14V 持续误插超出 PTC 额定，若要求 14V+ 需换更高耐压 PTC。

### 3.2 J2：1.25mm 2P 电池端子座

| 引脚 | 网络 | 连接 |
|---|---|---|
| 1 | `BAT_RAW` | Q2 AO3401A（SOT-23 pin1=G / pin2=S / pin3=D；D=`BAT_RAW`，S=`BAT_PROT`，G 经 R_G2 100kΩ 到 GND；体二极管 D→S）→ `BAT_PROT` → U2.3 BAT、U3.2/3、U4.3 |
| 2 | `GND` | 公共地 |

- 电池必须带保护板；PCB 丝印标清 `+ / -`。
- Q2 保护 TP4054、MAX17048 和 XC6206 全部电池侧负载；电池反接时 `BAT_PROT` 不建立。
- 兼容 502030；外廓暂按 38–39×29×12mm 评估，最终按电池样品 + 1.5–2mm 余量定。
- 1.25mm 2P 端子线由电池供应商压好；J2 型号 MX1.25mm-2P-WT（C53055348）。

### 3.3 U1：E73-2G4M08S1C（nRF52840）

| 引脚 | 模块引脚 | 网络/连接 | 说明 |
|---|---|---|---|
| 1 | P1.11 | `LED4` | 第 4 格 LED |
| 2 | P1.10 | `CHRG` | TP4054 CHRG，100kΩ 上拉到 +3V3 |
| 3 | P0.03 | `LED3` | 第 3 格 LED |
| 5 | GND | `GND` | 地 |
| 7 | AI0 | `VBUS_DET` | `VBUS_IN` 100k/100k 分压 + 100nF；ADC 阈值建议 1.5V |
| 11 | XL1 | `XTAL1` | Y1 32.768kHz（首板确认是否需外接） |
| 12 | P0.26 | `I2C_SDA` | I2C 数据 |
| 13 | XL2 | `XTAL2` | Y1 32.768kHz（首板确认是否需外接） |
| 14 | P0.06 | `I2C_SCL` | I2C 时钟 |
| 16 | P0.08 | `LED1` | 第 1 格 LED |
| 17 | P1.09 | `IMU_INT1` | LSM6DS3TR-C INT1 |
| 19 | VCC | `+3V3` | 3.3V 电源 |
| 20 | P0.12 | `LED2` | 第 2 格 LED |
| 21 | GND | `GND` | 地 |
| 22 | P0.07 | `ALRT` | MAX17048 ALRT，100kΩ 上拉到 +3V3 |
| 23 | VDH | `+3V3` | 普通电压模式接 3.3V |
| 24 | GND | `GND` | 地 |
| 25 | DCH | NC | 普通电压模式悬空；预留 DCH–VDH 10µH 焊盘 |
| 26 | RST | `RST` | 10kΩ 上拉到 +3V3 + TP_RST |
| 27 | VBS | `GND` | USB 未用，VBUS 接地 |
| 32 | P0.20 | `FLASH_CS` | W25Q128 /CS |
| 33 | P0.13 | `FLASH_SCK` | W25Q128 CLK |
| 34 | P0.22 | `FLASH_MOSI` | W25Q128 DI |
| 35 | P0.24 | `FLASH_MISO` | W25Q128 DO |
| 37 | SWD | `SWDIO` | 经 R_SWDIO 100Ω 到 J1.1 |
| 39 | SWC | `SWCLK` | 经 R_SWCLK 100Ω 到 J1.4 |

未用：P1.13、AI2/AI3/AI4/AI5/AI6/AI7、P1.00、P1.02、P1.04、P1.06、P0.15（pin28）、P0.17（pin30）、D+/D−、NF1/NF2。

- **32.768kHz 晶振**：当前 LCSC 版 E73 规格书明确写“32.768KHz 晶振需外接”，但 Ebyte 其他版本资料存在“模块内置/无需外接”的矛盾说法；首板必须拆模块确认。若模块内部已有 32.768kHz，则 Y1/C1/C2 不贴（DNP），不能与模块内部晶振并接。
- Y1：Q13FC13500004（C32346），32.768kHz ±20ppm，CL=12.5pF，SMD3215-2P；初稿 C1/C2=22pF×2，最终按晶体 CL 和 nRF52840 LFXO 输入电容调整。
- 模块 3.3V 去耦：C_M1 10µF + C_M2 100nF，靠近 VCC/VDH。
- 陶瓷天线区域净空：无铜、无电池、无磁铁、无金属；天线区不灌胶。
- VBS 接地、DCH 悬空需在首板按 E73 模块实测确认；若模块要求 DC/DC，预留 DCH–VDH 10µH 焊盘。

### 3.4 U2：TP4054 充电

| 引脚 | 名称 | 连接 |
|---|---|---|
| 1 | CHRG | `CHRG` → U1.2 P1.10，100kΩ 上拉到 +3V3 |
| 2 | GND | `GND` |
| 3 | BAT | `BAT_PROT`，10µF 到 GND（经 Q2 电池反接保护） |
| 4 | VCC | `VBUS_IN`，10µF + 100nF 到 GND |
| 5 | PROG | Rprog 20kΩ 到 GND（约 50mA） |

- TP4054 手册 VCC 工作范围 **4.0–6.0V**（绝对最大 7V）；前级 U8 MCP1703T-5002E/DB 5V LDO 在 250mA 时 dropout 330mV typ / 650mV max。首板默认 Rprog 20kΩ / 约 50mA，先实测 `VBUS_PROT`、`VBUS_SAFE` 和 `VBUS_IN`，要求 `VBUS_IN` ≥4.0V；要给 4.2V 电池留足充电余量，实际建议 ≥4.3–4.4V。若余量不足，保持 50mA 或换更低 dropout LDO；只有实测确认 ≥4.3V 后才考虑改回 Rprog 10kΩ / 100mA。
- TP4054 **只有 CHRG，没有 STDBY**；充电中 CHRG 拉低，充满/无输入为高阻（靠 100kΩ 上拉为高）。
- 充电状态判断：`VBUS_DET` 用 ADC 阈值（建议 1.5V），不要用数字 GPIO 高电平；`VBUS_DET` 有效 + `CHRG` 低 = 充电中；`VBUS_DET` 有效 + `CHRG` 高 = 已充满/未充；`VBUS_DET` 无效 = 无输入。
- 第一版不做低温充电保护；使用说明/App 提示 0°C 以下不要充电。

### 3.5 U3：MAX17048G+T10 电量计

| 引脚 | 名称 | 连接 |
|---|---|---|
| 1 | CTG | `GND` |
| 2 | CELL | `BAT_PROT`（MAX17048 内部未连，按手册接电池正极） |
| 3 | VDD | `BAT_PROT`，0.1µF 到 GND |
| 4 | GND | `GND` |
| 5 | ALRT | `ALRT` → U1.22 P0.07，100kΩ 上拉到 +3V3 |
| 6 | QSTRT | `GND` |
| 7 | SCL | `I2C_SCL` |
| 8 | SDA | `I2C_SDA` |
| EP | 散热焊盘 | `GND` |

- I2C 地址 0x36；3µA；-40～85°C。
- 按 250mAh 电池做配置/校准；App 显示精确百分比，机身 4 颗 LED 显示 4 格。

### 3.6 U4：XC6206P332MR-G 3.3V LDO

| 引脚 | 名称 | 连接 |
|---|---|---|
| 1 | VSS | `GND` |
| 2 | VOUT | `+3V3`，10µF + 100nF 到 GND |
| 3 | VIN | `BAT_PROT`，10µF 到 GND |

- 注意电池低压时 XC6206 压差与 W25Q 最低 2.7V 工作电压；首板实测低压截止点，必要时固件提前截止或更换低压差 LDO。

### 3.7 U5：LSM6DS3TR-C IMU

| 引脚 | 名称 | 连接 |
|---|---|---|
| 1 | SDO/SA0 | `GND`（I2C 地址 0x6A） |
| 2 | SDx | `GND` |
| 3 | SCx | `GND` |
| 4 | INT1 | `IMU_INT1` → U1.17 P1.09 |
| 5 | VDDIO | `+3V3`，100nF |
| 6, 7 | GND | `GND` |
| 8 | VDD | `+3V3`，100nF |
| 9 | INT2 | NC |
| 10, 11 | NC | 悬空（按手册焊接但不连接） |
| 12 | CS | `+3V3`（I2C 模式） |
| 13 | SCL | `I2C_SCL` |
| 14 | SDA | `I2C_SDA` |

### 3.8 U6：SPL07-003 气压计

| 引脚 | 名称 | 连接 |
|---|---|---|
| 1 | VDDIO | `+3V3`，100nF |
| 2 | SCL | `I2C_SCL` |
| 3 | GND | `GND` |
| 4 | SDA | `I2C_SDA` |
| 5 | SDO | `GND`（I2C 地址 0x76） |
| 6 | CSB | `+3V3`（I2C 模式） |
| 7 | NC | 悬空 |
| 8, 9 | GND | `GND` |
| 10 | VDD | `+3V3`，100nF + 1µF |

- 5 颗全贴；只有腰豆外壳开透气孔 + ePTFE 防水透气膜；其他 4 颗灌胶时保护传感器孔。
- 不能按 SPL06 旧封装画；使用 SMD-10P 2.0×2.0mm。

### 3.9 U7：W25Q128JVSIQ 16MB Flash

| 引脚 | 名称 | 连接 |
|---|---|---|
| 1 | /CS | `FLASH_CS` → U1.32 P0.20，10kΩ 上拉到 +3V3 |
| 2 | DO/IO1 | `FLASH_MISO` → U1.35 P0.24 |
| 3 | /WP/IO2 | `+3V3`（10kΩ 上拉） |
| 4 | GND | `GND` |
| 5 | DI/IO0 | `FLASH_MOSI` → U1.34 P0.22 |
| 6 | CLK | `FLASH_SCK` → U1.33 P0.13 |
| 7 | /HOLD/IO3 | `+3V3`（10kΩ 上拉） |
| 8 | VCC | `+3V3`，100nF + 1µF |

- 使用标准 SPI，不用 QSPI；WP/HOLD 上拉；CS 上拉保证复位期间不选中。
- 100Hz 6 轴约 4.32MB/h；16MB 约 3.7h；5 分钟同步约 360KB；覆盖最旧。

### 3.10 LED 指示

| 网络 | MCU 引脚 | 限流 | 说明 |
|---|---|---|---|
| `LED1` | P0.08（pin16） | 330Ω | 第 1 格（25%） |
| `LED2` | P0.12（pin20） | 330Ω | 第 2 格（50%） |
| `LED3` | P0.03（pin3） | 330Ω | 第 3 格（75%） |
| `LED4` | P1.11（pin1） | 330Ω | 第 4 格（100%） |

- LED：MHT192DUGCT（C7470862），0603 绿色，扩展库；Vf 2.3–2.8V @5mA，330Ω 限流，3.3V 下约 1.5–3.0mA；导光柱实际亮度首板确认。
- GPIO 高电平点亮；4 颗 LED + 分段导光柱/导光条；充电时当前格/流水，充满 4 格常亮，低电 1 格闪烁。
- 导光柱不能显示数字百分比；精确百分比看 App。

### 3.11 其他网络

| 网络 | 连接 |
|---|---|
| `I2C_SDA` / `I2C_SCL` | U1.12/14、U3.8/7、U5.14/13、U6.4/2；4.7kΩ 上拉到 +3V3 |
| `VBUS_DET` | `VBUS_IN` → 100kΩ → 节点 → 100kΩ → GND；节点 100nF 到 GND；节点 → U1.7 AI0；ADC 阈值建议 1.5V |
| `RST` | U1.26 → 10kΩ 上拉到 +3V3 + TP_RST |
| `SWDIO` / `SWCLK` | U1.37/39 ↔ 100Ω ↔ J1.1/4；D3/D4 BAT54S 轨钳位（pin1 GND / pin2 +3V3 / pin3 SWD） |
| `XTAL1` / `XTAL2` | U1.11/13 ↔ Y1 32.768kHz；22pF×2 到 GND；首板确认是否需外接 |

## 4. 关键料

| 位号 | 型号 | 立创编号 | 备注 |
|---|---|---|---|
| U1 | E73-2G4M08S1C | C356849 | nRF52840，陶瓷天线 |
| U2 | TP4054 | C382138 | 充电，SOT-23-5 |
| U3 | MAX17048G+T10 | C2682616 | 电量计，DFN-8 2×2 |
| U4 | XC6206P332MR-G | C5446 | 3.3V LDO，SOT-23-3 |
| U5 | LSM6DS3TR-C | C967633 | 6 轴 IMU，LGA-14 |
| U6 | SPL07-003 | C3253727 | 气压计，SMD-10P |
| U7 | W25Q128JVSIQ | C97521 | 16MB Flash，SOIC-8 208mil |
| Q1/Q2 | AO3401A | C15127 | P-MOS，SOT-23，反接保护 |
| U8 | MCP1703T-5002E/DB | C622648 | 5V/250mA LDO，输入 16V，SOT-223-3；TP4054 前级限压/隔离；输入接 `VBUS_SAFE`，10µF/25V，输出 10µF+100nF 靠近 U8 |
| U9 | NCP361SNT1G | C233714 | OVP 过压保护，TSOP-5-1.5mm；输入 1.2–20V，OVP 5.675V typ，600mA max；内部 PMOS；EN# 接 GND，FLAG# 经 R_FLAG 100k 上拉 |
| D2 | PESD5V0S1BL | C84374 | 5V ESD，VBUS_SAFE（OVP 输出），DFN1006-2；只保护 U8 输入 |
| D3/D4 | BAT54S | C7420333 | 双串联肖特基轨钳位，SWDIO/SWCLK，SOT-23；pin1 GND / pin2 +3V3 / pin3 SWD；VDD+0.4V max，非 IEC ESD |
| D5 | BZT52C10 | C707140 | 10V 稳压管，SOD-123；Q1 G-S 钳位，阴极接 `VBUS_PROT`、阳极接 `Q1_GATE`；把 12V 输入时的 Q1 VGS 限制在约 −10V（14V 持续超出 F1 额定） |
| F1 | 0603L020/12XR | C7472525 | PTC 200mA/12V，0603；14V 持续超出 PTC 额定 |
| Y1 | Q13FC13500004 | C32346 | 32.768kHz 12.5pF，SMD3215-2P |
| J1 | 4 触点磁吸 PCB 镀金焊盘 | 结构/外购 | 不对称布局，见 docs/j1-contact-layout.svg；M1 N / M2 S 非对称磁铁；1 SWDIO / 2 VBUS / 3 GND / 4 SWCLK |
| J2 | MX1.25mm-2P-WT | C53055348 | 1.25mm 2P 卧贴电池座 |
| LED1–4 | MHT192DUGCT | C7470862 | 绿色 0603 LED，Vf 2.3–2.8V |
| 导光柱 | 分段导光柱/导光条 | 结构/外购 | 4 格电量指示 |

完整阻容/去耦/上拉/ESD/OVP/PTC 清单见 [bom.csv](bom.csv)；网络连接见 [netlist.csv](netlist.csv)。

## 5. 设计注意与风险

- 本图是 Rev B 初稿，**尚未画 PCB**；保护子电路（29 器件）和整板 66 器件均已在 EasyEDA 专业版建立测试工程并跑通 ERC/网表（均 0 error / 0 warning，见 [docs/eda-run-result.md](docs/eda-run-result.md)）。已补静态网表和 [docs/erc-checklist.md](docs/erc-checklist.md)，画 PCB 前仍需复核封装焊盘脚位和 no-connect/机械脚接法。
- TP4054 手册 VCC 4.0–6.0V；输入路径为 PTC + P-MOS + OVP + ESD + U8 5V LDO，首板实测 `VBUS_PROT`、`VBUS_SAFE`、`VBUS_IN`、50mA 充电电流、PTC 压降和 U8 压差；确认 `VBUS_IN` ≥4.0V，建议 ≥4.3–4.4V。
- 保护窗口（Rev B 加 OVP）：U9 NCP361 在输入 >5.43–5.9V（typ 5.675V）时于约 0.7–1.5µs 断开输出，12V 误插时 `VBUS_SAFE` 被切断，D2/U8 不再承受 12V；D2 PESD5V0S1BL 现在只接在 `VBUS_SAFE`，不再直接面对 12V。Q1 在 U9 前，反接时保护 U9；Q1 G-S 加 D5 10V 稳压管后，12V 故障时 Q1 VGS 约 −10V，不超过 AO3401A 的 ±12V 绝对最大。U9 输入绝对最大 21V，但 F1 PTC 额定 12V，14V 持续误插超出 PTC 额定，若要求 14V+ 需换更高耐压 PTC。正常 5V 时 U9 压降约 15–20mV@50mA；首板仍需实测 5V 压降、12V 误插时 `VBUS_SAFE`≈0V、`OVP_FLAG` 拉低、D2/U8/PTC/U9 温升和 U9 自身温升。
- D3/D4 BAT54S 把 SWD 钳在约 -0.3V / VDD+0.4V max，100Ω 串阻限流；BAT54S 不是 IEC ESD 二极管，也不能保证 nRF52840 VDD+0.3V 绝对最大；ESD 能量主要靠 +3V3 去耦和串阻吸收，需做 ESD/信号完整性验证，并确认断电烧录时不会经 BAT54S 给 +3V3 反向供电。
- Q1/Q2 为 SOT-23 pin1=G / pin2=S / pin3=D，体二极管 D→S；符号脚位已在 EasyEDA 保护子电路工程中核对，画 PCB 时仍需按 AOS 手册和实物封装复核焊盘脚位。
- 电池反接保护 Q2 覆盖 TP4054、MAX17048、XC6206；电池本身仍必须带保护板。
- 低压时 XC6206 压差可能使 W25Q 低于 2.7V；首板实测低压截止点，固件提前截止或更换 LDO。
- 32.768kHz 晶振资料存在版本矛盾：当前规格书要求外接，首板拆模块确认；若模块内置则 Y1/C1/C2 DNP，不能并接。
- 4-pin 磁吸不是通用标准；已改为不对称触点 + 非对称磁铁布局，180° 反插无焊盘重合；但外壳开孔、磁铁极性和公差仍需结构确认，确认前不能投板。
- 气压计只有腰豆通气；其他 4 颗灌胶时必须保护传感器孔。
- 天线净空、电池/磁铁位置、IMU 刚性固定、灌胶后重新标定等结构事项见决策文档。
- 系统始终由电池经 XC6206 供电，没有 USB 单独给系统供电的路径；不接电池只插 5V 能否启动需首板实测，必要时下一版加 VBUS→LDO 的 OR-ing/load switch。
- 首板 PETG 3D 打印、不灌胶；IP67 是后续量产结构目标。

## 6. 下一步

1. 评审 Rev B 原理图/网表/ERC 检查表和 [docs/eda-run-result.md](docs/eda-run-result.md)。
2. 在 EasyEDA 中复核 PCB 封装焊盘脚位并画 PCB；整板原理图 ERC 已跑通（0/0，见 [docs/eda-run-result.md](docs/eda-run-result.md)）。
3. 首板 5 颗不灌胶，验证天线、气压计、充电、电量计、100Hz 记录、5 分钟同步和 30 小时续航。
4. 首板专项测试：电池反接保护、低压截止点、`VBUS_PROT`/`VBUS_SAFE`/`VBUS_IN`（50mA 时 ≥4.0V，建议 ≥4.3–4.4V）、U9 OVP 5V 压降与 12V 误插（`VBUS_SAFE`≈0V、`OVP_FLAG` 低、U8/D2/PTC/U9 温升）、D5 对 Q1 VGS 的钳位（12V 时约 −10V）、BAT54S SWD 钳位与断电反向供电、32.768kHz 晶振是否内置、4 触点不对称防反插和磁极方向。
