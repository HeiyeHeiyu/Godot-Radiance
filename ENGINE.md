以下文档按照 Matt Pocock 的 **“writing for agents”** 原则编写：前置一个紧凑的**上下文指针**，让代理知道何时触发、去哪找什么；主体用**步骤**与**参考**混合编排，代理可按需跳转而非线性通读。文档本身应作为 `AGENTS.md` 或项目根目录的 `ENGINE.md` 存在，供 Claude Code、Codex 等编码代理直接消费。

---

## 上下文指针（给代理）

**何时读本文**：当任务涉及本 Godot fork 的**构建、渲染器修改、模块新增、上游同步或 CI 调试**时，先读“架构原则”与“禁令”，再按任务类型跳转到对应步骤。**不要从头到尾通读**——每一节都有明确的触发条件。

**本文不包含**：游戏逻辑设计、GDScript 业务代码、美术管线。遇到这些任务，回到上游 Godot 官方文档。

---

## 架构原则（代理必须遵守的硬约束）

**原则 1：模块是逻辑扩展的唯一合法容器。** 所有**新增**的渲染特性逻辑——降噪调度、CLV 体素管理、流式加载策略、光追 Pass 编排——必须放在 `modules/` 下的独立子目录中，通过 `SCsub` 和 `register_types.cpp` 接入。官方明确建议：只有 GDExtension 无法满足、需要更深层引擎集成时才用 C++ 模块；而你的场景已经越过这条线，因此模块是正确的抽象层。

**原则 2：对 `servers/rendering/` 的修改必须是补丁，不是分支上的“直接编辑”。** Godot 自身管理第三方库的方式就是 vendor + patch：上游代码固定 commit 纳入，所有本地修改以 `.patch` 形式独立存放，升级时重打补丁而非面对手工修改。代理在修改核心渲染文件之前，必须先判断：这个改动能否以**新增类、继承、组合**的方式放进模块？如果能，走模块；只有在必须**替换** `_render_scene()` 入口或修改 RDG 节点调度时，才生成补丁。

**原则 3：屏障由引擎自动插入，模块不要试图"管同步"。**（2026-11-28 更正）

原表述"代理不得在高阶代码中手动插入 pipeline barrier"已经过时：`barrier()` 与 `full_barrier()` 在 4.7 里是 **deprecated 空函数**，只打一条 `WARN_PRINT`（`rendering_device.cpp:7100-7108`），调用它们等于什么都不做。真正发 barrier 的地方在 RDG 内部（`rendering_device_graph.cpp:1442/1446`）。

代理要遵守的是这三条，而不是"别写 barrier"这种已经无从违反的话：

1. **RDG 是强制的，不是可选的。** `RenderingDeviceGraph draw_graph` 是 `RenderingDevice` 的无条件私有成员（`rendering_device.h:1749`），每帧自动 begin/end。老的 `compute_list_begin` / `draw_list_begin` 已经是 RDG 的前端（`rendering_device.cpp:6662`、`:5645`），不存在"绕过 RDG 的老路径"。
2. **模块不能直接驱动主 RD 的 RDG。** `draw_graph` 在 private 区，无 friend、无 accessor；`RDG::ResourceTracker` 全在私有 struct 里。想在模块里 `add_*_list_*` 是做不到的。
3. **模块的正规入口只有四个**：`compute_list_*`（先例 `modules/lightmapper_rd/lightmapper_rd.cpp:849`）、`driver_callback_add`（`rendering_device.h:318`，先例 `modules/metal_fx/metal_fx.cpp:92`）、`create_local_device()`、`get_device_driver()`。资源依赖靠**绑定 uniform set 隐式推导**（`rendering_device.cpp:4705`），不需要也不应该手工声明。

**违反依赖的后果是有条件的**：dev 构建有 `ERR_FAIL_MSG` 断言，**release 构建静默**，靠 RDG 重排兜着（重排默认开启，`rendering_device.cpp:141`）。所以"本地跑着没事"不等于没写错。

**原则 4：降噪不是可选项，是光追/RTGI 交付的一部分。** 任何光追或噪声 GI Pass 的输出，必须经过降噪后才进入最终图像。代理不应先"把光追跑通、降噪以后再加"——噪声画面无法用于评估效果。

**降噪器得自己解决，别指望"引擎内建 JNLM"。**（2026-11-28 更正）实测源码：`servers/rendering/` 里 `denois` 命中数为 0，运行时段没有任何降噪器。JNLM 算法确实存在，但只作为 `modules/lightmapper_rd/lm_compute.glsl:1180` 的 `MODE_DENOISE` 变体，服务于 LightmapGI 的**编辑器烘焙**；入口 `LightmapperRD::_denoise()`（`lightmapper_rd.cpp:1017`）是私有成员，没有绑定到脚本，`LightmapGI::bake` 的绑定也被注释掉了。

因此可选路径只有三条：把那段 shader（MIT）复制进模块自建 dispatch；自己实现（SVGF / 非局部均值之类）；或等 DLSS RR。**选哪条是待决事项，不是既定事实。**

---

**原则 5：可合并性是硬约束，不是好习惯。** 本项目的存在意义是"能一直往前合"，而不是"一次做完一个巨大的分叉"。任何改动在落地前必须回答：上游发下一个 tag 时，这个改动能不能按补丁顺序重放？回答不了就不允许落地。

具体含义：
- 能放模块的绝不改核心文件。模块缺失时引擎仍要能编出来。
- 必须改核心时，补丁保持原子，且登记在 `patches/LEDGER.md`。
- 不为了短期效果去改 `SConstruct`、构建脚本或公共头文件签名——那是最容易变成孤岛的地方。
- 「可分发产物」（把成果剥离给别人装到官方版）是另一件事，不得为了它的便利牺牲可合并性。

