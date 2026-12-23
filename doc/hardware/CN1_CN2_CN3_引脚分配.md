# FPGA 核心板（XCZU2CG-SFVC784I）对外接口 CN1 / CN2 / CN3 完整引脚映射

> 面向软件/逻辑开发的接口定义书。每个对外信号都追到了 U23 的 BGA 球位与原理图引脚名，
> 经芯片转接的信号同时给出「连接器脚 → 转接芯片脚 → FPGA 脚 → PS 资源」全链路。
> 数据来源：网表 `扩展连接器.NET` + 原理图 `FPGA_CORE_V1.0.pdf`。

## 1. 平台概要

| 项目 | 内容 |
|---|---|
| FPGA | U23 = XCZU2CG-2SFVC784I（Zynq UltraScale+ MPSoC） |
| 连接器 | CN1 / CN2 / CN3，各 80Pin / 0.5mm，AXK6F80337YG |
| 供电 | 5V 由 CN3-71/73/75/77/79 输入 |
| PL 可用 IO | 104 根 = 52 对差分，全部在 CN1/CN2，无电源脚 |
| PL Bank 电压 | Bank64/65/66 的 VCCO = **1.8V**（VCC_1V8）；差分 IOSTANDARD 用 `LVDS` |
| PS MIO 电压 | Bank500(MIO0~25)=1.8V；Bank501(MIO26~51)=**3.3V**；Bank502(MIO52~77)=**3.3V** |
| PL 时钟 | X3 50MHz LVDS → IO_L14P_T2L_N2_GC_64(AC4) / IO_L14N_T2L_N3_GC_64(AC3)，未引到连接器 |
| PS 时钟 | PS_REF_CLK = 33.3333MHz（X1）→ R16 |
| PS-GTR | Quad505 Lane0，参考时钟 100MHz（X2 → F23/F24） |

## 2. 软件速查表：每个接口由谁驱动

| 接口 | 连接器引脚 | 板上器件 | FPGA/PS 侧资源 | 软件动作 |
|---|---|---|---|---|
| **千兆网口** | CN3-2/4, 8/10, 14/16, 20/22（MDI 4 对）+ CN3-1/3（LED） | U2 KSZ9031RNXIC | **PS GEM3（RGMII）**：MIO64~77；复位 MIO41 | PS 端开 GEM3（RGMII 3.3V），配 PHY 地址/MDIO |
| **USB2.0** | CN3-7(D-) / 9(D+) | U1 USB3320C（ULPI） | **PS USB0 ULPI 8bit**：MIO52~63；复位 MIO39；CLK 由 MIO52 输出 | PS 端开 USB0 = ULPI，MIO52~63 |
| **USB3.0** | CN3-26/28(TX), 32/34(RX) | 无，直连 | **PS-GTR Quad505 Lane0**：TX=E26/E25，RX=F28/F27 | PS 端开 USB0 的 GTR Lane0；100MHz 参考时钟 |
| **SD 卡** | CN3-48/50/52/54/56/58 | 无，直连（CLK 串 R22=22Ω） | **PS SD1**：MIO51/50/49/48/47/46（3.3V） | PS 端开 SD1 4-bit；无 CD/WP |
| **调试串口** | CN3-60 / 62 | 无 | **PS UART1**：MIO43 / MIO42（3.3V） | PS 端开 UART1 |
| **JTAG** | CN3-64~70 | 无 | PS_JTAG_TDI(R18) / TMS(N21) / TCK(R19) / TDO(T21) | 无需约束 |
| **PL 扩展** | CN1 + CN2 全部信号脚 | 无，直连 | **PL Bank64/65/66**，1.8V LVDS | XDC 里写 PACKAGE_PIN + `LVDS` |

## 3. CN1 —— PL 差分对（Bank64 × 21 对，Bank65 × 5 对）

排列规律：每 6 脚一组 `GND GND A_P B_P A_N B_N`；同一差分对 P 在奇数脚、N 在紧邻偶数脚。

