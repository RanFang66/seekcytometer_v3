# 贡献与开发规范

## 分支模型（主干开发 trunk-based）

- `main` 始终可发布；特性分支合并后删除。
- 特性分支命名：`feature/<模块>-<简述>`，如 `feature/gating-ellipse`。
- **跨层改动（如改协议/寄存器）必须在一个分支内把 PL + PS + 上位机 + MCU 一起改完再合**，这正是 monorepo 的价值。

## 提交规范（Conventional Commits + scope）

```
<type>(<scope>): <简述>

<正文：说明改动与影响>
```

- `type`：`feat` / `fix` / `refactor` / `docs` / `test` / `chore` / `perf`
- `scope`：`fpga` / `ps` / `host` / `mcu` / `contracts` / `doc` / `tools` / `ci`

## 接口契约（contracts/）纪律

- 寄存器 / 协议 / 错误码**只改 `contracts/schema/`**，四层代码一律引用 `contracts/generated/` 的生成产物，**禁止手抄**。
- 改完 schema 后运行 `tools/codegen` 重新生成，并提交生成产物。

## 工程 / 源码分离纪律

- IDE 工程 / workspace / build 一律放在 `build/`（git-ignored），禁止提交。
- Vivado / Vitis 只提交 `fpga/`、`ps/` 的源码与脚本。
- STM32 只提交 `.ioc` + `Core/` 用户代码；`Drivers/`、`Middlewares/` 已 ignore（CubeMX 可再生成）。
- 发布产物（`.bit` / `.elf` / 安装包）走 git-lfs 或外部存储，不进普通 git。
