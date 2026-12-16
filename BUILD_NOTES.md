# 构建与验证

GakuMotion 由 C++ 插件 `GakuMotion.dll` 和 C# NativeAOT 导入器 `GakuMotion.VmdImporter.Native.dll` 组成。日常使用预编译文件不需要开发工具，安装位置见[安装指南](docs/INSTALLATION.md)。当前运行时版本为 `0.2.0-rc.4+fork.5.0.13`，选择性移植上游 v0.2.0-rc.4 的修正。详情见[更新记录](docs/CHANGELOG.md)。运行时与测试使用仓库中的 ozz-animation 双骨 IK 源码，构建已启用 /bigobj。请配套使用同版导入器，以提供手臂扭转采样。

## RC4 分支 5.0.4 原生 Swing

使用 tools/GakuBurstBridge/build.ps1 -RunTests 构建配套 0.1.0.18。验证已停用的标志位被拒绝，旧采样入口返回不可用。三人 Live 预览默认关闭，摄影与 Live 需在实际播放时核对角色、原生写入和发束、裙摆响应。


## RC4 分支 5.0.3 渲染通知

配套 5.0.2 的 GakuBurstBridge 0.1.0.17。相机回调采用 [GakuLoader 1.2.1 的渲染协调接口](https://github.com/Gaku-Mod-Tools/GakuLoader/blob/v1.2.1/include/GakuRenderCoordination.h)。视线诊断采用 RC4 的共享帧通知。2026-12-14 本地构建、角色图与渲染订阅测试、网页桥接和前端测试通过。

重启后检查 RenderEvents 的 route=render-coordination、LiveAspectPreview 的 wrote_16x9=1 和 horizontal framing。验证原生镜头与 Motion 运镜的主体横向比例，暂停拖动、切镜、移交 Stage 后检查 aspect_restored、退出后相机和界面比例。实机画面待确认。

## RC4 分支 5.0.2 原生物理

运行时配套 GakuBurstBridge 0.1.0.17（本地扩展版）。在 tools/GakuBurstBridge 下为本次构建创建独立的 build 子目录，将 TEMP 和 TMP 指向其中的 tmp，再运行 .\build.ps1 -RunTests -OutputDirectory <本次构建绝对路径>。Runtime、Contracts、离线网页与桥接库分别构建。桥接库保留 C ABI v2/v3 及 Stage 接口，旧模拟计数器为零。

静态核对的游戏 Burst 文件 SHA-256 为 2C7808F1292D1E7D571F5BA51A2A7FE5C103FDFF311A3FF914C9F65B553A5011。三处调用对应两个 Swing 实现，子任务偏移 240，时间字段 556。运行时仍要求类型、大小、身份和实际调用匹配。两个场景外力读取函数独立核验完整指纹、调用参数、返回位置、输出字段与长度。旧版专用的 Quartz、袖部探针和 Stage 特殊时钟功能仍需各自通过验证。

2026-12-13 本地构建及合成测试通过。未部署或加载游戏。验收要分别查看摄影、Live 的主副角色，确认日志出现 requested=2、actual=2，native_passes 和 solver_calls 持续增加。暂停、拖动、换曲和交还 Stage 后还需确认动作、发束、衣摆与退出恢复。

## 环境与依赖

- Windows x64、PowerShell，以及安装了桌面 C++ 工作负载和 Windows SDK 的 Visual Studio 2022 或更新版本。
- NativeAOT 导入器构建需要 .NET 8 SDK、MSVC 和 Windows SDK；首次恢复依赖可能需要访问配置的 NuGet 源。运行预编译导入器不需要安装 .NET 运行时。
- 构建前确认仓库所需的 Dear ImGui、MinHook、KineTexture 与 Candidate B 来源文件均已就位。开发仓库的子模块需要按其仓库配置准备；发布源码快照包含构建所需的选择文件。
- 发布仓库根目录的 `global.json` 选择稳定的 .NET 8.0.427 feature band，允许该 band 中的更新补丁；开发仓库应按自身工具链选择兼容的 SDK。

## 构建

在所使用的 GakuMotion 仓库根目录执行相应命令。两套仓库的 `build.ps1` 参数与输出位置不同，请使用对应行：

| 仓库 | 命令 | 输出 |
| --- | --- | --- |
| 发布源码 | `pwsh -NoProfile -File build.ps1 -Target All` | `build/native/GakuMotion.dll` 与 `build/nativeaot/GakuMotion.VmdImporter.Native.dll` |
| 开发源码：运行时 | `powershell -NoProfile -File build.ps1 -Configuration Release` | `build/GakuMotion.dll` |
| 开发源码：导入器 | `powershell -NoProfile -File interop/publish-native.ps1 -OutputDir build/test-vmd-csharp` | `build/test-vmd-csharp/GakuMotion.VmdImporter.Native.dll` |

发布源码还支持 `-Target Runtime`、`-Target NativeAOT`、`-Target Preflight` 和 `-Target Contracts`；`-OutputRoot` 可指定输出目录，`-DotNet` 可指定 SDK 可执行文件。开发源码的运行时脚本提供 `-Configuration`、`-NoImGui`、`-Preview`、`-DiagnosticCapture` 和依赖目录选项，不支持发布脚本的 `-Target` 参数。两个脚本不会自动安装运行时插件。

将匹配的两个 DLL 放入 `GakuLoader/plugins/`，并正常退出、重新启动游戏才能加载新版。

## 离线验证

| 仓库 | 命令 | 检查范围 |
| --- | --- | --- |
| 发布源码 | `pwsh -NoProfile -File tests/run_release_tests.ps1` | 合成核心、舞台加载边界与界面语法 |
| 开发源码 | `powershell -NoProfile -File tests/run_tests.ps1` | 开发仓库的离线核心、相关边界与界面语法 |

两套仓库均提供 `tests/run_layout_tests.ps1`、`tests/test_layout_migration.ps1` 和 `tests/run_unicode_path_tests.ps1`，用于各自源码范围的合成路径与迁移检查。发布源码的 `pwsh -NoProfile -File build.ps1 -Target Contracts` 运行舞台加载的合成契约检查。

## 常见问题

| 现象 | 检查 |
| --- | --- |
| 找不到 Visual Studio、MSVC 或 SDK | 检查桌面 C++ 工作负载、x64 工具链与 Windows SDK |
| 找不到依赖源码 | 按所使用仓库的文件及子模块配置补全，不以空文件替代 |
| .NET SDK 不匹配或 NuGet 恢复失败 | 核对 SDK 版本、发布仓库的 `global.json` 与恢复日志 |
| 导入器加载或 ABI 失败 | 检查 DLL 是否来自同一配套构建，重新启动游戏并查看[故障排查](docs/TROUBLESHOOTING.md) |

架构与格式分别见[架构说明](docs/ARCHITECTURE.md)和[动作与镜头格式](docs/formats/ACTION_FORMATS.md)。

### 5.0.13 音频验证

Runtime 和 Contracts 均编译内置 GakuAudio。Contracts 默认只使用合成 WAV 离线验证。单独运行输出目录中的 `embedded_audio_contracts.exe playback` 可用零音量验证本机播放、跳转、暂停、恢复和停止。旧测试依赖窄字符路径，建议为 TEMP 和 TMP 指定英文目录。打包时将 deps/GakuAudio 的 LICENSE 和 THIRD_PARTY_NOTICES.md 放入 GakuMotion/licenses/GakuAudio。