| CN1 脚 | 网络名 | U23 球位 | 原理图引脚名 | 说明 |
|---|---|---|---|---|
| 1 | GND | — | — | 地 |
| 2 | GND | — | — | 地 |
| 3 | IO_65_L6_P | **R6** | IO_L6P_T0U_N10_AD6P_65 | Bank65 差分 P |
| 4 | IO_65_L16_P | **P7** | IO_L16P_T2U_N6_QBC_AD3P_65 | Bank65 差分 P |
| 5 | IO_65_L6_N | **T6** | IO_L6N_T0U_N11_AD6N_65 | Bank65 差分 N |
| 6 | IO_65_L16_N | **P6** | IO_L16N_T2U_N7_QBC_AD3N_65 | Bank65 差分 N |
| 7 | GND | — | — | 地 |
| 8 | GND | — | — | 地 |
| 9 | IO_65_L5_P | **R7** | IO_L5P_T0U_N8_AD14P_65 | Bank65 差分 P |
| 10 | IO_64_L17_P | **AB2** | IO_L17P_T2U_N8_AD10P_64 | Bank64 差分 P |
| 11 | IO_65_L5_N | **T7** | IO_L5N_T0U_N9_AD14N_65 | Bank65 差分 N |
| 12 | IO_64_L17_N | **AC2** | IO_L17N_T2U_N9_AD10N_64 | Bank64 差分 N |
| 13 | GND | — | — | 地 |
| 14 | GND | — | — | 地 |
| 15 | IO_65_L3_P | **U8** | IO_L3P_T0L_N4_AD15P_65 | Bank65 差分 P |
| 16 | IO_64_L18_P | **AB1** | IO_L18P_T2U_N10_AD2P_64 | Bank64 差分 P |
| 17 | IO_65_L3_N | **V8** | IO_L3N_T0L_N5_AD15N_65 | Bank65 差分 N |
| 18 | IO_64_L18_N | **AC1** | IO_L18N_T2U_N11_AD2N_64 | Bank64 差分 N |
| 19 | GND | — | — | 地 |
| 20 | GND | — | — | 地 |
| 21 | IO_65_L2_P | **U9** | IO_L2P_T0L_N2_65 | Bank65 差分 P |
| 22 | IO_64_L16_P | **AD2** | IO_L16P_T2U_N6_QBC_AD3P_64 | Bank64 差分 P |
| 23 | IO_65_L2_N | **V9** | IO_L2N_T0L_N3_65 | Bank65 差分 N |
| 24 | IO_64_L16_N | **AD1** | IO_L16N_T2U_N7_QBC_AD3N_64 | Bank64 差分 N |
| 25 | GND | — | — | 地 |
| 26 | GND | — | — | 地 |
| 27 | IO_64_L5_P | **AB7** | IO_L5P_T0U_N8_AD14P_64 | Bank64 差分 P |
| 28 | IO_64_L22_P | **AE2** | IO_L22P_T3U_N6_DBC_AD0P_64 | Bank64 差分 P |
| 29 | IO_64_L5_N | **AC7** | IO_L5N_T0U_N9_AD14N_64 | Bank64 差分 N |
| 30 | IO_64_L22_N | **AF2** | IO_L22N_T3U_N7_DBC_AD0N_64 | Bank64 差分 N |
| 31 | GND | — | — | 地 |
| 32 | GND | — | — | 地 |
| 33 | IO_64_L6_P | **AB6** | IO_L6P_T0U_N10_AD6P_64 | Bank64 差分 P |
| 34 | IO_64_L24_P | **AF1** | IO_L24P_T3U_N10_64 | Bank64 差分 P |
| 35 | IO_64_L6_N | **AC6** | IO_L6N_T0U_N11_AD6N_64 | Bank64 差分 N |
| 36 | IO_64_L24_N | **AG1** | IO_L24N_T3U_N11_64 | Bank64 差分 N |
| 37 | GND | — | — | 地 |
| 38 | GND | — | — | 地 |
| 39 | IO_64_L15_P | **AB4** | IO_L15P_T2L_N4_AD11P_64 | Bank64 差分 P |
| 40 | IO_64_L23_P | **AH2** | IO_L23P_T3U_N8_64 | Bank64 差分 P |
| 41 | IO_64_L15_N | **AB3** | IO_L15N_T2L_N5_AD11N_64 | Bank64 差分 N |
| 42 | IO_64_L23_N | **AH1** | IO_L23N_T3U_N9_64 | Bank64 差分 N |
| 43 | GND | — | — | 地 |
| 44 | GND | — | — | 地 |
| 45 | IO_64_L13_P | **AD5** | IO_L13P_T2L_N0_GC_QBC_64 | Bank64 差分 P |
| 46 | IO_64_L20_P | **AG3** | IO_L20P_T3L_N2_AD1P_64 | Bank64 差分 P |
| 47 | IO_64_L13_N | **AD4** | IO_L13N_T2L_N1_GC_QBC_64 | Bank64 差分 N |
| 48 | IO_64_L20_N | **AH3** | IO_L20N_T3L_N3_AD1N_64 | Bank64 差分 N |
| 49 | GND | — | — | 地 |
| 50 | GND | — | — | 地 |
| 51 | IO_64_L21_P | **AE3** | IO_L21P_T3L_N4_AD8P_64 | Bank64 差分 P |
| 52 | IO_64_L19_P | **AG4** | IO_L19P_T3L_N0_DBC_AD9P_64 | Bank64 差分 P |
| 53 | IO_64_L21_N | **AF3** | IO_L21N_T3L_N5_AD8N_64 | Bank64 差分 N |
| 54 | IO_64_L19_N | **AH4** | IO_L19N_T3L_N1_DBC_AD9N_64 | Bank64 差分 N |
| 55 | GND | — | — | 地 |
| 56 | GND | — | — | 地 |
| 57 | IO_64_L12_P | **AE5** | IO_L12P_T1U_N10_GC_64 | Bank64 差分 P |
| 58 | IO_64_L10_P | **AG6** | IO_L10P_T1U_N6_QBC_AD4P_64 | Bank64 差分 P |
| 59 | IO_64_L12_N | **AF5** | IO_L12N_T1U_N11_GC_64 | Bank64 差分 N |
| 60 | IO_64_L10_N | **AG5** | IO_L10N_T1U_N7_QBC_AD4N_64 | Bank64 差分 N |
| 61 | GND | — | — | 地 |
| 62 | GND | — | — | 地 |
| 63 | IO_64_L4_P | **AD7** | IO_L4P_T0U_N6_DBC_AD7P_64 | Bank64 差分 P |
| 64 | IO_64_L9_P | **AH8** | IO_L9P_T1L_N4_AD12P_64 | Bank64 差分 P |
| 65 | IO_64_L4_N | **AE7** | IO_L4N_T0U_N7_DBC_AD7N_64 | Bank64 差分 N |
| 66 | IO_64_L9_N | **AH7** | IO_L9N_T1L_N5_AD12N_64 | Bank64 差分 N |
| 67 | GND | — | — | 地 |
| 68 | GND | — | — | 地 |
| 69 | IO_64_L11_P | **AF7** | IO_L11P_T1U_N8_GC_64 | Bank64 差分 P |
| 70 | IO_64_L7_P | **AG9** | IO_L7P_T1L_N0_QBC_AD13P_64 | Bank64 差分 P |
| 71 | IO_64_L11_N | **AF6** | IO_L11N_T1U_N9_GC_64 | Bank64 差分 N |
| 72 | IO_64_L7_N | **AH9** | IO_L7N_T1L_N1_QBC_AD13N_64 | Bank64 差分 N |
| 73 | GND | — | — | 地 |
| 74 | GND | — | — | 地 |
| 75 | IO_64_L2_P | **AE9** | IO_L2P_T0L_N2_64 | Bank64 差分 P |
| 76 | IO_64_L8_P | **AF8** | IO_L8P_T1L_N2_AD5P_64 | Bank64 差分 P |
| 77 | IO_64_L2_N | **AE8** | IO_L2N_T0L_N3_64 | Bank64 差分 N |
| 78 | IO_64_L8_N | **AG8** | IO_L8N_T1L_N3_AD5N_64 | Bank64 差分 N |
| 79 | GND | — | — | 地 |
| 80 | GND | — | — | 地 |

