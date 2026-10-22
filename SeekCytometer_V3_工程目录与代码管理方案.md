# SeekCytometer V3 工程目录与代码管理方案

- 日期：2026-10-16
- 关联：《SeekCytometer V3 软件改进规划》（同目录，改进点编号与之对应）
- 目的：定义 V3 的仓库形态、目录结构、IDE 工程/源码分离规则、版本管理与 CI，作为所有后续开发的基础约束。

---

## 1. 仓库形态：单仓库（monorepo）

V2 的 4 个独立仓库（vivado / vitis / desktop / Peripheral）是问题 P1（接口手抄漂移）与 P2（版本错配）的温床。V3 的「接口契约单一来源」与「版本握手」两个地基改进，都要求跨层改动**原子化提交**、**单一版本号**，故采用单仓库。

| 方案 | 结论 |
|---|---|
| **单仓库（采用）** | 协议/寄存器改一次 = 一个 commit 同时改 PL/PS/上位机/MCU；单一版本号天然支持握手；契约 schema 与生成产物同仓。 |
| 多仓库 + 独立契约库 | 适合多团队、独立发布节奏，但跨层改动需协调多个 PR，正是 V2 踩过的坑。 |

代价（仓库大、工具生成物多）用第 4 节的 `.gitignore`/LFS 策略解决。

---

## 2. 核心原则：源码与 IDE 工程分离

**只提交「源码 + 重新生成工程的脚本」；IDE 工程/workspace/build 产物（可再生、绝对路径敏感、用户相关）一律放 `build/`（git-ignored）。**

各工具链「工程文件」形态不同，处理方式不同：

| 工具链 | 工程文件形态 | 能否分离 | 处理方案 |
|---|---|---|---|
| Vivado | `.xpr` + runs | ✅ 可分离 | 源码在 `fpga/`，`.xpr` 由 `fpga/scripts/create_project.tcl` 生成到 `build/vivado/` |
| Vitis | workspace + BSP | ✅ 可分离 | 源码在 `ps/`，workspace 由 `.xsa` + 脚本重建到 `build/vitis/` |
| QtCreator | 读 `CMakeLists.txt`/`.pro` | ✅ 天然分离 | 构建文件随源码在 `host/`，build 输出在 `build/qt/` |
| STM32CubeIDE | 目录即工程（`.ioc` + 生成代码 + 用户代码交错） | ⚠️ 无法干净分离 | 工程目录=源码目录，保留在 `mcu/<module>/`，只 ignore 可再生的 `Drivers/`/`Middlewares/`/`Debug/` |

关键差异：Vivado/Vitis 是「源码 + 生成工程」；QtCreator 本身没有独立工程格式（读你的构建文件）；CubeIDE 是「目录即工程」，硬拆会伤用户体验（CubeMX 重生成依赖 `USER CODE` 标记，用户代码与生成代码必须同目录共存）。

---

## 3. 目录结构

