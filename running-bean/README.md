# 跑豆（Running Bean）原理图初稿

- 状态：Rev A 原理图初稿，尚未做 ERC、网表和 PCB
- 日期：2026-12-30
- 依据：[docs/requirements-and-decisions.md](docs/requirements-and-decisions.md)
- 原理图：[schematic.svg](schematic.svg)

## 1. 方案摘要

- 5 颗豆子同板同 BOM；2 颗下肢（鞋/大腿）+ 2 颗手臂 + 1 颗腰。
- 只有腰豆使用气压计；5 颗都贴 SPL07-003，其他 4 颗灌胶时保护传感器孔。
- 主控：E73-2G4M08S1C（nRF52840，陶瓷天线）。
- IMU：LSM6DS3TR-C；气压计：SPL07-003；存储：W25Q128JVSIQ 16MB。
- 充电：TP4054，Rprog 10kΩ / 约 100mA；电量计：MAX17048G+T10。
- 稳压：XC6206P332MR-G，3.3V。
- 电池：1S 3.7V 250mAh 带保护板，兼容 502030；1.25mm 2P 端子线。
- 指示：4 颗 LED + 分段导光柱/导光条，显示 4 格电量；精确百分比看 App。
- 接口：4 触点磁吸 PCB 镀金焊盘（VBUS / GND / SWDIO / SWCLK）+ 专用充电座。
- 无马达、无按键、无霍尔；IMU 双击唤醒，连续敲击 5 次复位。

## 2. 总体框图

```text
J1 4 触点磁吸焊盘
  1 VBUS_5V ─ F1 PTC ─ D1 TVS ─ D2 肖特基 ─ VBUS_IN ─ U2 TP4054 ─ BAT+ ─ J2 电池
  2 GND                                                        │
  3 SWDIO_PAD ─ R 100Ω ─ SWDIO (U1.37)                         ├─ U3 MAX17048 电量计 (I2C)
  4 SWCLK_PAD ─ R 100Ω ─ SWCLK (U1.39)                         ├─ U4 XC6206 ─ +3V3
                                                               └─ 电池保护板

+3V3 ─ U1 E73-2G4M08S1C（nRF52840）
       ├─ Y1 32.768kHz 外接晶振
       ├─ U5 LSM6DS3TR-C（I2C 0x6A，INT1 → P1.09）
       ├─ U6 SPL07-003（I2C 0x76，仅腰豆使用）
       ├─ U7 W25Q128JVSIQ（SPI 16MB）
       ├─ U3 MAX17048（I2C 0x36，ALRT → P0.07）
       ├─ 4 颗 LED（P0.08 / P0.12 / P0.03 / P1.11）
       └─ VBUS_DET（AI0）、CHRG（P1.10）、RST（TP）
```

## 3. 引脚与网络

### 3.1 J1：4 触点磁吸 PCB 镀金焊盘

| 触点 | 网络 | 连接 |
|---|---|---|
| 1 | `VBUS_5V` | F1 PTC → D1 TVS → D2 肖特基 → `VBUS_IN` → U2.4 |
| 2 | `GND` | 公共地 |
| 3 | `SWDIO_PAD` | R_SWDIO 100Ω → U1.37 SWD |
| 4 | `SWCLK_PAD` | R_SWCLK 100Ω → U1.39 SWC |

- 4 触点排成一排，需不对称磁极/错位触点防反插。
- 触点镀金、O 型圈密封；触点区不灌胶。
- 4-pin 磁吸不是跨品牌通用标准；配套专用充电座，充电座输入可用 USB-C/普通 5V。
- SWDIO/SWCLK 对 GND 各加 ESD 保护。

### 3.2 J2：1.25mm 2P 电池端子座

| 引脚 | 网络 | 连接 |
|---|---|---|
| 1 | `BAT+` | U2.3 BAT、U3.2/3、U4.3、电池保护板正极 |
| 2 | `GND` | 公共地 |