## 4. CN2 —— PL 差分对（Bank66 × 18 对，Bank65 × 8 对）

| CN2 脚 | 网络名 | U23 球位 | 原理图引脚名 | 说明 |
|---|---|---|---|---|
| 1 | GND | — | — | 地 |
| 2 | GND | — | — | 地 |
| 3 | IO_66_L24_P | **C9** | IO_L24P_T3U_N10_66 | Bank66 差分 P |
| 4 | IO_66_L20_P | **C6** | IO_L20P_T3L_N2_AD1P_66 | Bank66 差分 P |
| 5 | IO_66_L24_N | **B9** | IO_L24N_T3U_N11_66 | Bank66 差分 N |
| 6 | IO_66_L20_N | **B6** | IO_L20N_T3L_N3_AD1N_66 | Bank66 差分 N |
| 7 | GND | — | — | 地 |
| 8 | GND | — | — | 地 |
| 9 | IO_66_L22_P | **C8** | IO_L22P_T3U_N6_DBC_AD0P_66 | Bank66 差分 P |
| 10 | IO_66_L23_P | **A9** | IO_L23P_T3U_N8_66 | Bank66 差分 P |
| 11 | IO_66_L22_N | **B8** | IO_L22N_T3U_N7_DBC_AD0N_66 | Bank66 差分 N |
| 12 | IO_66_L23_N | **A8** | IO_L23N_T3U_N9_66 | Bank66 差分 N |
| 13 | GND | — | — | 地 |
| 14 | GND | — | — | 地 |
| 15 | IO_66_L14_P | **E5** | IO_L14P_T2L_N2_GC_66 | Bank66 差分 P |
| 16 | IO_66_L21_P | **A7** | IO_L21P_T3L_N4_AD8P_66 | Bank66 差分 P |
| 17 | IO_66_L14_N | **D5** | IO_L14N_T2L_N3_GC_66 | Bank66 差分 N |
| 18 | IO_66_L21_N | **A6** | IO_L21N_T3L_N5_AD8N_66 | Bank66 差分 N |
| 19 | GND | — | — | 地 |
| 20 | GND | — | — | 地 |
| 21 | IO_66_L11_P | **D4** | IO_L11P_T1U_N8_GC_66 | Bank66 差分 P |
| 22 | IO_66_L19_P | **B5** | IO_L19P_T3L_N0_DBC_AD9P_66 | Bank66 差分 P |
| 23 | IO_66_L11_N | **C4** | IO_L11N_T1U_N9_GC_66 | Bank66 差分 N |
| 24 | IO_66_L19_N | **A5** | IO_L19N_T3L_N1_DBC_AD9N_66 | Bank66 差分 N |
| 25 | GND | — | — | 地 |
| 26 | GND | — | — | 地 |
| 27 | IO_66_L12_P | **C3** | IO_L12P_T1U_N10_GC_66 | Bank66 差分 P |
| 28 | IO_66_L10_P | **B4** | IO_L10P_T1U_N6_QBC_AD4P_66 | Bank66 差分 P |
| 29 | IO_66_L12_N | **C2** | IO_L12N_T1U_N11_GC_66 | Bank66 差分 N |
| 30 | IO_66_L10_N | **A4** | IO_L10N_T1U_N7_QBC_AD4N_66 | Bank66 差分 N |
| 31 | GND | — | — | 地 |
| 32 | GND | — | — | 地 |
| 33 | IO_66_L5_P | **E4** | IO_L5P_T0U_N8_AD14P_66 | Bank66 差分 P |
| 34 | IO_66_L9_P | **B3** | IO_L9P_T1L_N4_AD12P_66 | Bank66 差分 P |
| 35 | IO_66_L5_N | **E3** | IO_L5N_T0U_N9_AD14N_66 | Bank66 差分 N |
| 36 | IO_66_L9_N | **A3** | IO_L9N_T1L_N5_AD12N_66 | Bank66 差分 N |
| 37 | GND | — | — | 地 |
| 38 | GND | — | — | 地 |
| 39 | IO_66_L3_P | **F2** | IO_L3P_T0L_N4_AD15P_66 | Bank66 差分 P |
| 40 | IO_66_L8_P | **A2** | IO_L8P_T1L_N2_AD5P_66 | Bank66 差分 P |
| 41 | IO_66_L3_N | **E2** | IO_L3N_T0L_N5_AD15N_66 | Bank66 差分 N |
| 42 | IO_66_L8_N | **A1** | IO_L8N_T1L_N3_AD5N_66 | Bank66 差分 N |
| 43 | GND | — | — | 地 |
| 44 | GND | — | — | 地 |
| 45 | IO_66_L4_P | **G3** | IO_L4P_T0U_N6_DBC_AD7P_66 | Bank66 差分 P |
| 46 | IO_66_L7_P | **C1** | VCC_3.3V | Bank66 差分 P |
| 47 | IO_66_L4_N | **F3** | IO_L4N_T0U_N7_DBC_AD7N_66 | Bank66 差分 N |
| 48 | IO_66_L7_N | **B1** | IO_L7N_T1L_N1_QBC_AD13N_66 | Bank66 差分 N |
| 49 | GND | — | — | 地 |
| 50 | GND | — | — | 地 |
| 51 | IO_65_L10_P | **H4** | IO_L10P_T1U_N6_QBC_AD4P_65 | Bank65 差分 P |
| 52 | IO_66_L2_P | **E1** | IO_L2P_T0L_N2_66 | Bank66 差分 P |
| 53 | IO_65_L10_N | **H3** | IO_L10N_T1U_N7_QBC_AD4N_65 | Bank65 差分 N |
| 54 | IO_66_L2_N | **D1** | IO_L2N_T0L_N3_66 | Bank66 差分 N |
| 55 | GND | — | — | 地 |
| 56 | GND | — | — | 地 |
| 57 | IO_65_L19_P | **J5** | IO_L19P_T3L_N0_DBC_AD9P_65 | Bank65 差分 P |
| 58 | IO_66_L1_P | **G1** | IO_L1P_T0L_N0_DBC_66 | Bank66 差分 P |
| 59 | IO_65_L19_N | **J4** | IO_L19N_T3L_N1_DBC_AD9N_65 | Bank65 差分 N |
| 60 | IO_66_L1_N | **F1** | IO_L1N_T0L_N1_DBC_66 | Bank66 差分 N |
| 61 | GND | — | — | 地 |
| 62 | GND | — | — | 地 |
| 63 | IO_65_L11_P | **K4** | IO_L11P_T1U_N8_GC_65 | Bank65 差分 P |
| 64 | IO_65_L8_P | **J1** | IO_L8P_T1L_N2_AD5P_65 | Bank65 差分 P |
| 65 | IO_65_L11_N | **K3** | IO_L11N_T1U_N9_GC_65 | Bank65 差分 N |
| 66 | IO_65_L8_N | **H1** | IO_L8N_T1L_N3_AD5N_65 | Bank65 差分 N |
| 67 | GND | — | — | 地 |
| 68 | GND | — | — | 地 |
| 69 | IO_65_L12_P | **L3** | IO_L12P_T1U_N10_GC_65 | Bank65 差分 P |
| 70 | IO_65_L7_P | **L1** | IO_L7P_T1L_N0_QBC_AD13P_65 | Bank65 差分 P |
| 71 | IO_65_L12_N | **L2** | IO_L12N_T1U_N11_GC_65 | Bank65 差分 N |
| 72 | IO_65_L7_N | **K1** | IO_L7N_T1L_N1_QBC_AD13N_65 | Bank65 差分 N |
| 73 | GND | — | — | 地 |
| 74 | GND | — | — | 地 |
| 75 | IO_65_L13_P | **L7** | IO_L13P_T2L_N0_GC_QBC_65 | Bank65 差分 P |
| 76 | IO_65_L15_P | **N7** | IO_L15P_T2L_N4_AD11P_65 | Bank65 差分 P |
| 77 | IO_65_L13_N | **L6** | IO_L13N_T2L_N1_GC_QBC_65 | Bank65 差分 N |
| 78 | IO_65_L15_N | **N6** | IO_L15N_T2L_N5_AD11N_65 | Bank65 差分 N |
| 79 | GND | — | — | 地 |
| 80 | GND | — | — | 地 |