```
seekcytometer_v3/
├── README.md                     # 概览 + 快速开始
├── CONTRIBUTING.md               # 提交规范、分支、契约纪律
├── .gitignore                    # 忽略 IDE 工程/构建产物（含 /build/）
├── .gitattributes                # git-lfs 规则（发布产物/大文档）
├── SeekCytometer_V3_软件改进规划.md
├── SeekCytometer_V3_工程目录与代码管理方案.md
│
├── doc/                          # 文档（改进点10）
│   ├── architecture/             #   总体架构、数据流图
│   ├── adr/                      #   架构决策记录
│   ├── design/                   #   模块详细设计
│   └── pitfall-notes/            #   踩坑记录（从 V2 迁移有价值的过来）
│
├── contracts/                    # ★ 接口契约：单一事实来源（改进点1）
│   ├── schema/                   #   源定义（YAML/JSON schema）
│   │   ├── registers/            #     PL 寄存器映射 + 位域
│   │   ├── protocol/             #     PS↔上位机 帧/命令/错误码
│   │   └── mcu-protocol/         #     PS↔MCU 命令（统一外设协议）
│   └── generated/                #   自动生成产物（Verilog include / C 头 / C++ 头 / QML 枚举）
│
├── fpga/                         # PL（Vivado/Verilog）—— 只放源码
│   ├── rtl/
│   │   ├── adc/                  #   数据采集
│   │   ├── filter/               #   数据滤波
│   │   ├── analysis/             #   信号分析（特征提取）
│   │   ├── speed/                #   测速
│   │   ├── gating/               #   分选判断（配置驱动门控）
│   │   ├── drive/                #   分选驱动信号生成
│   │   └── common/               #   公共（CDC、AXI 工具、FIFO）
│   ├── ip/                       #   封装 IP
│   ├── constraints/              #   .xdc 约束
│   ├── tb/                       #   cocotb/verilator 仿真
│   └── scripts/                  #   create_project.tcl / build.tcl / export_xsa.tcl
│
├── ps/                           # PS（Vitis）—— 只放 app 源码 + 平台定义
│   ├── app/                      #   命令分发、系统状态机、故障处理
│   ├── drivers/                  #   设备驱动（signal_analyzer/ad_sample/dma）
│   ├── net/                      #   lwIP + 协议编解码（由 contracts 生成）
│   ├── telemetry/                #   遥测、结构化日志
│   ├── test/                     #   可单测的纯逻辑（解析/CRC/状态机）
│   └── platform/                 #   Vitis 平台工程源码（或 .xsa + 平台配置）
│
├── host/                         # 上位机（Qt）
│   ├── core/                     #   C++ 业务内核（与 UI 无关）
│   │   ├── net/                  #     TCP 客户端、协议编解码
│   │   ├── db/                   #     DAO、快照/迁移
│   │   ├── data/                 #     事件数据、FCS
│   │   ├── algo/                 #     门控/补偿/测速数学（可单测）
│   │   └── device/               #     设备模型、版本握手
│   ├── ui/                       #   QML 前端
│   │   ├── qml/                  #     QML 视图、组件
│   │   └── resources/            #     图片/样式/翻译
│   ├── test/                     #   Qt Test / GoogleTest
│   └── CMakeLists.txt            #   顶层构建入口
│
├── mcu/                          # 外围 MCU（改进点7：统一框架；各从站只保留业务逻辑 + .ioc + Core/ 用户代码）
│   ├── common/                   #   统一 HAL 抽象、协议、bootloader
│   ├── pmt-gateway/              #   PMT 增益/参考 DAC + Modbus 网关（原 adc-comm）
│   ├── motion/                   #   电机/运动 + 激光/LED 功率 + 温控（原 motor）
│   ├── fluidics/                 #   微流控 5 路压力控制（原 mfc）
│   ├── pzt/                      #   PZT 分选执行
│   └── led-lock/                 #   LED 指示 + 电磁锁（原 led）
│
├── tools/                        # 代码生成、构建/发布脚本
│   └── codegen/                  #   contracts/schema → 各语言产物（改进点1核心）
│
├── tests/                        # 跨模块集成测试、HIL
│   ├── hil/                      #   模拟仪器（对上位机+PS 回环）
│   └── integration/
│
├── build/                        # ★★★ git-ignored：IDE 工程/workspace/中间产物
│   ├── vivado/                   #   Vivado .xpr、runs、中间结果
│   ├── vitis/                    #   Vitis workspace、BSP、Debug/Release
│   ├── qt/                       #   QtCreator build 输出
│   └── cubeide/                  #   （可选）CubeIDE 统一 Debug 输出
│
└── release/                      # 发布产物（.bit/.elf/.bin/安装包）—— git-lfs 或外部存储
```

---

## 4. 各工具链「一条命令复现工程」

