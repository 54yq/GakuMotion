# Motion 原生兼容复查记录

## 2026-12-14 摄影接管后疑似仍有原动作输入

- 历史路径。c1914f9 验证 Live 角色图的输入隔离，428ec72 改为将已核验的动画片段停在末帧之后，保留原生作业与图输出。12 月 13 日 02:33:05 的 Live 日志记录 4 个输出、3 个已停放片段。摄影场景的 6dfe7c9 处理场景外力，未承诺隔离动作片段。
- 当前路径。对比 fork-v4.6.28-web 与 fork-v5.0.5，GkLiveActorClipEnd.hpp、GkLiveActorClockMvp.hpp、GkLiveAnimatorProbe.hpp 一致。摄影 SamplePhotography 传入 phase=-1，仅写监控状态，跳过 phase>=0 内的 Offer。原生模式保留 Animator，避免中断 Swing 的时间输入。
- 实机记录。03:19:10 加载 5.0.4，03:27:25 至 03:27:31 摄影《SOS》角色图仍运行，原生注入写入 54 根骨骼，桥报告清除 17 个场景力字段。该记录可证明原生作业运行，无法确认原动作对最终发束或裙摆的贡献。此前 03:16:17 Live 记录 prepared=0，紧随长帧，缺乏连续播放证据，需分案复核。
- 未决。按摄影《SOS》0 至 7.10 秒同角色同服装，核对动画片段局部时间、原生 Swing 前后输入、Motion 写入和最终出画。核实目标输出独占性，再决定是否仅暂停冲突片段。测试停止、换人、切场与 Stage 交还。此次未改运行时代码。

## 5.0.6 摄影复用 Live 片段保持

- 早期直接断开输入在历史日志出现 actor_output_job_chain 和 detached_ports=0。本版复用 428ec72 的时间保持策略，保持在片尾后一帧并允许引擎夹回片尾。不会清空静态值或重建 Swing。
- 摄影在原生写入确认后分别检查每个角色的所有输出，遇共享图拒绝写入。按 PhotoClipEnd 的 parked_clips 和 released 检查保持和退出，另查 PhysicsTrace 与 NativeSwingTrace。Live 过期的角色记录不触发自动启动故障，待有效回调再校验。
- 合成测试覆盖外来目标拒绝、重复释放、保留外部后续写入、图时钟不变及恢复。实机按上方 SOS 对照，检查片尾残留、跳转和交接。

## 5.0.7 原动作连接隔离与当前姿态初始化

- 5.0.6 的片尾保持会留下末帧姿态。旧方案依赖从输出查找唯一的物理节点，历史日志有 16 次 actor_output_job_chain。此次复用原来的端口与权重恢复原则，在可验证的片段边界操作，允许无来源输出和多输出，遇不确定拓扑保持原状。
- Stage 的 NativePerformance::ResetActorPhysics 使用角色组件 ResetDynamicSkin。Motion 复用此游戏接口，独立验证归属。没有引入 Stage 的时间线回放、缓存写入或额外的图求值。以桥接器接受的 Motion 姿态为初始化时点，保留原生场景外力过滤。
- 本机元数据已核对方法归属、参数数量及返回类型索引。合成测试覆盖端口反查、断开失败、恢复重试、外部新连接、独立角色和拖动。实机需用同一角色对照摄影与 Live 的 SOS 起播、跳转、暂停和退出，检查原片段是否确实断开、角色组件是否接受重置，以及发束裙摆表现。

## 5.0.8 摄影嵌套片段

2026-12-14 19:56 加载 5.0.7，摄影 DanceS-bb498118 在 5.19 秒暂停及继续播放时多次出现 mixed_clip_branch。Swing 匹配并持续执行，但无隔离或初始化成功记录。5.0.8 使用已有的去重遍历继续查找叶片段，保留混合节点与原生作业。合成图验证片段下再接中间节点、叶片段时能断开和恢复。需同曲复测暂停及恢复，另行确认 Live。

## 5.0.9 摄影暂停