- 电池必须带保护板；PCB 丝印标清 `+ / -`。
- 兼容 502030；外廓暂按 38–39×29×12mm 评估，最终按电池样品 + 1.5–2mm 余量定。
- 1.25mm 2P 端子线由电池供应商压好。

### 3.3 U1：E73-2G4M08S1C（nRF52840）

| 引脚 | 模块引脚 | 网络/连接 | 说明 |
|---|---|---|---|
| 1 | P1.11 | `LED4` | 第 4 格 LED |
| 2 | P1.10 | `CHRG` | TP4054 CHRG，100kΩ 上拉到 +3V3 |
| 3 | P0.03 | `LED3` | 第 3 格 LED |
| 5 | GND | `GND` | 地 |
| 7 | AI0 | `VBUS_DET` | VBUS 100k/100k 分压 + 100nF |
| 11 | XL1 | `XTAL1` | Y1 32.768kHz |
| 12 | P0.26 | `I2C_SDA` | I2C 数据 |
| 13 | XL2 | `XTAL2` | Y1 32.768kHz |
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
| 37 | SWD | `SWDIO` | 经 R_SWDIO 100Ω 到 J1.3 |
| 39 | SWC | `SWCLK` | 经 R_SWCLK 100Ω 到 J1.4 |

未用：P1.13、AI2/AI3/AI4/AI5/AI6/AI7、P1.00、P1.02、P1.04、P1.06、D+/D−、NF1/NF2。

- **32.768kHz 晶振必须外接**（模块规格书明确说明），Y1 接 XL1/XL2，负载电容按晶体 CL 调整（初稿 12pF×2）。
- 模块 3.3V 去耦：C_M1 10µF + C_M2 100nF，靠近 VCC/VDH。
- 陶瓷天线区域净空：无铜、无电池、无磁铁、无金属；天线区不灌胶。
- VBS 接地、DCH 悬空需在首板按 E73 模块实测确认；若模块要求 DC/DC，预留 DCH–VDH 10µH 焊盘。

### 3.4 U2：TP4054 充电

| 引脚 | 名称 | 连接 |
|---|---|---|
| 1 | CHRG | `CHRG` → U1.2 P1.10，100kΩ 上拉到 +3V3 |
| 2 | GND | `GND` |
| 3 | BAT | `BAT+`，10µF 到 GND |
| 4 | VCC | `VBUS_IN`，10µF + 100nF 到 GND |
| 5 | PROG | Rprog 10kΩ 到 GND（约 100mA） |

- TP4054 **只有 CHRG，没有 STDBY**；充电中 CHRG 拉低，充满/无输入为高阻（靠 100kΩ 上拉为高）。
- 充电状态判断：`VBUS_DET=高 + CHRG=低` 充电中；`VBUS_DET=高 + CHRG=高` 已充满/未充；`VBUS_DET=低` 无输入。
- 第一版不做低温充电保护；使用说明/App 提示 0°C 以下不要充电。

### 3.5 U3：MAX17048G+T10 电量计

| 引脚 | 名称 | 连接 |
|---|---|---|
| 1 | CTG | `GND` |
| 2 | CELL | `BAT+`（MAX17048 内部未连，按手册接电池正极） |
| 3 | VDD | `BAT+`，0.1µF 到 GND |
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
| 2 | VOUT | `+3V3`，1µF/10µF + 100nF 到 GND |
| 3 | VIN | `BAT+`，1µF/10µF 到 GND |

- 注意电池低压时 LDO 压差与 W25Q 最低 2.7V 工作电压；首板实测低压截止点。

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
| `LED1` | P0.08（pin16） | 1kΩ | 第 1 格（25%） |
| `LED2` | P0.12（pin20） | 1kΩ | 第 2 格（50%） |
| `LED3` | P0.03（pin3） | 1kΩ | 第 3 格（75%） |
| `LED4` | P1.11（pin1） | 1kΩ | 第 4 格（100%） |