## 5. CN3 —— 功能接口（PS 侧）

| CN3 脚 | 网络名 | 转接路径 | 转接芯片脚 | U23 球位 | 原理图引脚名 / PS 功能 |
|---|---|---|---|---|---|
| 1 | PHY1_AD0/LED1 | PHY LED，直连 U2 | U2-17 | **—** | 不经 FPGA，PHY LED 直接输出 |
| 2 | PHY1_MDI3_N | MDI → U2(KSZ9031) → RGMII → MIO | U2-11 | **—** | 不经 FPGA，经 U2 转 RGMII（见 6.2 表） |
| 3 | PHY1_AD1/LED2 | PHY LED，直连 U2 | U2-15 | **—** | 不经 FPGA，PHY LED 直接输出 |
| 4 | PHY1_MDI3_P | MDI → U2(KSZ9031) → RGMII → MIO | U2-10 | **—** | 不经 FPGA，经 U2 转 RGMII（见 6.2 表） |
| 5 | — | 悬空 | — | — | 未连接 |
| 6 | GND | — | — | — | 地 |
| 7 | USB2.0_N | D+/D- → U1(USB3320) → ULPI → MIO | U1-19 | **—** | 不经 FPGA，经 U1 转 ULPI（见第 7 节） |
| 8 | PHY1_MDI2_N | MDI → U2(KSZ9031) → RGMII → MIO | U2-8 | **—** | 不经 FPGA，经 U2 转 RGMII（见 6.2 表） |
| 9 | USB2.0_P | D+/D- → U1(USB3320) → ULPI → MIO | U1-18 | **—** | 不经 FPGA，经 U1 转 ULPI（见第 7 节） |
| 10 | PHY1_MDI2_P | MDI → U2(KSZ9031) → RGMII → MIO | U2-7 | **—** | 不经 FPGA，经 U2 转 RGMII（见 6.2 表） |
| 11 | — | 悬空 | — | — | 未连接 |
| 12 | GND | — | — | — | 地 |
| 13 | — | 悬空 | — | — | 未连接 |
| 14 | PHY1_MDI1_N | MDI → U2(KSZ9031) → RGMII → MIO | U2-6 | **—** | 不经 FPGA，经 U2 转 RGMII（见 6.2 表） |
| 15 | — | 悬空 | — | — | 未连接 |
| 16 | PHY1_MDI1_P | MDI → U2(KSZ9031) → RGMII → MIO | U2-5 | **—** | 不经 FPGA，经 U2 转 RGMII（见 6.2 表） |
| 17 | — | 悬空 | — | — | 未连接 |
| 18 | GND | — | — | — | 地 |
| 19 | — | 悬空 | — | — | 未连接 |
| 20 | PHY1_MDI0_N | MDI → U2(KSZ9031) → RGMII → MIO | U2-3 | **—** | 不经 FPGA，经 U2 转 RGMII（见 6.2 表） |
| 21 | — | 悬空 | — | — | 未连接 |
| 22 | PHY1_MDI0_P | MDI → U2(KSZ9031) → RGMII → MIO | U2-2 | **—** | 不经 FPGA，经 U2 转 RGMII（见 6.2 表） |
| 23 | — | 悬空 | — | — | 未连接 |
| 24 | GND | — | — | — | 地 |
| 25 | — | 悬空 | — | — | 未连接 |
| 26 | USB3.0_TX_N | 直连 PS-GTR | — | **E26** | PS_MGTRTXN0_505 |
| 27 | — | 悬空 | — | — | 未连接 |
| 28 | USB3.0_TX_P | 直连 PS-GTR | — | **E25** | PS_MGTRTXP0_505 |
| 29 | — | 悬空 | — | — | 未连接 |
| 30 | GND | — | — | — | 地 |
| 31 | — | 悬空 | — | — | 未连接 |
| 32 | USB3.0_RX_N | 直连 PS-GTR | — | **F28** | PS_MGTRRXN0_505 |
| 33 | — | 悬空 | — | — | 未连接 |
| 34 | USB3.0_RX_P | 直连 PS-GTR | — | **F27** | PS_MGTRRXP0_505 |
| 35 | — | 悬空 | — | — | 未连接 |
| 36 | GND | — | — | — | 地 |
| 37 | — | 悬空 | — | — | 未连接 |
| 38 | WIFI_IRQN | 直连 | — | **H18** | PS_MIO38（WIFI_IRQ） |
| 39 | — | 悬空 | — | — | 未连接 |
| 40 | WIFI_BT_RESETN | 直连 | — | **H17** | PS_MIO35（BT_RESETN） |
| 41 | — | 悬空 | — | — | 未连接 |
| 42 | BT_UART_RX | 直连 | — | **J17** | PS_MIO37（BT_UART_RX） |
| 43 | — | 悬空 | — | — | 未连接 |
| 44 | BT_UART_TX | 直连 | — | **K17** | PS_MIO36（BT_UART_TX） |
| 45 | — | 悬空 | — | — | 未连接 |
| 46 | WIFI_BT_EN | 直连 | — | **L17** | PS_MIO34（BT_EN） |
| 47 | — | 悬空 | — | — | 未连接 |
| 48 | WIFI_SD_CLK | 经 R22(22Ω) 串联 | — | **L21** | PS_MIO51（SD1_CLK） |
| 49 | — | 悬空 | — | — | 未连接 |
| 50 | WIFI_SD_CMD | 直连 | — | **M19** | PS_MIO50（SD1_CMD） |
| 51 | — | 悬空 | — | — | 未连接 |
| 52 | WIFI_SD_D0 | 直连 | — | **L20** | PS_MIO46（SD1_D0） |
| 53 | — | 悬空 | — | — | 未连接 |
| 54 | WIFI_SD_D1 | 直连 | — | **H21** | PS_MIO47（SD1_D1） |
| 55 | — | 悬空 | — | — | 未连接 |
| 56 | WIFI_SD_D2 | 直连 | — | **J21** | PS_MIO48（SD1_D2） |
| 57 | — | 悬空 | — | — | 未连接 |
| 58 | WIFI_SD_D3 | 直连 | — | **M18** | PS_MIO49（SD1_D3） |
| 59 | — | 悬空 | — | — | 未连接 |
| 60 | PS_UART_TX | 直连 | — | **K19** | PS_MIO43（UART1_RX） |
| 61 | — | 悬空 | — | — | 未连接 |
| 62 | PS_UART_RX | 直连 | — | **L18** | PS_MIO42（UART1_TX） |
| 63 | — | 悬空 | — | — | 未连接 |
| 64 | PS_JTAG_TDI | 直连 | — | **R18** | PS_JTAG_TDI |
| 65 | — | 悬空 | — | — | 未连接 |
| 66 | PS_JTAG_TMS | 直连 | — | **N21** | PS_JTAG_TMS |
| 67 | — | 悬空 | — | — | 未连接 |
| 68 | PS_JTAG_TCK | 直连 | — | **R19** | PS_JTAG_TCK |
| 69 | — | 悬空 | — | — | 未连接 |
| 70 | PS_JTAG_TDO | 直连 | — | **T21** | PS_JTAG_TDO |
| 71 | VCC_5V | 电源 | — | — | 5V 输入 |
| 72 | GND | — | — | — | 地 |
| 73 | VCC_5V | 电源 | — | — | 5V 输入 |
| 74 | GND | — | — | — | 地 |
| 75 | VCC_5V | 电源 | — | — | 5V 输入 |
| 76 | GND | — | — | — | 地 |
| 77 | VCC_5V | 电源 | — | — | 5V 输入 |
| 78 | GND | — | — | — | 地 |
| 79 | VCC_5V | 电源 | — | — | 5V 输入 |
| 80 | GND | — | — | — | 地 |

