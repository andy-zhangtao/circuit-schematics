# 分段 LED 沙漏 PCB 与生产文件

本目录是 `segmented-led-hourglass` 的 PCB 工程说明与嘉立创生产文件。PCB 在 **嘉立创EDA专业版 V4.1.128** 中由原理图同步建立，使用真实 LCSC 器件与封装，已完成布局、2 层布线、底层 GND 铺铜、严格 DRC 和 Gerber/BOM/CPL 导出。

## 板卡规格

| 项目 | 参数 |
| --- | --- |
| 板框 | 65.02 × 45.01 mm（2560 × 1772 mil），四角 R≈2.0 mm（79 mil）圆角 |
| 叠层 | 2 层，1.6 mm FR-4，Top/Bottom 各 1 oz 铜 |
| 器件 | 38 个位号，全部顶层 SMT；全部绑定 LCSC 料号与现成 SMD 封装/3D 模型，`SMD=Yes` |
| 网络 | 27 个电气网络（`+5V`、`GND`、`CC1`、`CC2`、`LAD1–LAD5`、`VTH1–VTH4`、`RAMP`、`RAMP_A`、`RAMP_B`、`SEG1–SEG4`、`SEG1_G–SEG4_G`、`RESET_G`、`RESET_D`、`TOUCH_A`） |
| 安装孔 | 4 × Ø2.2 mm NPTH（适配 M2 螺丝），坐标见下表 |
| 接口 | J1 USB-C 6P 纯 SMD 卧贴（左板边，旋转 270°）；J2 XH2.54 5P SMD 卧贴（右板边，旋转 90°） |
| 走线 | 自动布线 27/27 网络：`+5V` 20 mil，信号/栅极 10 mil；GND 由顶层走线 + 底层整板铺铜并联 |
| 过孔 | 29 个（孔径 0.3048/0.30505 mm，外径 0.6096 mm）：12 个自动布线过孔 + 17 个 GND 缝合过孔 |
| 铺铜 | 底层整板 `GND` 实心铺铜（非孤岛），通过 17 个缝合过孔与顶层 GND 互连 |
| 触摸复位 | 2 块顶层暴露铜皮焊盘（非 BOM 器件）：`TOUCH_A` / `RESET_G`，尺寸 180×220 mil，间隙 1.016 mm；顶层阻焊开窗、顶层钢网无开口 |
| 丝印 | 板名 `SEGMENTED LED HOURGLASS v1.0`、`USB-C 5V`、`TOUCH RESET`、J2 脚位说明、J2 引脚标注 `5V / S1–S4` |

### 安装孔坐标（原点为板框左下角）

| 孔位 | X (mil) | Y (mil) | X (mm) | Y (mm) | 类型 |
| --- | ---: | ---: | ---: | ---: | --- |
| MH1（左下） | 160 | 160 | 4.064 | 4.064 | Ø2.2 mm NPTH |
| MH2（右下） | 2400 | 160 | 60.960 | 4.064 | Ø2.2 mm NPTH |
| MH3（左上） | 160 | 1612 | 4.064 | 40.945 | Ø2.2 mm NPTH |
| MH4（右上） | 2400 | 1612 | 60.960 | 40.945 | Ø2.2 mm NPTH |

---

## 布局与接口说明

