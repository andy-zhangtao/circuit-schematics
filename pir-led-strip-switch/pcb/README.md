# PIR + 光敏 LED 灯条开关 PCB（v1.1）

本目录是 `pir-led-strip-switch` 的 PCB 工程与生产文件。PCB 在 **嘉立创EDA专业版 V4.1.128** 中由生产原理图建立，使用真实 LCSC 器件与封装，已完成布局、2 层布线、GND 铺铜、严格 DRC 和生产文件导出。

## 板卡规格

| 项目 | 参数 |
| --- | --- |
| 板框 | 50.8 × 35.56 mm（2000 × 1400 mil），四角 R1.52 mm 圆角 |
| 叠层 | 2 层，1.6 mm FR-4，Top/Bottom 各 1 oz 铜 |
| 器件 | 25 个位号，全部位于顶层，全部绑定 LCSC 料号与现成封装/3D 模型 |
| 网络 | 12 个电气网络（`VBUS`、`+5V`、`GND`、`CC1`、`CC2`、`LIGHT`、`THRESH`、`PIR_OUT`、`PIR_REF`、`CTRL`、`GATE`、`LED_RET`） |
| 安装孔 | 4 × Ø2.2 mm NPTH（适配 M2 螺丝），坐标见下表 |
| 走线 | 电源/地/灯条回路主走线 30–40 mil，信号 10 mil；J1 VBUS 焊盘引出 20 mil 短颈，J3 的 +5V 支路 12 mil，GND 局部 12/20/24 mil 短颈；27 个过孔（孔径 0.3048 mm / 外径 0.61 mm） |
| 铺铜 | 底层整板 `GND` 铺铜 |
| 丝印 | 位号 + 接口标注：`USB-C 5V`、J3 `5V / OUT / GND`、J2 `LED +5V / LED_RET`、Q2 `E / C`、板名 `PIR LED SWITCH v1.1` |

### 安装孔坐标（原点为板框左下角）

| 孔位 | X (mil) | Y (mil) | X (mm) | Y (mm) |
| --- | ---: | ---: | ---: | ---: |
| MH1（左上） | 100 | 280 | 2.540 | 7.112 |
| MH2（左中） | 100 | 700 | 2.540 | 17.780 |
| MH3（右上） | 1900 | 280 | 48.260 | 7.112 |
| MH4（右下） | 1900 | 1030 | 48.260 | 26.162 |

## 布局与接口说明

- **电源输入区（左侧）**：J1 USB-C 卧贴座放在板子左边缘，插口朝左贴齐板边（CPL 中旋转 270°）；F1 2A PTC、D1 SMF6.0A TVS、C2 输入去耦、R1/R2 CC 下拉位于其右侧；`VBUS` 从 J1 焊盘以 20 mil 短颈引出后经底层 30 mil 主干和顶层 40 mil 走线接到 F1，F1 后为 `+5V` 主母线。D1 当前位于 F1 后的 `+5V` 侧（阴极接 +5V），改用 6.0V 档 SMF6.0A。
- **灯条输出区（右下）**：J2 为 `+5V / LED_RET` 输出；Q1 AO3400A 低边开关；C1 470µF 电解位于底边、靠近 J2/输出回路；`LED_RET` 主走线 30–40 mil，`+5V` 与 `GND` 采用粗线 + 底层铺铜回流。
- **PIR 接口区（右上）**：J3 为 Samtec `SSM-103-L-SV` SMD 1×3 2.54 mm 排母（LCSC `C5760831`，无定位孔）；pin1=+5V、pin2=PIR_OUT、pin3=GND；C5 就近去耦；R13 100kΩ 0805 将 `PIR_OUT` 下拉到 GND；R4/R5 产生 2.5V `PIR_REF`。J3 已右移到板子右侧（CPL X ≈ 46.228 mm），板宽从 40.64 mm 增至 50.8 mm，为 HC-SR501 模块预留横向空间。
- **光敏与比较器区（中左部）**：Q2 光敏三极管、R3 上拉、RP1 阈值电位器已移到板子左侧（Q2 X ≈ 10.16 mm、RP1 X ≈ 9.652 mm），降低被 HC-SR501 模块本体遮挡的风险；U1 MCP6547 居中，C3/C4/C6/R6/R7 靠近 U1；R8/R9 靠近 Q1 栅极。
- **USB-C 座**：J1 封装自带 2 个 Ø0.6 mm NPTH 定位孔和 4 个 0.8 mm 宽金属化槽孔（外壳焊盘），生产文件中分别位于 `Drill_NPTH_Through.DRL` 与 `Drill_PTH_Through.DRL`。