- GPIO 高电平点亮；每路约 1.3mA。
- 4 颗 LED + 分段导光柱/导光条；充电时当前格/流水，充满 4 格常亮，低电 1 格闪烁。
- 导光柱不能显示数字百分比；精确百分比看 App。

### 3.11 其他网络

| 网络 | 连接 |
|---|---|
| `I2C_SDA` / `I2C_SCL` | U1.12/14、U3.8/7、U5.14/13、U6.4/2；4.7kΩ 上拉到 +3V3 |
| `VBUS_DET` | `VBUS_IN` → 100kΩ → 节点 → 100kΩ → GND；节点 100nF 到 GND；节点 → U1.7 AI0 |
| `RST` | U1.26 → 10kΩ 上拉到 +3V3 + TP_RST |
| `SWDIO` / `SWCLK` | U1.37/39 ↔ 100Ω ↔ J1.3/4；对 GND ESD |
| `XTAL1` / `XTAL2` | U1.11/13 ↔ Y1 32.768kHz；12pF×2 到 GND |

## 4. 关键料（初稿）

| 位号 | 型号 | 立创编号 | 备注 |
|---|---|---|---|
| U1 | E73-2G4M08S1C | C356849 | nRF52840，陶瓷天线 |
| U2 | TP4054 | C382138 | 充电，SOT-23-5 |
| U3 | MAX17048G+T10 | C2682616 | 电量计，DFN-8 2×2 |
| U4 | XC6206P332MR-G | C5446 | 3.3V LDO，SOT-23-3 |
| U5 | LSM6DS3TR-C | C967633 | 6 轴 IMU，LGA-14 |
| U6 | SPL07-003 | C3253727 | 气压计，SMD-10P |
| U7 | W25Q128JVSIQ | C97521 | 16MB Flash，SOIC-8 208mil |
| J1 | 4 触点磁吸 PCB 镀金焊盘 | 结构/外购 | VBUS/GND/SWDIO/SWCLK |
| J2 | 1.25mm 2P 端子座 | 待定 | 电池连接 |
| Y1 | 32.768kHz 晶振 | 待定 | 12.5pF，负载电容按规格调整 |
| LED1–4 | 4 颗 LED + 分段导光柱 | 待定 | 4 格电量指示 |
| F1/D1/D2 | PTC 500mA / TVS 5V / SS14 | 待定 | 输入保护 |

阻容、ESD、TVS、PTC、连接器、导光柱等具体料号待原理图评审后补 BOM。

## 5. 设计注意与风险

- 本图是初稿，**尚未做 ERC/网表仿真**；画 PCB 前必须复核 E73 模块电源引脚、32.768kHz 晶振负载电容、封装和 SMT 可贴性。
- E73 模块的 VCC/VDH 接 3.3V、VBS 接地、DCH 悬空是按 nRF52840 普通电压模式画的；首板需实测确认，DCH–VDH 预留 10µH 焊盘。
- TP4054 没有 STDBY；充电状态靠 VBUS_DET + CHRG 判断。
- 4-pin 磁吸不是通用标准，配套专用充电座；不能保证与其他电子产品通用。
- 气压计只有腰豆通气；其他 4 颗灌胶时必须保护传感器孔。
- 天线净空、电池/磁铁位置、IMU 刚性固定、灌胶后重新标定等结构事项见决策文档。
- 首板 PETG 3D 打印、不灌胶；IP67 是后续量产结构目标。

## 6. 下一步

1. 复核本原理图引脚/网络（尤其 E73 电源和 32.768kHz 晶振）。
2. 选定 Y1、J2、LED/导光柱、ESD/TVS/PTC 的具体料号，补 BOM。
3. 生成网表/EasyEDA 工程，做 ERC 和 PCB 布局。
4. 首板 5 颗不灌胶，验证天线、气压计、充电、电量计、100Hz 记录、5 分钟同步和 30 小时续航。
