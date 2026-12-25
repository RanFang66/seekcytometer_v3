# XCZU2CG 核心板 Bring-up 测试记录与后续检查方案

> 测试日期：2026-12-24
> 板卡：XCZU2CG-2SFVC784I 核心板（`FPGA_CORE_V1.0`）
> 测试工具：Vivado 2023.1 / Vitis 2023.1（Windows，本机）
> 测试范围：UART、SD 卡（SD1）、eMMC（SD0）、以太网（GEM3 + KSZ9031）、USB2.0（USB3320C ULPI）、USB3.0（PS-GTR Lane0）、PS_LED

---

## 1. 测试环境与工程交付物

### 1.1 硬件环境

- 板卡处于 **JTAG 启动模式**，通过 JTAG 下载运行裸机程序
- 串口连接 UART0（MIO42/43），115200 8N1
- SD 卡：FAT32 格式（本次实测识别容量约 30448 MiB）
- 网口按 100M 环境测试（硬件缺网络变压器，千兆不通）
- USB3 TX 已在载板侧加 100nF AC 耦合电容，已纳入 USB3.0 链路测试

### 1.2 测试工程文件

| 路径 | 说明 |
|---|---|
| `fpga/scripts/bringup/create_ps_test_project.tcl` | Vivado 2023.1 PS-only 工程脚本，生成 bitstream 并导出 XSA |
| `fpga/constraints/bringup.xdc` | PS-only 阶段占位约束 |
| `ps/test/bringup/create_vitis_project.tcl` | xsct 一键重建 Vitis 平台、添加 xilffs、编译测试 App |
| `ps/test/bringup/main.c` | 串口菜单与一键全测 |
| `ps/test/bringup/board.c/.h` | MIO39/40/41 GPIO、复位脉冲、PS_LED |
| `ps/test/bringup/uart_test.c/.h` | UART0 回环 / PC echo 测试 |
| `ps/test/bringup/sd_test.c/.h` | SD1 分阶段初始化、寄存器诊断、FAT32 文件读写 |
| `ps/test/bringup/eth_test.c/.h` | PHY 复位、GEM3 MDIO 扫描、GPIO 位翻转备选、PHY 地址扫描 |
| `ps/test/bringup/usb_test.c/.h` | USB3320C 复位、DWC3 初始化、ULPI ID 读取 |
| `ps/test/bringup/usb3_test.c/.h` | USB3.0 SS 设备模式链路测试（GTR Lane0、DSTS/LTSSM/OTG 诊断） |
| `ps/test/bringup/emmc_test.c/.h` | SD0 eMMC 分阶段初始化、信息读取、扇区读/写/恢复测试 |
| `ps/test/bringup/README.md` | 编译、运行与测试说明 |

构建产物（已 git 忽略）：

- `build/vivado_bringup/seekcytometer_v3_bringup.xsa`
- `build/vivado_bringup/ps_config_summary.txt`
- `build/vitis_bringup/bringup_test/Debug/bringup_test.elf`

### 1.3 复现命令

```powershell
# 生成 Vivado 工程、bitstream 和 XSA
D:\Xilinx\Vivado\2023.1\bin\vivado.bat -mode batch `
  -source fpga/scripts/bringup/create_ps_test_project.tcl

