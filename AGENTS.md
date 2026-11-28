# Godot-Radiance

基于 **4.8.0-beta** 的渲染改造分支，基线锚在 `maidopi-usagi/godot:dynamic_gi_2`（见 ADR-0004）。

两段主线：**先用 HDDAGI（HDDA 分页体素 + 屏幕探针 + SVGF）拿到可靠的动态 GI 打底**，**再把 CLV 的 TOD 预计算叠在上面**。硬件光追与降噪贯穿其间，DLSS RR 收尾。

CLV 的全称、来源、与 CLPV 的区别、检索注意事项，都在 `GLOSSARY.md` 的 `CLV` 条——**检索时用全称**。

## 目的

自用的技术探索引擎，将来服务独立游戏。终点是一个**开箱即用、可合并上游更新、在典型 3D 场景下画质可证明优于官方 4.7** 的分支（`GLOSSARY.md` 的「目的地」条）。判断值不值得维护的标准，就是最后半句。

- **可合并性**是硬约束，见 `ENGINE.md` 原则 5。不做孤岛。
- **画质判据**是固定基准场景的 A/B 对比 + 帧率，主观截图不算数。见 ADR-0002。
- UI / 主题 / 图标 / 看板娘：**范围外**，项目稳定期再议。
- 把成果剥离成"别人装到官方版上"的产物：**稳定期添头**，不占主干。

## 上下文指针

- **读本文**：接手本项目、准备写第一行代码、或判断一件事该落在哪个目录时。
- **同时读 `ENGINE.md`**：动引擎或写模块之前。它是架构硬约束，本文不复述。
- **按需读 `BUILD.md`**：搭环境、编译失败、或不确定该用哪条命令时。

## 三个位置的分工

