# SeekCytometer V3

流式细胞分选系统 V3 软件工程（单仓库 monorepo）。

## 系统组成

| 目录 | 层次 | 说明 |
|---|---|---|
| `fpga/` | PL | 数据采集 / 滤波 / 信号分析 / 测速 / 分选判断 / 驱动信号生成（Vivado / Verilog） |
| `ps/` | PS | 寄存器配置、数据搬运、TCP 通信（Vitis，裸机或 FreeRTOS + lwIP） |
| `host/` | 上位机 | Qt（QML 前端 + C++ 业务内核） |
| `mcu/` | 外围 MCU | 多块 STM32（pmt-gateway / motion / fluidics / pzt / led-lock） |
| `contracts/` | 接口契约 | 寄存器表 / 协议 / 错误码单一事实来源，自动生成四层代码 |

## 规划文档（入口）

- [软件改进规划](SeekCytometer_V3_软件改进规划.md) —— V3 相对 V2 的全部改进点与要解决的问题
- [工程目录与代码管理方案](SeekCytometer_V3_工程目录与代码管理方案.md) —— 目录结构、工程/源码分离规则、版本管理、CI

## 开发环境

- FPGA（PL+PS）：Xilinx Vitis 统一开发组件（Vivado + Vitis），`/opt/Xilinx/2026.1/`
- 上位机：QtCreator
- MCU：STM32CubeMX（生成配置）+ STM32CubeIDE（开发调试）
- 脚本 / 文档：VSCode 或终端 vim

## 快速开始（各层重建工程）

> 核心原则：只提交源码 + 重新生成脚本；IDE 工程 / workspace / build 全部在 `build/`（git-ignored）。

- **Vivado**：`vivado -source fpga/scripts/create_project.tcl`（在 `build/vivado/` 生成 `.xpr`）
- **Vitis**：先 `fpga/scripts/export_xsa.tcl` 出 `.xsa`，再用它重建 BSP / platform，编译 `ps/app`
- **Qt**：QtCreator 打开 `host/CMakeLists.txt`，build 目录指向 `build/qt/`
- **STM32**：CubeMX 打开各 `mcu/<module>/*.ioc` 重新生成 HAL，再用 CubeIDE 打开工程

详见 [工程目录与代码管理方案](SeekCytometer_V3_工程目录与代码管理方案.md)。
