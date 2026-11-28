# ADR-0004：升基线到 4.8.0-beta，全盘接 HDDAGI

- 状态：已采纳
- 日期：2026-11-28
- 取代：ADR-0003

## 背景

ADR-0003 记录了"跟随上游 PR #122999"，但它当时基于一个**未核实的前提**：以为该 PR 实现的是 CLV。

#11 查实后，前提不成立：

- PR #122999 是 **HDDAGI**——SDFGI 的追踪后端换成 HDDA 分页稀疏体素，配屏幕探针 + SVGF，逐帧实时求解。
- 在 25 个相关源文件里检索 `prt` / `precomput` / `clipmap` / `time.of.day`：**0 命中**。没有 PRT、没有 TOD 预计算、没有固定开销设计。
- 换句话说：它解决的是"动态 GI 能不能跑"，不是"大世界 GI 怎么做到开销固定"。后者才是 CLV 要回答的问题。

同时代价查清了：PR base = `master @8f2e46b`（4.8.0-beta），本地 4.7-stable 落后 3883 commit；91/127 文件在 `servers/rendering/`，SDFGI 被整体移除并改名，**无法只取一部分**。

## 决策

**全盘跟，升基线。**

- 基线从 `4.7-stable` 升到 PR 的基线（4.8.0-beta）。
- 上游来源改为 `maidopi-usagi/godot` 的 `dynamic_gi_2` 分支，而不是 `godotengine/godot` 的 stable tag。
- 接受 SDFGI 被移除（HDDAGI 取代它）。
- 主线表述改为两段：**先用 HDDAGI 拿到可靠的动态 GI 打底，再把 CLV 的 TOD 预计算叠在上面**。CLV 不再是"第一步要做的事"，而是"第二层要加的东西"。

## 后果

**换来的**

- 直接站在一个 CI 全绿、Windows Vulkan 实测可跑的实现上，省下数月。
- 它踩过的坑（cascade 滚动寻址跨后端成立）写在我们手上，不必重新发现。

**付出的**

- **基线是 beta。** 4.8 正式版尚未发布，上游还在动；我们跟着动。
- **可合并性的锚点变了。** 原锚是"上游 tag"，现锚是"别人的 fork 分支"。PR 合入后这个锚才回到上游；若 PR 被弃，我们要么接手维护这个分支，要么退回 4.7 + 自研——那时成本比现在高得多。
- **失去 SDFGI。** 这是官方当前的默认大世界 GI；移除它意味着我们在"官方特性完整性"上做了减法，未来与官方做 A/B 时要说明这一点。
- 仅支持 Forward+，Mobile / Compatibility 渲染器不在覆盖范围。

## 记录

- PR 分析：`D:\GodotHub\research\pr-122999.md`
- 证据缓存：`D:\GodotHub\research\_pr122999_src\`
- 决策票据：issue #12
