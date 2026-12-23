# KSZ9031RNX（PHY）ID 读取测试方法

> 适用板卡：ALINX AXU2CG-E 核心板（FPGA：XCZU2CG-2SFVC784I，核心板网表：`xczu2cg-2sfvc784i_核心板网表.NET`）
> 工具链：Vivado/SDK 2017.4（`D:\Vivado\SDK\2017.4\bin\xsdb.bat`）
> 测试性质：**只写 PS 寄存器并软件位翻转 MDC/MDIO，不下载比特流、不写 Flash**，断电即恢复。

---

## 1. 测试目标

在不依赖任何 PL 设计、不启动 ARM 系统软件的前提下，用 JTAG + XSDB 通过 MDIO 读取 PHY 的 ID 寄存器，验证：

1. FPGA 与 PHY 之间的 MDC / MDIO 连线是否连通
2. PHY 是否供电、是否退出复位、内部是否工作
3. PHY 的实际 MDIO 地址（本板为 **4**）

---

## 2. 硬件事实（均有数据来源）

### 2.1 连接关系（来源：核心板网表 `.NET` 原文）

| 信号 | PHY 引脚（U2 = KSZ9031RNXIC） | FPGA 球位（U23） | 网表网络名 |
|---|---|---|---|
| MDC | 36 | **B20** | `PHY1_MDC` |
| MDIO | 37 | **F20** | `PHY1_MDIO`（R13 上拉至 3.3V） |
| PHY_RST | 42 | **J19** | `PHY_RST`（R14 上拉至 3.3V，C47 到地） |
| RXC / PHYAD2 | 35 | C19 | `PHY1_RXCK` |

### 2.2 FPGA 球位对应的 PS MIO（来源：Vivado `get_package_pins`，见 `pinmap.log`）

```
PIN J19 FUNC=PS_MIO41_501
PIN B20 FUNC=PS_MIO76_502
PIN F20 FUNC=PS_MIO77_502
PIN E19 FUNC=PS_MIO64_502   （TXC）
PIN C19 FUNC=PS_MIO70_502   （RXC）
PIN D19 FUNC=PS_MIO69_502   （TX_CTL）
PIN A19 FUNC=PS_MIO75_502   （RX_CTL）
PIN C18/B18/G19/A18 = MIO68/67/66/65（TXD3~0）
PIN D20/G21/G20/B19 = MIO74/73/72/71（RXD3~0）
```

即：**MDC = MIO76，MDIO = MIO77，PHY_RST = MIO41**。

### 2.3 PS 初始配置（来源：厂商 XSA 提取出的 `psu_init.tcl`）

- `MIO_PIN_76`（0xFF180130）L3_SEL = 6 → `gem3_mdc`
- `MIO_PIN_77`（0xFF180134）L3_SEL = 6 → `gem3_mdio`
- PHY 地址 strap：PHYAD[2:0] 由 pin17/pin38/pin35 决定，实测结果为 **4**

本测试会把 MIO76/77 改成 GPIO（L3_SEL = 0），用软件位翻转 MDC/MDIO。

### 2.4 GPIO 寄存器（来源：`xgpiops_v3_1/src/xgpiops_hw.h`、`xgpiops.c`）

- GPIO 基址：**0xFF0A0000**（psu_init.tcl 中 `APERTURE NAME: GPIO, START ADDRESS: FF0A0000`）
- 每 bank 数据寄存器：`base + bank*4 + 0x40`（读写）
- 每 bank 输入寄存器：`base + bank*4 + 0x60`（DATA_RO，只读，反映真实引脚电平）
- DIRM / OUTEN：bank1 = 0xFF0A0244 / 0xFF0A0248；bank2 = 0xFF0A0284 / 0xFF0A0288

### 2.5 bank / 位（已由实测交叉验证）

| MIO | bank | bit |
|---|---|---|
| MIO40（PS_LED，K18） | 1 | 14 |
| MIO41（PHY_RST，J19） | 1 | 15 |
| MIO76（MDC，B20） | 2 | 24 |
| MIO77（MDIO，F20） | 2 | 25 |

> 结论依据：驱动 bit14 → LED 闪烁；驱动 bit24 → PHY pin36 实测翻转；驱动 bit25 → PHY pin37 实测翻转；均通过万用表确认。

---

## 3. 协议要点（Clause 22 管理帧）

**这是最容易出错的地方。**

