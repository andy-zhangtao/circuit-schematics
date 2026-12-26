# PIR + 光敏 LED 灯条开关 PCB（v2.0）

本目录是 `pir-led-strip-switch` 的 PCB 工程与生产文件。PCB 在 **嘉立创EDA专业版 V4.1.128** 中由生产原理图建立，使用真实 LCSC 器件与封装，已完成布局、2 层布线、GND 铺铜、严格 DRC 和生产文件导出。v2.0 已改为 **全部 25 个位号 SMD、全部嘉立创 SMT**，无手焊件。

## 板卡规格

| 项目 | 参数 |
| --- | --- |
| 板框 | 50.8 × 35.56 mm（2000 × 1400 mil），四角 R1.52 mm 圆角 |
| 叠层 | 2 层，1.6 mm FR-4，Top/Bottom 各 1 oz 铜 |
| 器件 | 25 个位号，全部位于顶层，全部绑定 LCSC 料号与现成 SMD 封装/3D 模型，`SMD=Yes` |
| 网络 | 12 个电气网络（`+5V`、`GND`、`CC1`、`CC2`、`LIGHT`、`LIGHT_G`、`PIR_OUT`、`N_MID`、`G_P`、`CTRL`、`GATE`、`LED_RET`） |
| 安装孔 | 4 × Ø2.2 mm NPTH（适配 M2 螺丝），坐标见下表 |
| 走线 | 自动布线信号/GND 10 mil，`+5V` 顶层 20 mil；另在底层增加 **50 mil 宽 `+5V` 母线和 50 mil 宽 `LED_RET` 母线**作为大电流并联通路；GND 底层整板铺铜 |
| 过孔 | 21 个（孔径约 0.305 mm / 外径 0.61 mm）：4 个自动布线信号过孔（`G_P`、`PIR_OUT`）、13 个 GND 缝合过孔、2 个 `+5V` 母线过孔、2 个 `LED_RET` 母线过孔 |
| 铺铜 | 底层整板 `GND` 铺铜 |
| 丝印 | 位号 + 接口标注：`USB-C 5V`、J3 `5V / OUT / GND`、J2 `LED +5V / LED_RET`、Q2 `E / C`、板名 `PIR LED SWITCH v2.0` |

### 安装孔坐标（原点为板框左下角）

| 孔位 | X (mil) | Y (mil) | X (mm) | Y (mm) |
| --- | ---: | ---: | ---: | ---: |
| MH1（左上） | 100 | 280 | 2.540 | 7.112 |
| MH2（左中） | 100 | 700 | 2.540 | 17.780 |
| MH3（右上） | 1900 | 280 | 48.260 | 7.112 |
| MH4（右下） | 1900 | 1030 | 48.260 | 26.162 |

## 布局与接口说明

- **电源输入区（左侧）**：J1 为 HYCW579-USBC06-650B 6P 纯 SMD USB-C 卧贴座（LCSC C42400240，旋转 270° 贴齐左板边），无 PTH 槽孔和 NPTH 定位孔；A9/B9 为 VBUS、A12/B12 与外壳焊盘 7–10 为 GND、A5/B5 为 CC1/CC2；R1/R2 5.1kΩ 下拉到 GND；C2/C3/C4 负责输入与逻辑去耦。v2.0 已移除 F1 PTC 与 D1 TVS，输入保护依赖 USB 适配器。
- **灯条输出区（底部）**：J2 为 JST-XH 2P SMD 座（LCSC C18077881），pin1=`+5V`，pin2=`LED_RET`；Q1 AO3400A 低边开关位于其左上方；C1 10µF MLCC 靠近输出侧。`+5V` 通过底层 50 mil 母线（J1 附近 → 板下缘 → J2 附近）与顶层 20 mil 并联；`LED_RET` 通过底层 50 mil 母线（Q1 漏极附近 → J2 pin2 附近）与顶层 10 mil 并联，降低大电流压降与温升。
- **PIR 接口区（右上）**：J3 为 Samtec `SSM-103-L-SV` SMD 1×3 2.54 mm 排母（LCSC C5760831，无定位孔）；pin1=+5V、pin2=`PIR_OUT`、pin3=GND；C5 就近去耦；R13 100kΩ 将 `PIR_OUT` 下拉到 GND。HC-SR501 模块不贴片，由用户插接。
- **光敏与离散逻辑区（中左部）**：Q2 ZSPT-1608C-08-Z3 光敏三极管位于板子左侧（避开 HC-SR501 模块本体遮挡）；R3 上拉、R10/R11 分压、R6 正反馈紧邻 Q2；Q3/Q4 AO3400A（串联 NMOS）与 Q5 AO3401A（P-MOS 高边）从 Q2 右侧排列到板中部；R12 上拉、R7 下拉（**5.1k，C27834**）、C6 滤波与 R8/R9 栅极驱动靠近各自 MOS。v2.0 不再有 U1、RP1、R4/R5。
- **USB-C 座**：J1 为纯 SMD 封装，所有焊盘均为矩形 SMD 焊盘；钻孔文件中没有 J1 金属化槽孔，也没有 J1 NPTH 定位孔。

