# v2.0 SPICE 仿真验证（NGspice-47）

本目录包含 **v2.0 离散 MOS 逻辑** 的 SPICE 仿真模型、网表、波形和验证记录。v1.x（MCP6547 比较器方案）的旧模型与波形已归档到 [`legacy_v1_mcp6547/`](legacy_v1_mcp6547/)，仅作历史参考，不再代表当前电路。

![v2.0 瞬态仿真波形](waveforms.svg)

![v2.0 回差验证波形](waveforms_hysteresis.svg)

> **本次仿真直接发现并修正了一个 v2.0 原理图缺陷。** 原 v2.0 把 R7 设为 100kΩ；在“暗 + PIR 低”时，LIGHT≈4.5V 会通过 R6（100kΩ）和 R3（10kΩ）在 CTRL 上形成分压，使 CTRL≈2.16V，足以让 Q1 AO3400A 误导通（仿真中灯条电流约 1A，灯条无法关闭）。把 **R7 从 100kΩ 改为 5.1kΩ（LCSC C27834，同名 0805 基础库）** 后，关断状态 CTRL≈0.211V，低于 AO3400A Vgs(th) 最小值 0.65V，逻辑恢复正常。电路板、BOM、CPL、JLC SMT 文件和文档均已同步更新；R7 封装不变，PCB 布局无需改线。

## 文件

| 文件 | 作用 |
| --- | --- |
| `easyeda_ngspice_netlist.cir` | v2.0 自包含 8s 瞬态网表（内嵌 AO3400A / AO3401A 简化模型，可直接用 NGspice 运行；若要粘贴到嘉立创EDA NGspice，按需去掉 `.control/run/quit/.endc` 块） |
| `v2_mos_models.lib` | v2.0 使用的简化 AO3400A / AO3401A 子电路模型 |
| `v2_hysteresis_pir_high.cir` | 回差验证网表：PIR_OUT 恒定 3.3V，光敏电流由暗→亮→暗缓慢变化 |
| `v2_dc_four_states.cir` | 四稳态 DC 工作点检查网表（默认暗 + PIR 低，修改 `II1` / `VV2` 可得其他三态） |
| `waveforms.svg` | v2.0 8s 瞬态仿真波形（LIGHT/LIGHT_G、PIR_OUT、G_P/N_MID、CTRL/GATE、LED_RET） |
| `waveforms_hysteresis.svg` | v2.0 回差验证波形（Q2 等效电流、LIGHT/LIGHT_G、CTRL/LED_RET） |
| `legacy_v1_mcp6547/` | v1.x MCP6547 方案的历史 netlist、行为模型、LTspice 工程与旧波形（不适用于 v2.0） |

## 仿真模型与等效

| 实际器件 | 仿真模型 / 参数 | 说明 |
| --- | --- | --- |
| USB-C 5V 输入 | `VV1 = 5V` 理想电压源 | 未模拟适配器内阻和 USB 线缆压降 |
| Q2 光敏三极管 | `II1` 脉冲电流源 | `PULSE(0 0.45m 1.5 0.5 0.5 2.5 7)`：0A=暗，0.45mA=亮；1.5–2.0s 渐亮、2.0–4.5s 亮、4.5–5.0s 渐暗 |
| HC-SR501 PIR_OUT | `VV2` 脉冲电压源 | `PULSE(0 3.3 0.2 1m 1m 1 2)`：0.2–1.2s、2.2–3.2s、4.2–5.2s、6.2–7.2s 输出 3.3V |
| Q1 / Q3 / Q4 AO3400A | `AO3400A` 简化 LEVEL=1 NMOS 子电路 | VTO=0.90V，KP=12A/V²，λ=0.01；约 Rds≈52mΩ@Vgs=2.5V、23mΩ@Vgs=4.5V；Cgs=600pF、Cgd=60pF、体二极管简化模型 |
| Q5 AO3401A | `AO3401A` 简化 LEVEL=1 PMOS 子电路 | VTO=-0.90V，KP=4A/V²，λ=0.02；约 Rds≈61mΩ@Vgs=-5V、156mΩ@Vgs=-2.5V；Cgs=650pF、Cgd=100pF、体二极管简化模型 |
| 灯条 | `RLOAD = 5Ω`（+5V → LED_RET） | 等效 5V/1A 恒阻负载；真实 LED 灯条为非线性和恒流特性，需实测确认 |
| C1/C3 | 10µF ×2 | 与板载 10µF MLCC 一致（v2.0 无 470µF 电解） |
| C2/C4/C5/C6 | 100nF ×4 | 与板载一致 |
| R1/R2 CC 下拉 | 未包含 | 只影响 USB-C 取电协议，不参与控制逻辑 |