```
前导(Preamble)  32 bit 全 1
ST (2 bit)      0,1
OP (2 bit)      1,0 = 读；0,1 = 写
PHYAD (5 bit)   高字节在前
REGAD (5 bit)   高字节在前
TA (2 bit)      读：释放 MDIO（Z），PHY 在第 2 拍驱动 0；写：1,0
DATA (16 bit)   读：PHY 驱动；写：MAC 驱动
```

### 两个致命坑

1. **ST 和 OP 一共 4 bit，不能只发 2 bit。** 只发 `0,1` 会让 PHY 解出的地址/寄存器全部错位，表现为所有地址都读回 `0xFFFF`（总线空闲电平）。
2. **采样相位**：PHY 在 MDC 上升沿更新 MDIO，因此要在 **MDC 为低电平期间采样**。若在 MDC 拉高后立即采样，会整体晚 1 bit（例：`0x0022` 会被读成 `0x0045`，即 `0x0022<<1|1`）。

---

## 4. 运行方法

### 4.1 前置条件

- 板子上电，JTAG（Digilent HS1）连接正常
- 与 JTAG 相关的 USB 访问需在沙箱外执行
- `psu_init.tcl` 已从厂商 XSA 中提取，放在工作目录

工作目录（本次实测）：`C:\Users\45060\AppData\Local\Temp\fpga_phy_test`
其中需要：`psu_init.tcl`、`phyid5.xsdb`

### 4.2 脚本 `phyid5.xsdb`（完整可复现版本）

```tcl
set ws C:/Users/45060/AppData/Local/Temp/fpga_phy_test
set logf [open $ws/xsdb_phyid5.log w]
proc L {args} { global logf; puts $logf [eval concat $args]; flush $logf }
connect
after 1500
if {[catch {targets -set -filter {name =~ "APU*"}} e]} { L "APU_SET_ERR: $e"; L "ALL_DONE"; close $logf; exit }
source $ws/psu_init.tcl
configparams force-mem-accesses 1
init_ps [subst {$psu_mio_init_data $psu_peripherals_pre_init_data $psu_pll_init_data $psu_clock_init_data $psu_peripherals_init_data $psu_post_config_data}]
after 100
mask_write 0xFF1800A4 0x000000FF 0x00000000   ;# MIO41 GPIO (PHY_RST)
mask_write 0xFF180130 0x000000FF 0x00000000   ;# MIO76 GPIO (MDC  bank2 bit24)
mask_write 0xFF180134 0x000000FF 0x00000000   ;# MIO77 GPIO (MDIO bank2 bit25)
after 20
mwr 0xFF0A0244 0x00008000   ;# DIRM_1  MIO41 out
mwr 0xFF0A0248 0x00008000   ;# OUTEN_1
mwr 0xFF0A0284 0x03000000   ;# DIRM_2  MIO76/77 out
mwr 0xFF0A0288 0x03000000   ;# OUTEN_2
mwr 0xFF0A0044 0x00008000   ;# PHY_RST = 1 (释放)
mwr 0xFF0A0048 0x03000000   ;# MDC=1 MDIO=1
after 100
L "READY"

proc wb {v} {
    mwr 0xFF0A0048 [expr {($v & 1) << 25}]
    mwr 0xFF0A0048 [expr {(($v & 1) << 25) | 0x01000000}]
}
# Clause 22 读: 32x1 | ST=01 | OP=10 | PA[4:0] | RA[4:0] | TA | 16bit
proc phy_read {pa ra} {
    for {set i 0} {$i < 32} {incr i} { wb 1 }
    wb 0
    wb 1
    wb 1
    wb 0
    for {set i 4} {$i >= 0} {incr i -1} { wb [expr {($pa >> $i) & 1}] }
    for {set i 4} {$i >= 0} {incr i -1} { wb [expr {($ra >> $i) & 1}] }
    mwr 0xFF0A0288 0x01000000       ;# MDIO -> 输入（释放总线）
    mwr 0xFF0A0048 0x00000000
    mwr 0xFF0A0048 0x01000000       ;# TA 1
    mwr 0xFF0A0048 0x00000000
    mwr 0xFF0A0048 0x01000000       ;# TA 2
    set d 0
    for {set i 0} {$i < 16} {incr i} {
        mwr 0xFF0A0048 0x00000000                    ;# MDC 低
        set bit [expr {([mrd -value 0xFF0A0068] >> 25) & 1}]
        mwr 0xFF0A0048 0x01000000                    ;# MDC 高
        set d [expr {($d << 1) | $bit}]
    }
    mwr 0xFF0A0288 0x03000000       ;# MDIO -> 输出
    wb 1
    return $d
}
set hits 0
for {set pa 0} {$pa < 8} {incr pa} {
    set v [phy_read $pa 2]
    L "PA $pa reg2=[format 0x%04X $v]"
    if {$v != 0xFFFF && $v != 0x0000} {
        incr hits
        L "  >> PA $pa : reg0=[format 0x%04X [phy_read $pa 0]] reg1=[format 0x%04X [phy_read $pa 1]] reg3=[format 0x%04X [phy_read $pa 3]]"
    }
}
L "hits=$hits"
L "ALL_DONE"
close $logf; exit
```

