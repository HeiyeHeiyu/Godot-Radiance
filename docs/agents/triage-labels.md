# Triage Labels

The skills speak in terms of five canonical triage roles. This file maps those roles to the actual label strings used in this repo's issue tracker.

| Label in mattpocock/skills | Label in our tracker | Meaning                                  |
| -------------------------- | -------------------- | ---------------------------------------- |
| `needs-triage`             | `needs-triage`       | Maintainer needs to evaluate this issue  |
| `needs-info`               | `needs-info`         | Waiting on reporter for more information |
| `ready-for-agent`          | `ready-for-agent`    | Fully specified, ready for an AFK agent  |
| `ready-for-human`          | `ready-for-human`    | Requires human implementation            |
| `wontfix`                  | `wontfix`            | Will not be actioned                     |

When a skill mentions a role (e.g. "apply the AFK-ready triage label"), use the corresponding label string from this table.

In the GitHub tracker the label is a real issue label, created once per repo:

```powershell
gh label create needs-triage --description "Maintainer needs to evaluate this issue" --force
gh label create needs-info --description "Waiting on reporter for more information" --force
gh label create ready-for-agent --description "Fully specified, ready for an AFK agent" --force
gh label create ready-for-human --description "Requires human implementation" --force
gh label create wontfix --description "Will not be actioned" --force
```

## 不适用于 wayfinder 票据

`/wayfinder` 的地图与票据只带 `wayfinder:` 标签（`research`/`prototype`/`grilling`/`task`），**永远不带**这里的 triage 标签：它们是决策，不是待实现的活儿。别把 `ready-for-agent` 写到票据上。