> 这些 MOSFET 模型是 **简化板级模型**，不是 Alpha & Omega 原厂 SPICE 模型；用于验证逻辑状态、栅极电平和粗略压降/时序，不用于精确开关损耗、EMI、热或极限参数签核。

## 仿真结果（NGspice-47，2026-12-22）

### 1. 四稳态 DC 工作点（5V，1A 负载，R7=5.1k）

| 环境 | PIR | LIGHT | LIGHT_G | PIR_OUT | G_P | CTRL | GATE | LED_RET | 灯条 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 暗（I1=0） | 低（0V） | 4.366V | 2.183V | 0V | 5.000V | 0.211V | 0.211V | 5.000V | **灭** |
| 暗（I1=0） | 高（3.3V） | 4.783V | 2.391V | 3.3V | 0.000V | 5.000V | 4.999V | 0.020V | **亮** |
| 亮（I1=0.45mA） | 低（0V） | 0.437V | 0.218V | 0V | 5.000V | 0.021V | 0.021V | 5.000V | **灭** |
| 亮（I1=0.45mA） | 高（3.3V） | 0.437V | 0.218V | 3.3V | 5.000V | 0.021V | 0.021V | 5.000V | **灭** |

关键点：

- 暗 + PIR 高时 Q3/Q4 串联导通，G_P 从 5V 拉到 0V，Q5 导通，CTRL/GATE≈5V，Q1 导通，LED_RET≈0.020V（1A 下 Q1 压降约 20mV）。
- 黑暗 + PIR 低时 G_P=5V，Q5 关断；**R7=5.1k 把 CTRL 压到 0.211V**，远低于 Q1 的 Vgs(th) 最小值 0.65V，灯条可靠熄灭。
- 亮环境时 LIGHT_G≈0.218V，Q3 关断，即使 PIR 为高也不能点亮灯条。

### 2. 8s 瞬态（`easyeda_ngspice_netlist.cir`）

- PIR 高电平区间：0.2–1.2s、2.2–3.2s、4.2–5.2s、6.2–7.2s。
- 亮环境判据 `LIGHT < 2.5V` 区间：1.738–4.708s。
- **LED 点亮区间（LED_RET < 2.5V）**：**0.200–1.203s、4.674–5.203s、6.200–7.203s**。
- 2.2–3.2s、4.2–4.5s 的 PIR 高脉冲处于亮环境区间，全部被屏蔽，验证了“环境亮强制关灯”。
- 4.5–5.0s 光敏电流逐渐减小，4.674s 时 LIGHT 回升使 Q3 导通，灯在 PIR 仍为高时重新点亮，直到 5.2s PIR 撤除。
- 稳态灯条电流约 0.997A；输入瞬时峰值电流约 1.70A（由 C6/开关边沿引起，持续时间为 ns 级，不代表稳态负载）。

### 3. 回差验证（PIR 恒高 3.3V，`v2_hysteresis_pir_high.cir`）

