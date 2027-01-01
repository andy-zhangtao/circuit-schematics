# EVT1 PCB 制造导出

2027-01-01 从 EasyEDA Pro 工程 `running-bean-revd-evt1` 的 `PCB1` 导出。当前版本是 **96×76mm、4 层** EVT1 工厂测试板，不是最终 38–39×29×12mm 产品板。

## 文件

| 文件 | 说明 |
|---|---|
| `RunningBean_EVT1_Gerber.zip` | EasyEDA 默认一键 Gerber：Top/Bottom、Inner1/Inner2、丝印、阻焊、钢网、板框、PTH/NPTH/Via 钻孔、飞针 JSON |
| `RunningBean_EVT1_BOM.csv` | EasyEDA 原始 BOM，UTF-16LE、Tab 分隔（虽然扩展名是 `.csv`） |
| `RunningBean_EVT1_CPL.csv` | EasyEDA 原始坐标文件过滤掉 `J1A`–`J1D`、`TP1`–`TP9` 铜焊盘后的版本，UTF-16LE、Tab 分隔 |
| `RunningBean_EVT1_JLC_BOM.csv` | 给嘉立创 SMT 上传用的 UTF-8 逗号分隔 BOM，103 个位号 / 47 行 |
| `RunningBean_EVT1_JLC_CPL.csv` | 给嘉立创 SMT 上传用的 UTF-8 逗号分隔坐标文件，103 个 SMT 位号，毫米坐标 |

## 已核对

- 板框：`96.000 × 76.000mm`；4 个 Ø3.2mm 非金属化安装孔在 `(4,4)`、`(4,72)`、`(92,4)`、`(92,72)`。
- 铜层：Top、Inner1（GND）、Inner2（+3V3）、Bottom 四层都在 Gerber 中。
- BOM 的 103 个位号与 `../bom.csv` 中 `Assembly=SMT` 的位号集合完全一致；不含 `J1`/`TP1`–`TP9` 铜焊盘，也不含板外 NTC 线束 `RT1`。
- CPL 过滤后 103 行，与 BOM 位号集合一致；所有器件在 Top 层。
- PCB DRC 0 违规、飞线 0；J1 焊盘 1.5mm、TP1–TP9 焊盘 1.0mm，均不开钢网。

## 下单前必须确认

- 当前 EasyEDA 设计规则配置名仍是 `JLCPCB Capability(Two Layers Board)`；虽然现有约束比多层模板更严、DRC 为 0，下单前要按嘉立创 **4 层叠层**确认规则、铜厚和板厚。
- `J3`（TYPE-C 6P）和 `SW1`（SK12D07VG4）在 EasyEDA 原始坐标文件里 `SMD=No`，但仍保留在 BOM/CPL 中；需确认嘉立创按 SMT 还是插件/手工方式处理。
- `Y1`、`C_X1`、`C_X2` 仍在 BOM/CPL 中；按 Rev D 要求先确认 E73 模块内部是否已有 32.768kHz 晶振，再决定贴装或 DNP。
- `RT1` 103AT-2 线束不在本制造 BOM/CPL 中，需另行采购/压接或与嘉立创 FA 确认随板交付，并预插 J4。
- E73 模块下方仍有 `LED4`、`SWCLK`、`SWDIO`、`FLASH_MISO` 等走线；天线端顶部禁布区已下延到 y=74.65mm，但射频性能仍需实测确认。
- 96×76mm 4 层板的打样/贴片费用会明显高于之前按 2 层 ≤50×50mm 做的粗估，需重新询价。