753667e 与 0543012 的衣物保持依赖旧物理或出画改写，df411e2 已移除。51070ec 保留摄影连续求值，5.0.8 的片段隔离也没有暂停时钟。现在只在摄影明确暂停且未拖动时借用已核实的角色图时钟，保留动作断开状态，允许没有可断开片段的专属角色图暂停。播放、拖动及交接时只恢复自身保留的手动模式。预览与 Live 逻辑不变。实机待核对 DanceS-bb498118 5.19 秒暂停、恢复与交还。

## 5.0.10 原生空动作图与归还

5.0.9 摄影日志在 20:45:03 记录 held=1，整图暂停同时停止物理。沿用 4.2.1 的 CampusActorAnimationBuilder.Build，使用角色的 Animator 和现有已初始化的 CampusActorAnimationRig，避免重新构建服装。原图暂停后在新 PlayableGraph 上建图，核对原骨架与作业未被替换、输出归属、作业数、动作片段数。保留 ResetDynamicSkin 初始化。摄影检查同角色的 matched_passes 增长、injected 与 writes，两秒无写入则尝试归还。Live 主角保持已有独立图，其他角色沿用原路径。

回收顺序为停止独立图、核实停止、销毁独立图、释放建图器句柄、核实原图有效性、恢复原先运行的时钟和播放状态并回读。原本已暂停的 Live 图由原控制方恢复。对失效图不调用 Play。角色发现暂时失败也检查仍有效的原图。实机需分别检查摄影及 Live 的暂停、继续、停止、切场和 Stage 交接。

## 5.0.11 独立图空轨

5.0.10 只检查一个 CampusActorAnimationJob 和零片段，未区分未连接与有空轨。本机 12 月 11 日的 global-metadata.dat 可确认 CampusActorAnimationBuilder.Build、BuildRigPlayable、MotionDefinePlayer._outputMixerPlayable、AnimationMixerPlayable 与 AnimationLayerMixerPlayable 的 Create(graph,inputCount)、PlayableGraph.ConnectInternal 及 PlayableHandle 的端口与权重接口。元数据不能确认游戏是否总会创建空轨或默认混合器的具体类型。

独立图检查建图器实际生成的输入。已有混合器要求子输入全部为空，缺少输入时读取原图唯一角色作业的直接上游类型。匹配时建立同类型零输入混合器，否则使用 AnimationMixerPlayable。仅在新图内连接到角色作业，回读双向端口和权重 1，复核同一作业且没有动作片段。失败先销毁新图并恢复原图，再按既有条件尝试原生片段隔离。空轨随独立图销毁。

验收记录看 EmptyTrack 的 photo、layer、reuse、matched，另核对 PhotoGraph 的 native_writes 或 IndependentActorGraph 的 confirmed_swing、MotionPoseReset 和归还结果。日志不能代替发束和衣物实机验收。

## 5.0.12 摄影身体与原生物理出画对齐

5.0.11 摄影在 23:45:12 至 23:45:51 的采样中，求解计数与帧号同步增加，source_frame 落后一帧，render_pose_aligned=0。该记录不能证明发束骨骼自身的逐帧变化。复用 0ad8bf3 的摄影姿态对齐部分，保持渲染平滑默认关闭。只对齐身体旋转与髋部位置，允许身体显示滞后一帧。Live 和摄影在拖动期间都不使用旧包。验收时同动作同时间段检查 render_pose_aligned、实际发束表现以及暂停、拖动、恢复和交还。

## 2026-12-17 5.0.13 配乐引擎内置

5.0.12 的动作配乐通过加载器查询可选服务，未安装时退回 MCI。5.0.13 私有绑定 GakuAudio v0.2.0，沿用客户端时钟、预设及回退路径。未调整 5.0.12 的摄影物理对齐、Live 图、人物或舞台交接。旧契约测试在中文临时路径退出，使用英文 TEMP/TMP 后全套合成测试通过，包含旧预设迁移、离线 WAV、引擎释放重建。零音量合成播放通过。安装哈希与查询版本单独记录在构建目录，游戏加载、画面与实机同步待验。
