# 核心板 Bring-up 测试工程（XCZU2CG-2SFVC784I）

本目录是核心板外设硬件功能测试的 Vitis 裸机应用源码：

- 串口：UART0，MIO42/43，115200 8N1
- SD 卡：SD1，MIO46~51，4-bit，3.3V，无 CD/WP
- eMMC：SD0，MIO13~22，8-bit，MIO23 复位，Bank500 1.8V
- 以太网：GEM3 + KSZ9031RNX，PHY 地址 5（实测；文档写 4，本板 strap 为 5），复位 MIO41，100M 环境
- USB2.0：USB3320C ULPI，MIO52~63，复位 MIO39
- USB3.0：PS-GTR Quad505 Lane0，100MHz 参考时钟 X2，载板 TX 需 100nF AC 耦合
- PS_LED：MIO40

## 目录内容

| 文件 | 说明 |
|---|---|
| `main.c` | 串口菜单，支持单项测试 / 一键全测 |
| `board.c/.h` | MIO39/40/41 GPIO、复位脉冲、延时 |
| `uart_test.c/.h` | UART0 回环 / PC echo 测试 |
| `sd_test.c/.h` | SD1 初始化、卡信息、扇区 0 读取、FAT32 文件读写 |
| `emmc_test.c/.h` | SD0 eMMC 分阶段初始化、信息读取、扇区读/写/恢复测试 |
| `eth_test.c/.h` | PHY 复位、GEM3 MDIO 读 PHY ID、GPIO 位翻转备选 |
| `usb_test.c/.h` | USB3320C 复位 + ULPI Vendor/Product ID 读取 |
| `usb3_test.c/.h` | USB3.0 SS 设备模式链路测试（GTR Lane0，LTSSM/DSTS 轮询） |
| `create_vitis_project.tcl` | xsct 一键重建 Vitis 平台并编译测试 App |

## 一、生成 Vivado 硬件平台与 XSA

在仓库根目录执行（Vivado 2023.1）：

```powershell
D:\Xilinx\Vivado\2023.1\bin\vivado.bat -mode batch `
  -source fpga/scripts/bringup/create_ps_test_project.tcl
```

输出：

- `build/vivado_bringup/project/seekcytometer_v3_bringup.xpr`
- `build/vivado_bringup/seekcytometer_v3_bringup.xsa`
- `build/vivado_bringup/ps_config_summary.txt`

脚本已按硬件文档配置：器件 `xczu2cg-sfvc784-2-i`、DDR4 16-bit/8Gb/row16/2400、
Bank0=1.8V、Bank1/2=3.3V、UART0(MIO42~43)、SD1 4-bit(MIO46~51)、SD0 eMMC、
GEM3(MIO64~77)、USB0 ULPI(MIO52~63)、USB3 GT Lane0、TTC0 定时器。
QSPI/PCIe/I2C/GEM0~2/USB1 等未用外设已关闭。

> 注意：Vivado 2023.1 中 SD1 选 `SD 3.0` 会强制 8-bit MIO39~51 并与 UART0 冲突；
> 本脚本使用 `SD 2.0 + 4Bit + MIO 46 .. 51`，兼容 SDHC/FAT32 卡。

## 二、生成并编译 Vitis 测试 App

在仓库根目录执行（Vitis 2023.1）：

```powershell
D:\Xilinx\Vitis\2023.1\bin\xsct.bat ps/test/bringup/create_vitis_project.tcl
```

脚本会重建 `build/vitis_bringup/`，创建平台 `ps_bringup`、添加 `xilffs` 库、
编译 FSBL/BSP，并生成：

```
build/vitis_bringup/bringup_test/Debug/bringup_test.elf
```

## 三、JTAG 运行

1. 板子 PS_MODE 置为 JTAG 启动模式，连接 JTAG 下载器并上电。
2. 用 Vitis 2023.1 打开工作区 `build/vitis_bringup`（或直接用 Vitis IDE 打开该目录）。
3. 选择 `bringup_test` 应用，配置 JTAG Run/Debug：
   - Reset entire system
   - Program FPGA
   - 运行 FSBL / psu_init 完成 PS 初始化（Vitis 会自动处理 ZynqMP FSBL）
   - Download `bringup_test.elf`
4. 打开 UART0（MIO42/43，115200 8N1）串口终端，应看到菜单：

```
==============================================
 SeekCytometer V3 core-board bring-up test
 Board: XCZU2CG-2SFVC784I
 Console: UART0 MIO42/43 115200 8N1
