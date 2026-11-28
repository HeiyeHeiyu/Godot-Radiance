# GLOSSARY

本仓库的领域词汇。词条只收 `AGENTS.md` / `ENGINE.md` / `BUILD.md` 里已经存在的说法，不新造词。
`/domain-modeling` 在 grilling 中遇到含混词时增补或改写本文件；改了就写明来源。

## 路线与阶段

| 词 | 含义 | 来源 |
| --- | --- | --- |
| **主线** | 四件事按序：CLV 体素 GI → 硬件光追 → JNLM 降噪 → DLSS RR 收尾 | `AGENTS.md` 首段 |
| **生死门** | 一个决定整条路线是否成立的单点验证。本仓库特指步骤 4：光追能不能在这台机器上出图 | `AGENTS.md` 步骤 4 |
| **探针** | 只回答"能不能"的最小实现，不进最终画面。因此探针阶段不受降噪约束 | `AGENTS.md` 步骤 4 |
| **开洞** | 从 GDScript 层调到 C++ 模块的一条最小链路（`ClassDB.class_exists` 为真即可）。线没通，之后无法区分引擎问题与自己的问题 | `AGENTS.md` 步骤 3 |
| **CLV** | **Cascade Lighting Volume（级联光照体积）**，腾讯 MagicDawn 团队自研的大世界全局光照方案。核心是级联体素（Cascade）+ Clipmap 流式加载，运行时 GPU 内存与采样开销固定，支持 TOD 动态光照。先在 UE 落地，后适配 Unity Built-in / URP / HDRP；GDC 2026 披露 iPhone 12 上仅增 0.83 ms | 检索时**用全称而不是缩写**：`CLV` 的默认语义被 "Customer Lifetime Value" 占据。**注意两点**（2026-11-28 论文调研）：① SIGGRAPH 2025 论文里的写法是 **Cascaded** Lighting Volume；② **CLV ≠ CLPV**——CLV 是预烘焙数据的插值调度，CLPV（Cascade Light Propagation Volumes）是运行时传播，别混称 |
| **PRTGI** | 基于 PRT（Precomputed Radiance Transfer）的 TOD 全局光照。CLV 方案本身包含"基于 PRT 的 TOD 全局光照与压缩技术" | CLV 提供体素级联的数据组织与流送框架，PRTGI 提供离线预计算的光线传输数据；「CLV PRTGI」是准确组合，不是拼凑 |
| **体素区块** | CLV 里体素数据的最小组织单位，流式上传的粒度 | `ENGINE.md` |

## 代码位置

| 词 | 含义 | 来源 |
| --- | --- | --- |
| **上游 / 纯上游** | `D:\GodotHub\godot-src\` 的 4.7-stable 原样源码。不提交、不手改，升级时整体替换 | `AGENTS.md` |
| **模块** | `modules/<name>/`，逻辑扩展的唯一合法容器。用 `SCsub` + `register_types.cpp` 接入 | `ENGINE.md` 原则 1 |
| **补丁** | `patches/` 下对 `servers/rendering/` 等核心文件的原子改动，一补丁只做一件事 | `ENGINE.md` 原则 2 |
| **账本** | `patches/LEDGER.md`，逐条登记补丁文件名、触及的上游文件、目的、可否定 upstream、在哪个上游 commit 上验过 | `ENGINE.md` 补丁步骤 2 |

## 渲染概念

| 词 | 含义 | 来源 |
| --- | --- | --- |
| **RDG** | Rendering Device Graph。资源依赖的同步权威，自动生成屏障 | `ENGINE.md` 原则 3 |
| **JNLM** | Joint Non-local means 降噪算法。**只存在于 `modules/lightmapper_rd` 的烘焙路径**（`lm_compute.glsl` 的 `MODE_DENOISE`），运行时不可调用、未绑定脚本 | 降噪是交付必需项，但提供者要自己解决，见 `ENGINE.md` 原则 4 |
| **DLSS RR** | Ray Reconstruction。Godot 无任何相关代码，Streamline 集成要从零做 | `AGENTS.md` 路线判断 |

## 目的与范围（2026-11-28 定）

| 词 | 含义 | 备注 |
| --- | --- | --- |
| **目的地** | 一个开箱即用、可合并上游更新、在典型 3D 场景下画质可证明优于官方 4.7 的自用引擎分支 | 全项目唯一的终点，所有票据向它收口 |
| **可合并性** | 我们的改动与上游代码解耦的程度：模块承载新增，补丁承载必须的替换，补丁保持原子，任何时候都能对上游 tag 重放 | **硬约束**，见 `ENGINE.md` 原则 5 |
| **可分发产物** | 把探索成果剥离成能装到**官方版**上的独立产物，给别人用 | **添头**，项目稳定期再做，不占主干。与"可合并性"是两件事，别混用"解耦"一词 |
| **画质判据** | 判定"优于官方"的口径：固定基准场景 A/B 对比图 + 帧率，可量化指标作辅助 | 主观截图不算数；基准场景由票据选定 |
| **开箱即用** | 每版 CI 出带版本号的 artifact，解压即跑，不需要使用者自己构建 | 与 `ADR-0001` 云上构建配套 |

## 词与词的分界

- **探针 ≠ 补丁**：探针是验证手段，可以扔掉；补丁是长期资产，要进账本。
- **模块 ≠ 补丁**：能新增类/继承/组合解决的走模块；只有必须替换 `_render_scene()` 入口或改 RDG 调度时才出补丁。
- **决策 ≠ 补丁登记**：决策进 `.scratch/`，补丁进 `LEDGER.md`。见 `docs/agents/issue-tracker.md`。
