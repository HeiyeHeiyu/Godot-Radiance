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
| **CLV** | 项目主线的体素化全局光照方案。文档只给缩写，未给全称，按名使用即可 | `AGENTS.md`、`ENGINE.md` |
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
| **JNLM** | Godot 内置的降噪器（Compute Shader，无额外依赖）。是光追交付的基线，不是"以后再补"的可选项 | `ENGINE.md` 原则 4 |
| **DLSS RR** | Ray Reconstruction。Godot 无任何相关代码，Streamline 集成要从零做 | `AGENTS.md` 路线判断 |

## 词与词的分界

- **探针 ≠ 补丁**：探针是验证手段，可以扔掉；补丁是长期资产，要进账本。
- **模块 ≠ 补丁**：能新增类/继承/组合解决的走模块；只有必须替换 `_render_scene()` 入口或改 RDG 调度时才出补丁。
- **决策 ≠ 补丁登记**：决策进 `.scratch/`，补丁进 `LEDGER.md`。见 `docs/agents/issue-tracker.md`。