==============================================
Select test:
  1 : UART0 loopback test (TX-RX jumper)
  2 : UART0 echo test (send 16 bytes from PC)
  3 : SD card test (SD1, 4-bit, FAT32)
  4 : Ethernet PHY ID test (GEM3 + KSZ9031)
  5 : USB2 ULPI PHY test (USB3320C)
  6 : PS_LED blink (MIO40)
  7 : eMMC test read-only (SD0, MIO13..22)
  8 : eMMC raw write/read/restore test (SD0)
  9 : USB3.0 SS link test (GTR Lane0, connect USB3 host)
  a : run all non-interactive tests
  m : show this menu
Choice>
```

## 四、测试项说明

### 1. UART0 测试

- `1`：短接 UART0 TX/RX（MIO42/43）后执行回环，发送 32 字节并比对。
  通过则打印 `[UART] loopback PASS (32 bytes)`。
- `2`：不短接，接 USB 转 TTL 到 PC，用串口工具发送 16 字节，板子回显并打印 PASS。
- 若菜单无输出：确认串口线接的是 MIO42/43、波特率 115200；若仍无输出，
  在 Vivado 中改为 UART1(MIO42/43) 重新导出 XSA，再重跑 Vitis 脚本。

### 2. SD 卡测试（SD1）

- 卡需格式化为 FAT32（8GB 卡）。
- `3`：逐步执行 SD 初始化并打印每一步结果（clk_400k → identify → cmd0 →
  cmd8 → acmd41 → cmd2/3 → cmd9 → clk_19m → select → get_buswidth →
  sd_mode_init），失败时打印控制器 PRES/ERR/NORM/CLK/RESP 寄存器便于定位；
  成功后打印 CardType/总线宽度/容量/CID/CSD，读扇区 0 并检查 `0x55 0xAA`，
  然后通过 FatFs 在 `1:/BRINGUP.TXT` 创建/写入/读回校验。
- 通过后把卡插回 PC，可看到 `BRINGUP.TXT`。
- eMMC（SD0）测试见下一节。

### 3. 以太网 PHY 测试

- `4`：通过 MIO41 复位 PHY（低 50ms、释放后等 500ms），打印 MIO41 输出回读、
  MIO_PIN_76/77 与 GPIO 线上电平；
  先尝试 GEM3 硬件 MDIO（地址 5，并扫描 0..31），若失败/异常则自动切换到
  MIO76/77 GPIO 位翻转并扫描全部 PHY 地址 0..31（测试完恢复 GEM3 MDIO 复用）。
- 期望读回 `ID1=0x0022 ID2=0x1622`，并打印 BMSR link 状态（仅供参考）。
- 若所有地址都读回 0xFFFF，日志会提示检查 PHY 1.2V/3.3V 供电、MIO41 电平、
  MDIO 上拉和 25MHz 晶振。
- 通过后打印 `[ETH] RESULT: PASS`。
- 注意：当前硬件缺网络变压器，千兆不通，测试按 **100M** 进行，不要把千兆不通判为故障。

#### lwIP ping / TCP echo 测试（可选第二 App）

需要验证网络协议栈时，在 Vitis IDE 中基于同一个平台 `ps_bringup` 新建应用，
模板选择 **lwIP Echo Server**。要点：

- 平台 Domain 需要添加 `lwip213` 库；关闭 DHCP（静态 IP `192.168.1.10/24`）。
- 在应用 `main.c` 的 `init_platform()` 之前加入 MIO41 PHY 复位（低 20ms、高后等 100ms）。
- lwIP 驱动会自动扫描 PHY 地址 1~31，本板 PHY 地址 5 可被找到；
  如果 GEM3 MDIO 一直 busy，需要参考 `eth_test.c` 的 GPIO 位翻转方式或排查 MDIO。
- PC 配 `192.168.1.2/24`，执行 `ping 192.168.1.10`，并用 TCP 工具连 7 端口做 echo。

### 4. USB2.0 ULPI 测试

- `5`：MIO39 复位 USB3320C（低 50ms），等待 200ms；通过 `XUsbPsu_CfgInitialize`
  初始化 PS USB0 DWC3 控制器（base 0xFE200000）及其 PHY，清除 GUSB2PHYCFG.SUSPHY，
  再通过 DWC3 的 ULPI viewport 读取 ULPI Vendor/Product ID。
- 期望 Vendor ID = `0x0424`（Microchip/SMSC），打印 `[USB] ULPI link PASS`。
- **关于 U 盘测试**：Vitis 2023.1 裸机 BSP 只带 `usbpsu` 设备驱动（device mode），
  没有可直接使用的 XHCI USB Host + U 盘 Mass Storage 协议栈。可选方案：
  1. 先用本测试确认 USB3320C ULPI 链路正常；
  2. 使用 Vitis 自带 `usbpsu` Mass Storage Device 示例（板子作为设备接 PC），
     验证 USB2 数据通路和 PC 枚举；
  3. 需要真正 Host 读 U 盘时，建议后续移植/引入 USB Host 协议栈，
     或使用 U-Boot/Linux 环境验证。
- USB3.0（GTR Lane0）需在载板 TX 加 100nF AC 耦合（已确认具备），
  可在 USB2 通过后另行验证。

### 5. PS_LED

- `6`：MIO40 翻转 5 次，观察板载 LED2 闪烁。


### 6. eMMC 测试（SD0）

Vivado PS 配置中已使能 SD0 eMMC（MIO13~22，8-bit，MIO23 复位，SlotType=eMMC，
Bank500=1.8V），测试代码在 `emmc_test.c/.h`：

- `7`：只读测试。分阶段执行
  `clk_400k → identify → check_cd → cmd0 → cmd1 → cmd2/3 → cmd9 →
  clk_26m → select → emmc_mode`，打印 `CardType`（2=MMC、5=eMMC）、
  CID/CSD、容量和扇区 0 前几个字节；失败时打印控制器寄存器与 MIO13~23 复用值。
- `8`：在只读测试基础上增加原始写/读/恢复测试：
  - 选取用户区末尾往前 0x1000 个扇区作为临时测试扇区；
  - 先读出并保存原 512 字节；
  - 写入测试 pattern，读回比对；
  - 再写回原始数据并读回校验，尽可能保证不破坏原内容。
  - 注意：测试过程中该扇区会被临时改写，测试期间请勿断电。
- 一键全测 `a` 只执行 eMMC 只读测试 `7`，不执行写测试。
- eMMC 与 SD1 共用 XSDPS 驱动：SD0 对应 xilffs 的 `0:/`，SD1 对应 `1:/`。


## 五、一键全测

输入 `a` 依次执行 UART 回环、SD1、eMMC 只读、Ethernet PHY、USB ULPI，并打印汇总：

```
=============== SUMMARY ===============
 UART loopback : PASS/FAIL
 SD1 card      : PASS/FAIL
 eMMC SD0      : PASS/FAIL
 Ethernet PHY  : PASS/FAIL
 USB2 ULPI PHY : PASS/FAIL
