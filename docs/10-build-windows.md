# 10 Windows 构建实录

> 目标：在**本机从零**构建 PvZ-Portable 的 Windows Release 可执行文件，并验证它能启动。
> 结论：**构建成功**，产物已冒烟测试（缺少版权素材时按预期弹 FATAL ERROR）。
> 记录时间：2026-11-19 00:06（本机）
> 结论标记：**[已验证]** = 实际执行过；**[未验证]** = 未实测。

---

## 0. 一句话结果

```
产物  : D:\PvZModified\build\windows\dist\pvz-portable.exe
大小  : 8,740,352 字节 (8.3 MB，静态链接)
SHA256: 1798C595738AC176C35A1DA98A592183A644664F6CF2AD026C3A090DC8DC2BCE
冒烟  : 启动后弹出 "FATAL ERROR" 对话框（缺 main.pak/properties，预期结果）→ PASS
```

**一条命令重建**（依赖已就绪时）：

```powershell
cd D:\PvZModified
powershell -ExecutionPolicy Bypass -File scripts\build-windows.ps1 -SkipDeps
```

---

## 1. 环境（实测）

| 项 | 实测值 | 来源 |
|---|---|---|
| 系统 | Windows（x64） | — |
| PowerShell | **5.1.26100.9818**（Windows 自带；没有 pwsh 7） | `$PSVersionTable` |
| MSVC | 19.51.36257 / VCToolsVersion **14.51.36231** | `cl` / `vcvars64.bat` |
| VS 安装 | `D:\vs`（**非**默认 Program Files 路径） | 脚本探测 |
| CMake | **4.2.1**（`D:\CMacke\bin\cmake.exe`） | `cmake --version` |
| Ninja | **1.13.2**（`tools\ninja\ninja.exe`，脚本首次运行时下载） | `ninja --version` |
| vcpkg | **2026-10-29**（bootstrap 到 `tools\vcpkg`） | `vcpkg version` |
| 依赖 triplet | **x64-windows-static**（静态链接，MSVC 运行库 /MT） | 与上游 README 推荐一致 |
| 源码 | `third_party/PvZ-Portable`，commit `730dbce`（深度 1 clone） | — |
| CPU | Ryzen 9 7945HX，16C/32T | 编译 `-j32` |

依赖版本（vcpkg 实装）：sdl3 **3.4.20**、sdl3-mixer **3.2.4**、libopenmpt **0.8.7**、libpng **1.6.59**、libjpeg-turbo **3.2.1**、zlib、libspng、mpg123、libvorbis、libogg（后四者为 libopenmpt 的传递依赖）。

---

## 2. 脚本做了什么（`scripts/build-windows.ps1`）

6 步，幂等，可重复执行：