## 模块开发步骤（触发：新增一个渲染特性）

**步骤 1**：在 `modules/` 下创建目录（例如 `modules/your_clv/`），放入 `SCsub`、`config.py`、`register_types.h`、`register_types.cpp`，以及你的类源文件。模块的 `register_types.cpp` 必须定义 `initialize_<modulename>_module` 和 `uninitialize_<modulename>_module`，中间名与文件夹名严格一致。

**步骤 2**：如果模块目录是独立 Git 仓库，Godot 官方支持在 `modules/` 下使用另一个 VCS 管理该模块。代理应优先通过 `custom_modules` 构建选项引入，而不是把整个 Godot 源码树作为单一仓库管理。

**步骤 3**：模块内部如果涉及光追，调用 `RenderingDevice` 暴露的 `blas_create()` / `tlas_create()` / `raytracing_list_trace_rays()`，不要自己从 RHI 层重新封装 BVH 构建。Godot 4.7 已将这些 API 暴露给 GDExtension，源码模块可以直接使用。

**步骤 4**：如果模块需要在构建时禁用未使用的引擎子系统来压缩编译单元，在 `custom.py` 或构建命令中显式关闭（导航、物理、音频等），不要修改 `SConstruct` 的默认逻辑。

---

## 补丁管理步骤（触发：必须修改 `servers/rendering/`）

**步骤 1**：在独立的 `patches/` 目录中为每一处核心修改生成原子化补丁。**一个补丁只做一件事**：一个补丁负责“重写 `_render_scene()` 入口”，一个补丁负责“替换不透明 Pass 调度”，一个补丁负责“RDG 依赖声明调整”。不要生成一个混杂多种改动的巨大 patch。

**步骤 2**：补丁目录中维护一个 `README.md` 或 `LEDGER.md`，逐条登记：补丁文件名、触及的上游文件、变更目的、是否可 upstream、以及**在哪个上游 commit 上验证通过**。Godot 生态已有先例将 57 个修改文件和 55 个新增文件显式登记并重验，代理应遵循同样的审计纪律。

**步骤 3**：升级上游时，先把纯上游 Godot 拉到目标版本，然后**按补丁顺序 `git apply`**。如果某个补丁失败，代理应报告失败发生在哪个补丁的第几个 hunk，而不是直接修改上游文件来“绕过”。能够 upstream 的修复应尽量回馈 Godot，以降低长期 fork 成本。

---

## 构建与 CI（触发：编译失败、CI 配置变更、缓存问题）

**本项目只有一条构建路径：GitHub Actions，本地不编译。** 决策见 `docs/adr/0001-cloud-only-build.md`。下面所有缓存、artifact、runner 磁盘的约束，都是给这条唯一路径用的；代理不要在本地起编译，也不要建议用户本地装工具链。

**本地/CI 编译选项**：优先启用 `scu_build=yes`（单编译单元），将 clean build 时间从约 10 分钟降到 6 分钟左右。但注意：`scu_build` 对**模块共享库的增量编译**帮助有限，代理不应期望它解决模块层面的迭代速度。Godot 4.5+ 已支持 ccache，CI 中应同时启用。

**CI 缓存路径**：使用 `.scons-cache/`（不是旧的 `SCONS_CACHE` 环境变量），并通过 GitHub Actions 的 `actions/cache@v4` 恢复和保存。缓存上限为 **10 GiB**，而 runner 磁盘约 14 GiB，因此缓存大小应限制在 7 GiB 以内，避免解压后撑爆磁盘。

**Ninja 后端**：SCons 默认是图灵完备但增量性能较差的构建系统，Godot 已支持可选 Ninja 后端来缓解增量构建瓶颈。代理在配置 CI 时应优先采用 Ninja 生成器，而不是纯 SCons 的默认后端。

**Artifact 内容**：除了引擎二进制，必须把 Streamline SDK 的运行时 DLL（若走 DLSS RR 路径）和任何自定义模块产出的动态库一并打包。缺少这些文件会导致“CI 成功但本地无法运行光追”的假阳性。

---

## 渲染特性实现参考（给代理的决策表）

| 特性           | 实现路径                                                                                         | 代理不应做的事                         |
| -------------- | ------------------------------------------------------------------------------------------------ | -------------------------------------- |
| 自定义管线入口 | 继承 `RenderForwardClustered`，重写 `_render_scene()`，保留父类资源生命周期                      | 从零实现 RHI 资源管理                  |
| 硬件光追       | `RenderingDevice` 的 `blas_create`/`tlas_create` → 光追管线 → SBT → `raytracing_list_trace_rays` | 手动构建 BVH 或从 Vulkan 原生 API 起步 |
| 降噪基线       | JNLM（内置 Compute Shader，兼容任何 RenderingDevice GPU），可调 Denoiser Strength                | 等待 DLSS RR 调通后才评估画面          |
| CLV / 体素 GI  | 在模块中实现体素区块的数据组织与流式上传，可参考 SDFGI cascade 的分层思路                        | 直接修改 SDFGI 核心文件而不做补丁      |
| 神经网络防漏光 | 作为独立研究项，参考 NeuralGI 的四层 Transformer + 体素级预测，与主渲染管线解耦                  | 让神经网络模块阻塞光追/CLV 主线的交付  |

---

## 给代理的完成标准

当代理被要求在本项目中执行任何修改时，**完成的定义**是：模块代码通过编译，补丁可独立 `git apply` 且不触及补丁登记清单之外的文件，CI 产出可下载的 artifact，并且若涉及光追/噪声 GI，输出经过 JNLM 降噪。如果任务涉及上游同步，完成的定义是补丁按序重放成功、失败补丁已登记到 ledger、且代理明确报告了需要人工介入的冲突点。