## 6. 千兆网口链路（CN3 → U2 KSZ9031 → PS GEM3）

### 6.1 MDI 差分对（连接器到 PHY，软件无需约束）

| CN3 脚 | 网络 | U2 引脚 | 说明 |
|---|---|---|---|
| 2 | PHY1_MDI3_N | U2-11 | MDI3 N |
| 4 | PHY1_MDI3_P | U2-10 | MDI3 P |
| 8 | PHY1_MDI2_N | U2-8 | MDI2 N |
| 10 | PHY1_MDI2_P | U2-7 | MDI2 P |
| 14 | PHY1_MDI1_N | U2-6 | MDI1 N |
| 16 | PHY1_MDI1_P | U2-5 | MDI1 P |
| 20 | PHY1_MDI0_N | U2-3 | MDI0 N |
| 22 | PHY1_MDI0_P | U2-2 | MDI0 P |

### 6.2 RGMII（PHY → PS MIO，软件必须按此配置 GEM3）

| 信号 | 方向 | U2 引脚 | U23 球位 | 原理图引脚名 | PS 资源 |
|---|---|---|---|---|---|
| PHY1_TXCK | PHY→PS | U2-24 | **E19** | PS_MIO64 | GEM3_TXC |
| PHY1_TXD0 | PS→PHY | U2-19 | **A18** | PS_MIO65 | GEM3_TXD0 |
| PHY1_TXD1 | PS→PHY | U2-20 | **G19** | PS_MIO66 | GEM3_TXD1 |
| PHY1_TXD2 | PS→PHY | U2-21 | **B18** | PS_MIO67 | GEM3_TXD2 |
| PHY1_TXD3 | PS→PHY | U2-22 | **C18** | PS_MIO68 | GEM3_TXD3 |
| PHY1_TXCTL | PS→PHY | U2-25 | **D19** | PS_MIO69 | GEM3_TX_CTL |
| PHY1_RXCK | PHY→PS | U2-35 | **C19** | PS_MIO70 | GEM3_RXC |
| PHY1_RXD0 | PHY→PS | U2-32 | **B19** | PS_MIO71 | GEM3_RXD0 |
| PHY1_RXD1 | PHY→PS | U2-31 | **G20** | PS_MIO72 | GEM3_RXD1 |
| PHY1_RXD2 | PHY→PS | U2-28 | **G21** | PS_MIO73 | GEM3_RXD2 |
| PHY1_RXD3 | PHY→PS | U2-27 | **D20** | PS_MIO74 | GEM3_RXD3 |
| PHY1_RXCTL | PHY→PS | U2-33 | **A19** | PS_MIO75 | GEM3_RX_CTL |
| PHY1_MDC | PS→PHY | U2-36 | **B20** | PS_MIO76 | GEM3_MDC |
| PHY1_MDIO | 双向 | U2-37 | **F20** | PS_MIO77 | GEM3_MDIO |
| PHY_RST | PS→PHY | U2-42 | **J19** | PS_MIO41 | PHY_RST(GPIO) |

