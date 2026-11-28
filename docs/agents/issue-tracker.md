# Issue tracker: GitHub

Issues and specs for this repo live as GitHub issues. Use the `gh` CLI for all operations.

- **Repo**: `HeiyeHeiyu/Godot-Radiance`（公开）。`gh` 在克隆目录内会自动推断，不需要显式传 `-R`。
- **票据归属**：**全部票据都开在这个仓库**，包括将来 `modules/clv/` 的决策票据。模块仓库只放代码，不放票据。理由：只有一眼前沿，找人接手时不用挨个仓库翻。
- **编译**：**只走云上**（`actions`，见 `docs/adr/0001-cloud-only-build.md`），本地不编译。票据里提到"验证过"时，写清是哪一个 run、哪个 artifact，别只写"本地通过"。

## Conventions

- **Create an issue**: `gh issue create --title "..." --body "..."`. Use a heredoc for multi-line bodies.
- **Read an issue**: `gh issue view <number> --json number,title,body,labels,comments`.
- **List issues**: `gh issue list --state open --json number,title,body,labels,comments --jq '[.[] | {number, title, body, labels: [.labels[].name], comments: [.comments[].body]}]'` with appropriate `--label` and `--state` filters.
- **Make an issue a sub-issue of a parent**: `gh issue create --parent <parent> ...`, or `gh issue edit <parent> --add-sub-issue <child>` afterwards (`gh` 2.94+). Older `gh`: `gh api --method POST repos/<owner>/<repo>/issues/<parent>/sub_issues -F sub_issue_id=<child-db-id>`.
- **Blocking**: GitHub's **native issue dependencies**. Add an edge with `gh issue create --blocked-by <n>,<n> ...` or `gh issue edit <child> --add-blocked-by <blocker>`. Older `gh`: `gh api --method POST repos/<owner>/<repo>/issues/<child>/dependencies/blocked_by -F issue_id=<blocker-db-id>`, where the id is the blocker's numeric **database id** (`gh api repos/<owner>/<repo>/issues/<n> --jq .id`), not `#number`. Where dependencies aren't available, fall back to a `Blocked by: #<n>` line at the top of the body.
- **Count open blockers**: `gh api repos/<owner>/<repo>/issues/<n> --jq .issue_dependencies_summary.blocked_by` (0 means startable).
- **Comment on an issue**: `gh issue comment <number> --body "..."`
- **Apply / remove labels**: `gh issue edit <number> --add-label "..."` / `--remove-label "..."`
- **Close**: post the explanation with `gh issue comment <number> --body "..."`, then `gh issue close <number>`.

Infer the repo from `git remote -v`; `gh` does this automatically when run inside a clone.

## Pull requests as a triage surface

**PRs as a request surface: no.** _(Set to `yes` if this repo treats external PRs as feature requests; `/triage` reads this flag.)_

## When a skill says "publish to the issue tracker"

Create a GitHub issue in `HeiyeHeiyu/Godot-Radiance`.

## When a skill says "fetch the relevant ticket"

Read it as in **Read an issue** above.

## 改 issue 正文先备份

`gh issue edit --body` 是**整体替换**，不是追加。拿不到 body 时它会把正文清空（2026-11-28 真踩过：`--jq -r .body` 多给了一个参数导致取 body 失败，重定向生成空文件，正文被清空）。

安全写法：

```powershell
gh issue view <n> --json body --jq '.body' > $env:TEMP\issue.md   # --jq 只接一个参数，不要加 -r
# 确认文件非空再往下
gh issue edit <n> --body-file $env:TEMP\issue.md
```

## Wayfinding operations

Used by `/wayfinder`. The **map** is a single issue with **child** issues as tickets.

- **Map**: a single issue labelled `wayfinder:map`, holding the Notes / Decisions-so-far / Fog body.
- **Child ticket**: an issue linked to the map as a GitHub sub-issue. Labels: `wayfinder:<type>` (`research`/`prototype`/`grilling`/`task`). Once claimed, the ticket is assigned to the driving dev.
- **Blocking**: native issue dependencies (see above). This is what makes the frontier visible in the UI.
- **Frontier query**: list the map's open children, drop any with an open blocker or an assignee; first in map order wins.
- **Claim**: `gh issue edit <n> --add-assignee @me`, the session's first write.
- **Resolve**: `gh issue comment <n> --body "<answer>"`, then `gh issue close <n>`, then append a context pointer to the map's Decisions-so-far.

## 与补丁账本、本地草稿的分界

| 去哪 | 存什么 |
| --- | --- |
| GitHub Issues | 决策票据、wayfinder 地图、triage 流程里的 issue |
| `patches/LEDGER.md` | 补丁登记：文件名、触及的上游文件、目的、验证 commit |
| `.scratch/` | 本地临时草稿，**不进 git**（已在 `.gitignore`）。用完即弃 |

三处不混：决策不进账本，账本不进 issue，草稿不进仓库。