### 4.3 执行命令

```powershell
cd C:\Users\45060\AppData\Local\Temp\fpga_phy_test
Remove-Item xsdb_phyid5.log -ErrorAction SilentlyContinue
& "D:\Vivado\SDK\2017.4\bin\xsdb.bat" -eval "source phyid5.xsdb"
Get-Content xsdb_phyid5.log
```

> 注意：用 `Start-Process` 后台启动 `xsdb.bat` 容易导致进程被提前回收；建议前台运行，或用 `run_in_background` 配合完整命令行。

---

## 5. 期望输出（本板实测，两次一致）

```
READY
PA 0 reg2=0xFFFF
PA 1 reg2=0xFFFF
PA 2 reg2=0xFFFF
PA 3 reg2=0xFFFF
PA 4 reg2=0x0022
  >> PA 4 : reg0=0x1140 reg1=0x7949 reg3=0x1622
PA 5 reg2=0xFFFF
PA 6 reg2=0xFFFF
PA 7 reg2=0xFFFF
hits=1
ALL_DONE
```

---

## 6. 结果判读

| 寄存器 | 值 | 含义 |
|---|---|---|
| reg2（PHYID1） | **0x0022** | Micrel/Cadence OUI |
| reg3（PHYID2） | **0x1622** | KSZ9031RNX 型号 |
| reg0（BMCR） | 0x1140 | 自协商使能、1000M 全双工 |
| reg1（BMSR） | 0x7949 | 能力位正常；**bit2 = 0 表示当前无链路** |

**本板 PHY 的 MDIO 地址为 4（PHYAD[2:0] = 100）**，后续 PS/PL 驱动必须使用该地址。

---

## 7. 常见故障与排查顺序

按以下顺序逐层排除（每层都有明确的物理判据）：

1. **JTAG 扫不到器件** → 检查供电、JTAG 排线、启动模式拨码（PS_MODE）
2. **APU 目标不存在 / DAP AXI 错误** → 断电重新上电；确认 PS_MODE = JTAG 模式
3. **读回全 0xFFFF 且引脚有翻转** → 帧格式错误（ST/OP 少发 2 bit）或采样相位晚 1 bit
4. **读回 0xFFFF 且 pin 36 不翻转** → MIO76 未切到 GPIO（确认 L3_SEL=0）、或 B20 焊接问题
5. **读回 0xFFFF 且 pin 37 不跟随驱动电平** → MIO77 / F20 / R13 一侧连线问题
6. **读到 0x0022 但 bit2 无链路** → PHY 与 FPGA 通信正常，问题在媒体侧（网线、变压器、RJ45、对端设备）

### 已验证的寄存器/地址对照（避免重复踩坑）

| 项目 | 正确值 | 易错点 |
|---|---|---|
| DATA_RO 偏移 | 0x60 + 4*bank | 曾误用 0xA0（那是别的 bank） |
| bank2 数据寄存器 | 0xFF0A0048 | 曾误用 0xFF0A0058 |
| MASK_DATA_n_LSW | 只写，读回无意义 | 读写应使用 DATA_n |
| MIO76/77 所属 bank | bank 2 | 不是 bank 3（bank3 是 EMIO） |
| GEM3 硬件 MDIO | 本环境下 MAN 一直 busy | 建议使用本文的 GPIO 位翻转方式 |

---

## 8. 附加说明

- 该测试**不下载比特流**，只配置 PS 的 IOU_SLCR / GPIO 寄存器；断电后恢复原状。
- 若板上原有设计在运行，本测试会覆盖 PS 的 MIO 复用与 GPIO 输出状态，建议在无业务运行时执行。
- `psu_init.tcl` 来自厂商 XSA（AXU2CG-E），如缺失可用 Vivado 的 `write_psu_init` 重新生成。