- **电源输入区（左上）**：J1 为 HOAUC `HYCW579-USBC06-650B` 6P 纯 SMD USB-C 卧贴座（`C42400240`，扩展料 1/2），旋转 270° 贴齐左板边；A9/B9=+5V，A5/B5=CC1/CC2，A12/B12 与外壳 7–10=GND。R1/R2 5.1kΩ 分别把 CC1/CC2 下拉到 GND；C1/C3 10µF + C2/C4 100nF 就近去耦。
- **阈值梯区（上中）**：R3–R12 10 只 10kΩ 排成两行；网络标签 LAD1–LAD5 与 VTH1–VTH4 逐个引出，避免中间节点短接。上排 R3–R7（+5V→LAD1→…→VTH4），下排 R8–R12（VTH4→VTH3→VTH2→VTH1→LAD5→GND）。
- **RC 斜坡区（左下/中下）**：R13/R14/R15（3×1MΩ）串联 + C6/C7/C8（3×10µF）并联到 GND，RAMP 节点布到 U1 的 pin2/6/9/13；RAMP 走线远离 Q1–Q4 大电流输出区。
- **比较器区（中）**：U1 LM324DT（`C71035`，基础库）位于板中部，SOIC-14 旋转 0°；pin4=+5V，pin11=GND；四路输出经 R18–R21 100kΩ 下拉后到 Q1–Q4 栅极。
- **输出区（右侧）**：Q1–Q4 AO3400A（`C20917`）旋转 180°，漏极（pin3）靠近 J2，源极（pin2）接 GND，栅极（pin1）接 SEG1_G–SEG4_G；R18–R21 紧贴各自栅极。J2 为 Bossie `BX-XH2.54-5PLT`（`C18077884`，扩展料 2/2），旋转 90° 置于右板边：pin1=+5V，pin2–5=SEG1–SEG4，pin6/7 机械焊盘=GND。
- **触摸复位区（下中）**：两块 180×220 mil 顶层暴露铜皮焊盘位于板下缘中部，中心分别在 `(1000,230)`、`(1220,230)` mil（25.4/30.988 mm，5.842 mm），间隙 40 mil≈1.016 mm。R17 100kΩ 从 +5V 上拉到 `TOUCH_A`；`RESET_G` 接 R16 1MΩ 下拉、C5 100nF、Q5 栅极；Q5 漏极 `RESET_D` 经 R22 100Ω 接 RAMP。铜皮焊盘不属于任何元器件，不出现在 BOM/CPL 中。
- **输入/输出方向**：J1 在左板边、J2 在右板边；若装入外壳，左右两侧分别留出 USB-C 插头与 XH2.54 端子线拔插空间。

---

## 原理图与 PCB 校验记录（2026-12-26）

- **生产原理图**：38 个位号 / 41 个 U1 子单元符号 / 106 个引脚全部放置并打网络标签；EasyEDA 网表与 `../README.md` 网络表逐脚一致（27 个网络）。
- **原理图 DRC/ERC**：`eda.sch_Drc.check(true,false,true)` 返回 1 条 `SHOWDANDLING` 警告（`TOUCH_A` 单端网络，另一端为 PCB 铜皮焊盘，故意不建原理图器件）；无其他错误。
- **PCB 同步**：`eda.pcb_Document.importChanges(undefined,true)` 导入 38 个器件；全部重新布局到板内，无器件重叠、无焊盘越界。
- **自动布线**：`eda.pcb_Document.autoRouting()` 返回 `success:true`、`totalNetsCount:27`、`successNetsCount:27`、`failedNets:[]`。
- **铺铜与过孔**：底层 GND 铺铜在加入 17 个缝合过孔后重建成功（`rebuildCopperRegionsByLayer(2)` 返回 1 个 poured 区域）；总过孔 29 个。
- **PCB DRC / 飞线**：`eda.pcb_Drc.check(true,true,true)` 返回 `[]`（0 违规）；`startCalculatingRatline()` 后 `getRatlines()` 总数 0。
- **触摸焊盘**：导出 Gerber 中 `Gerber_TopLayer.GTL` 和 `Gerber_TopSolderMaskLayer.GTS` 均包含两块触摸焊盘，`Gerber_TopPasteMaskLayer.GTP` 不包含（钢网不印锡膏），`Drill_*` 中无额外孔。

---

## 生产文件

```text
production/
├── gerber/
│   └── segmented_led_hourglass_gerber.zip   # 嘉立创EDA 一键导出（14 个文件：Gerber + 钻孔 + 下单说明）
├── drill/
│   ├── Drill_PTH_Through.DRL                # 金属化孔（29 个过孔；无插件通孔器件）
│   ├── Drill_PTH_Through_Via.DRL            # 过孔钻孔文件（29 个）
│   └── Drill_NPTH_Through.DRL               # 非金属化孔（仅 4×Ø2.2 mm 安装孔）
├── jlc/
│   ├── segmented_led_hourglass_bom_jlc.csv  # 嘉立创 SMT 上传 BOM（11 行 / 38 位号，2 种扩展料）
│   └── segmented_led_hourglass_cpl_jlc.csv  # 嘉立创 SMT 上传 CPL（38 行，坐标 mm）
├── bom/
│   ├── segmented_led_hourglass_bom.xlsx     # 嘉立创EDA 导出 BOM（溯源用）
│   ├── segmented_led_hourglass_bom.csv      # UTF-8 逗号分隔版本
│   └── segmented_led_hourglass_bom_lceda_utf16.tsv  # 官方原始导出（UTF-16LE、Tab 分隔）
└── cpl/
    ├── segmented_led_hourglass_cpl.xlsx     # 嘉立创EDA 导出坐标文件（溯源用）
    ├── segmented_led_hourglass_cpl.csv      # UTF-8 逗号分隔版本
    └── segmented_led_hourglass_cpl_lceda_utf16.tsv    # 官方原始导出（UTF-16LE、Tab 分隔）
```