## v2.0 全 SMT 说明

v2.0 的 25 个位号全部放进 `production/jlc/` 上传文件，嘉立创可一次贴完：

- **扩展料（4 种）**：J1 `C42400240`（HYCW579-USBC06-650B，USB-C 6P SMD）、Q2 `C5337510`（ZSPT-1608C-08-Z3 光敏三极管）、J2 `C18077881`（BX-XH2.54-2PLT，XH2.54 2P SMD）、J3 `C5760831`（SSM-103-L-SV，1×3 SMD 排母）。
- **基础库（21 个位号）**：C1/C3 `C15850`、C2/C4/C5/C6 `C49678`、R1/R2/R7 `C27834`（R7 为 5.1k 关断修正料）、R3 `C17414`、R6/R10/R11/R12/R13 `C149504`、R8 `C17408`、R9 `C17514`、Q1/Q3/Q4 `C20917`、Q5 `C15127`。
- **无手焊件**：C1/D1/F1/J2/J3/RP1/U1 旧手焊清单已取消；`pir_led_switch_hand_solder_bom.csv` 已删除。
- `production/bom/` 与 `production/cpl/` 保留完整 25 位号官方导出作为溯源；嘉立创 SMT 下单上传 `production/jlc/` 下的 BOM 与 CPL 即可。

## 验证记录（2026-12-22）

- **生产原理图 ERC**：`eda.sch_Drc.check(true,false,true)` 返回 `[]`（0 违规）；25 个唯一位号、全部引脚已分配网络标签；无未连接/单脚网络。
- **网表一致性**：生产原理图与 PCB 焊盘网络逐脚核对，v2.0 的 12 个网络及全部 25 个器件与主目录 README 网表一致；J1 外壳焊盘 7–10 接 GND；Q5 使用完整基础库设备 `AO3401A_C15127`（非不完整 `AO3401A_P`）。
- **PCB DRC 与连通性**：`eda.pcb_Drc.check(true,true,true)` 严格检查返回 0 违规；全部网络 0 条未布线 ratline；`autoRouting()` 12/12 网络布通；底层 GND 铺铜与 `+5V`/`LED_RET` 50 mil 母线重建后再次检查通过；PCB 文档已保存。
- **大电流路径**：顶层 `+5V` 20 mil + 底层 50 mil 并联；顶层 `LED_RET` 10 mil + 底层 50 mil 并联；GND 使用底层整板铺铜 + 13 个缝合过孔。曾尝试直接把全部顶层 `+5V` 改为 30 mil、`LED_RET` 改为 40 mil，产生 29 个间距错误，因此改用底层并联母线方案，最终 DRC 0。
- **SPICE 验证（2026-12-22）**：NGspice-47 四稳态 DC、8s 瞬态与回差仿真通过；发现原 R7=100k 在暗 + PIR 低时通过 R3/R6 把 CTRL 抬到约 2.16V 导致 Q1 误导通，已把 R7 改为 5.1k（C27834），并完成原理图 ERC、PCB import 同步、位置恢复、DRC 0 / ratline 0 与生产文件重导出；v2.0 仍待实物验证。详细结果见 `../simulation/README.md`。
- **导出校验**：Gerber 压缩包共 14 个文件（含 3 个钻孔 DRL 与制板说明）；`Drill_NPTH_Through.DRL` 仅 4×Ø2.2 mm 安装孔（无 J1 定位孔）；`Drill_PTH_Through.DRL`/`Drill_PTH_Through_Via.DRL` 共 21 个 Ø0.3048/0.30505 mm 过孔，无 J1 金属化槽孔。完整 BOM 13 行合计 25 个位号；完整 CPL 25 行全部在板内、顶层（J1 旋转 270°，其余 0°）、`SMD=Yes`、单位 mm；R7 料号已同步为 `0805W8F5101T5E` / `C27834`（5.1k），CPL 坐标保持 `(30.48, 18.796)mm` 不变。
- **嘉立创 SMT 模板校验**：`production/jlc/pir_led_switch_bom_jlc.csv` 为 **13 行、合计 25 个位号**，全部 LCSC 料号匹配 `C\d+`；扩展料恰好为 J1/Q2/J2/J3 四种，其余 21 个位号均为基础库。`production/jlc/pir_led_switch_cpl_jlc.csv` 为 **25 行**，位号与 SMT BOM 展开集合完全一致，坐标已去除 `mm` 且均在 50.8 × 35.56 mm 板框内（X 5.588–46.228、Y 4.572–32.512），`Layer` 全为 `Top`，`Rotation` 仅 J1 为 270°。