| 步骤 | 内容 |
|---|---|
| 1/6 | 探测工具链：cmake / vcvars64 / ninja / vcpkg（支持非默认 VS 路径，含 vswhere 兜底） |
| 2/6 | `vcvars64.bat` 环境注入当前进程（解析 `set` 输出，要求 ≥20 个变量） |
| 3/6 | vcpkg **classic 模式**安装 6 个依赖到 `tools\vcpkg\installed\x64-windows-static`（用本地二进制缓存，二次构建免重编） |
| 4/6 | CMake configure：`-G Ninja`、`-DCMAKE_TOOLCHAIN_FILE=<vcpkg>`、`-DVCPKG_TARGET_TRIPLET=x64-windows-static`、`-DVCPKG_MANIFEST_MODE=OFF`、`-DCONSOLE=OFF` |
| 5/6 | `cmake --build`（`-j32`） |
| 6/6 | 产物归集到 `build\windows\dist\`，写 `README-RUNTIME.txt`（含 commit/版本/SHA256） |

可选参数：

```powershell
-SkipDeps        # 跳过依赖安装（依赖已就绪）
-Clean           # 删除 build\windows\cmake 后重配（不删依赖）
-SmokeTest       # 构建完启动 exe，非阻塞观察 12s，记录窗口标题/退出码后结束进程
-Triplet <name>  # 换 triplet（默认 x64-windows-static）
-Jobs <n>        # 并行度（默认 CPU 核数）
```

---

## 3. 实测耗时

| 阶段 | 耗时 | 说明 |
|---|---|---|
| 工具链探测 + vcvars | ~2.0 s | 每次都要加载 MSVC 环境 |
| vcpkg 依赖安装 | **145 s（2.4 min）** | 本次复用了已下载的源码 tarball；**从零首次**还要加上下载时间（见 §4.6，曾卡在 python embed 下载） |
| CMake configure | **4.6 s** | CMake 4.2.1 + vcpkg toolchain 正常 |
| 编译（全量 115 个目标，`-j32`） | **20.9 s** | 7945HX 32 线程；换机器可能 2-5 分钟 |
| 归集 + 冒烟 | ~15 s | 冒烟等 12s 观察窗口 |

**注**：以上"全量"是工程首次成功编译（115 个 .obj），没有增量缓存；后续增量编译通常 < 10 s。

---

## 4. 踩过的坑（脚本已修复，记录备查）

### 4.1 PS 5.1 把无 BOM 的 UTF-8 当 ANSI 读 → 语法错误

现象：脚本一运行就报 `表达式或语句中包含意外的标记"cmake"`、`标记"&&"不是此版本中的有效语句分隔符`、`字符串缺少终止符` 等一串解析错误，指向的都是中文附近的字符串。
原因：脚本是 UTF-8 **无 BOM**，PowerShell 5.1 按本地代码页（GBK）解码，中文的 UTF-8 字节与后续 ASCII 引号被错配成 GBK 双字节字符，导致引号"消失"。
修复：文件头加 **UTF-8 BOM**（`EF BB BF`）。本项目所有 `.ps1` 都要求带 BOM。**[已验证]**

### 4.2 `$ErrorActionPreference='Stop'` + 原生程序 stderr → 直接终止

现象：vcpkg 往 stderr 打一条 warning，脚本立刻以 Parse/RemoteException 终止。
原因：PS 5.1 会把原生程序的 stderr 包装成 `ErrorRecord`，Stop 策略下变成终止错误；即使 `2>&1` 管道也不能避免。
修复：`Invoke-Native` 里临时 `$ErrorActionPreference='Continue'`，执行完恢复；成败交给退出码。**[已验证]**

### 4.3 全局 `VCPKG_ROOT` 指向 VS 自带 vcpkg

现象：`vcpkg.exe` 报 "using detected vcpkg root ... ignoring mismatched VCPKG_ROOT environment value D:\vs\VC\vcpkg"。
修复：脚本内 `$env:VCPKG_ROOT = <tools\vcpkg>` 显式覆盖。**[已验证]**

### 4.4 静态 triplet 的库名与预期不同

静态 triplet 下实际文件名是：

| 期望（错误） | 实际（正确） |
|---|---|
| `SDL3.lib` | **`SDL3-static.lib`** |
| `SDL3_mixer.lib` | **`SDL3_mixer-static.lib`** |
| `libopenmpt.lib` | **`openmpt.lib`** |
| `png16.lib` | **`libpng16.lib`** |

脚本的依赖完整性检查已按实际名字修正。**[已验证]**

### 4.5 PowerShell 数组字面量里 `'str' + $var` 被逗号优先级拆开

现象：`'-DCMAKE_MAKE_PROGRAM=' + $ninja` 在 `@( ... )` 里被解析成两个参数（`-DCMAKE_MAKE_PROGRAM=` 和路径），CMake 报 `Ignoring extra path from command line` + `unable to find a build program`。
原因：PS 里逗号运算符优先级高于 `+`。
修复：改用字符串插值 `"-DCMAKE_MAKE_PROGRAM=$ninja"`。**[已验证]**

### 4.6 vcpkg 首次下载 python embed 卡住

现象：yasm（mpg123 的构建工具依赖）需要 `python-3.15.2-embed-amd64.zip`，vcpkg 从 python.org 下载时长时间 0 字节。
处理：手动下载官方 zip，校验 vcpkg 脚本里声明的 SHA512（`d03cfd58…fcc02c`）一致后放入 `tools/vcpkg/downloads/`，vcpkg 直接复用。**[已验证]**
后续如再遇到下载卡住，用同样办法：先 `Invoke-WebRequest` 取到 `tools/vcpkg/downloads/<文件名>`，再重跑。

### 4.7 依赖装好了但 `-SkipDeps` 仍报"依赖不完整"

原因同 4.4（库名判断错误），不是依赖真缺失。已修。

---

## 5. 产物与运行

```
build\windows\
├─ cmake\                        # CMake/Ninja 构建树（可删，重配即可）
│  └─ pvz-portable.exe
├─ dist\
│  ├─ pvz-portable.exe           # 归集产物（8.3 MB，静态链接）
│  └─ README-RUNTIME.txt         # 运行时说明（素材放哪、存档位置、构建信息）
└─ logs\
   ├─ vcpkg-install-*.log
   ├─ cmake-configure-*.log
   ├─ cmake-build-*.log
   └─ smoke-*.txt                # 冒烟测试记录
```

**运行要求**：`main.pak` + `properties/`（来自玩家合法拥有的 GOTY 版）放在 exe 同目录，或用 `-resdir <路径>` 指定。存档写在 `%APPDATA%\io.github.wszqkzqk\PvZPortable\`。

**冒烟测试实测输出**（`build\windows\logs\smoke-20261119-000535.txt`）：

```
window title : FATAL ERROR
still running after ~12s : True        # 模态对话框阻塞中
verdict      : PASS(缺素材提示)
```

这与 README 描述一致：没有素材时程序弹 FATAL ERROR 提示，不会静默崩溃。**[已验证]**

---

## 6. 换一台机器怎么复现

1. 装好 **Visual Studio 2022/2026**（含"使用 C++ 的桌面开发"），记下安装路径（脚本会探测 `D:\vs`、默认 Program Files、vswhere）。
2. 装 **CMake ≥ 3.12**（本机 4.2.1 可用），放进 PATH 或 `tools\cmake\bin\`。
3. 准备 **git** 与 **网络**（首次要拉 vcpkg 仓库、下载依赖源码，约 1-2 GB）。
4. 源码放到 `third_party\PvZ-Portable`（`git clone --depth 1 https://github.com/wszqkzqk/PvZ-Portable.git`）。
5. 运行：
   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\build-windows.ps1 -SmokeTest
   ```
6. 首次约 10-30 分钟（看网络）；之后 `-SkipDeps` 约 30 秒。

> 脚本不需要管理员权限；所有下载都在 `tools\` 与 `build\` 下，不污染系统。

---

## 7. 已知限制

- 当前只能构建 **Windows x64**；32 位需要另建 triplet（未验证）。
- 依赖是 **classic 模式**安装（`tools/vcpkg/installed`），不是 manifest 模式；工程转正后建议切到 manifest + `CMakePresets.json`（见 `01-tech-plan.md` ADR-006）。
- CMake 4.2.1 实测可用；但上游 `cmake_minimum_required(VERSION 3.12...4.0)` 在更老的 CMake 3.x 上未验证。
- 冒烟测试在没有素材时**必然**是 FATAL ERROR；真正"进游戏"要等素材到位（见 `00-prep-report.md` §6 Q-A4）。
- vcpkg 下载源为 GitHub/python.org，弱网环境需自行准备镜像或手动放置文件（§4.6）。
