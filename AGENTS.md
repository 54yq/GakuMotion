# GakuMotion

- Use `build.ps1` for local Runtime, NativeAOT and synthetic-contract builds.
- Ordinary source edits and builds do not require a snapshot approval status.
- Retain dependency licenses and attribution notices. Keep source and parameter provenance accurate.
- Do not deploy outside the local scope below, control the game, access real user motions/models/captures, publish a Release or change remote repositories unless the current user request authorizes that action.
- Keep user data and unrelated working changes intact. Use synthetic inputs for isolated tests.
- Record build/test results separately from game loading and visual acceptance.
- Make local Git checkpoints after validating the requested changes.

- Whenever features change, update `README.md` alongside the implementation and review it before uploading or publishing. Preserve the agreed structure: 基础功能 (including 已合入上游的改进) → 分支扩展 → 功能演示 → 上游 PR 说明 → 文档与反馈 → 相关项目. Integrate changes into the relevant section, consolidate repeated descriptions, and keep each demo video in the demo section. Distinguish upstream capabilities, fork additions, integrated upstream contributions and experimental limitations; retain branding and attribution, and link to upstream installation and general usage guides.

- Refer to fork maintainer 54yq as 野生的空白 in reader-facing text. Describe upstream PR contributions briefly and factually; link the relevant feature descriptions directly to their PRs with verified target branches and statuses. Distinguish merged, pending and closed-unmerged PRs, refresh the dated PR list, and avoid repeated ownership claims or promotional wording.

- Present the demo videos as highlighting major capabilities while also including basic fixes. Keep the README feature demos linked to the relevant capabilities: BV1otWa62EgK for ensemble playback, BV1G6s76KE3C for character import and stage takeover, and BV14Ds76bE4e for takeover with more than three actors. Link character-import functionality to https://github.com/54yq/GakuActors and distinguish its role from Motion playback/takeover.

## Motion 分支原生兼容与历史修正复查

本节适用于 Motion 及配套物理桥，沿用 GakuStage 2.0 的开发和验收原则。子项目的 ABI、许可和安全要求继续执行。

- 先查本地文件与引擎逻辑。核对原曲、角色槽、资源层级、动画曲线、约束和渲染节点，沿真实入口追踪加载、绑定、求值、出画和释放。优先离线对照和已有日志。仅用实机确认离线无法证明的表现，遵守用户限定的检查范围。
- 每次修正先复查旧分支、当前 RC 基线、历次移植、未提交工作、历史构建、失败案例、测试和实机记录。说明旧问题触发条件、修正原理、适用范围、当前继承与遗漏。旧版表现和上游改动均须复核。例外限定在已验证的歌曲、角色槽、道具、场景和动作阶段。
- 保留原生演出框架、轨道、求值顺序、播放时钟、人物动作与站位、物理、相机及 Stage 控制权交接。先核实引擎已承担的职责，保留有效算法、参数与边界，仅补足差异。禁止为单项调整重写原轨、重复求值、重复补偿、双重驱动物理或接管整套演出。
- 发现回写冲突时，按帧列明写入方、节点、参数、时段及先后顺序。优先在原生参数上做局部、可撤销的修正，仅让冲突通道在必要时段让出控制权。区分原动作片段、Animator、原生 Swing 求解、场景外力及 Motion 出画写入。不得凭图仍在播放就卸载整张图。确需改变原有逻辑时，先说明影响并由用户决定。
- 关闭、停止、换人、换装、切场、卸载或交还 Stage 时，只撤销本功能的改动，保留引擎与其他功能的后续更新。验证同帧开关、连续播放、暂停、跳转首帧及恢复。摄影和 Live 分开验收，按同曲、同角色、同时间点对照旧问题与原生结果。风场查看发束和衣物实际响应，人物比例核对求值输入和出画位置。
- 每次交付分别记录历史修正、原生职责、新增变化、未决项、离线测试、安装、实际加载与视觉验收。复查示例见 [原生兼容复查记录](docs/NATIVE_COMPAT_REVIEW.md)。
- 实机排查不使用 Computer Use。优先使用本机资源、日志及 GakuAutoTools。默认由用户重启。仅在用户授权启动时，先用 GakuAutoTools 和进程核查运行状态，复用现有实例，必要时通过桌面「学マス.url」经 DMM GAME PLAYER 启动，禁止直接运行 gakumas.exe。授权恢复现场时尽量恢复原曲和时间点。

## 运行时问题排查与实机复测

- 先用现有日志、资源和源码确定异常最早出现在哪一层。写清可区分的根因假设、能证实或排除它的观测，并沿配置或资源、运行时实际读取值、求解和写回、最终显示逐段核对。遇到原生作业时，查实际执行的分支、默认值、下限和回退值。
- 优先复用已有复现资料和正常样本。单次运行按角色与同一源帧对齐输入和输出，跨运行用动作时间对齐。做单变量对照并保留预期行为。记录临时缓解措施与根因修复各自的证据。
- 发布诊断版前先离线验证目标能匹配、字段能读出有效值、单项读取失败能记录原因，并核对成对 DLL 的版本、哈希和桥接导出。需要启动日志确认实际加载时，优先在正常启动或播放中采集。
- 只有现有资料无法区分假设、且预期数据只能从实机取得时，才请求用户复测。合并本轮所需采样，指明一次短复现要回答的问题。未采到数据时先修复并验证采样；再次请求测试前，写明上次缺了什么、这次如何取得。
- 如果连续复测仍未改变判断，或又需要采同类参数，暂停请求复测并重新评估排查方法。主动给出可执行的候选方案和推荐项，说明影响范围、要保留的行为、验证标准与回退方式。根因仍有不确定性时，可以先用可回退的输入隔离或最小改动验证效果。涉及明显功能取舍时，带着方案与用户一起决定。
- 在问题记录中分别标明已证实的原因、未决项、构建、安装、实际加载和视觉验证状态，并写清每项结论适用的场景。

## 分支版本维护

- 在 `src/GakuMotionPlugin.cpp` 的 `GakuPlugin_Query` 中维护插件版本，格式为 `<上游版本>+fork.<分支版本>`。上游版本字段用于标明源码基线，分支版本独立递增。
- 每次确定新的分支版本时，在同一次变更中更新插件描述符、README 的当前版本和 `docs/CHANGELOG.md`。在本地用 `fork-v<分支版本>` 标签标记经过验证的对应提交。
- 用该提交构建运行时 DLL，并核对 `GakuPlugin_Query` 实际返回的版本与 Git 标签一致。分支仓库发布时沿用此标签和版本号。记录构建、部署和实机验证状态。