| 位置 | 内容 | 提交到哪 |
| --- | --- | --- |
| `D:\GodotHub\godot-src\` | 纯上游 Godot 源码 | 不提交 |
| `D:\GodotHub\Godot-Radiance\modules\<name>\` | 自写模块，一个模块一个独立 git 仓库 | 模块自己的仓库 |
| `D:\GodotHub\Godot-Radiance\patches\` | 对 `servers/rendering/` 等核心文件的原子补丁 | 本目录 git |

每一次改动落在模块目录里，或落在 `patches\` 里的一个补丁上。`godot-src\` 保持纯净，升级上游时才能整体替换。

本目录只放改引擎的东西。游戏工程、美术管线、GDScript 业务代码在别的目录。

## 推送前必查（隐私）

公开仓库，提交元数据同样是公开的。**推之前跑这两条**：

```powershell
git log --format="%an <%ae>" | Sort-Object -Unique
grep -rn "真实姓名\|C:\\Users" . --exclude-dir=.git
```

第一条必须只出现中性身份（`HeiyeHeiyu <HeiyeHeiyu@users.noreply.github.com>`）。机器上的全局 git 身份是真实姓名，**每个新仓库都要先 `git config user.name/user.email` 覆盖**，否则一提交就带出去。第二条查文件内容里的本机路径与姓名。

历史里一旦带出去，改本地身份没用，必须重写历史（`git filter-branch --env-filter`）+ `git push --force-with-lease`。

## 落盘位置（硬规定）

**本项目产生的一切都落在 D 盘，不进 C 盘。** C 盘只剩 9 GB，装一套 VCTools 就会爆。

- 编译器：**不装**。构建全在云上（`docs/adr/0001-cloud-only-build.md`），本地不产生 `bin\`、不留 15 GB 构建产物。
- Python 侧：本地不需要 SCons。`D:\GodotHub\scons-venv` 是早期试装遗留，可删。
- 构建缓存：在 CI 里（`actions/cache`，上限 7 GB），本地不留缓存。
- 票据：GitHub Issues（`HeiyeHeiyu/Godot-Radiance`）。`.scratch/` 只放本地草稿，不进 git。

`%TEMP%` 只允许放一次性的小文件，且用完即删。

## 开工步骤

按序执行。上一步的完成标准没过，不开始下一步。

### 步骤 1：云上构建链

本地不装编译器。要立起来的是这条流水线：Actions 拉 `4.7-stable` → 按账本顺序打补丁 → 挂 `modules/` → 编译 → 上传可运行的 artifact。做法见 `BUILD.md`。

**完成标准**：一次 workflow run 成功，下载到的 artifact 解压后能在这台机器上开出编辑器窗口——`--version` 有输出，新建空场景能播放。

这一步替掉了原来"装 MSVC"的活。基线仍然要校准：第一次跑必须**不带任何补丁和模块**，纯上游编一遍。后面任何编译错误，才都是自己的东西带进来的。

### 步骤 2：源码树

拉 `maidopi-usagi/godot` 的 `dynamic_gi_2` 分支（4.8.0-beta 基线 + HDDAGI）到 `D:\GodotHub\godot-src\`，见 `BUILD.md`。这棵树**只读、只改，不编译**：写补丁、读 RD 源码都靠它，编译不在这里发生。

**完成标准**：`SConstruct`、`modules\`、`servers\rendering\` 三者在位，且 `git -C D:\GodotHub\godot-src rev-parse --short HEAD` 输出的是 `dynamic_gi_2` 分支的头（2026-11-28 时为 `4a8f64a6`；分支会移动，对不上先确认上游是否已往前，不要盲目重拉）。

### 步骤 3：开洞

建 `modules\clv\`，注册一个类进去，让 GDScript 能调到它。

**完成标准**：CI 编译通过，下载的 artifact 跑起编辑器，任意项目里 `ClassDB.class_exists("你的类名")` 为真，调用它拿到预期返回值。

**状态：已通过（2026-11-28）。** `modules/clv` 里的 `CLVProbe` 已在 CI 产物上验过：`class_exists: true`、`ping` / `add` / `info` 三个方法都返回预期值。验收工程 `D:\GodotHub\clvcheck`（`--headless` 跑即可）。证据见 issue #3。

洞是从脚本层打到 C++ 层的一条线。线没通，后面每一步都无法判断是引擎问题还是自己的问题。

### 步骤 4：光追生死门

用 `RenderingDevice` 的 `blas_create` / `tlas_create` / `raytracing_list_trace_rays` 跑一次，结果画到屏幕上。

**完成标准**：CI 产出的二进制在这台机器上跑出可辨认的光追图像（非全黑、非全白），并且确认执行在 RTX 4060 上而不是 Intel 核显。

**状态：已通过（2026-11-28）。** 探针在 `D:\GodotHub\probe`，纯 GDScript，不需要编 C++、不需要重新编引擎、不需要外部 glslang（Godot 内建 GLSL→SPIR-V）。复跑命令见该目录的 `RUN.md`。证据、核到的函数签名与四条遗留风险见 issue #1。

这一步只回答"这台机器能不能"，不进最终画面，因此不受 `ENGINE.md` 原则 4 的降噪约束。探针一旦成为正式渲染路径，降噪立即恢复为必需项。

生死门的意义：光追是全计划里唯一依赖硬件和驱动的环节。它不通，CLV 退回纯软件 GI，整条路线重排。

## 路线判断

下面是建议，不是 `ENGINE.md` 的约束。理由给的是改判断时需要的东西。

**光追探针排在 CLV 之前。** CLV 的工作量最大，但全部是可控的自己写代码；光追的成本在硬件、驱动、扩展三处，全是外部变量。先探外部变量，代价最小的时候试错。

**CLV 第一版只做单区块静态体素加粗糙间接光。** 体素管理、流式加载、LOD 这些等画面能看之后再上。第一版的意义是让后面每一步都有一个可对照的进展。

**DLSS RR 排最后，且预算按超过前三条线之和来估。** Godot 没有任何 DLSS 相关代码，Streamline 集成要从零做，Vulkan 下还要 NGX 初始化和运行时 DLL 分发（`BUILD.md` 的 artifact 一节）。**注意：JNLM 不是现成可用的基线**——它只在烘焙路径里，见 `ENGINE.md` 原则 4 的更正；运行时降噪要先自己解决，不能拿它当"先有画面"的退路。

**编译用 standard 版，不用 mono。** mono 只增加构建链复杂度和编译时间，除非确实要写 C# 扩展。`Godot_v4.7-stable_mono_win64` 那个现成包是运行参考，不是构建目标。

## 本机实测（2026-11-28）

换机器要重跑一遍再下判断。

| 项 | 状态 |
| --- | --- |
| 独显 | NVIDIA GeForce RTX 4060 Laptop，Vulkan 1.4.329，驱动 596.49 |
| 光追扩展 | `VK_KHR_acceleration_structure`、`VK_KHR_ray_query`、`VK_KHR_ray_tracing_pipeline` 全部在位 |
| 核显 | Intel UHD，Vulkan 1.3.293，无光追 |
| dotnet | 10.0.303 |
| Python | 3.13.14 |
| git | 2.55.0 |
| MSVC | 不安装。构建只在云上，见 `docs/adr/0001-cloud-only-build.md` |
| SCons | 本地不需要；CI 里 `pip install scons` |
| D 盘可用 | 130 GB |

结论：**光追已验证可用**（步骤 4 通过），扩展与驱动这一层不再是风险。当前风险在别处：基线是 4.8-beta、上游仍在动（见 ADR-0004）。

## Agent skills

### Issue tracker

GitHub Issues at `HeiyeHeiyu/Godot-Radiance`, via the `gh` CLI; all tickets — including future modules — live in this one repo. See `docs/agents/issue-tracker.md`.

### Triage labels

Five canonical roles as real GitHub labels: `needs-triage` / `needs-info` / `ready-for-agent` / `ready-for-human` / `wontfix`. See `docs/agents/triage-labels.md`.

### Domain docs

Single-context: `GLOSSARY.md` + `docs/adr/` at the repo root. See `docs/agents/domain.md`.