- LED 点亮区间：0–1.884s、4.675–8.0s。
- 由暗变亮、灯关闭：1.8829s，`LIGHT`≈1.786V，`LIGHT_G`≈0.901V，对应 Q2 等效电流 **≈0.345mA**。
- 由亮变暗、灯开启：4.6749s，`LIGHT`≈2.221V，`LIGHT_G`≈0.902V，对应 Q2 等效电流 **≈0.293mA**。
- 回差约 **0.052mA（约 15%）**；Q3 栅极本身在 0.90V 附近翻转，R6 从 CTRL 引入的正反馈改变了触发翻转所需的 Q2 电流，因此形成等效光敏电流回差。

### 4. Q3 Vgs(th) 工艺角检查（3.33Ω / 1.5A 负载）

把模型 VTO 分别设为 0.65V、0.90V、1.45V（AO3400A 数据手册 Vgs(th) 范围）：

| VTO | 暗 + PIR 高 LED_RET | 暗 + PIR 低 LED_RET | 亮 + PIR 高 LED_RET |
| ---: | ---: | ---: | ---: |
| 0.65V | 0.029V | 5.000V | 5.000V |
| 0.90V | 0.030V | 5.000V | 5.000V |
| 1.45V | 0.035V | 5.000V | 5.000V |

三种阈值下逻辑状态均正确；阈值偏高时 Q1/Q3 压降仅略有增加。该检查只扫了 AO3400A 的 VTO，未覆盖全部工艺角与温度、电源容差。

## 复现步骤

本机安装 NGspice（当前为 Homebrew `ngspice` 47）后，在 `simulation/` 目录执行：

```bash
cd simulation
ngspice -b v2_dc_four_states.cir
ngspice -b v2_hysteresis_pir_high.cir
ngspice -b easyeda_ngspice_netlist.cir
```

- `v2_dc_four_states.cir` 会打印 `LIGHT/LIGHT_G/PIR_OUT/N_MID/G_P/CTRL/GATE/LED_RET` 及输入电流；把其中的 `II1` 在 `0` / `0.45m`、`VV2` 在 `0` / `3.3` 之间切换即可复现四个稳态。
- `v2_hysteresis_pir_high.cir` 与 `easyeda_ngspice_netlist.cir` 已带 `.control run quit .endc`，`ngspice -b` 可直接运行并完成 8s 瞬态；若需要导出 CSV 数据，可在临时副本中把 `.control` 块替换为：
  ```spice
  .control
  set wr_vecnames
  set wr_singlescale
  option numdgt=7
  tran 1m 8 0 1m
  wrdata v2_transient_8s.dat v(light) v(light_g) v(pir_out) v(n_mid) v(gp) v(ctrl) v(gate) v(led_ret) i(vv1)
  quit
  .endc
  ```
- 波形 SVG 由上述 `wrdata` 导出数据绘制；图中绿色阴影表示 `LED_RET < 2.5V`（灯亮）区间，浅黄色阴影表示 `LIGHT < 2.5V`（环境亮）区间。

## 局限与后续实物验证

1. **模型是简化的 LEVEL=1 模型**：未使用 AOS 原厂模型，未建模栅极电荷平台、Rds 温度系数、封装寄生、体二极管反向恢复和开关损耗；不应用于 EMI/热签核。
2. **Q2 用理想脉冲电流源等效**：未建模光敏三极管暗电流、光谱响应、视角、灯条直射光自反馈。实板上 Q2 必须遮挡灯条直射光，否则可能自激振荡。
3. **PIR 用理想矩形脉冲等效**：HC-SR501 的 30–60s 预热、灵敏度、约 60s 延时、H 可重复触发、输出纹波均需实物确认。
4. **灯条用 5Ω 电阻等效**：真实 5V LED 灯条非恒阻，且线缆/接插件有压降；满载电流和温升需实物测量。
5. **未覆盖 USB-C CC 协议、USB 适配器限流、PCB 走线寄生、TVS/PTC**：v2.0 已移除 TVS/PTC，输入保护依赖适配器。
6. **仍需首板实测**：四象限逻辑、亮暗阈值/回差、Q1/Q5 温升、灯条满载 1–1.5A 压降与长时间稳定性；建议首板先用限流 5V 电源、小电流灯条验证。