# 生成 Vitis 平台并编译测试 App
D:\Xilinx\Vitis\2023.1\bin\xsct.bat ps/test/bringup/create_vitis_project.tcl
```

测试程序通过串口菜单运行：

- `1`：UART0 回环（TX-RX 短接）
- `2`：UART0 echo（PC 发送 16 字节）
- `3`：SD1 测试
- `4`：以太网 PHY 测试
- `5`：USB2 ULPI PHY 测试
- `6`：PS_LED（MIO40）闪烁
- `7`：eMMC 只读测试（SD0，MIO13~22）
- `8`：eMMC 原始写/读/恢复测试（SD0）
- `9`：USB3.0 SS 链路测试（GTR Lane0，device mode）
- `a`：依次执行 UART/SD/eMMC 只读/ETH/USB2 并打印汇总

---

## 2. 测试结果汇总

| 测试项 | 结果 | 说明 |
|---|---|---|
| UART0（MIO42/43） | **PASS** | 串口打印、回环、PC echo 均正常 |
| PS_LED（MIO40） | **PASS** | LED 正常闪烁，GPIO 输出通路正常 |
| 以太网 PHY（GEM3 + KSZ9031） | **PASS** | PHY 实际地址为 **5**；GEM3 硬件 MDIO 读回 `0x0022/0x1622`；当前 link DOWN（未接网线） |
| SD 卡（SD1，MIO46~51） | **PASS** | CMD8 返回 `0x1AA`，4-bit 50MHz，容量 30448 MiB，扇区 0 签名 `55 AA`，FAT32 挂载及文件写/读通过（原卡座侧无响应问题已解决） |
| eMMC（SD0，MIO13~22） | **PASS** | 识别为 eMMC（CardType=5），7456 MiB，8-bit HS200（Mode=7），只读测试与原始写/读/恢复测试均通过 |
| USB2.0 ULPI（USB3320C） | **FAIL** | DWC3 初始化正常、MIO39 复位正常，但 ULPI viewport 一直 BUSY，疑似 USB3320C 无 ULPI 时钟/未工作，待硬件排查 |
| USB3.0（GTR Lane0） | **FAIL（链路级）** | GTR Lane0 PLL 锁定、ICM=USB0、100MHz 参考时钟配置正常；但 DWC3 `VBUSVLD=0/BSESVLD=0`，链路停在 `SS_DIS`，疑似受 USB3320C/ULPI 未工作影响，待修复 USB2 后复测 |

---

## 3. 各项测试详细结果

### 3.1 UART0：PASS

- MIO42/43，115200 8N1
- 串口正常打印菜单和测试信息
- 回环测试和从 PC 发送 16 字节的 echo 测试均通过

> 说明：硬件文档中 UART 控制器编号/方向曾有冲突（UART0 vs UART1，MIO42/43 TX/RX），
> 本次按 **UART0 + MIO42 .. 43** 配置，实测串口工作正常。

### 3.2 PS_LED：PASS

- MIO40 驱动板载 LED2 正常闪烁，证明 `XGpioPs` 和 MIO40 GPIO 输出通路正常。

### 3.3 以太网 PHY：PASS

最终日志：

```
--- Ethernet PHY test (GEM3 + KSZ9031) ---
[ETH] MIO41 readback: low=0 high=1
[ETH] MIO_PIN_76/77=0x000000C0/0x000000C0 MST_TRI2=0x00000FC0
[ETH] bb idle: DATA_RO_2=0x03000000 OUTEN_2=0x03000000 (MDC=1 MDIO=1)
[ETH] GEM3 MDIO addr 5: ID1=0x0022 ID2=0x1622
[ETH] PHY ID PASS (KSZ9031 @ addr 5)
[ETH] BMSR=0x7949 link=DOWN (informational)
[ETH] RESULT: PASS (PHY/MDIO verified; run lwIP echo app for ping/TCP)
```

结论与发现：

1. **PHY 地址实测为 5，不是硬件文档中记录的 4**。
   - 读地址 4 返回 `0xFFFF`；
   - GPIO 位翻转扫描 0..31 在地址 5 读到 `ID1=0x0022`、`ID2=0x1622`；
   - 后续改用 GEM3 硬件 MDIO 读地址 5，同样读到 `0x0022/0x1622`，确认 GEM3 MDIO 通路正常。
   - 后续 lwIP / 驱动配置需使用 **PHY 地址 5**（lwIP 会自动扫描 1..31，也能找到）。
2. PHY 复位 MIO41 输出回读低 0/高 1，GPIO 控制正常。
3. MDC/MDIO（MIO76/77）GPIO 位翻转和 GEM3 硬件 MDIO 两种方式都能正常工作。
4. BMSR=`0x7949`，link=DOWN，符合当前未接网线/对端的状态；PHY ID 已足以判定 PHY 芯片与 MDIO 链路正常。
5. 下一步：接上网线确认 link UP，再做 lwIP ping / TCP echo 测试。

### 3.4 SD 卡（SD1）：PASS

最终通过日志：

```
--- SD1 test ---
[SD] cfg: dev=1 base=0xFF170000 clk=177776001 Hz CD=0 WP=0 bus=4 slot=2
[SD] MIO_PIN_46..51=0x00000010 0x00000010 0x00000010 0x00000010 0x00000010 0x00000010 MST_TRI1=0x00B00400
[SD] HC_Version=2 Host_Caps=0x31E8C881
[SD] stage clk_400k           : OK (0)
[SD] stage identify           : OK (0)
[SD] CardType=1 Card_Version=0
[SD] stage check_cd           : OK (0)
[SD] stage cmd0               : OK (0)
[SD] raw CMD8 st=0 resp0=0x000001AA
[SD] stage cmd8               : OK (0)
[SD] after CMD8 Card_Version=2 (1=SDv1, 2=SDv2)
[SD] stage acmd41             : OK (0)
[SD] stage cmd2/3             : OK (0)
[SD] stage cmd9               : OK (0)
[SD] stage clk_19m            : OK (0)
[SD] stage select             : OK (0)
[SD] stage get_buswidth       : OK (0)
[SD] SCR=02 35 80 83
[SD] stage sd_mode_init       : OK (0)
[SD] CardType=1 BusWidth=2 BusSpeed=50000000
[SD] SectorCount=62357504 (30448 MiB)
[SD] CID=28DF0163 4785FCF7 53443332 00035344
[SD] CSD=800A4000 00EDDF7F 325B5900 00400E00
[SD] sector0 signature=55 AA
[SD] FAT mount OK
[SD] FAT file write/read PASS (36 bytes)
[SD] RESULT: PASS
```

结论与发现：

1. SD1 分阶段初始化全部通过：CMD8 返回 `resp0=0x000001AA`，
   `Card_Version=2`（SD v2.0/SDHC），4-bit 总线（`BusWidth=2`），50MHz；
2. 卡容量识别为 `SectorCount=62357504`（约 30448 MiB），CID/CSD 读取正常；
3. 扇区 0 读到有效 MBR 签名 `55 AA`；
4. FatFs 挂载 FAT32 成功，创建/写入/读回 `BRINGUP.TXT`（36 字节）校验通过；
5. 此前出现的 `raw CMD8 st=2`（卡无响应）问题在卡座侧硬件处理后已解决，
   当前 PS 侧 SD1 配置、MIO 复用和卡座硬件通路均正常。

### 3.5 USB2.0 ULPI（USB3320C）：FAIL（待硬件排查）

最终日志：

```
--- USB2.0 ULPI PHY test (USB3320C) ---
[USB] MIO39 readback: low=0 high=1
[USB] DWC3 base=0xFE200000
[USB] XUsbPsu_CfgInitialize status=0
[USB] GCTL=0x00692004 GSTS=0x7E800000 GUSB2PHYCFG=0x00022417
[USB] ULPI read timeout (BUSY stuck), GUSB2PHYACC=0x02800000
[USB] check: USB3320C 3.3V/1.2V power, ULPI clock on MIO52, MIO39 high
[USB] RESULT: FAIL
```

分析：

1. **PS 侧已确认正常**：
   - MIO39 复位输出回读低 0/高 1，GPIO 控制正常；
   - DWC3 基址为 `0xFE200000`（`XPAR_XUSBPSU_0_BASEADDR`），
     `XUsbPsu_CfgInitialize()` 返回 0；
   - `GUSB2PHYCFG=0x00022417`：已处于 ULPI 模式，PHYSOFTRST=0、SUSPHY=0（已主动清除 SUSPHY）。
2. **失败点**：ULPI viewport 访问时 `GUSB2PHYACC=0x02800000`，
   即 `NEWREGREQ(bit25)` 和 `BUSY(bit23)` 一直保持，ULPI 事务无法完成。
3. 这说明 DWC3 控制器无法通过 ULPI 与 USB3320C 完成寄存器读写，最常见原因是：
   - USB3320C 没有输出 60MHz ULPI_CLK 到 MIO52；
   - USB3320C 供电异常、晶振未起振或复位/焊接问题。
4. 结论：**PS 侧 USB0/DWC3 初始化和 GPIO 控制正常，问题集中在 USB3320C 及其外围硬件**。

### 3.6 eMMC（SD0）：PASS

测试对象：板载 eMMC（Samsung KLM8G1GETF，SD0，MIO13~22 8-bit，MIO23 复位/总线电源，Bank500 1.8V）。

只读测试 `7` 日志：

```
--- eMMC test (SD0, MIO13..22, 8-bit) ---
[EMMC] cfg: dev=0 base=0xFF160000 clk=177776001 Hz CD=0 WP=0 bus=8 slot=1
[EMMC] MIO13/21/22/23=0x00000008/0x00000008/0x00000008/0x00000008 MST_TRI0=0x00000000
[EMMC] HC_Version=2 Host_Caps=0x75ECC881
[EMMC] stage clk_400k         : OK (0)
[EMMC] stage identify         : OK (0)
[EMMC] CardType=5 (2=MMC, 5=eMMC)
[EMMC] stage check_cd         : OK (0)
[EMMC] stage cmd0             : OK (0)
[EMMC] stage cmd1             : OK (0)
[EMMC] stage cmd2/3           : OK (0)
[EMMC] stage cmd9             : OK (0)
[EMMC] stage clk_26m          : OK (0)
[EMMC] stage select           : OK (0)
[EMMC] stage emmc_mode        : OK (0)
[EMMC] stage set_blksize      : OK (0)
[EMMC] CardType=5 Card_Version=4 BusWidth=3 BusSpeed=200000000 Mode=7 BlkSize=512
[EMMC] SectorCount=15269888 (7456 MiB)
[EMMC] CID=9C92B08C 345206CB 38475446 00150100
[EMMC] CSD=EF8E4040 FFF6DBFF 320F5903 00D02701
[EMMC] sector0[0..3]=00 00 00 00, sig=00 00
[EMMC] RESULT: PASS
```

结论与发现：

1. eMMC 初始化全流程通过：识别为 eMMC（`CardType=5`），`Card_Version=4`，
   8-bit 总线，`Mode=7`（HS200），`BusSpeed=200000000`，容量 7456 MiB；
2. 扇区 0 读取正常（当前为全 0，符合未格式化/空白 eMMC 状态）；
3. 写/读/恢复测试 `8`（在用户区末尾向前 0x1000 个扇区做 512 字节写入、读回校验，
   再将原始内容写回并校验）也已 PASS；
4. eMMC 测试过程中修复了两个软件问题：
   - 分阶段初始化漏掉 `XSdPs_SetBlkSize(512)`，导致 `sd.BlkSize=0`、DMA 读扇区失败；
   - `XSdPs sd` 局部变量未清零，重复运行时残留 `IsReady==READY`，
     `XSdPs_CfgInitialize()` 返回 `XST_DEVICE_IS_STARTED(5)`；
5. 结论：**eMMC 芯片、8-bit 数据线、时钟、复位/总线电源及读写通路均正常**。

### 3.7 USB3.0 SS（PS-GTR Quad505 Lane0）：FAIL（链路级，已定位到 VBUS/session 状态）

测试方法：菜单项 `9`，以 USB0 **device mode** 初始化 DWC3（SuperSpeed 使能），
清除 `GUSB3PIPECTL.SUSPHY`、`GUSB2PHYCFG.SUSPHY`，调用 `XUsbPsu_Start()`，
读取 GTR 状态、OTG 状态，并轮询 `DSTS`/`GDBGLTSSM` 最长 20 秒。

最终日志：

```
--- USB3.0 SS test (PS-GTR Quad505 Lane0, device mode) ---
[USB3] connect the USB3 SS pair (CN3 26/28/32/34) to a USB3 host
[USB3] DWC3 base=0xFE200000 EnableSuperSpeed=1
[USB3] XUsbPsu_CfgInitialize status=0
[USB3] GCTL=0x00692004 GHWPARAMS0=0x4020404A GUSB3PIPECTL=0x010C8002
[USB3] GTR: PLL_STS=0x00000038(lk=1) ICM_CFG0=0x00000003 REFCLK_SEL=0x00000080 fpd_pipe=0x00000000 fpd_pwr=0x00000001
[USB3] cleared GUSB2PHYCFG.SUSPHY -> 0x00022417
[USB3] OTG: OCFG=0x00000000 OCTL=0x00000040 OEVT=0x80000000 OEVTEN=0x00000000 OSTS=0x00000819 (vbus=0 bses=0)
[USB3] XUsbPsu_Start status=0 DCTL=0x80000000 DCFG=0x00080804
[USB3] SetLinkState(RX_DET) status=0 DCTL=0x800000A0
[USB3] after 20ms: DCTL=0x800000A0 DSTS=0x009211FC
[USB3] DSTS=0x009211FC spd=4 (SuperSpeed) link=4 (SS_DIS) GDBGLTSSM=0x41090440
[USB3] no SuperSpeed U0 detected within timeout
[USB3] RESULT: FAIL
```

分析：

1. **PS-GTR Lane0 侧配置/时钟正常**：
   - `PLL_STS=0x38` 且 bit4 锁定标志 `lk=1`，说明 100MHz 参考时钟和 GTR PLL 正常；
   - `ICM_CFG0=0x03` 表示 Lane0 配置为 USB0；
   - `REFCLK_SEL=0x80` 为 100MHz 参考时钟选择；
   - `fpd_pipe=0`（PIPE_CLK_SELECT，已对照 ZCU102 模板确认）、`fpd_pwr=1` 正常。
2. **DWC3 初始化/启动成功，但链路状态停在 `SS_DIS`**：
   - `XUsbPsu_CfgInitialize`、`XUsbPsu_Start` 均返回 0；
   - `DSTS` 的 `link=4 (SS_DIS)`，`GDBGLTSSM` 一直为 `0x41090440`；
   - 写入 `SetLinkState(RX_DET)` 后 `DCTL=0x800000A0` 且 20ms 后仍保持，状态机未动作。
3. **关键定位点：`OSTS=0x00000819` 中 `VBUSVLD=0`、`BSESVLD=0`**：
   - DWC3 没有看到有效的 VBUS/session；
   - ZynqMP USB0 在 ULPI 模式下通过 USB3320C 获取 VBUS/session 状态，
     而当前 USB3320C 的 ULPI 访问一直 BUSY（无 60MHz ULPI 时钟），
     因此 `VBUSVLD/BSESVLD` 无法有效置位，device controller 不启动 SuperSpeed 链路；
   - 这也说明当前 USB3 失败很可能不是 GTR Lane0 本身的问题，而是 USB2/ULPI PHY 硬件问题导致的连锁结果。
4. 结论：**GTR Lane0 时钟与协议配置已确认正常；USB3 链路级测试因 `VBUSVLD/BSESVLD=0` 停在 SS_DIS，需先修复 USB3320C/ULPI 硬件，再复测菜单 `9`**。

---

## 4. 测试过程中发现并修正的配置/代码问题

| 问题 | 现象 | 修正 |
|---|---|---|
| Vivado part 写法 | 文档写 `xczu2cg-2sfvc784i` | Vivado 2023.1 有效 part 为 `xczu2cg-sfvc784-2-i` |
| SD1 4-bit 与 UART0 冲突 | Vivado `SD 3.0` 强制 MIO39~51 8-bit，与 MIO42/43 冲突 | 使用 `SD 2.0 + 4Bit + MIO 46 .. 51` |
| PHY 地址 | 文档记录为 4，实际读不到 PHY | 实测本板 PHYAD=**5**，已修改测试默认地址并保留全地址扫描 |
| USB 寄存器基址 | 最初读 `0xFF9D0000`，读出全 0 | 改用 `XPAR_XUSBPSU_0_BASEADDR=0xFE200000`，并调用 `XUsbPsu_CfgInitialize()` |
| USB PHY 挂起 | `GUSB2PHYCFG.SUSPHY=1` | 初始化后清除 SUSPHY 再访问 ULPI |
| lwIP 定时器 | 平台原先未启用 TTC0 | 在 Vivado PS 配置中启用 TTC0，供后续 lwIP Echo 使用 |
| SD 诊断信息不足 | `CardInitialize FAILED (1)` 无法定位阶段 | 改为分阶段初始化并打印控制器寄存器、引脚复用及原始 CMD8 结果 |
| SD1 卡无响应 | `raw CMD8 st=2`、`RESP0=0` | 卡座侧硬件处理后 CMD8 返回 `0x1AA`，SD1 只读/FAT32 文件读写全部 PASS |
| ETH 诊断信息不足 | 只读地址 4，失败后无法区分地址变化和硬件故障 | 增加 MIO41 回读、GPIO 线电平、GEM3 MDIO 全地址扫描和 GPIO 位翻转扫描 |
| eMMC 分阶段初始化漏设 block size | 初始化到 `emmc_mode` 均 OK，但扇区 0 读取失败 | 在 `emmc_mode` 后补 `XSdPs_SetBlkSize(512)`（与 `XSdPs_MmcCardInitialize` 一致），并打印 `Mode/BlkSize` |
| eMMC 实例栈残留 | 第二次运行 `CfgInitialize` 返回 `5`（`XST_DEVICE_IS_STARTED`） | 调用 `XSdPs_CfgInitialize()` 前 `memset` 清零实例；SD1 测试同步修复 |
| USB3 测试初始版本未请求 Rx.Detect | 链路一直 `SS_DIS` | 增加 `XUsbPsu_SetLinkState(RX_DET)`，并修复按 SOF 计数器刷屏的日志逻辑 |
| USB3 诊断信息不足 | 无法区分 GTR 时钟/配置与 DWC3 session 状态 | 增加 GTR `PLL_STS/ICM_CFG0/REFCLK_SEL/fpd_pipe/fpd_pwr`、`GUSB3PIPECTL/GUSB2PHYCFG` 与 OTG `OSTS(VBUSVLD/BSESVLD)` 打印 |

上述修改已同步到：

- `fpga/scripts/bringup/create_ps_test_project.tcl`
- `ps/test/bringup/*.c/.h`
- `ps/test/bringup/README.md`

---

## 5. 后续硬件检查方案

### 5.1 SD 卡（SD1）检查清单（已通过，保留作参考）

> 当前 SD1 已 PASS（CMD8 `0x1AA`、FAT32 文件写/读通过），下列清单保留作为硬件问题排查记录。
> 原问题是 `raw CMD8 st=2`（无响应），现已解决。

| 序号 | 检查项 | 方法 | 正常预期 |
|---|---|---|---|
| 1 | SD 卡座供电 VDD | 万用表测卡座 VDD 对 GND | 稳定 3.3V |
| 2 | SD 时钟 | 逻辑分析仪/示波器测 CN3-48（MIO51，经 R22 22Ω） | 初始化期间约 400kHz 方波 |
| 3 | SD CMD 线 | 万用表/示波器测 CN3-50（MIO50） | 空闲高电平 3.3V，无对地短路 |
| 4 | 连接器到卡座连通性 | 万用表通断档测 CN3 与卡座 | CN3-48↔CLK、50↔CMD、52↔D0、54↔D1、56↔D2、58↔D3 全部导通 |
| 5 | 串联电阻 R22 | 测 R22（22Ω）及两端连通性 | 22Ω 且焊接良好 |
| 6 | 卡座接触 | 换卡、清洁触点、确认插入方向/到位 | 卡在 PC 上可正常读写 |
| 7 | 上拉 | 检查 CMD/DAT 上拉电阻/上拉电平 | CMD/DAT 空闲为 3.3V 高电平 |
| 8 | 交叉验证 | 换一张已知正常的 SDHC/FAT32 卡 | 能通过 CMD8（resp0=0x1AA） |

补充判断：

- 若示波器测 CN3-48 无 400kHz 时钟：先确认 PS 侧 SD 控制器已配置（当前配置已确认），
  再查 MIO51 到 CN3 的连线/焊接（R22、连接器虚焊）。
- 若有时钟、CMD 高电平、3.3V 供电但卡仍不响应：重点查卡座触点、卡座型号/封装、
  信号顺序是否与 CN3 定义一致。
- 已验证结果：菜单 `3` 输出 `raw CMD8 st=0 resp0=0x000001AA`、ACMD41 OK、
  `sector0 signature=55 AA`、`FAT file write/read PASS`、`[SD] RESULT: PASS`。

### 5.2 USB3320C（ULPI）检查清单

测试程序日志已确认 DWC3 初始化正常但 ULPI 始终 BUSY，按下列顺序逐项排查：

| 序号 | 检查项 | 引脚/网络（来源网表） | 正常预期 |
|---|---|---|---|
| 1 | 3.3V 供电 | U1-20、U1-21、U1-32（VCC_3.3V） | 3.3V |
| 2 | 1.8V 供电 | U1-8、U1-11、U1-14、U1-28、U1-30（VCC_1V8_S2） | 1.8V |
| 3 | 复位 | U1-27 / H19（USB_RESET，MIO39） | 初始化后高电平 3.3V/1.8V 正常，无持续低电平 |
| 4 | 26MHz 晶振 | X5 连接 U1-25/U1-26（XO/XI，C60/C128） | 起振，约 26MHz |
| 5 | ULPI 时钟 | U1-1 经 R10(33Ω) 到 U23-G18（MIO52，USB2.0_CLK） | 约 60MHz 时钟 |
| 6 | R10 串联电阻 | U1-1 ↔ R10 ↔ MIO52/G18 | 33Ω，焊接良好 |
| 7 | ULPI 数据/控制线 | U1-3~13、U1-2/29/31（DATA0~7/DIR/STP/NXT）到 MIO52~63 | 无虚焊、无相邻短路 |
| 8 | D+/D- | U1-18/19 到 CN3-9/7（USB2.0_P/N） | 连通，无短路 |
| 9 | USB_ID | U1-23 经 R39(0Ω) 到 3.3V | 固定高电平（无 OTG） |
| 10 | 焊接/器件 | USB3320C、X5、去耦电容 | 无连锡、无锡珠、方向正确 |

补充判断：

- 若 MIO52 没有 60MHz ULPI_CLK：优先查 X5 晶振、U1 供电、U1 焊接；
  没有 ULPI 时钟时 DWC3 的 ULPI viewport 必然一直 BUSY。
- 若时钟、供电、复位均正常但 ULPI 仍 BUSY：检查 ULPI 数据/控制总线焊接与走线，
  以及 D+ / D- / VBUS 相关电路。
- 硬件修复后重新运行菜单 `5`，期望读到
  `[USB] ULPI VendorID=0x0424`（Microchip/SMSC），并打印 `[USB] ULPI link PASS`。

### 5.3 USB3.0 SS（GTR Lane0）检查清单

当前结论：GTR PLL 锁定、ICM_CFG0=USB0、100MHz 参考时钟配置正常，
但 `OSTS.VBUSVLD=0`、`OSTS.BSESVLD=0`，DWC3 device mode 停在 `SS_DIS`。
按以下顺序排查：

| 序号 | 检查项 | 方法 / 判据 | 正常预期 |
|---|---|---|---|
| 1 | USB3320C/ULPI 硬件 | 先完成 5.2 节检查并让菜单 `5` PASS | ULPI VendorID=`0x0424`，`GUSB2PHYACC.BUSY` 可释放 |
| 2 | DWC3 OTG 会话状态 | 运行菜单 `9`，看 `[USB3] OTG: ... OSTS=... (vbus= bses=)` | `vbus=1`、`bses=1` |
| 3 | GTR Lane0 状态 | 看 `[USB3] GTR:` 日志 | `lk=1`、`ICM_CFG0=0x3`、`REFCLK_SEL=0x80`、`fpd_pipe=0`、`fpd_pwr=1` |
| 4 | USB3 Host/线缆 | 用 USB3 线连接 CN3-26/28(TX)、32/34(RX) 到 PC USB3 端口 | PC 端口为 USB3，线缆支持 USB3 |
| 5 | 载板 AC 耦合 | 检查载板 TX 线上 100nF 电容 | 已确认有，焊接/容值正常 |
| 6 | CN3 到 USB3 座连通性 | 万用表测 CN3-26/28/32/34 到 USB3 座 SS 差分脚 | 导通、无短路、极性正确 |
| 7 | GTR 100MHz 参考时钟 | 若 `lk=0` 或疑似时钟异常，测 X2 100MHz | 约 100MHz、无异常 SSC |
| 8 | 链路状态复测 | USB2 修复后重新运行菜单 `9` | `link` 出现 `RX_DET/POLL/RECOV/U0`，最终 `spd=4 link=0(U0)` |

补充说明：

- 当前软件测试为 **device mode 链路级测试**，不包含 USB3 描述符/枚举/读写；
  即使链路训练到 U0，PC 也不会把它识别为可用设备，需后续引入 USB Device 协议栈或 U-Boot/Linux 验证完整枚举。
- `spd=4` 在未建立链路时也可能显示为配置速率，**必须以 `link=U0` 为 PASS 判据**。
- 当前优先事项仍是修复 USB3320C/USB2 ULPI；它同时阻塞 USB2 测试并导致 USB3 device mode 的 VBUS/session 状态无效。

### 5.4 以太网后续测试

PHY 已确认正常，下一步：

1. 接网线到 PC/交换机，确认 `BMSR` 的 link 位变为 UP（100M 环境）。
2. 基于 `ps_bringup` 平台创建 **lwIP Echo Server** 应用：
   - Domain 添加 `lwip213` 库，关闭 DHCP，使用静态 IP（如 `192.168.1.10/24`）；
   - 在 `init_platform()` 前通过 MIO41 复位 PHY（低 50ms、释放后等待 500ms）；
   - PHY 地址 5 或由 lwIP 自动扫描；
   - PC 配 `192.168.1.2/24`，执行 `ping 192.168.1.10` 和 TCP 7 端口 echo。
3. 若 GEM3 MDIO 在 lwIP 中出现异常，可回退到已验证的 GPIO 位翻转方式排查。

### 5.5 USB U 盘测试说明

当前 Vitis 2023.1 裸机 BSP 只带 `usbpsu` 设备模式驱动，没有现成的
XHCI USB Host + U 盘 Mass Storage 协议栈。因此本轮先验证 USB3320C/ULPI；
后续可按以下方式验证 U 盘：

1. 使用 Vitis 自带的 `usbpsu` Mass Storage Device 示例，板子作为设备连接 PC，
   验证 USB2 数据通路；
2. 需要真正 Host 读 U 盘时，引入/移植 USB Host 协议栈，或使用 U-Boot/Linux 环境验证；
3. USB3.0（GTR Lane0）已提供菜单 `9` 链路级测试，待 USB3320C/USB2 修复后复测；
   完整 USB3 枚举/读写同 U 盘测试一样需要后续协议栈或 Linux/U-Boot 环境。

---

## 6. 当前结论

- **已通过**：UART0、PS_LED、以太网 PHY（KSZ9031，地址 5，GEM3 MDIO 正常）、
  SD 卡（SD1，4-bit 50MHz，30448 MiB，FAT32 文件写/读 PASS）、
  eMMC（SD0，KLM8G1GETF，7456 MiB，8-bit HS200，只读及写/读/恢复均 PASS）。
- **待硬件排查**：
  - USB2 ULPI：DWC3 初始化正常，ULPI 事务 BUSY，重点查 USB3320C 供电、X5 26MHz 晶振、MIO52 60MHz ULPI 时钟及焊接；
  - USB3.0（GTR Lane0）：GTR PLL 已锁定、Lane0=USB0、100MHz 参考时钟和 PIPE 配置正常；
    但 DWC3 `OSTS.VBUSVLD=0/BSESVLD=0`，链路停在 `SS_DIS`，需先修复 USB3320C/ULPI
    后重新运行菜单 `9` 复测链路训练。
- **后续软件工作**：USB 硬件修复后重跑 `5`/`9`；以太网接网线后做 lwIP ping/TCP echo；
  USB U 盘 Host 测试与 USB3 完整枚举/读写按需引入 Host/Device 协议栈或使用 U-Boot/Linux。