## 生产文件

```text
production/
├── gerber/
│   └── pir_led_switch_gerber.zip        # 嘉立创EDA一键导出（14 个文件：Gerber + 钻孔 + 制板说明）
├── drill/
│   ├── Drill_PTH_Through.DRL            # 金属化孔（仅 21 个过孔，无 J1 槽孔）
│   ├── Drill_PTH_Through_Via.DRL        # 过孔钻孔文件（21 个）
│   └── Drill_NPTH_Through.DRL           # 非金属化孔（仅 4 个 M2 安装孔，无 J1 定位孔）
├── jlc/
│   ├── pir_led_switch_bom_jlc.csv       # 嘉立创 SMT 上传 BOM（13 行 / 25 位号，4 种扩展料）
│   └── pir_led_switch_cpl_jlc.csv       # 嘉立创 SMT 上传 CPL（25 行，坐标 mm）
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
2. **SMT 贴片（v2.0 全 SMT）**：嘉立创 PCBA/SMT 下单只上传 `production/jlc/pir_led_switch_bom_jlc.csv` 与 `production/jlc/pir_led_switch_cpl_jlc.csv`。模板共 **13 行 BOM（合计 25 个位号）** 与 **25 行 CPL**，全部 `SMD=Yes`、Top 面；J1、Q2、J2、J3 为仅有的 4 种扩展料，其余 21 个位号均为基础库。坐标已去掉 `mm` 后缀，单位 mm（板内 X 5.588–46.228、Y 4.572–32.512），`Rotation` 仅 J1 为 270°、其余 0°。下单时仍应在页面核对物料匹配、库存/价格、贴片预览和极性方向。
3. **无手焊件**：v2.0 不需要任何手焊。HC-SR501 模块仍由用户自行购买并插到 J3 排母；J2 为 XH2.54 2P 座，需要配 XH2.54 2P 端子线连接灯条。
4. **J3 库存与方向**：J3 保持 Samtec `SSM-103-L-SV`（LCSC `C5760831`）SMD 1×3 2.54 mm 排母，库存较少（此前查询约 24 片，5 片打样够用），下单前请核对实时库存；如缺货需替换为同封装/同脚位的 SMD 排母并重新核对封装。J3 丝印已标注 `5V / OUT / GND`。HC-SR501 模块不贴片，由用户断电插接并核对模块丝印。
5. **HC-SR501 机械干涉**：HC-SR501 模块体积较大，首版投板前仍建议用实物模块试插，确认模块本体不遮挡 Q2 光敏三极管，且红外探头朝向不被外壳/灯条遮挡。
6. **极性/方向**：Q2 为 ZSPT-1608C-08-Z3（LCSC C5337510，最小起订 10 片），pin1=发射极（GND）、pin2=集电极（LIGHT），0603 封装注意方向；Q1/Q3/Q4 为 AO3400A NMOS（pin1=G, pin2=S, pin3=D）；Q5 为 AO3401A PMOS（pin1=G, pin2=S, pin3=D），源极 2 脚必须接 +5V，注意与 Q1 方向区分；J2 pin2 为 `LED_RET`，不是 GND，不能接外壳。
7. **电流限制与保护**：AO3400A 方案建议灯条总电流 ≤1.5 A；如使用更大电流灯条，请更换 Q1 与连接器并重新评估走线与散热。**v2.0 无 F1 PTC、无 D1 TVS、无 470µF 电解**，只能用于带限流保护的 5V USB 适配器；若需要输入浪涌/短路保护，需要下一版加回保护件（增加 2 种扩展料上料费）。
8. **安装孔**：4 × Ø2.2 mm NPTH 适配 M2 螺丝；若外壳需要 M3 或不同孔距，请按结构重新布置孔位。
9. **工程源文件**：本地嘉立创EDA工程位于 `/Users/zhangtao/Documents/LCEDA-Pro/projects/pir_led_switch_ltspice.eprj2`（Board `pir_led_switch_v1`、生产原理图 `pir_led_switch_prod`/`P1`、PCB `pir_led_switch_pcb`）。