## 验证记录（2026-12-21）

- **生产原理图 ERC**：`eda.sch_Drc.check(true,false,true)` 返回 `[]`（0 违规）；J1 未使用引脚（A6/A7/A8/B6/B7/B8）已标记 NC；已加入 R13、替换 D1 与 J3。
- **网表一致性**：生产原理图与 PCB 焊盘网络逐脚核对，12 个网络及全部 25 个器件与主目录 README 网表一致；J1 外壳焊盘 1–4 与 J2 机械焊盘 3/4 接 GND。
- **PCB DRC 与连通性**：`eda.pcb_Drc.check(true,true,true)` 严格检查返回 0 违规；全部网络 0 条未布线 ratline；底层 GND 铺铜重建后再次检查通过；PCB 文档已保存。
- **仿真复验**：沿用 `../simulation/README.md` 记录的嘉立创EDA专业版在线 NGspice 8s 瞬态仿真结果（LED 点亮区间 0.204–1.201 s、4.756–5.201 s、6.204–7.201 s；亮环境 1.75–4.751 s 屏蔽 PIR；回差约 0.225/0.262 mA）。生产板比仿真测试台多出的 C2–C5 去耦、CC 下拉、PTC、TVS、R13 下拉属未参与逻辑仿真的外围保护/去耦/默认偏置件。
- **导出校验**：Gerber 压缩包共 14 个文件（含 3 个钻孔 DRL 与制板说明）；钻孔文件含 27×Ø0.3048 mm 过孔、4×0.8 mm 金属化槽孔（J1）、2×Ø0.6 mm NPTH（J1）、4×Ø2.2 mm NPTH 安装孔；J3 为 SMD 焊盘，无定位孔。BOM 17 行合计 25 个位号；CPL 25 行全部在板内、顶层（J1 旋转 270°，其余 0°）、单位 mm。
- **嘉立创标准模板校验**：`production/jlc/pir_led_switch_bom_jlc.csv` 为 17 行、合计 25 个位号，全部 LCSC 料号匹配 `C\d+`；`production/jlc/pir_led_switch_cpl_jlc.csv` 为 25 行，位号与 BOM 展开集合完全一致，坐标已去除 `mm` 且均在 50.8 × 35.56 mm 板框内（X 5.232–46.228、Y 4.572–32.512），`Layer` 全为 `Top`，`Rotation` 仅 J1 为 270°。

## 生产文件

```text
production/
├── gerber/
│   └── pir_led_switch_gerber.zip        # 嘉立创EDA一键导出（14 个文件：Gerber + 钻孔 + 制板说明）
├── drill/
│   ├── Drill_PTH_Through.DRL            # 金属化孔（含 27 过孔 + J1 4 个金属化槽孔）
│   ├── Drill_PTH_Through_Via.DRL        # 过孔钻孔文件（27 个）
│   └── Drill_NPTH_Through.DRL           # 非金属化孔（J1 2 个定位孔 + 4 个 M2 安装孔）
├── jlc/
│   ├── pir_led_switch_bom_jlc.csv       # 嘉立创 SMT 标准 BOM 模板（Comment, Designator, Footprint, LCSC Part #, Quantity）
│   └── pir_led_switch_cpl_jlc.csv       # 嘉立创 SMT 标准 CPL 模板（Designator, Mid X, Mid Y, Layer, Rotation；坐标单位 mm）
├── bom/
│   ├── pir_led_switch_bom.xlsx          # 嘉立创EDA导出 BOM（溯源用）
│   ├── pir_led_switch_bom.csv           # 由官方导出转换的 UTF-8 逗号分隔版本
│   └── pir_led_switch_bom_lceda_utf16.tsv # 嘉立创EDA原始导出（UTF-16LE、Tab 分隔）
└── cpl/
    ├── pir_led_switch_cpl.xlsx          # 嘉立创EDA导出坐标文件（mm，溯源用）
    ├── pir_led_switch_cpl.csv           # 由官方导出转换的 UTF-8 逗号分隔版本
    └── pir_led_switch_cpl_lceda_utf16.tsv # 嘉立创EDA原始导出（UTF-16LE、Tab 分隔）
```