### 6.3 网口 LED

| CN3 脚 | 网络 | U2 引脚 | 说明 |
|---|---|---|---|
| 1 | PHY1_AD0/LED1 | U2-17 | PHY LED0，4.7K 上拉到 3.3V，不经 FPGA |
| 3 | PHY1_AD1/LED2 | U2-15 | PHY LED1，4.7K 上拉到 3.3V，不经 FPGA |

## 7. USB2.0 链路（CN3 → U1 USB3320C → ULPI → PS USB0）

| 信号 | 方向 | U1 引脚 | 网络 | U23 球位 | 原理图引脚名 | PS 资源 |
|---|---|---|---|---|---|---|
| USB2.0_DATA0 | 双向 | U1-3 | USB2.0_DATA0 | **C16** | PS_MIO56 | USB0_DATA0 |
| USB2.0_DATA1 | 双向 | U1-4 | USB2.0_DATA1 | **A16** | PS_MIO57 | USB0_DATA1 |
| USB2.0_DATA2 | 双向 | U1-5 | USB2.0_DATA2 | **F17** | PS_MIO54 | USB0_DATA2 |
| USB2.0_DATA3 | 双向 | U1-6 | USB2.0_DATA3 | **E17** | PS_MIO59 | USB0_DATA3 |
| USB2.0_DATA4 | 双向 | U1-7 | USB2.0_DATA4 | **C17** | PS_MIO60 | USB0_DATA4 |
| USB2.0_DATA5 | 双向 | U1-9 | USB2.0_DATA5 | **D17** | PS_MIO61 | USB0_DATA5 |
| USB2.0_DATA6 | 双向 | U1-10 | USB2.0_DATA6 | **A17** | PS_MIO62 | USB0_DATA6 |
| USB2.0_DATA7 | 双向 | U1-13 | USB2.0_DATA7 | **E18** | PS_MIO63 | USB0_DATA7 |
| USB2.0_DIR | PHY→PS | U1-31 | USB2.0_DIR | **D16** | PS_MIO53 | USB0_DIR |
| USB2.0_NXT | PHY→PS | U1-2 | USB2.0_NXT | **B16** | PS_MIO55 | USB0_NXT |
| USB2.0_STP | PS→PHY | U1-29 | USB2.0_STP | **F18** | PS_MIO58 | USB0_STP |
| USB_RESET | PS→PHY | U1-27 | USB_RESET | **H19** | PS_MIO39 | USB0_RESET(GPIO) |
| USB2.0_CLK | PS→PHY | U1-1 | 经 R10(33Ω) | **G18** | PS_MIO52 | USB0_CLK |

