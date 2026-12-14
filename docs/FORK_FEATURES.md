# GakuMotion 分支功能对照

2026-12-13 对照 [上游 RC4](https://github.com/crested-ezios/GakuMotion/tree/v0.2.0-rc.4) 和 [dev 的 8f1f0d1](https://github.com/crested-ezios/GakuMotion/commit/8f1f0d1)。以下按具体操作区分两边的 Motion，单独安装其他插件后能做到的事另计。

## 只在分支找到的操作

| 场景 | 分支能做什么 | 实现入口 |
| --- | --- | --- |
| 原生 Live | 暂停、续播、拖动原演出进度，在结束前 0.5 到 3 秒自动回到开头。可接管角色播放外部动作，退出后恢复原演出。 | [面板](../frontend/src/motion/components/ForkWorkspace.tsx) · [接管](../src/GkLiveTakeoverDriver.hpp) |
| Live 构图与物理 | 接管时可切到 16:9，保留主体大小并扩展上下视野。兼容场景中可保持角色动画图推进，让头发和衣物继续使用原生物理。可查看更新频率和卡顿记录。 | [投影](../src/GkLiveAspectProjection.hpp) · [角色时钟](../src/GkLiveActorClockMvp.hpp) · [监测](../src/GkLiveFrameMonitor.hpp) |
| 角色和道具 | 单独隐藏某个角色的模型，保留骨架驱动。摄影时可自动隐藏未接管角色。按角色控制麦克风、行李箱等道具，按组或网格调整时间轴道具。 | [模型显隐](../src/GkActorModelVisibility.hpp) · [角色道具](../src/GkLiveActorProps.hpp) · [时间轴道具](../src/GkLiveTimelineProps.hpp) |
| 曲库和分轨 | 挂载外部文件夹，递归扫描、按来源筛选，把转换结果写入管理缓存。按同目录数字或字母后缀分配动作，移除来源时保留原文件。 | [文件夹曲库](FOLDER_LIBRARY.md) · [扫描](../src/GkFolderLibrary.hpp) |
| 分角色校正 | 分别调整前臂扭转分担、轴向角并锁定。主角色可保存，副角色按当前角色锁定。 | [前臂选项](../frontend/src/motion/components/ForkExtensions.tsx) · [多人运行时](../src/GkEnsembleRuntime.hpp) |
| 摄影与 Live 环境 | 摄影和接管 Live 时默认关闭景深，摄影重新启用后可对焦主角色头部。可独立切换镜头光晕、调整角色固定打光、保存摄影场景音乐偏好，以及调整 Live 风场。 | [相机](../src/GkCameraBridge.hpp) · [灯光](../src/GkFixedActorLighting.hpp) · [舞台页](../frontend/src/motion/pages/StagePage.tsx) |

动画图、风场与骨骼校正依赖具体场景或模型，仍属实验功能。导入新人物由 [GakuActors](https://github.com/54yq/GakuActors) 负责，Motion 负责分配动作与控制演出。

## 两边都有的功能

- 超过三人的多人播放、分轨延时、站位与朝向、Web 看板、舞台节点控制、VMD 运镜、与 GakuStage 的相机和背景交接。分支另保留拖动换人时让动作和时间偏移留在原槽、手调站位和朝向随人的操作。
- 第一帧预览、独立音乐音量、表情倍率、D 腿骨导入、预设名称、缺轨眨眼和源帧率均已合入上游，详见[贡献记录](../README.md#已合入上游的改进)。上游也有游戏音效屏蔽。
- 此次同步的前臂连续性、口型参数、腿长补偿、鞋底 IK、袖子修正、自动时钟和多人镜头修正来自上游或沿用其设计。具体开关和数据要求见[更新记录](CHANGELOG.md)。

## 5.0.0 的兼容范围

新导入的标准动作与镜头按每单位 0.080 米计算。旧曲目保持原文件，Meni 保留专用比例。重导旧曲时建议同时核对走位和镜头。此版没有批量改写曲库，也未移植上游整套多语言界面、整库一键重烘焙和全部诊断接口。以上为源码对照，游戏内表现仍待验证。