### 制板/贴片注意事项

1. **Gerber 下单**：直接上传 `production/gerber/pir_led_switch_gerber.zip`，2 层、1.6 mm、1 oz 铜、无阻抗要求、绿色阻焊/白色丝印即可。
2. **SMT 贴片**：嘉立创 PCBA/SMT 下单直接上传 `production/jlc/pir_led_switch_bom_jlc.csv` 与 `production/jlc/pir_led_switch_cpl_jlc.csv`；系统按 `LCSC Part #` 匹配料号并按坐标贴装。标准模板共 17 行 BOM（合计 25 个位号）与 25 行 CPL，已完成换算与一致性校验：CPL 坐标去掉 `mm` 后缀、单位 mm（板内 X 5.232–46.228、Y 4.572–32.512），`Layer` 统一 `Top`，`Rotation` 仅 J1 为 270°、其余 0°。`bom/`、`cpl/` 下的官方导出留作溯源，**不要和标准模板重复上传**。下单时仍应在页面核对物料匹配、库存/价格、贴片预览和极性方向。
3. **J1 的插件风险**：官方导出中 J1 的 `SMD` 字段为 `No`；标准模板虽已去掉该列，但不会改变 J1 的物理封装——J1 含 4 个金属化外壳槽孔与 2 个 NPTH 定位孔，嘉立创审单时仍可能按“含插件焊盘/需人工确认”处理。若系统不接受 J1 走标准 SMT，可让嘉立创审核确认，或从 BOM/CPL 中排除 J1 后手工焊接该座。
4. **J3 库存与方向**：J3 为 Samtec `SSM-103-L-SV`（LCSC `C5760831`）SMD 1×3 2.54 mm 排母，库存较少（查询时约 24 片），下单前请核对实时库存；如缺货需替换为同封装/同脚位的 SMD 排母并重新核对封装。J3 丝印已标注 `5V / OUT / GND`，HC-SR501 模块不采购、不贴片，由用户断电插接并核对模块丝印。
5. **HC-SR501 机械干涉**：HC-SR501 模块体积较大，虽已加宽板框并移动 J3/Q2/RP1，首版投板前仍建议用实物模块试插，确认模块本体不遮挡光敏三极管 Q2，且模块红外探头朝向不被外壳/灯条遮挡。
6. **极性/方向**：C1 为 470µF 贴片电解，注意极性；D1 SMF6.0A 阴极接 +5V、阳极接 GND；Q1 为 AO3400A 低边 NMOS；J2 pin2 为 `LED_RET`，不是 GND，不能接外壳。
7. **电流限制与保护**：AO3400A 方案建议灯条总电流 ≤1.5 A；若使用更大电流灯条，请按主目录 README 更换 Q1 并重新评估走线/散热。F1 保持电流 2 A、D1 当前位于 F1 后 +5V 侧；如需更高浪涌余量，可后续评估升级 PTC 或将 TVS 移到 F1 前 VBUS 侧。
8. **安装孔**：4 × Ø2.2 mm NPTH 适配 M2 螺丝；若外壳需要 M3 或不同孔距，请按结构重新布置孔位。
9. **工程源文件**：本地嘉立创EDA工程位于 `/Users/zhangtao/Documents/LCEDA-Pro/projects/pir_led_switch_ltspice.eprj2`（Board `pir_led_switch_v1`、生产原理图 `pir_led_switch_prod`/`P1`、PCB `pir_led_switch_pcb`）。
