# BUILD

**本项目只在云上构建。** 本地不装 MSVC、不跑 `scons`、不产生 `bin\`。理由见 `docs/adr/0001-cloud-only-build.md`。

本地只做三件事：读源码、改源码（写补丁或模块）、跑 CI 产出的二进制做冒烟。

## 1. 本地：拉源码（只为读和改）

```powershell
git clone --depth 1 --branch dynamic_gi_2 https://github.com/maidopi-usagi/godot.git D:\GodotHub\godot-src
git -C D:\GodotHub\godot-src rev-parse --short HEAD
```

分支头在 2026-11-28 是 `4a8f64a6`（4.8.0-beta 基线 + HDDAGI）。分支会移动，**对不上不等于出错**，先确认上游有没有往前推。原先的 `4.7-stable` 已经不是我们的基线了，见 ADR-0004。

浅克隆够用，升级上游时重新克隆一份比翻历史快。这棵树**不编译**，只用来写补丁、读 `servers/rendering/`。源码路径保持纯 ASCII；`D:\GodotHub` 满足条件，不要挪进带中文的用户目录。

## 2. 云上：构建流水线

**这是唯一构建路径。** 工作流文件 `.github/workflows/build.yml` 由步骤 1 产出，必须做对五件事：

1. **拿上游**：直接 checkout `godotengine/godot` 的 `4.7-stable` tag。不要把整棵上游拷进本仓库。
2. **打补丁**：按 `patches/LEDGER.md` 的行序逐个 `git apply`。失败就停，报告是第几个补丁的第几个 hunk——不要改上游文件绕过。
3. **挂模块**：`custom_modules=<本仓库>/modules`。每个子目录是一个模块，规则见 `ENGINE.md`。
4. **编译**：

```powershell
pip install scons
scons platform=windows target=editor dev_build=yes scu_build=yes accesskit=no d3d12=no custom_modules=<repo>\modules -j$env:NUMBER_OF_PROCESSORS
```

`accesskit=no` 和 `d3d12=no` 是**必须给的**：这两个驱动要额外 SDK（`misc\scripts` 里现装），runner 上没有，不给就报 `requires dependencies to be installed` 并退出 255。本项目只走 Vulkan 光追，这两个驱动与主线无关。将来若真要用 D3D12 后端，先跑 `python misc\scripts\install_d3d12_sdk_windows.py` 再打开。

5. **缓存与产物**：`cache_path` 走 `actions/cache@v4`，上限 **7 GB**（runner 磁盘约 14 GB，见 `ENGINE.md`）；`bin\` 里的 exe 连同全部 DLL 一起打包上传。

   **参数名是 `cache_path`，不是 `scons_cache_path`。** 写错了 SCons 不会报错，只在构建日志里少一行 `SCons cache enabled`，然后静默不缓存——查的时候看这一行，别信参数看着对。

**第一次跑必须不带任何补丁和模块**，纯上游编一遍。这是基线：之后任何编译错误，才都是自己的东西带进来的。

**实测（2026-11-28，4.8-beta + HDDAGI 基线）**：全程 **17 分 11 秒**；打包后 artifact **73 MB**（只含 exe 与 BUILD-INFO，不含 `bin/obj` 与 pdb）；SCons 缓存 **244 MB**，`cache_path` 已生效。二进制自报版本 `4.8.beta.custom_build.4a8f64a6d`。

（更早的 4.7-stable 基线首次构建是 18 分 08 秒、artifact 612 MB —— 那时还没排除 `obj/` 与 pdb。）

## 3. 本地：跑 artifact 做冒烟

从 Actions run 页下载 artifact，解压到 D 盘，直接运行：

```powershell
.\godot.windows.editor.dev.x86_64.exe --version
.\godot.windows.editor.dev.x86_64.exe --editor --path D:\GodotHub\smoke-test
```

`--version` 有输出、能开出编辑器并播放一个空场景，冒烟就算过。

**双显卡注意**：本机是 RTX 4060 + Intel UHD。Windows 设置 → 显示 → 图形 → 添加这个 exe → 设为「高性能」。否则 Vulkan 可能落到没有光追扩展的核显上，光追相关的验证会得到假阴性。

## 4. artifact 里必须有的东西

`bin\` 里的 exe 单独拷走会缺依赖。分发时必须一起带上：

- 引擎自带的 `.dll`（`godot_vulkan`、`godot_d3d12` 等驱动库）
- 一旦接入 Streamline：`nvngx_dlssd.dll`、`sl.interposer.dll`、`sl.reflex.dll` 及其同目录资源

少一个 DLL 的表现是"CI 成功但本地光追不出现"，属于最难查的一类假阳性。

## 坑

**路径超过 260 字符。** Godot 源码层级深。CI 上不用担心，本地若临时编译需以管理员身份开一次长路径支持：

```powershell
reg add HKLM\SYSTEM\CurrentControlSet\Control\FileSystem /v LongPathsEnabled /t REG_DWORD /d 1 /f
```

**`ERROR: ... requires dependencies to be installed`（accesskit / d3d12）。** 少了 `accesskit=no d3d12=no`。这两个驱动要额外 SDK，SCons 在 SConscript 阶段就直接 255 退出，一个文件都还没编。

**`ERROR: The Python zstandard module is needed.`** 4.8 起生成 `core/extension/gdextension_interface_dump.gen.h` 需要它，4.7 不需要。CI 里和 scons 一起装：`pip install scons zstandard`。

**`scu_build=yes` 报出奇怪的符号错误。** 先去掉 `scu_build` 重编一次。SCU 把多个编译单元合并，模块代码里若有跨文件的静态符号冲突会在这里暴露。这一条在 CI 上一样适用。

**CI 缓存撑爆磁盘。** runner 磁盘约 14 GB，解压后的缓存超过 7 GB 就会把构建挤死。缓存大小要主动压。

**artifact 缺 DLL。** 见上一节。这是"成功了但跑不起来"的头号原因。

**云端没装 scons 就报错。** runner 不预装 scons，工作流里必须先 `pip install scons`；版本要钉住，否则某天上游发新版会让构建悄悄变样。

## 附：万一要本地编（非常规路径）

只有在 CI 完全不可用时才动这条路——离线、额度耗尽、或者需要现场调 PDB。动用前先算磁盘：工具链 8 GB + 源码 870 MB + 产物 15 GB。

```powershell
winget install Microsoft.VisualStudio.2022.BuildTools --override "--quiet --wait --installPath D:\Microsoft\VSBuildTools --cache D:\Microsoft\VSBuildToolsCache --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
python -m venv D:\GodotHub\scons-venv
D:\GodotHub\scons-venv\Scripts\python.exe -m pip install scons
```

编译必须在 **Developer PowerShell for VS** 里跑，普通终端找不到 `cl.exe`：

```powershell
cd D:\GodotHub\godot-src
D:\GodotHub\scons-venv\Scripts\scons.exe platform=windows target=editor dev_build=yes scu_build=yes custom_modules=D:\GodotHub\Godot-Radiance\modules -j$env:NUMBER_OF_PROCESSORS
```

`--installPath` 和 `--cache` 必须给：不给的话 7–8 GB 全落到 C 盘，本机 C 盘只剩 9 GB。