=======================================
```

### 7. USB3.0 SS 链路测试（GTR Lane0）

Vivado PS 配置已使能 USB3_0（GT Lane0，100MHz 参考时钟 X2），测试代码在
`usb3_test.c/.h`，菜单项 `9`：

- 以 USB0 **device mode** 初始化 DWC3（`XUsbPsu_CfgInitialize`，SuperSpeed 使能）；
- 清除 `GUSB3PIPECTL.SUSPHY`，调用 `XUsbPsu_Start()` 启动设备控制器；
- 轮询 `DSTS`（USBLNKST + CONNECTSPD）和 `GDBGLTSSM` 最多 20 秒；
- 把 USB3 SS 差分对（CN3-26/28 TX、CN3-32/34 RX）通过 USB3 线连接到 PC/USB3 Host
  后，期望检测到 `spd=4 (SuperSpeed)` 且 `link=U0`，打印 `[USB3] RESULT: PASS`；
- 该测试只验证 GTR Lane0 物理链路训练和控制器链路状态，不依赖 USB3320C ULPI
  （USB2 PHY）；后续完整枚举/读写需要 USB Host/Device 协议栈。

失败时检查：
- X2 100MHz 参考时钟是否正常；
- CN3 26/28（TX_P/N）、32/34（RX_P/N）到连接器/USB3 座的连接；
- 载板侧 USB3 TX 100nF AC 耦合电容（已确认有）；
- USB3 线缆和 PC 端口是否支持 USB3。

## 六、测试记录建议

每块板记录：板卡编号、日期、Vivado/Vitis 版本、使用的 XSA、SD 卡型号、
网线/SD 卡/U 盘连接方式、串口原始日志、各项 PASS/FAIL 与异常现象。