1. **Vivado**：改完 `fpga/rtl` 后
   - GUI 用户：`vivado -source fpga/scripts/create_project.tcl`，在 `build/vivado/` 生成 `.xpr` 打开。
   - CI：`build.tcl`（非工程模式，`read_verilog → synth → impl → write_bitstream`，连 `.xpr` 都不生成）。
   - 两种模式读同一份 `fpga/rtl` 源码，工程脏了删掉重建即可。
2. **Vitis**：`fpga/scripts/export_xsa.tcl` 出 `.xsa` → Vitis 用它生成 BSP/platform → 编译 `ps/app`。生成链 `fpga → .xsa → ps`，workspace 只存在于 `build/vitis/`。
3. **QtCreator**：打开 `host/CMakeLists.txt`，build 目录指向 `build/qt/`；`.pro.user` 等用户文件已 ignore。
4. **STM32CubeIDE**：`mcu/<module>/` 本身就是 CubeMX 工程目录；提交 `.ioc` + `Core/`（含 `USER CODE` 用户代码），ignore `Debug/`、`Release/`、`Drivers/`、`Middlewares/`（CubeMX 从 `.ioc` 一键再生成）。

---

## 5. 代码管理

### 5.1 版本号与握手（改进点2）

- 整体一套发布版本（semver `V3.0.0`），tag 打在 `main` 上，代表「PL 位流 + PS 固件 + 上位机 + MCU 固件」的兼容组合。
- 每个组件内嵌两字段：`release_version`（发布版本）+ `contract_version`（`contracts/` schema 版本）。
- 握手规则：上位机连接时逐一查询 PL/PS/MCU 的 `{release_version, contract_version}`：
  - `contract_version` 不一致 → 协议不兼容，**直接拒绝**；
  - `release_version` 不一致 → 固件过期，**警告或拒绝**（按现场策略）。

### 5.2 分支模型：主干开发

- `main` 始终可发布；打 release tag。
- `feature/<模块>-<简述>` 短期分支，合并后删除。
- 不设长期 `develop`/`release` 分支（单开发者没必要）。

### 5.3 提交规范：Conventional Commits + scope

```
feat(fpga/gating): 支持椭圆门控
fix(ps/net): 修复 TCP 粘包拆包
refactor(host/core): 抽出 DataManager 内核
test(ps): 协议解析单元测试
chore(ci): 增加 contract 生成一致性检查
```

### 5.4 `.gitignore` / LFS

- `build/`、各 IDE 工程/中间产物、`.pro.user`、CubeMX 可再生代码等已写入 `.gitignore`（见文件）。
- 发布产物（`.bit`/`.elf`/`.bin`/`.img`/安装包/大 PDF）→ git-lfs（规则已备好在 `.gitattributes`，注释状态），或外部 artifact 存储。

### 5.5 CI（从轻到重，先落地轻量部分）

1. **contracts 生成一致性检查**（最高性价比）：CI 跑 `tools/codegen`，断言输出与 `contracts/generated/` 逐字节一致，否则失败——强制「单一事实来源」纪律不被手改破坏。
2. **RTL 仿真**：verilator/cocotb（免费）跑 `fpga/tb/` 算法级回归。
3. **上位机单元测试**：Qt Test / GoogleTest（`host/test/`）。
4. **PS 纯逻辑单测**：解析/CRC/状态机用 host 编译器交叉编译跑单测。
5. Vivado 综合/实现、Vitis 编译需 license runner，**后期再上**，不阻塞 1~4。

---

## 6. 迁移说明

- V3 为**全新仓库，不迁移 V2 git 历史**；V2 四个仓库保留作归档参考。
- 从 V2 **以源码形式**移植可复用算法/模式（`baseline_estimator`、`pulse_analyzer`、DAO 模式等），不搬生成物与工程文件。

---

## 7. 附件

- `fpga/scripts/create_project.tcl` —— Vivado 工程生成骨架（已建，TODO 器件与顶层待填）。
- `.gitignore` / `.gitattributes` / `README.md` / `CONTRIBUTING.md` —— 已建。