USB 差分对：CN3-9(USB2.0_P) ↔ U1-18(D+)；CN3-7(USB2.0_N) ↔ U1-19(D-)。
USB_ID：U1-23 经 R39(0Ω) 固定接 3.3V，无 OTG 检测。

## 8. USB3.0 链路（CN3 直连 PS-GTR Quad505 Lane0）

| CN3 脚 | 网络 | U23 球位 | 原理图引脚名 | 说明 |
|---|---|---|---|---|
| 26 | USB3.0_TX_N | **E26** | PS_MGTRTXN0_505 | Quad505 Lane0 |
| 28 | USB3.0_TX_P | **E25** | PS_MGTRTXP0_505 | Quad505 Lane0 |
| 32 | USB3.0_RX_N | **F28** | PS_MGTRRXN0_505 | Quad505 Lane0 |
| 34 | USB3.0_RX_P | **F27** | PS_MGTRRXP0_505 | Quad505 Lane0 |

参考时钟：X2 100MHz → F23/F24 = PS_MGTREFCLK0P/N_505。
AC 耦合电容不在核心板上（网表中该两对只有 CN3 与 U23 两个节点），需在载板侧加 USB3 TX 100nF。

## 9. SD 卡链路（CN3 直连 PS SD1）

| CN3 脚 | 网络名 | 串联器件 | U23 球位 | 原理图引脚名 | PS 资源 |
|---|---|---|---|---|---|
| 48 | WIFI_SD_CLK | 经 R22 串联 | **L21** | PS_MIO51 | SD1_CLK |
| 50 | WIFI_SD_CMD | — | **M19** | PS_MIO50 | SD1_CMD |
| 52 | WIFI_SD_D0 | — | **L20** | PS_MIO46 | SD1_D0 |
| 54 | WIFI_SD_D1 | — | **H21** | PS_MIO47 | SD1_D1 |
| 56 | WIFI_SD_D2 | — | **J21** | PS_MIO48 | SD1_D2 |
| 58 | WIFI_SD_D3 | — | **M18** | PS_MIO49 | SD1_D3 |

