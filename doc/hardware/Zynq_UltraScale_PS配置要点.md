# Zynq UltraScale+ PS 配置要点（XCZU2CG 定制板）

> 适用：硬件工程师提供的核心板（XCZU2CG-2SFVC784I + KSZ9031RNX + USB3320C + eMMC + SD 卡）
> 用途：在 Vivado 里配置 Zynq UltraScale+ MPSoC PS（`zynq_ultra_ps_e`）IP 时的对照参考
> 数据来源：核心板原理图 `FPGA_CORE_V1.0.pdf`、网表 `xczu2cg-2sfvc784i_核心板网表.NET`、引脚分配文档 `CN1_CN2_CN3_引脚分配.md`、KSZ9031RNX 官方数据手册，均已逐项核对

---

## 一、器件型号

| 项 | 值 |
|---|---|
| FPGA Part | **xczu2cg-2sfvc784i**（-2 速度、工业级）|
| 注意 | 不要选成 `-1` / `-e`（之前工程就是错的）|

---

## 二、DDR 配置 ⚠️（最容易错，务必逐项核对）

板上 DDR 颗粒：**MT40A512M16LY-062E**（Micron，8 Gbit = 512M×16，x16 位宽，DDR4-3200，单颗）。

| 参数 | 正确值 | 常见错误 |
|---|---|---|
| Memory Type | **DDR4** | — |
| Speed | **2400**（ZU2CG 最高 2400）| 别选 3200 |
| Data Width（总线位宽）| **16 bit** | ❌ 别选 32 bit |
| DRAM IC Bus Width（单颗位宽）| 16 bit | — |
| Device Density（单颗容量）| **8 Gb**（8192 Mbit）| ❌ 别选 4 Gb |
| Components（颗粒数量）| **1 片**（Single）| ❌ 别选 2 片 |
| Row Address Count | **16** | ❌ 别留 15 |
| ECC | Disabled | — |
| 总容量 | 1 GB（自动）| — |

> 关键点：这颗是 **单颗 x16、8Gbit**，不是常见的"2 片 x16 组成 32bit"。配错会导致 FSBL 卡在 DDR 初始化（表现为 JTAG 调试"等待 FSBL 完成超时"）。

---

## 三、PS MIO Bank 电压

| Bank | MIO 范围 | 电压 |
|---|---|---|
| Bank 500 | MIO0 ~ 25 | **1.8V**（LVCMOS18）|
| Bank 501 | MIO26 ~ 51 | **3.3V**（LVCMOS33）|
| Bank 502 | MIO52 ~ 77 | **3.3V**（LVCMOS33）|

> 之前错误地把 Bank1/2 配成 1.8V，导致 SD1/USB/GEM3（都在 3.3V bank）电平不对。

---

## 四、MIO 引脚分配（逐脚核对）

| MIO | 功能 | 说明 |
|---|---|---|
| 0 ~ 12 | 未用 | **QSPI 禁用**（板子没有 QSPI Flash）|
| 13 ~ 22 | **SD0（eMMC）** | 数据/命令/时钟，8-bit |
| 23 | SD0 bus power | eMMC 复位脚 |
| 24 ~ 25 | 未用 | 悬空 |
| 26 ~ 31 | 未用 | — |
| 32 ~ 33 | 未用 | 无 I2C，**I2C1 禁用** |
| 34 ~ 38 | WiFi/BT（可选）| MIO34=BT_EN、MIO35=BT_RESETN、MIO36=UART1_TX、MIO37=UART1_RX、MIO38=WIFI_IRQ |
| **39** | **USB0 复位** | GPIO，低有效 |
| 40 | PS_LED | GPIO（软件可控 LED）|
| **41** | **PHY 复位** | GPIO，低有效（KSZ9031 RESET_n）|
| **42** | **UART0 RX** | 调试串口 |
| **43** | **UART0 TX** | 调试串口 |
| 44 ~ 45 | 未用 | — |
| **46 ~ 51** | **SD1（SD 卡）** | D0~D3 / CMD / CLK，4-bit |
| **52 ~ 63** | **USB0（ULPI 8-bit）** | USB3320C |
| **64 ~ 75** | **GEM3（RGMII）** | 千兆网口数据/控制 |
| **76** | **GEM3 MDC** | — |
| **77** | **GEM3 MDIO** | — |

---

## 五、外设使能 / 禁用清单

| 外设 | 配置 |
|---|---|
| **UART0** | 使能，MIO42(TX) / MIO43(RX)，115200 |
| **UART1** | 可选（蓝牙），MIO36/37 |
| **SD0** | 使能，eMMC，MIO13~23，8-bit |
| **SD1** | 使能，SD 卡，MIO46~51，4-bit，**无 CD/WP** |
| **GEM3** | 使能，RGMII，MIO64~75，MDIO=MIO76/77 |
| **USB0** | 使能，ULPI，MIO52~63，复位=MIO39 |
| **USB3** | 使能，**GTR Quad505 Lane0**（不是 Lane1）|
| **QSPI** | **禁用** |
| **PCIe** | **禁用** |
| **I2C1** | **禁用** |
| **GEM0/1/2、USB1、其余未用外设** | 禁用 |

