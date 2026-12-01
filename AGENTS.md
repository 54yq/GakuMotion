# GakuMotion 代理开发指南

## 分支与发布模型

GakuMotion 遵循五层分支与发布递进流程（详见 [CONTRIBUTING.md](CONTRIBUTING.md)）：

- `feature/*`（`feat/<name>`、`fix/<name>`）-> `dev` -> `main` -> `vX.Y.Z` Tag -> GitHub Release。
- 经过验证的集成工作合入 `dev`，定期将 `dev` 合并至 `main`，并确保所有热修复（hotfix）同步回并至 `dev`。
- 严禁提交构建产物、缓存文件、凭据或未经授权的游戏资源。

## 构建与验证入口

- **原生插件与导入器构建（`build.ps1`）**：
  - `powershell -NoProfile -File build.ps1 -Target Runtime` — 构建 C++ 运行时插件（`build/native/GakuMotion.dll`）。
  - `powershell -NoProfile -File build.ps1 -Target NativeAOT` — 构建 C# NativeAOT VMD 导入器（`build/nativeaot/GakuMotion.VmdImporter.Native.dll`）。
  - `powershell -NoProfile -File build.ps1 -Target Contracts` — 舞台加载（stage-load）契约输入与校验。
  - `powershell -NoProfile -File build.ps1 -Target All`（或 `Frontend`、`Preflight`）— 完整构建插件、导入器与 React UI（详见 [BUILD_NOTES.md](BUILD_NOTES.md)）。
- **前端构建与测试**：
  - `powershell -NoProfile -File frontend\build.ps1 -Dependencies Ci` — 对 `GakuMotion.UI/` 执行离线生产构建，并校验相对路径与 Source Map。
  - `powershell -NoProfile -File tests\run_frontend_tests.ps1` — 运行 TypeScript 类型检查、Vitest 单元测试、`preview:build` 与生产资源门禁检查。
- **离线 C++ 与桥接契约测试**：
  - `powershell -NoProfile -File tests\run_web_panel_tests.ps1` — 无头（Headless）`gakumotion.web-panel/v1` 桥接契约测试。
  - `powershell -NoProfile -File tests\run_gui_ux_tests.ps1` — 旧版 ImGui UX 测试套件（`GKMOTION_ENABLE_IMGUI`）。
  - `powershell -NoProfile -File tests\run_release_tests.ps1` — 合成核心逻辑、舞台加载边界及 ImGui 骨架语法检查。
- **跨仓库契约一致性校验**：
  - `powershell -NoProfile -File tools\check_loader_contracts.ps1` — 校验本地随附（vendored）的 `GakuLoader` SDK 头文件 SHA-256 一致性。
  - `powershell -NoProfile -File tools\check_contract_parity.ps1` — 校验共享的 `GakuCharaAdapter` / `RinhaFacialFit` 契约与眼部键表（eye-key tables）SHA-256 一致性。

## 文档与交接规范

- 将长期有效的架构、API、格式及用户文档保留在 `docs/` 中（由 [docs/README.md](docs/README.md) 索引）。
- 不要将 `docs/history/` 或阶段性交接/评审记录提交至 Git 跟踪范围。
- 仅限本地保存的会话交接、调研笔记与阶段性总结请存放在 `DevAgents/handoffs/` 中（已通过 `.gitignore` 忽略）。

## 安全、溯源与操作边界

- 保留依赖项的许可证与归属声明（详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)），确保代码来源与参数出处准确无误。
- **实机部署与游戏控制边界**：当具备自动化实机验收条件（如已知游戏目录与 `GakuAutoTools` 自动化工具）时，可先将目标文件备份至 `backup/{timestamp}/`（不得提交进 Git），再部署至游戏目录尝试自行实机验收；若为不稳定的新功能探索，默认需在验收完毕后还原环境；若为针对已知问题的修复，验收通过后可默认留在游戏目录。不具备自动化实机验收条件时，仍不得擅自部署或控制游戏。
- 除非当前用户请求明确授权，否则严禁访问真实用户的动作/模型/截图数据、发布 Release，或推送/修改远程仓库。
- **Git 检查点与工作区策略**：`feat/<name>` 与 `fix/<name>` 分支在完成一轮修改后即自动本地提交作为检查点，保持工作区干净；`dev` 分支仅在实机验收已通过时自动本地提交作为检查点，若仅通过离线测试则保留改动在工作区（文档契约或治理修订经用户明确授权后可本地提交）。
- **外部/上游 PR 过滤**：若向外部/上游仓库提交 PR，默认不要把 `AGENTS.md`、`DevAgents/` 等本地代理工作规约一并带入 PR。
- 保持用户数据及无关工作区改动完好无损；隔离离线测试必须使用合成输入数据。
- 离线构建/测试结果与游戏内实机加载及视觉验收结果必须分开记录。

本仓库构建脚本不包含自动部署至游戏目录的步骤。