### 导出校验摘要

| 项目 | 结果 |
| --- | --- |
| Gerber 文件数 | 14（Top/Bottom 铜、Top/Bottom 阻焊、Top/Bottom 丝印、Top 钢网、板框、文档层、钻孔图、PTH/NPTH/Via DRL、下单说明） |
| 板框 | 65.024 × 45.009 mm 圆角矩形 |
| NPTH 钻孔 | 4 个 Ø2.19964 mm，坐标 (4.064,4.064)、(60.96,4.064)、(4.064,40.9448)、(60.96,40.9448) mm |
| PTH/Via 钻孔 | 29 个（17 个 Ø0.30480 mm + 12 个 Ø0.30505 mm）；无 J1/J2 插件孔 |
| 官方 BOM | 11 行，38 个唯一位号，总数量 38 |
| 官方 CPL | 38 行，与 BOM 位号集合一致；X 5.588–59.411 mm，Y 10.668–37.338 mm；全部 Top / SMD=Yes |
| CPL 旋转 | 0°×32、90°×1（J2）、180°×4（Q1–Q4）、270°×1（J1） |
| JLC BOM | 11 行 / 38 位号；LCSC 料号 11 种，全部匹配 `C\d+` |
| JLC CPL | 38 行；与 JLC BOM 展开位号集合完全一致，全部 Top |
| 扩展料 | 仅 J1 `C42400240`、J2 `C18077884`；其余 36 个位号全部 Basic Part |

---

## 制板 / 贴片注意事项

1. **制板下单**：上传 `production/gerber/segmented_led_hourglass_gerber.zip`；2 层、1.6 mm、1 oz 铜、常规绿色阻焊/白色丝印。板厚、铜厚如改动，请重新核对大电流温升。
2. **SMT 下单**：只上传 `production/jlc/segmented_led_hourglass_bom_jlc.csv` 与 `production/jlc/segmented_led_hourglass_cpl_jlc.csv`。共 11 行 BOM（38 个位号）与 38 行 CPL，全部 Top 面、SMD；J1、J2 为仅有的 2 种扩展料（按 LCSC 料号收 2 种上料费）。下单时核对物料匹配、库存、价格、贴片预览和方向。
3. **无手焊件**：PCB 全部 38 个器件均为 SMD；触摸铜皮与安装孔不是元器件。用户只需准备 USB-C 5V ≥2A 适配器、XH2.54 5P 端子线和 4 段 5V 两线 LED 灯带。
4. **J1/J2 方向**：J1 为 270°、J2 为 90°。J1 为 USB-C 6P 纯 SMD（无 PTH 槽孔）；J2 为 XH2.54 5P SMD，丝印 `5V / S1–S4` 对应 pin1–5，6/7 为机械焊盘接 GND。请按板边实际方向准备外壳开孔。
5. **灯带接线**：J2 pin1=+5V 公共正极；pin2–5 分别接 SEG1–SEG4 各段负极；pin6/7=GND。灯带总电流建议 ≤1.2A，单段 ≤0.3A；不要接 12V 灯带或可寻址灯带。
6. **触摸铜皮**：位于板下缘，直接裸露；不要在该区域涂三防漆/贴胶带，否则手指无法桥接。保持两块铜皮之间清洁干燥，避免金属碎屑短接（短接会持续复位，使 4 段保持全亮）。
7. **保护与电源**：本板未放置 TVS、PTC、反接保护，依赖 USB 适配器限流；首次上电建议使用带限流功能的 5V 电源并测量总电流。
8. **工程源文件**：本地嘉立创EDA专业版工程位于 `/Users/zhangtao/Documents/LCEDA-Pro/projects/Segmented LED Hourglass.eprj2`（Board `Board1`，原理图 `Schematic1` / P1 `4e271b850aa3b9e4`，PCB `6721d4f5416090f7`）。
