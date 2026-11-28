# Domain Docs

How the engineering skills should consume this repo's domain documentation when exploring the codebase.

Layout: **single-context** — one `GLOSSARY.md` and one `docs/adr/` at the repo root.

## Before exploring, read these

- **`GLOSSARY.md`** at the repo root.
- **`docs/adr/`**: read ADRs that touch the area you're about to work in.

If any of these files don't exist, **proceed silently**. Don't flag their absence; don't suggest creating them upfront. The `/domain-modeling` skill (reached via `/grill-with-docs` and `/improve-codebase-architecture`) creates them lazily when terms or decisions actually get resolved.

## File structure

```
/
├── GLOSSARY.md
├── docs/adr/
│   └── 0001-<decision>.md
├── AGENTS.md          ← 入口，边界与开工步骤
├── ENGINE.md          ← 架构硬约束
├── BUILD.md           ← 环境与构建命令
├── modules/<name>/    ← 自写模块，各自独立仓库
└── patches/           ← 核心文件补丁 + LEDGER.md
```

## Use the glossary's vocabulary

When your output names a domain concept (in an issue title, a refactor proposal, a hypothesis, a test name), use the term as defined in `GLOSSARY.md`. Don't drift to synonyms the glossary explicitly avoids.

If the concept you need isn't in the glossary yet, that's a signal: either you're inventing language the project doesn't use (reconsider) or there's a real gap (note it for `/domain-modeling`).

## Flag ADR conflicts

If your output contradicts an existing ADR, surface it explicitly rather than silently overriding:

> _Contradicts ADR-0007 (event-sourced orders), but worth reopening because…_

## 本仓库的额外约束

`ENGINE.md` 的**架构原则**优先于任何 ADR 和任何技能默认做法。ADR 与 `ENGINE.md` 冲突时，`ENGINE.md` 赢，ADR 需要改写。原因是 `ENGINE.md` 的四条原则是本次 fork 存在的理由，不是历史遗留偏好。