---

## 六、时钟要点

| 时钟 | 频率 | 说明 |
|---|---|---|
| PS 参考时钟 | **33.333 MHz** | 板子 X1 晶振 |
| APU | 1200 MHz | APLL |
| DDR | 1200 MHz（接口 600 MHz）| DPLL |
| IOPLL | 1500 MHz | FBDIV=90 |
| LPD_LSBUS | 100 MHz | IOPLL/15 |
| GEM3_REF | **125 MHz** | IOPLL/12（RGMII 用）|
| SDIO1_REF | 187.5 MHz | IOPLL/8 |
| USB0_BUS_REF | 250 MHz | IOPLL/6 |

> 按"Requested Frequency"填写，工具会自动计算分频。参考时钟务必填 33.333 MHz。

---

## 七、软件 / BSP 侧要点

1. **BSP stdout/stdin = `psu_uart_0`**（调试串口是 UART0，不是 UART1）。
2. **网口 PHY 地址 = 4**（KSZ9031 的 PHYAD 被拉成 100=4，不是默认的 0/1）。
3. **网口 PHY 复位**：软件里把 MIO41 配成 GPIO，先拉低 ≥10ms 再拉高。
4. **网口测试用固定 100M**（缺网络变压器，千兆不通），不要依赖读 PHY 状态。
5. **SD 卡测试用 SD1（`psu_sd_1`）**，不是 SD0（那是 eMMC）。

---

## 八、关键坑点（务必记牢）

1. **DDR 是 16bit / 单颗 / 8Gb / row16**（最容易错）。
2. **调试串口是 UART0 @ MIO42/43**。
3. **Bank1/2 是 3.3V**，不是 1.8V。
4. **没有 QSPI、没有 PCIe、没有 I2C**，这三样都关掉。
5. **USB3 在 GTR Lane0**，不是 Lane1。
6. **PHY MDIO 地址是 4**。
7. **USB0 复位 = MIO39，网口 PHY 复位 = MIO41**。

---

## 附：外设连接参考（网表/原理图追踪）

### 网口（GEM3 ↔ KSZ9031RNX，RGMII）

| 信号 | PHY 引脚(U2) | FPGA 球位 | PS 资源 |
|---|---|---|---|
| TXD[3:0] | 22/21/20/19 | C18/B18/G19/A18 | MIO68/67/66/65 |
| TX_CTL | 25 | D19 | MIO69 |
| GTX_CLK | 24 | E19 | MIO64 |
| RXD[3:0] | 27/28/31/32 | D20/G21/G20/B19 | MIO74/73/72/71 |
| RX_CTL | 33 | A19 | MIO75 |
| RX_CLK | 35 | C19 | MIO70 |
| MDC | 36 | B20 | MIO76 |
| MDIO | 37 | F20 | MIO77（1.5K 上拉到 3.3V）|
| RESET_n | 42 | J19 | MIO41（10K 上拉，低有效）|

- PHY 参考时钟：X4 = 25MHz 晶振（XI=46/XO=45，负载电容 15pF）。
- PHY 供电：1.2V 核（VCC_1V2_S3，与 FPGA VCC_PSPLL 共轨）+ 3.3V I/O。
- PHY MDIO 地址：4（PHYAD[2:0]=100）。

### USB2.0（USB0 ULPI ↔ USB3320C）

| 信号 | USB3320C 引脚 | FPGA 球位 | PS 资源 |
|---|---|---|---|
| DATA0~7 | 3/4/5/6/7/9/10/13 | C16/A16/F17/E17/C17/D17/A17/E18 | MIO56/57/54/59/60/61/62/63 |
| DIR | 31 | D16 | MIO53 |
| NXT | 2 | B16 | MIO55 |
| STP | 29 | F18 | MIO58 |
| CLK | 1 | G18 | MIO52 |
| RESET | 27 | H19 | MIO39 |

- USB3.0（SS）走 **PS-GTR Quad505 Lane0**，参考时钟 X2=100MHz。
- USB3 TX 需在载板侧串 100nF 耦合电容（核心板无）。

### SD 卡（SD1）

| 信号 | FPGA 球位 | PS 资源 |
|---|---|---|
| CLK | L21 | MIO51（串 22Ω）|
| CMD | M19 | MIO50 |
| D0 | L20 | MIO46 |
| D1 | H21 | MIO47 |
| D2 | J21 | MIO48 |
| D3 | M18 | MIO49 |

- 无 CD/WP，软件不要依赖卡检测/写保护。
- MIO46~51 属 Bank501（3.3V）。

### eMMC（SD0）

- MIO13~22（数据/命令/时钟）+ MIO23（复位），8-bit，Bank500（1.8V）。
- 芯片：Samsung KLM8G1GETF（8GB）。

---

*文档生成日期：2026-12-23*