说明：
- 网络名虽为 `WIFI_SD_*`（沿用 WiFi 模块命名），板上并未装 WiFi 模块，**这 6 根就是 SD 卡信号**，走 PS SD1（SDIO1），4-bit 模式。
- MIO46~51 属于 Bank501，VCCO = 3.3V，SD 卡为 3.3V 电平，无需外部电平转换。
- 连接器上没有 CD（卡检测）和 WP（写保护）引脚，软件不要依赖这两根，也不要占用 MIO24/MIO25（球 AB19/AB21，悬空）。

## 10. 串口 / JTAG / 复位与配置引脚

| 功能 | CN3 脚 | 网络 | U23 球位 | 原理图引脚名 | 说明 |
|---|---|---|---|---|---|
| 串口 | 60 | PS_UART_TX | **K19** | PS_MIO43 | PS UART1 |
| 串口 | 62 | PS_UART_RX | **L18** | PS_MIO42 | PS UART1 |
| JTAG | 64 | PS_JTAG_TDI | **R18** | PS_JTAG_TDI | 调试口 |
| JTAG | 66 | PS_JTAG_TMS | **N21** | PS_JTAG_TMS | 调试口 |
| JTAG | 68 | PS_JTAG_TCK | **R19** | PS_JTAG_TCK | 调试口 |
| JTAG | 70 | PS_JTAG_TDO | **T21** | PS_JTAG_TDO | 调试口 |

板载（不在连接器上，但软件会用到）：

| 功能 | 网络 | U23 球位 | 原理图引脚名 | 说明 |
|---|---|---|---|---|
| — | PS_POR_B | **P16** | PS_POR_B | — |
| — | PS_SRST_B | **N19** | PS_SRST_B | — |
| — | PS_INIT_B | **P21** | PS_INIT_B | — |
| — | PS_PROG_B | **R17** | PS_PROG_B | — |
| — | PS_DONE | **M21** | PS_DONE | — |
| — | PS_MODE0 | **P19** | PS_MODE0 | — |
| — | PS_MODE1 | **P20** | PS_MODE1 | — |
| — | PS_MODE2 | **R20** | PS_MODE2 | — |
| — | PS_MODE3 | **T20** | PS_MODE3 | — |
| — | PS_LED | **K18** | PS_MIO40 | — |

| 板载指示灯 | 驱动源 | 说明 |
|---|---|---|
| LED1 | PS_DONE(M21) 经 R7 4.7K | 配置完成指示 |
| LED2 | PS_LED = MIO40(K18) 经 R27 4.7K | 软件可控，高电平点亮 |
| LED3 | 3.3V 常亮 | 电源指示 |

## 11. 给软件的具体约束清单

### 11.1 PS 配置（Vivado ZynqMP Block）

| 外设 | 配置 |
|---|---|
| GEM3 | RGMII，MIO64~77；PHY = KSZ9031，复位脚 MIO41（GPIO，低有效） |
| USB0 | ULPI 8-bit，MIO52~63；复位 MIO39（GPIO）；无 OTG（ID 接 3.3V） |
| USB0 GTR | PS-GTR Lane0（Quad505），参考时钟 PS_MGTREFCLK0_505 = 100MHz |
| SD1 | 4-bit，MIO46~51，3.3V；无 CD/WP |
| UART1 | MIO42/43，3.3V |
| 未使用 | GEM0/1/2、SD0（板上 eMMC 已占用 MIO13~23）、USB1、MIO34~38（WiFi/BT，可留作 GPIO） |

### 11.2 PL 约束（XDC 片段格式）

```tcl
# CN1 / CN2 全部为 1.8V LVDS 差分对；以下按“对”给出，P/N 不可互换
set_property PACKAGE_PIN R6   [get_ports {io_65_l6_p}]
set_property PACKAGE_PIN T6   [get_ports {io_65_l6_n}]
set_property IOSTANDARD LVDS  [get_ports {io_65_l6_p io_65_l6_n}]
# …… 其余各对按第 3、4 节表格照抄球位即可
```

### 11.3 需要注意的三点

1. **PL 侧只有 1.8V**：Bank64/65/66 的 VCCO 全部由 1.8V 供电，接 3.3V 器件必须外加电平转换，不可直接在 XDC 里写 LVCMOS33。
2. **串口方向命名与 PS 功能相反**：网表 `PS_UART_TX` 接的是 MIO43、`PS_UART_RX` 接的是 MIO42；按 ZynqMP MUX，MIO42=UART1_TX、MIO43=UART1_RX。接 USB 转串口模块时请以此 MUX 功能为准并实测确认。
3. **USB3.0 无 AC 耦合电容**：核心板上 TX 对直通连接器，载板需串 100nF；否则 PS-GTR 链路可能训练失败。
