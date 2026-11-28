# BUILD

本文件的命令都在 Windows PowerShell 7 里执行。凡是编译命令，必须在 **Developer PowerShell for VS** 里跑，普通终端找不到 `cl.exe`。

## 1. 装 MSVC

需要 Visual Studio 2022 的 C++ 桌面工作负载（MSVC v143 + Windows 11 SDK）。

图形界面：打开 Visual Studio Installer，装 Build Tools 2022 或 Community 2022，勾选「使用 C++ 的桌面开发」。

命令行：

```powershell
winget install Microsoft.VisualStudio.2022.BuildTools --override "--quiet --wait --installPath D:\Microsoft\VSBuildTools --cache D:\Microsoft\VSBuildToolsCache --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
```

`--installPath` 和 `--cache` 必须给：不给的话 7–8 GB 全落到 C 盘，本机 C 盘只剩 9 GB。

装完确认：

```powershell
& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
```

有路径输出即成功。

## 2. 装 SCons

装在 D 盘的独立 venv 里，不污染用户级 site-packages（那在 C 盘）：

```powershell
python -m venv D:\GodotHub\scons-venv
D:\GodotHub\scons-venv\Scripts\python.exe -m pip install scons
D:\GodotHub\scons-venv\Scripts\scons.exe --version
```

之后每条构建命令前，把 `D:\GodotHub\scons-venv\Scripts` 放在 PATH 最前，或直接用全路径调 `scons.exe`。

## 3. 拉源码

```powershell
git clone --depth 1 --branch 4.7-stable https://github.com/godotengine/godot.git D:\GodotHub\godot-src
git -C D:\GodotHub\godot-src describe --tags
```

`describe --tags` 输出 `4.7-stable` 才算到位。浅克隆够用，升级上游时重新克隆一份比翻历史快。

源码路径保持纯 ASCII。`D:\GodotHub` 满足条件，不要挪进带中文的用户目录。

## 4. 第一次构建：纯上游

先编一遍没改过的上游。这一步是校准基线：后面任何编译错误，都是自己的东西带进来的。

```powershell
cd D:\GodotHub\godot-src
scons platform=windows target=editor dev_build=yes scu_build=yes -j$env:NUMBER_OF_PROCESSORS
```

笔记本上按 20 分钟量级估。构建产物在 `bin\`，文件名 `godot.windows.editor.dev.x86_64.exe`。

验证：

```powershell
.\bin\godot.windows.editor.dev.x86_64.exe --version
.\bin\godot.windows.editor.dev.x86_64.exe --editor --path D:\GodotHub\godot-src\bin
```

第二条能开出编辑器窗口、能新建一个空场景并播放，基线就算确立。

## 5. 后续构建：带自写模块

```powershell
cd D:\GodotHub\godot-src
scons platform=windows target=editor dev_build=yes scu_build=yes custom_modules=D:\GodotHub\Godot-Radiance\modules -j$env:NUMBER_OF_PROCESSORS
```

`custom_modules` 指向的目录下，每一个子目录就是一个模块。模块目录里放 `SCsub`、`config.py`、`register_types.h`、`register_types.cpp`，规则见 `ENGINE.md`。

SCons 缓存目录固定在源码根：

```powershell
scons platform=windows target=editor dev_build=yes custom_modules=... scons_cache_path=D:\GodotHub\godot-src\.scons-cache
```

`.scons-cache` 上限留在 7 GB 以内（`ENGINE.md` 的 CI 一节说明了原因）。

## 6. artifact

`bin\` 里的 exe 单独拷走会缺依赖。分发时必须一起带上：

- 引擎自带的 `.dll`（`godot_vulkan`、`godot_d3d12` 等驱动库）
- 一旦接入 Streamline：`nvngx_dlssd.dll`、`sl.interposer.dll`、`sl.reflex.dll` 及其同目录资源

少一个 DLL 的表现是"CI 成功但本地光追不出现"，属于最难查的一类假阳性。

## 坑

**`cl` 找不到。** 用的是普通 PowerShell。改用 Developer PowerShell for VS，或先执行 `Launch-VsDevShell.ps1`。

**路径超过 260 字符。** Godot 源码层级深。以管理员身份开一次长路径支持：

```powershell
reg add HKLM\SYSTEM\CurrentControlSet\Control\FileSystem /v LongPathsEnabled /t REG_DWORD /d 1 /f
```

**编出来的引擎跑在核显上。** 本机是 RTX 4060 + Intel UHD 双显卡。Windows 设置 → 显示 → 图形 → 添加 `godot.windows.editor.dev.x86_64.exe` → 设为「高性能」。否则 Vulkan 可能选到没有光追扩展的核显。

**编译中过热降频。** 笔记本插电，电源计划切到高性能。长时间编译掉到 15 W 会让构建时间翻倍。

**`scu_build=yes` 报出奇怪的符号错误。** 先去掉 `scu_build` 重编一次。SCU 把多个编译单元合并，模块代码里若有跨文件的静态符号冲突会在这里暴露。

**SCons 找不到 Python。** 本项目不给全局 `python` 装包，SCons 只在 `D:\GodotHub\scons-venv` 里。报 `scons: command not found` 时先 `$env:PATH = "D:\GodotHub\scons-venv\Scripts;" + $env:PATH`。venv 基于本机 Python 3.13.14，不要用 `py -3.11` 另装一份。

**磁盘。** 源码约 870 MB，`dev_build=yes` 的构建产物在 15 GB 量级。D 盘 130 GB 可用，够做一到两个完整构建。
