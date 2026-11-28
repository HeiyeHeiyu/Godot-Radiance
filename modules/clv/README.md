# modules/clv

CLV（Cascade Lighting Volume）的实现位置。**现在只有开洞探针，没有实现。**

## 目录里有什么

| 文件 | 作用 |
| --- | --- |
| `config.py` | 能否编译（目前恒 True） |
| `SCsub` | 把本目录的 `*.cpp` 编进引擎 |
| `register_types.h/.cpp` | 在 `MODULE_INITIALIZATION_LEVEL_SCENE` 注册类 |
| `clv_probe.h/.cpp` | `CLVProbe`：证明脚本层能调到 C++ |

## 为什么先只有探针

`ENGINE.md` 原则 1 要求新增逻辑一律进模块。但"模块能被引擎编进去、脚本能调到"这件事必须先独立验证一次——
否则后面任何一个错误都分不清是引擎构建的问题还是自己代码的问题。

## 验证方式

CI 出包后，脚本里：

```gdscript
var p := CLVProbe.new()
print(p.ping())          # clv module alive
print(p.add(2, 3))       # 5
print(p.info())          # {module: clv, stage: probe, engine: 4.8.beta...}
```

三条都成立，洞才算打通。之后真实实现从这里长，探针可以删。

## 纪律

- 本模块不得依赖 `servers/rendering/` 的私有类型（那会把可合并性换掉）。需要引擎内部能力时，走 `compute_list_*` 或补丁。
- 不在这里改上游文件。必须改的，落 `patches/` 并登记 `patches/LEDGER.md`。
