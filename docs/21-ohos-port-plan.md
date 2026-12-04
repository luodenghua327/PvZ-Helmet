# 21 鸿蒙（HarmonyOS / OpenHarmony）移植方案

> 状态：调研 + 方案稿（2026-11-18）
> 结论标记：**[已验证]** = 本机命令实测 / GitHub 原始文件或 commit 核实 / 官方文档 已确认；**[推测]** = 需真机或后续步骤验证
> 调研基线：PvZ-Portable `third_party/PvZ-Portable`（非 git 工作区，`git log` 不可用，见 §0 说明）、DevEco Studio 26.0.0 + HarmonyOS SDK API 26

---

## 0. 摘要（先看这里）

1. **本机鸿蒙原生工具链完整可用，且已实测编译出 aarch64 的 `.so`。** clang = `OHOS (dev) clang version 15.0.4`，`--target=aarch64-linux-ohos` 有效，`ohos.toolchain.cmake` + 自带 CMake 3.28.2 + Ninja 1.13.2 可正常 configure/build，sysroot 里 EGL / GLESv3 / libnative_window / libohaudio / libace_napi / librawfile / libhilog 全部齐备。**工具链不是风险。** **[已验证]**

2. **SDL3 对鸿蒙的支持已经存在，但地位很特殊：在 `main` 分支上有完整后端，却还没有进任何一个 release tag。**
   - `libsdl-org/SDL` `main` 有 `src/video/openharmony/`（16 个文件：video/window/opengl/events/keyboard/mouse/clipboard/vulkan）+ `src/audio/ohaudio/`（3 个文件）等一整套 OHOS 后端。**[已验证]**
   - 来自 commit `a24429c192cfee5ae92697f12f219cad27635fb4`「harmonyos: Port SDL3 to HarmonyOS/OpenHarmony.」，115 个文件，author 2026-06-09、committer 2026-09-15，Outfit7 赞助，PR #16281。**[已验证]**
   - **但 `release-3.2.12`…`release-3.4.20` 全部 tag、以及 `release-3.4.x` / `release-3.2.x` 分支上都没有这个目录（探测全部 404）。** 当前 `main` 版本号是 3.5.0（开发线）。**[已验证]**

3. **因此推荐路线 A：用 SDL3 `main`（或等 3.6.0 tag）构建 OHOS 后端，PvZ-Portable 的 `platform/default/` 层几乎不改。** 反过来「在 `platform/` 自写鸿蒙平台层绕过 SDL」（路线 B）在今天的性价比很差——SDL 官方已把最难的 EGL/XComponent/OHAudio/事件桥接做完了，重写是负收益。

4. **PvZ-Portable 的平台层极薄，这是最大的好消息。** 全部平台相关代码只有 **6 个函数**：`MakeWindow()` + `InitInput()` / `ProcessDeferredMessages()` / `StartTextInput()` / `StopTextInput()` / `SetTextInputRect()`。全仓 246 个源文件里 SDL 引用只有 **299 处、37 个不同符号**，且高度集中在 `platform/default/`（132 处）与 `sound/`；**游戏逻辑 `src/Lawn/` 基本不碰 SDL。** **[已验证]**

5. **`main.cpp` 不需要改。** SDL3 在 `SDL_main.h` 里为 OHOS 定义 `SDL_MAIN_NEEDED` + `SDL_MAIN_EXPORTED`，会把 `main()` 自动改名成 `SDL_main` 符号并导出，正好满足 OHOS 侧「加载 `libmain.so`、找 `SDL_main`、后台线程调用」的约定。**[已验证]**

6. **真正的风险不在 C/C++，而在四件事**：①SDL3 后端未进 release，必须 pin commit 自建；②`SDL_ShowSimpleMessageBox` 在 OHOS 上是 TODO，而 PvZ 缺素材时正是靠它弹 FATAL ERROR；③DevEco 模拟器在中国大陆以外无法下载，**必须准备真机**；④签名/HAP 打包需要华为开发者账号。**[已验证]（①②③）+ [推测]（④细节）**

7. **工作量估算：到「真机看到第一帧画面」约 13.5 人日；到「可交付测试包」约 26 人日；含风险缓冲建议排 33 人日（单人）/ 20 人日（双人并行）。** **[推测]**

---

## 1. 本机鸿蒙工具链实测（全部 [已验证]）

### 1.1 版本与路径

| 项 | 实测值 | 证据 |
|---|---|---|
| DevEco Studio | `DS-261.23567.138.36.2600821` | `Get-Content "D:\DevEco Studio\build.txt"` |
| Native SDK 版本 | `apiVersion 26` / `version 26.0.0.105` / `Release` | `native\oh-uni-package.json` |
| clang | `OHOS (dev) clang version 15.0.4 (llvm-project 329916b990b43824d4b7e67de911fee7a966b1c8)`，`Target: x86_64-w64-windows-gnu`（host） | `clang.exe --version` |
| ld.lld | `LLD 15.0.4 (compatible with GNU linkers)` | `ld.lld.exe --version` |
| CMake（必须用 NDK 自带的） | `cmake version 3.28.2` | `native\build-tools\cmake\bin\cmake.exe --version` |
| Ninja | `1.13.2` | `native\build-tools\cmake\bin\ninja.exe --version` |
| Node | `v24.14.1` | `D:\DevEco Studio\tools\node\node.exe --version` |
| hvigorw | `6.26.4` | `tools\hvigor\bin\hvigorw.bat --version` |
| ohpm | `26.0.0.630` | `tools\ohpm\bin\ohpm.bat --version` |
| 模拟器 | `tools\emulator\Emulator.exe` 存在（含 `sdk-pkg.json`、`vulkan-1.dll`） | 目录列举 |

### 1.2 目标三元组（`--target` 实测）

```
$ clang --target=aarch64-linux-ohos  -dumpmachine  →  aarch64-unknown-linux-ohos
$ clang --target=arm-linux-ohos      -dumpmachine  →  arm-unknown-linux-ohos
$ clang --target=x86_64-linux-ohos   -dumpmachine  →  x86_64-unknown-linux-ohos
$ clang --target=riscv64-linux-ohos  -dumpmachine  →  riscv64-unknown-linux-ohos
```

⚠️ clang 本身接受 riscv64，但 **`ohos.toolchain.cmake` 只认三种 `OHOS_ARCH`**：`arm64-v8a` / `armeabi-v7a` / `x86_64`，其他值直接 `FATAL_ERROR`。**[已验证]**

### 1.3 预定义宏（决定 `#ifdef` 分支走向，很关键）

```
$ clang --target=aarch64-linux-ohos --sysroot=<ndk>/sysroot -dM -E -x c NUL
#define __OHOS__ 1
#define __OHOS_FAMILY__ 1
#define __OHOS_Major__ 0
#define __linux__ 1        ← 注意：也定义了！
#define __unix__ 1
#define __aarch64__ 1
#define __ARM_ARCH 8
#define __ELF__ 1
```

- `__OHOS__` 会被定义 → SDL / PvZ 可用它做分支。**[已验证]**
- **`__MUSL__` 不会被编译器预定义**，是 `ohos.toolchain.cmake` 手工追加 `-D__MUSL__` 的。绕过 toolchain 文件直接调 clang 会丢掉它。**[已验证]**
- **`__linux__` 同时被定义**（SDL 文档说 `SDL_PLATFORM_LINUX` 不会定义，那是 SDL 自己显式排除的）。**移植时要警惕仓库里已有的 `#ifdef __linux__` 分支被误触发。** **[已验证]**

### 1.4 CMake 工具链文件

路径：`D:\DevEco Studio\sdk\default\openharmony\native\build\cmake\ohos.toolchain.cmake`（17,384 字节 / 430 行）。

关键行为（读文件核实）：

- `set(CMAKE_SYSTEM_NAME OHOS)`、`set(CMAKE_SYSTEM_VERSION 1)`、`set(OHOS OHOS)`
- `CMAKE_SYSROOT = <ndk>/sysroot`；`CMAKE_LIBRARY_ARCHITECTURE = aarch64-linux-ohos`
- 默认值：`OHOS_ARCH=arm64-v8a`、`OHOS_STL=c++_shared`、`OHOS_PIE=TRUE`、`OHOS_ARM_NEON=thumb`
- 公共 CFLAGS 含 `-fdata-sections -ffunction-sections -funwind-tables -fstack-protector-strong -fno-addrsig -Wa,--noexecstack`
- 公共链接参数：`--rtlib=compiler-rt -fuse-ld=lld -Wl,--build-id=sha1 -Wl,--fatal-warnings -lunwind`
- **默认加 `-Wl,--no-undefined`**（除非传 `-DOHOS_ALLOW_UNDEFINED_SYMBOLS=ON`）→ 有未定义符号就直接链接失败，移植期建议先放开
- 可选 `-DOHOS_COMPATIBLE_SDK_VERSION=16.0.0`，此时额外链接 `-ldeviceinfo_ndk.z`（该库在 sysroot 中存在：已 `Test-Path` 为 True）

### 1.5 sysroot 里的库（139 个 `.so`，三种 ABI 各 139 个）

`sysroot/usr/lib/aarch64-linux-ohos/` 共 **139 个 `.so`**（`arm-linux-ohos`、`x86_64-linux-ohos` 同为 139）。本方案关心的都在：

| 用途 | 库 | 状态 |
|---|---|---|
| 图形 | `libEGL.so`、`libGLESv2.so`、`libGLESv3.so`、`libGLv4.so`、`libvulkan.so` | ✅ |
| 窗口/缓冲 | `libnative_window.so`、`libnative_window_manager.so`、`libnative_buffer.so`、`libnative_image.so`、`libnative_vsync.so`、`libnative_display_soloist.so`、`libnative_fence.so` | ✅ |
| ArkUI/XComponent | `libace_ndk.z.so`、`libace_napi.z.so` | ✅ |
| 音频 | `libohaudio.so`、`libohaudiosuite.so`、`libOpenSLES.so` | ✅ |
| 资源/日志 | `librawfile.z.so`、`libhilog_ndk.z.so`、`libhitrace_ndk.z.so` | ✅ |
| 输入 | `libohinput.so`、`libohinputmethod.so`、`libohgame_controller.z.so` | ✅ |
| 运行时 | `libuv.so`、`libicu.so`、`libffrt.z.so`、`libz.so` | ✅ |

C++ 运行时**不在 sysroot 里**，而在 `native\llvm\lib\aarch64-linux-ohos\`：

- `libc++_shared.so` = 1,262,504 B ✅（`OHOS_STL=c++_shared` 时需要随 HAP 一起打包）
- `libc++_static.a` = 10,707,806 B ✅（`OHOS_STL=c++_static` 走 `-static-libstdc++`）

对应头文件（`sysroot/usr/include/`）实测存在：`EGL/egl.h`、`GLES3/gl3.h`、`GLES3/gl32.h`、`GLES2/gl2.h`、`native_window/external_window.h`、`ohaudio/native_audiostream_base.h` + `native_audiostreambuilder.h` + `native_audiorenderer.h`、`ace/xcomponent/native_interface_xcomponent.h`、`rawfile/raw_file.h`、`multimodalinput/oh_input_manager.h`、`arkui/native_key_event.h`、`hilog/log.h`、`napi/native_api.h`、`vulkan/vulkan.h`。**[已验证]**

### 1.6 端到端编译实测（最强证据）

**A. 裸 clang 直接编译链接** —— 用 `probe.cpp` 同时使用 EGL + GLESv3 + native_window + OHAudio + XComponent 头 + rawfile + hilog + C++20（`<optional> <thread> <memory>`）：

```
$ clang++ --target=aarch64-linux-ohos --sysroot=<ndk>\sysroot -std=c++20 -O2 -fPIC -shared \
    -o libprobe.so probe.cpp -lEGL -lGLESv3 -lnative_window -lohaudio -lace_ndk.z -lrawfile.z -lhilog_ndk.z -D__MUSL__
exit=0
$ llvm-readelf -h libprobe.so
  Class: ELF64   Type: DYN (Shared object file)   Machine: AArch64
$ llvm-readelf -d libprobe.so | grep NEEDED
  libEGL.so  libGLESv3.so  libnative_window.so  libohaudio.so
  libace_ndk.z.so  librawfile.z.so  libhilog_ndk.z.so  libc++_shared.so  libc.so
$ llvm-nm -D libprobe.so | grep probe_entry
  0000000000002334 T probe_entry
```

**B. CMake + `ohos.toolchain.cmake` 实测 configure + build 成功（两种 ABI）**：

```
$ cmake -S . -B build-arm64 -G Ninja -DCMAKE_MAKE_PROGRAM=<ndk>\build-tools\cmake\bin\ninja.exe \
    -DCMAKE_TOOLCHAIN_FILE=<ndk>\build\cmake\ohos.toolchain.cmake \
    -DOHOS_ARCH=arm64-v8a -DOHOS_STL=c++_shared -DCMAKE_BUILD_TYPE=Release
-- The CXX compiler identification is Clang 15.0.4
-- Configuring done (1.5s)   -- Generating done (0.0s)        → exit 0
$ cmake --build build-arm64
[2/2] Linking CXX shared library libprobe.so                   → exit 0

$ cmake ... -DOHOS_ARCH=x86_64 ...   （模拟器 ABI）            → configure+build exit 0
```

**B 的注意点**：configure 时出现 `clang++: warning: argument unused during compilation: '--gcc-toolchain=<ndk>/llvm'`——无害，可忽略。

> 结论：**工具链层面没有任何阻塞。** 剩下的全部是「SDL3 用哪个版本」和「应用工程 + 素材」问题。

---

## 2. SDL3 / SDL2 / SDL3_mixer 在鸿蒙的真实状态

### 2.1 SDL3 `main` 已有完整 OHOS 后端 **[已验证]**

`libsdl-org/SDL` `main` 分支：

**`src/video/openharmony/`（16 个文件）**

```
SDL_openharmonyvideo.c/.h        (11,620 B)   video device + 窗口管理
SDL_openharmonywindow.c/.h        (6,720 B)   窗口/表面/XComponent
SDL_openharmonyopengl.c/.h        (2,678 B)   EGL + GLES 上下文
SDL_openharmonyevents.c/.h       (21,304 B)   事件泵/输入事件桥接
SDL_openharmonykeyboard.c/.h      (3,468 B)   物理键盘
SDL_openharmonymouse.c/.h         (2,381 B)   鼠标（外接）
SDL_openharmonyclipboard.c/.h     (7,225 B)   剪贴板
SDL_openharmonyvulkan.c/.h        (6,476 B)   Vulkan 表面扩展
```

**`src/audio/ohaudio/`**

```
SDL_ohaudio.c        (28,352 B)   OHAudio 后端
SDL_ohaudio.h         (1,232 B)
SDL_ohaudiofuncs.h    (4,988 B)
```

另有多处（`SDL` CMakeLists 的 `elseif(OHOS)` 分支同时挂载）：`src/core/openharmony/`（`SDL_openharmony.c`，NAPI + XComponent 注册）、`src/main/openharmony/`、`src/misc/openharmony/`、`src/filesystem/openharmony/`、`src/haptic/openharmony/`、`src/joystick/openharmony/`、`src/power/openharmony/`、`src/locale/openharmony/`、`src/sensor/openharmony/`、`src/camera/openharmony/`。

**`SDL3/CMakeLists.txt` 关键行（原文节选）**：

```cmake
81:   include("${SDL3_SOURCE_DIR}/cmake/PreseedOpenHarmonyCache.cmake")
1728: elseif(OHOS)  # OpenHarmony/HarmonyOS
1734:   sdl_link_dependency(openharmonycore   LIBS libace_napi.z.so libace_ndk.z.so deviceinfo_ndk.z rawfile.z hilog_ndk.z ohcommonevent)
1763:   sdl_link_dependency(openharmonyfs     LIBS ability_runtime)
1806:   sdl_link_dependency(openharmonypower  LIBS ohbattery_info)
1848:   sdl_link_dependency(openharmonycamera LIBS ohcamera ohimage image_receiver native_image native_buffer)
1858:   sdl_link_dependency(openharmonyvideo  LIBS native_display_manager pasteboard udmf)
```

**commit 证据**

```
sha       = a24429c192cfee5ae92697f12f219cad27635fb4
author    = 2026-06-09T04:52:31Z
committer = 2026-09-15T16:33:00Z
files     = 115
message   = harmonyos: Port SDL3 to HarmonyOS/OpenHarmony.
            ... tested on real hardware from Huawei, and commercial games are
            being prepped to ship with it already. ...
            There is _heavy_ documentation in docs/README-harmonyos.md ...
            This work was sponsored by Outfit7: https://outfit7.com/
```

URL：<https://github.com/libsdl-org/SDL/commit/a24429c192cfee5ae92697f12f219cad27635fb4>（PR #16281）

**官方文档 `docs/README-harmonyos.md`（37,603 B / 872 行）实测存在** —— 这是整个移植最省时间的东西，包含环境搭建、工程模板、构建、调试、启动时序、各子系统支持矩阵：
<https://github.com/libsdl-org/SDL/blob/main/docs/README-harmonyos.md>

**应用工程模板 `openharmony-project/` 实测存在**（逐文件 200）：`AppScope/app.json5`、`build-profile.json5`、`entry/src/main/cpp/CMakeLists.txt`、`entry/src/main/ets/entryability/EntryAbility.ets`、`entry/src/main/ets/pages/Index.ets`、`entry/src/main/module.json5`。模板里的 native CMakeLists 是：

```cmake
add_subdirectory("SDL")
include_directories(${NATIVEAPP_ROOT_PATH} ${NATIVEAPP_ROOT_PATH}/include ${NATIVEAPP_ROOT_PATH}/SDL/include)
add_library(main SHARED myapp.c)
target_link_libraries(main PUBLIC SDL3::SDL3)
```

→ **不需要手写 ArkTS 胶水，直接把这个模板拷来改包名即可。** **[已验证]**

### 2.2 但没有任何 release tag 包含它**【核心风险】**

逐 tag 探测 `src/video/openharmony` 与 `src/audio/ohaudio` 目录（GitHub Contents API，404 = 不存在）：

| tag | `video/openharmony` | `audio/ohaudio` |
|---|---|---|
| release-3.2.12（PvZ 的 CMake 下限） | 404 | 404 |
| release-3.2.14 / 3.2.20 / 3.2.24 / 3.2.28 / 3.2.30 | 404 | 404 |
| release-3.4.0 / 3.4.4 / 3.4.10 / 3.4.20（当前最新发布） | 404 | 404 |
| `release-3.4.x` 分支 / `release-3.2.x` 分支 | 404 | 404 |
| `main` | **200** | **200** |

- tag 时间参照：`release-3.4.20` = 2026-11-03，`release-3.4.0` = 2026-01-01，`main` HEAD = 2026-11-18。OHOS 后端 committer date 2026-09-15 **早于 3.4.20**，但显然只进了 `main`，没有回移到 3.4 发布分支。**[已验证]**
- `main` 的版本号现在是 `SDL_MINOR_VERSION 5`（3.5.0 开发线）；`release-3.4.20` 是 3.4.20。**[已验证]**
- 二手报道（Tech AI Wire / Phoronix）称该后端「计划随 SDL 3.6.0 发布」，与 `main` 当前 3.5.0 的版本号不一致 → **以「tag 里有没有」为准，不要把 3.6.0 当硬承诺。** **[推测]**
- 引用：<https://techaiwire.com/articles/sdl3-harmonyos-openharmony-port-merged/>、<https://www.phoronix.com/news/SDL3-Ported--To-HarmonyOS>

### 2.3 各子系统支持矩阵（摘自 SDL 官方 `README-harmonyos.md`）**[已验证]**

支持版本：**HarmonyOS 5.0.4（API 16）及以上**，实测机型 Huawei Mate 80。

| 子系统 | 状态 | 对 PvZ 的影响 |
|---|---|---|
| Video / Window | ✅ 单窗口、全屏、触摸、鼠标、物理键盘、文本输入、剪贴板、系统主题 | 够用（PvZ 就是单窗口全屏） |
| Render/GL | ✅ GLES 2/3 + Vulkan，EGL 内部管理 | 够用（PvZ 用 GLES2 上下文） |
| Audio | ✅ OHAudio 后端（录音需麦克风权限） | 够用（PvZ 只播放） |
| Filesystem / IOStream | ✅ `assets://` → RawFile；绝对路径 → 普通文件；`SDL_GetPrefPath()` → `/data/storage/el2/base/files/<APP>` | **正好映射 PvZ 的「pak 内置 + 存档写沙箱」** |
| Time / Timer / Thread / LoadSO | ✅ | 够用 |
| Log | ✅ 走 hilog（`hdc hilog` 看） | 调试通道 |
| Clipboard | ✅ 写随意；读需 `ohos.permission.READ_PASTEBOARD`（受限权限，要向华为申请） | PvZ 用法是「复制/粘贴存档名」→ 需降级 |
| **Message boxes** | ❌ **TODO** | **PvZ 缺素材时 `SDL_ShowSimpleMessageBox` 弹 FATAL ERROR 会失效** |
| **Joystick** | ❌ TODO（API 在，实现空） | 无影响 |
| Haptic / HIDAPI / Process / Sensor(部分) / Storage | ❌/部分 TODO | 无影响 |
| Pen / 系统对话框 / SDL_EVENT_DISPLAY_ORIENTATION | ❌ TODO | 需自己处理旋转/尺寸变化 |
| `SDL_HINT_ORIENTATION` 运行时 | ❌ TODO（只能在 `module.json5` 里静态写死） | 横屏锁定靠 `module.json5` |

### 2.4 SDL3 的 OHOS 启动时序（决定工程结构）**[已验证]**

摘自官方文档，已在 header 侧交叉核实：

1. 入口是 ArkTS `entry/src/main/ets/entryability/EntryAbility.ets`（`UIAbility`），它 import 原生库 → `libSDL3.so` 被加载。
2. `libSDL3.so` 的 constructor `SDL_RegisterNativeInterfaces` 用 **NAPI** 注册原生模块；实现在 `src/core/openharmony/SDL_openharmony.c`。该模块顺带 hook XComponent 的回调。
3. `EntryAbility.onCreate` 把 ArkTS 对象交给 native；SDL 反过来「monkey-patch」`EntryAbility`，用 C 实现几个 ArkTS 方法（少写 ArkTS）。
4. `onWindowStageCreate`（C 里实现）调 `windowStage.loadContent('pages/Index')`。
5. `Index.ets` 只有一个 **XComponent**。它的 `OnSurfaceCreated` 落到 `SDL_XComponent_OnSurfaceCreatedCallback()` → `SDL_OpenHarmonyMainSurfaceCreated()` → `RunAppOpenHarmonyMain()`。
6. 这里 dlopen **`libmain.so`**（PvZ 的代码就在这里）：找 `SDL_main` 符号 → 起线程调用它（ANSI main 路径）；找不到就找 `SDL_AppInit` / `SDL_AppIterate` 等 Main Callbacks 符号。都没有 → 直接终止进程。
7. 之后 XComponent 每帧 `OnFrame` → `SDL_OpenHarmonyOnFrameCallback()` → 调 `libmain.so` 的 `SDL_AppIterate()`（仅 Main Callbacks 路径）。

文档明确警告：**ANSI `main` 路径「能跑」但是「at their own risk」，强烈建议迁到 Main Callbacks。**

**关键交叉核实（对 PvZ 极其有利）**：`include/SDL3/SDL_main.h` 中

```c
#elif defined(SDL_PLATFORM_OPENHARMONY)
    /* On HarmonyOS/OpenHarmony SDL does a lot of work to gain control of the app. */
    #define SDL_MAIN_NEEDED
    #define SDL_MAIN_EXPORTED
...
#if defined(SDL_MAIN_NEEDED) || defined(SDL_MAIN_AVAILABLE) || defined(SDL_MAIN_USE_CALLBACKS)
#define main SDL_main
```

→ **`src/main.cpp` 里的 `int main(int argc, char** argv)` 在 OHOS 上会被自动改名成 `SDL_main` 并导出，正好是 `RunAppOpenHarmonyMain()` 要找的符号。`main.cpp` 一行都不用改。** **[已验证]**

唯一的坑：`main()` 最后 `return 0` → SDL 会 `exit()` 进程 → 文档说这在鸿蒙上「looks like a crash」。缓解见 §8-R6。

### 2.5 SDL2 的鸿蒙移植现状 **[已验证]**

- GitHub 上 **`openharmony-sig/SDL` 不存在**（API 返回 404），**`openharmony-sig/SDL2` 也不存在**。
- 真实仓库在 Gitee：**`gitee.com/openharmony-sig/ohos_sdl2` → HTTP 200，存在。** 这是 OpenHarmony SIG 的 **SDL2** 移植仓；另有社区把 SDL2 2.30.0 适配 HarmonyOS PC 的合并记录（`OpenHarmonyPCDeveloper/build_in_harmonyos`）。
- **没有 `openharmony-sig/ohos_sdl3`（404）。** → SDL3 的官方路线只有上游 `main`。
- 结论：**SDL2 的社区移植对 PvZ 没用**（PvZ 是 SDL3 API：`MIX_Mixer` / `SDL_AudioStream` / `SDL_CreateSurfaceFrom` 都是 SDL3-only）。仅作为「鸿蒙上跑 SDL 系库」的先例参考。

### 2.6 SDL3_mixer 的鸿蒙构建先例 **[已验证]**

OpenHarmony 兼容性框架 `build_in_harmonyos`（AtomGit/GitCode 上的 OpenHarmony PC 生态项目）**已有 `archives/s/sdl3_mixer/3.2.4` 的适配成果，状态 `published`**，其 `notes.md` 原文要点（GBK 转码后）：

```
# sdl3_mixer 3.2.4 适配笔记
## 编译环境
- 构建系统: cmake
- 编译日期: 2026-06-17
- 编译器: clang/clang++
- 状态: published
## 编译步骤
### 配置
- 配置选项: -DCMAKE_BUILD_TYPE=Release -DSDLMIXER_VENDORED=OFF -DSDLMIXER_SAMPLES=OFF
- 依赖: SDL3 3.4.8
### 编译
- 编译器: clang 15.0.4
- 编译时间: ~2分钟
- 生成库文件: libSDL3_mixer.so (387KB)
### 测试
- 无标准测试套件（CTest: No tests were found）
```

URL：`https://raw.gitcode.com/.../build_in_harmonyos/raw/.../archives/s/sdl3_mixer/3.2.4/notes.md`

**解读**：
- SDL3_mixer 能在 clang 15.0.4 + OHOS 工具链下交叉编译通过，**只需要 CMake，不需要打补丁**。**[已验证]**
- 但注意它用的是 **`-DSDLMIXER_VENDORED=OFF`**（不用 vendored dr_mp3/dr_flac/stb_vorbis，走系统 codec 或干脆关掉）。
- 同一框架里 **`sdl3` 也有「built」记录（3.4.8）**，但那是他们自己的 `__OHOS__` 小补丁版（「添加平台检测 / 禁用 SDL_TRAY / 禁用 pthread 线程取消」），**不是**上游的 `src/video/openharmony` 后端 → **不能拿来当「SDL3 视频能用」的证据**，只能当「SDL3 能编过」的证据。**[已验证]**

### 2.7 相关依赖在鸿蒙的构建先例（同一框架 `build_in_harmonyos/archives/`，逐个 HTTP 200）**[已验证]**

| 依赖 | 先例 | 关键结论 |
|---|---|---|
| `zlib` | ✅ 有 | 「configure 脚本在 HarmonyOS 上原生支持，无需补丁」「编译简单，无兼容性问题」 |
| `libpng` | ✅ 有 | 可编（其 README 内容较空，见 notes.md） |
| `libjpeg-turbo` | ✅ 有 | **必须 `-DWITH_SIMD=0`**：「由于 HarmonyOS 平台识别问题，SIMD 模块编译会失败」；已知问题 E096 SIMD 链接失败 |
| `libopenmpt` | ✅ 有（0.7.13） | 构建时**显式禁用全部可选依赖**（mpg123 / ogg / vorbis / portaudio / sndfile / flac / pulse） |
| `sdl3` | ✅ 有（3.4.8，自打补丁版） | 见 §2.6 解读 |
| `sdl3_mixer` | ✅ 有（3.2.4，published） | 见 §2.6 |

---

## 3. 两条路线对比与推荐

### 3.1 路线 A：采用 SDL3 上游 OHOS 后端（**推荐**）

**含义**：把 SDL3 从「发布的 3.4.20」换成「`main` 的一个 pin 死 commit（或将来含 OHOS 后端的 tag）」，让 SDL 自己负责窗口/EGL/触摸/音频/文件系统；PvZ-Portable 的 `platform/default/Window.cpp`、`platform/default/Input.cpp` **保持原样**。

**要做的事**

1. vendor SDL3 到 `third_party/SDL`（pin `a24429c192` 或更新），用 NDK 交叉编译成 `libSDL3.so`。
2. `cmake --install` 到一个 prefix，让 PvZ 的 `find_package(SDL3 CONFIG)` 不改代码就能找到（**这条能省掉对 PvZ `CMakeLists.txt` 依赖部分的改动**）。
3. PvZ `CMakeLists.txt` 只加一个 `elseif(OHOS)` 分支：`add_library(pvz-portable SHARED ...)` + `set_target_properties(... OUTPUT_NAME main)`（产出 `libmain.so`），沿用 `platform/default/`。
4. 用 SDL 的 `openharmony-project/` 模板建 DevEco 工程，把 `add_library(main SHARED ...)` 指向 PvZ 的源码。
5. 处理少数 SDL3 在 OHOS 上未实现的 API（§4.4 清单）。

**代价**：0 行 SDL 内部代码；约 **6 处** PvZ 侧条件编译/兜底。
**风险**：pin 的是开发线（非 tag），未来升级要重测；SDL3 的 OHOS 后端本身有 FIXME（线程锁）。

### 3.2 路线 B：在 `SexyAppFramework/platform/` 自写 OMOH 平台层，绕过 SDL 的窗口/输入/音频

**含义**：新写 `src/SexyAppFramework/platform/ohos/Window.cpp` + `Input.cpp`（+ 音频实现），模仿 `platform/switch/` 的裸 EGL 写法（`eglGetDisplay` / `eglCreateWindowSurface(..., OHNativeWindow*, ...)`），彻底不用 SDL 的 video/audio 子系统。

**需要自己做的事（对照 `platform/switch/` 的实际代码量）**

| 能力 | 自写工作量 | 备注 |
|---|---|---|
| EGL 初始化 + GLES2 上下文 + surface 重建 | 小（switch 版 123 行可抄） | 唯一需要的是「把 `OHNativeWindow*` 拿到手」 |
| XComponent 回调注册（NAPI + `OH_NativeXComponent_RegisterCallback`） | 中 | 要写 NAPI 模块注册、`OH_NativeXComponent_GetTouchEvent` |
| 触摸/鼠标事件 → `mWidgetManager->MouseMove/MouseDown/MouseUp` | 小（switch 版有现成映射） | |
| 键盘 → `KeyDown/KeyUp` + 文本输入（IME） | **大** | switch 版用 `swkbd`，鸿蒙要 `OH_InputMethod` 或 ArkTS 侧拉起输入法 |
| 音频输出（OHAudio） | **大** | 要把 `SDLSoundManager` / `SDLMusicInterface` / `OpenMptMusic` 三处 `SDL_AudioStream` / `MIX_*` 全部替换成 OHAudio 混音实现 → **等于自己写一个 mixer** |
| 「主循环」节拍 | 小 | `ProcessDeferredMessages` 里 pump |

**关键判断**：`sound/` 目录是 **SDL3_mixer（`MIX_Mixer`/`MIX_Track`/`MIX_Audio`）+ `SDL_AudioStream`** 的深度用户（`SDLMusicInterface.cpp` 光 `MIX_*` 就有 30+ 处）。路线 B 如果不重写混合器，要么仍然要 SDL3 的 audio 子系统（那就没「绕过」），要么自己实现 mixer + 重采样 + 音量/loop/pitch（`MIX_SetTrackFrequencyRatio` 等）。**这一块单独就是 8~12 人日，且极易出音质/爆音问题。**

### 3.3 结论

| 维度 | 路线 A（用 SDL3 OHOS 后端） | 路线 B（自写 platform/ohos） |
|---|---|---|
| SDL 内部改动 | 0 | 不适用 |
| PvZ 侧改动 | ~6 处条件编译 | 新写 ~1200-2000 行 + 改 `sound/` 三个文件 |
| 音频 | 直接可用（OHAudio 后端已被上游测过） | 需自写 OHAudio mixer（8~12 人日） |
| 文件系统 / pak / 存档 | 直接可用（`assets://` + prefpath） | 需自写 rawfile + 沙箱路径 |
| 剪贴板 / 消息框 / 光标 | 剪贴板可用，其余需兜底 | 全部自写 |
| 上游维护性 | 跟 SDL 升级即可 | 永久自维护 |
| 额外人日（相对 A） | — | **+18 ~ +26 人日** |

**推荐路线 A。** 路线 B 只在「法务/合规不允许用未发布 SDL 开发线」或「SDL3 后端在目标机型上有硬伤」时才考虑；即使那样，也应先尝试把上游 `a24429c192` **回移到 3.4.20**（patch 级操作），而不是从零重写。

---

## 4. PvZ-Portable 平台层接口清单（代码核对）

### 4.1 `platform/` 目录结构 **[已验证]**

```
src/SexyAppFramework/platform/
├── default/      Window.cpp (4,096 B)  Input.cpp (23,131 B)   ← SDL3 实现（Windows/Linux/macOS/Android/iOS 用）
├── emscripten/   Window.cpp (3,041 B)                          ← 复用 default/Input.cpp
└── switch/       Window.cpp (3,012 B)  Input.cpp (3,362 B)     ← 裸 EGL + libnx，不走 SDL
```

`CMakeLists.txt` 的平台选择（第 86-110 行）：

```cmake
if(NINTENDO_SWITCH)
    SOURCES += platform/switch/Window.cpp platform/switch/Input.cpp
elseif(EMSCRIPTEN)
    SOURCES += platform/emscripten/Window.cpp platform/default/Input.cpp
else()
    SOURCES += platform/default/Window.cpp   platform/default/Input.cpp
endif()
```

→ **加 OHOS 只需在 `else()` 之前插一个 `elseif(OHOS)` 分支**，最省事的是让它落进 `else()`（即完全复用 `platform/default/`）。**[已验证]**

### 4.2 平台层抽象出的全部接口 = 6 个函数 **[已验证]**

对 `platform/**/*.cpp` 全量 grep `SexyAppBase::`，结果只有：

| 文件 | 定义的成员函数 |
|---|---|
| `platform/default/Window.cpp` | `MakeWindow()` |
| `platform/emscripten/Window.cpp` | `MakeWindow()` |
| `platform/switch/Window.cpp` | `MakeWindow()` |
| `platform/default/Input.cpp` | `InitInput()`、`ProcessDeferredMessages(bool)`、`StartTextInput(std::string&)`、`StopTextInput()`、`SetTextInputRect(const Rect&)` |
| `platform/switch/Input.cpp` | 同上 5 个 |

**这就是「移植到新平台必须实现的接口清单」——6 个函数。**

`platform/default/Window.cpp` 的 `MakeWindow()` 做的事（OHOS 上由 SDL 内部等价完成）：

1. `SDL_SetHint(SDL_HINT_APP_ID, ...)`（可选；`SDL_HINT_ORIENTATIONS` 仅 Android/iOS 分支）
2. `SDL_Init(SDL_INIT_VIDEO)`
3. `SDL_WindowFlags = SDL_WINDOW_OPENGL | RESIZABLE | HIGH_PIXEL_DENSITY | (fullscreen)`
4. `SDL_GL_SetAttribute(PROFILE_ES, 2, 0)` → `SDL_CreateWindow` → `SDL_GL_CreateContext`（移动端最多重试 20 次；桌面端回落 GL2.1）
5. `SDL_GL_SetSwapInterval(1)`
6. `mGLInterface = make_unique<GLInterface>(this)` + `InitGLInterface()`
7. `mActive`（焦点）、`mPhysMinimized=false`、`mMinimized` → `Mute/Unmute`、`RehupFocus()`
8. `ReInitImages()`；`mWidgetManager->mImage = mGLInterface->GetScreenImage()`；`MarkAllDirty()`
9. `mGLInterface->UpdateViewport()`；`mWidgetManager->Resize(mScreenBounds, mGLInterface->mPresentationRect)`

`platform/switch/Window.cpp` 是「无 SDL」的对照实作，EGL 部分可以直接映射到 OHOS：

```cpp
mWindow = eglGetDisplay(EGL_DEFAULT_DISPLAY);
eglInitialize(mWindow, nullptr, nullptr);
eglBindAPI(EGL_OPENGL_ES_API);
// RGBA8 + DEPTH24 + STENCIL8
eglChooseConfig(mWindow, framebufferAttributeList, &config, 1, &numConfigs);
mSurface = eglCreateWindowSurface(mWindow, config, nwindowGetDefault(), nullptr);   // ← OHOS 换成 OHNativeWindow*
mContext = eglCreateContext(mWindow, config, EGL_NO_CONTEXT, ctxAttr);              // EGL_CONTEXT_CLIENT_VERSION=2
eglMakeCurrent(mWindow, mSurface, mSurface, mContext);
eglSwapInterval(mWindow, 1);
...
mGLInterface = std::make_unique<GLInterface>(this); InitGLInterface();
mGLInterface->UpdateViewport();
mWidgetManager->Resize(mScreenBounds, mGLInterface->mPresentationRect);
```

**唯一需要替换的就是 `nwindowGetDefault()` → XComponent 的 `OHNativeWindow*`。** 这行在路线 A 里由 SDL 的 `SDL_openharmonywindow.c` 完成。**[已验证]**

### 4.3 OHOS 必须替换/验证的能力清单

| # | 能力 | 现状（default/SDL 实现） | OHOS 上 |
|---|---|---|---|
| 1 | 窗口创建 | `SDL_CreateWindow` | ✅ SDL3 OHOS 后端（单窗口全屏） |
| 2 | EGL/GLES 上下文 | `SDL_GL_CreateContext`，GLES2 profile | ✅ GLES2/GLES3 均支持 |
| 3 | 尺寸变化 / 旋转 | `SDL_WINDOW_RESIZABLE` + 事件 | ⚠️ `SDL_EVENT_DISPLAY_ORIENTATION` 未实现；靠 `module.json5` 锁横屏。**要自己处理 surface 重建** |
| 4 | 触摸 → 鼠标映射 | `default/Input.cpp` 里 `SDL_EVENT_FINGER_*` → `mWidgetManager->RemapMouse/MouseMove/MouseDown/MouseUp` | ✅ 触摸/多点触控可用 |
| 5 | 物理键盘 | `SDL_EVENT_KEY_DOWN/UP` → `KeyDown/KeyUp` | ✅ |
| 6 | 文本输入（IME） | `SDL_StartTextInput()` / `SDL_EVENT_TEXT_INPUT` | ✅（`StartTextInput` 会拉起软键盘） |
| 7 | 音频输出 | `SDLSoundManager` + `SDLMusicInterface`（`MIX_*`）+ `OpenMptMusic`（`SDL_AudioStream`） | ✅ OHAudio 后端 |
| 8 | 文件路径：内置素材 | `SDL_GetBasePath()` | ✅ 返回 `"assets://"` → 走 RawFile |
| 9 | 文件路径：可写存档 | `SDL_GetPrefPath()` | ✅ `/data/storage/el2/base/files/<APP>`（`fopen` 也可写） |
| 10 | 剪贴板 | `SDL_Set/GetClipboardText` | ⚠️ 写 OK；读需受限权限 |
| 11 | 系统光标 | `SDL_CreateSystemCursor` / `SDL_SetCursor` / `SDL_CreateColorCursor` | ❌ 无光标后端 → **必须条件编译兜底**（见 §4.4） |
| 12 | 消息框 | `SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, ...)` | ❌ TODO → **PvZ 缺素材时的 FATAL ERROR 弹不出来** |
| 13 | 时间 | `SDL_GetTicks` / `SDL_GetPerformanceCounter` | ✅ |
| 14 | 主循环节拍 | `ProcessDeferredMessages()` 里 `SDL_PumpEvents` + 事件分发 | ✅ |

### 4.4 需要在 PvZ 侧加 `#ifdef __OHOS__` 兜底的 6 处

从 `SexyAppBase.cpp`（66 处 SDL 引用）与 `sound/` 的实际符号清单里筛出：

| 处 | 用到的 SDL API | 鸿蒙状态 | 兜底方案 |
|---|---|---|---|
| ① | `SDL_CreateSystemCursor` / `SDL_CreateColorCursor` / `SDL_SetCursor` / `SDL_DestroyCursor` / `SDL_GetDefaultCursor` / `SDL_ShowCursor` / `SDL_HideCursor` / `SDL_SYSTEM_CURSOR_*` | 无光标后端（返回 NULL / no-op） | `#ifdef __OHOS__` 整体空实现；鼠标光标交给系统（触摸设备本来无光标） |
| ② | `SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, ...)` | TODO | 换 `OH_LOG_Print` + 全屏纯色「错误文案」回退，或 ArkTS 侧 `promptAction.showDialog` |
| ③ | `SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS)` | 文档未保证 | 换 OHOS 沙箱目录 / ArkTS 文件选择器（`@ohos.file.picker`） |
| ④ | `SDL_GetAndroidExternalStoragePath` | Android-only（应已被 `#ifdef __ANDROID__` 包住） | 核实宏保护 |
| ⑤ | `SDL_GetClipboardText` | 需受限权限 | 失败即返回空串，走「用户手输」路径 |
| ⑥ | `mActive` / 焦点 / 前后台 | OHOS 生命周期不同 | 用 SDL 的 `SDL_EVENT_WINDOW_FOCUS_*` / `SDL_EVENT_APP_*` 对齐 `RehupFocus()` + `MuteOnLostFocus` |

> 其余 30 个 SDL 符号（`SDL_GetTicks`、`SDL_GetPrefPath`、`SDL_GetBasePath`、`SDL_AudioStream*`、`MIX_*`、`SDL_CreateSurfaceFrom`、`SDL_iconv` 等）在 OHOS 后端上**都有实现**，不需要动。

---

## 5. HarmonyOS 应用侧集成方案

### 5.1 工程结构（基于 SDL 官方模板，最少改动）

```
mygame-openharmony/                       ← 从 SDL/openharmony-project/ 拷来
├── AppScope/
│   ├── app.json5                          ← 改 bundleName: com.<org>.pvzportable
│   └── resources/base/element/string.json ← 改 app_name
├── build-profile.json5                    ← 加 signingConfig；加 arm64-v8a 的 abiFilters
├── entry/
│   └── src/main/
│       ├── module.json5                   ← 权限 + 固定横屏 orientation
│       ├── cpp/
│       │   └── CMakeLists.txt             ← add_library(main SHARED <PvZ 源码>) + PvZ 的第三方依赖
│       ├── ets/
│       │   ├── entryability/EntryAbility.ets   ← 模板自带，SDL 会 monkey-patch
│       │   └── pages/Index.ets                 ← 单个 XComponent
│       └── resources/rawfile/              ← 静态数据（见 §5.4 决策）
└── hvigor/ ...
```

**不要用 DevEco「新建工程」向导**——官方文档明确这么写，因为 SDL 需要特定的 ArkTS 骨架（`EntryAbility.ets` 里 import 原生库、`Index.ets` 里的 XComponent 布局）。

### 5.2 Stage 模型 + XComponent + NAPI：数据流

```
ArkTS 侧                                       native 侧
───────────────────────────────────────────────────────────────────────
EntryAbility.onCreate
  └─ import { ... } from 'libSDL3.so'   ──►  dlopen libSDL3.so
                                            constructor: SDL_RegisterNativeInterfaces
                                            → napi_module_register（NAPI 模块）
                                            → OH_NativeXComponent_RegisterCallback
EntryAbility.onWindowStageCreate
  └─ (C 实现) windowStage.loadContent('pages/Index')
pages/Index.ets  <XComponent id="pvz" type="surface">
  └─ OnSurfaceCreated(void* window)     ──►  OHNativeWindow*   ◄── 关键交付物
                                            ↓
                                          eglCreateWindowSurface(display, cfg, nativeWindow, NULL)
                                          eglCreateContext / eglMakeCurrent
                                            ↓
                                          dlopen("libmain.so") → dlsym("SDL_main") → 起线程调用
                                          （PvZ 的 main() 因 SDL_MAIN_NEEDED 已自动改名为 SDL_main）

触摸：XComponent 的 DispatchTouchEvent 回调
  └─ OH_NativeXComponent_GetTouchEvent(component, window, &touchEvent)
       OH_NativeXComponent_TouchEvent {
         id, screenX, screenY, x, y, type(UP/DOWN/MOVE/CANCEL),
         size, force, deviceId, timeStamp, sourceTool
       }
     → OHOS_ConvertTouchEvent() → SDL_SendTouch(...) → SDL_EVENT_FINGER_DOWN/MOTION/UP
     → PvZ default/Input.cpp 已在监听 finger 事件 → mWidgetManager->MouseDown/Up/Move
```

**`OHNativeWindow*` → EGL 的确切做法（已核实上游实现）**：SDL3 的 `src/video/openharmony/SDL_openharmonyopengl.c` 复用的是通用 `SDL_EGL_*` 层，用的是 `window->internal->egl_surface`：

```c
bool OPENHARMONY_GLES_MakeCurrent(SDL_VideoDevice *_this, SDL_Window *window, SDL_GLContext context)
{   return SDL_EGL_MakeCurrent(_this, window->internal->egl_surface, context); }
SDL_GLContext OPENHARMONY_GLES_CreateContext(SDL_VideoDevice *_this, SDL_Window *window)
{   return SDL_EGL_CreateContext(_this, window->internal->egl_surface); }
bool OPENHARMONY_GLES_SwapWindow(SDL_VideoDevice *_this, SDL_Window *window)
{   return SDL_EGL_SwapBuffers(_this, window->internal->egl_surface); }
```

即：`Q: EGLNativeWindowType` 在 OHOS 上就是 `OHNativeWindow*`，直接传给 `eglCreateWindowSurface` 即可。**[已验证]**

### 5.3 音频

**路线 A（推荐）**：不写任何音频代码。SDL 用 `src/audio/ohaudio/SDL_ohaudio.c`，把 `SDL_AudioStream` / `SDL_OpenAudioDevice` 映射到 OHAudio（`OH_AudioStreamBuilder_Create` → `SetSampleRate` / `SetEncodingType` / `SetRendererCallback` → `OH_AudioStreamBuilder_GenerateRenderer`）。sysroot 里 `libohaudio.so` 与 `ohaudio/*.h` 齐备。**[已验证]**

**路线 B（仅当自写平台层）**：用 `OH_AudioStreamBuilder_Create(&b, AUDIOSTREAM_TYPE_RENDERER)` + `OH_AudioStreamBuilder_SetRendererCallback`（`OH_AudioRenderer_CallBack_OnWriteData`）做 48 kHz / 双声道 / F32 推流，然后把 `SDLSoundManager` / `SDLMusicInterface` / `OpenMptMusic` 的 `MIX_*` / `SDL_AudioStream` 换成自己实现的 track 混合。

### 5.4 资源（`main.pak` + `properties/`）放哪：建议「内置 + 首次运行解压」双轨

PvZ-Portable 的存档/素材路径设计（代码核对）：

- 只读素材走 `GetResourcePath(...)`（`ImageFont.cpp`、`ImageLib.cpp` 都在用）。
- 可写数据走 `GetAppDataPath(...)`：`userdata/users.dat`、`userdata/user<N>.dat`、`userdata/game<id>_<mode>.dat/.v4`。
- Android 侧用 `ResourceImportActivity.java`（SAF `ActivityResultContracts` + `ZipInputStream`）让用户选一个资源 zip → 解到 `gameDir`。**不申请存储权限。**

鸿蒙上两种落法：

| 方案 | 做法 | 优点 | 缺点 |
|---|---|---|---|
| **A. 内置 rawfile**（推荐给首发） | 把 `main.pak` + `properties/` 放到 `entry/src/main/resources/rawfile/`，用 `librawfile.z.so`（`OH_ResourceManager_*`）读；或直接让 SDL 的 `assets://` 路径吃掉 | 免下载、免权限、启动即玩 | HAP 体积变大（素材版权素材不能公开分发 → 见下） |
| **B. 运行时导入**（对应 Android SAF） | ArkTS 用 `@ohos.file.picker` 选 zip → 解压到 `context.filesDir`；native 侧用 `GetAppDataPath` 同目录 | 合规（不含版权素材） | 首次体验多一步；要找鸿蒙的 zip 解压方案（`@ohos.zlib`） |

**现实建议**：版权素材**不能**进公开仓库/HAP → 首发走 **B**，与 Android 的 `ResourceImportActivity` 对齐；把 PvZ 的 `userdata/` 统一映射到 `context.filesDir`（等价 `SDL_GetPrefPath()`）。

### 5.5 权限与配置

- `module.json5`：`requestPermissions` 目前基本不需要（只播放音频、不录麦克风、不读剪贴板）。
- 横屏：`module.json5` 里 `"orientation": "landscape"`（`SDL_HINT_ORIENTATION` 运行时不可用）。
- 签名：`build-profile.json5` 加 `signingConfig`，最省事是在 DevEco GUI 里「File → Project Structure → Signing Configs → Automatically generate signature」，登录华为开发者账号自动生成 `.p7b`/`.cer`/`.p12`。命令行 `hvigorw assembleHap` 产出 `.hap`。

### 5.6 官方文档入口（URL 均实测 HTTP 200）

| 主题 | URL |
|---|---|
| XComponent 开发指导 | <https://developer.huawei.com/consumer/cn/doc/harmonyos-guides/use-xcomponent> |
| XComponent guidelines（英文/新路径） | <https://developer.huawei.com/consumer/cn/doc/harmonyos-guides/xcomponent-guidelines> |
| OHAudio 播放 | <https://developer.huawei.com/consumer/cn/doc/harmonyos-guides/using-ohaudio-for-playback> |
| NAPI 简介 | <https://developer.huawei.com/consumer/cn/doc/harmonyos-guides/napi-introduction> |
| SDL 官方鸿蒙文档（最实用） | <https://github.com/libsdl-org/SDL/blob/main/docs/README-harmonyos.md> |
| SDL OHOS PR | <https://github.com/libsdl-org/SDL/pull/16281> |

本地头文件是最好的参考（比在线文档准，且版本匹配本机 SDK）：
`D:\DevEco Studio\sdk\default\openharmony\native\sysroot\usr\include\ace\xcomponent\native_interface_xcomponent.h`

---

## 6. 交叉编译方案

### 6.1 依赖链与版本

| 依赖 | 目标版本 | 构建系统 | OHOS 上的坑 | 难度 |
|---|---|---|---|---|
| zlib | 1.4 | configure / CMake | 无（有先例：原生支持无补丁） | ★☆☆☆☆ |
| libpng | 1.6.59 | CMake | 需 `ZLIB_ROOT`；有先例 | ★☆☆☆☆ |
| libjpeg-turbo | 3.2.1 | CMake | **必须 `-DWITH_SIMD=0`**（平台识别失败 → SIMD 链接失败 E096） | ★★☆☆☆ |
| SDL3 | `main` pin commit（含 OHOS 后端） | CMake | **必须用 NDK 自带 cmake**；`OHOS_STL` 选 static 可省一个 `.so` | ★★☆☆☆ |
| SDL3_mixer | 3.2.4 | CMake | 有 published 先例；`-DSDLMIXER_VENDORED=OFF` 时要注意 codec 来源；**PvZ 若要 `.ogg`/`.mp3` 音乐需补 vendored codec** | ★★★☆☆ |
| libopenmpt | 0.8.7 | CMake（+ autotools） | C++ 重依赖；**必须关掉 mpg123/ogg/vorbis/flac/portaudio/sndfile/pulse**；有 0.7.13 先例 | ★★★★☆ |

**libopenmpt 交叉编译难度评估** **[推测，基于先例 + 其构建特性]**：
- 它是纯 C++ + 内部大量模板/查表，**不依赖 autotools 之外的复杂工具**，CMake 路径可用。
- 真正的坑是 **可选依赖探测**：默认会去 `find_package` mpg123/ogg/vorbis/flac/portaudio/libsndfile/pulse，交叉编译环境下这些东西要么找不到（配置报错）、要么被误探测到宿主库 → **必须显式传一串 `-DNO_*` / `-DBUILD_SHARED_LIBS=OFF`**。先例（0.7.13）正是「全部可选依赖禁用」才编过的。
- **必须先确定 PvZ 到底需要 libopenmpt 解哪些格式**（PvZ 的 `.mo3`/`.mod` 走 libopenmpt，`.ogg` 走 SDL3_mixer）。若只需 module 格式，「禁用全部可选依赖」正好够用。
- 估时：**2~3 人日**（含反复排查可选依赖）。若坚持要 mpg123/vorbis，再加 1~2 人日。

### 6.2 目录结构

```
D:\PvZModified\
├── third_party\
│   ├── PvZ-Portable\                    （已有）
│   ├── SDL\                             ← 新增，pin a24429c192（或含 OHOS 后端的 tag）
│   ├── SDL_mixer\                       ← SDL3_mixer
│   ├── libopenmpt\
│   ├── libpng\
│   ├── libjpeg-turbo\
│   └── zlib\
├── build\
│   └── ohos\
│       ├── deps\arm64-v8a\              ← 交叉编译产物 install prefix
│       │   ├── include\
│       │   └── lib\  (libSDL3.a/.so, libSDL3_mixer.a, libopenmpt.a, libpng.a, libjpeg.a, libz.a)
│       ├── sdl\ sdl_mixer\ libopenmpt\ libpng\ libjpeg\ zlib\   ← 各自 build 目录
│       └── pvz\                         ← libmain.so
├── ohos\                                ← 新增 DevEco 工程（从 SDL/openharmony-project 拷）
│   └── entry\src\main\{cpp,ets,resources}
└── scripts\
    └── build-ohos.ps1                   ← 见 §6.3
```

### 6.3 `scripts/build-ohos.ps1` 骨架（**只做骨架，不保证跑通**）

```powershell
<#
.SYNOPSIS
    PvZ-Portable HarmonyOS (OHOS/OpenHarmony, arm64-v8a) 交叉编译脚本【骨架】。
.DESCRIPTION
    流程：工具链定位/自检 -> 依赖交叉编译(SDL3 -> SDL3_mixer / libopenmpt / libpng / libjpeg-turbo / zlib)
          -> PvZ-Portable 产出 libmain.so -> 拷进 ohos 工程 -> hvigorw assembleHap。
    【本脚本为方案骨架，未在真机/完整依赖链上跑通，勿直接当 CI 用。】
.PARAMETER Arch
    OHOS_ARCH：arm64-v8a（默认，真机）| x86_64（模拟器）| armeabi-v7a。
.PARAMETER SdkRoot
    DevEco SDK native 根目录，默认 D:\DevEco Studio\sdk\default\openharmony\native。
.PARAMETER Stl
    c++_shared（默认，需把 libc++_shared.so 打进 HAP）| c++_static（推荐，少一个 .so）。
.EXAMPLE
    pwsh -File scripts\build-ohos.ps1
.EXAMPLE
    pwsh -File scripts\build-ohos.ps1 -Arch x86_64 -Clean -SkipDeps
#> 
[CmdletBinding()]
param(
    [ValidateSet('arm64-v8a','x86_64','armeabi-v7a')] [string]$Arch = 'arm64-v8a',
    [string]$SdkRoot = 'D:\DevEco Studio\sdk\default\openharmony\native',
    [ValidateSet('c++_shared','c++_static')] [string]$Stl = 'c++_shared',
    [string]$RepoRoot,
    [string]$BuildRoot,
    [string]$Configuration = 'Release',
    [string]$SdkApi = '16.0.0',      # OHOS_COMPATIBLE_SDK_VERSION；空串表示不传
    [switch]$Clean,
    [switch]$SkipDeps,
    [switch]$SkipHap,
    [int]$Jobs = 0
)
$ErrorActionPreference = 'Stop'

# ---------------------------------------------------------------- 常量
# 本机已实测版本，仅用于日志/告警
$KnownGood = [ordered]@{
    clang      = '15.0.4 (OHOS dev)'
    cmake      = '3.28.2'          # 必须用 NDK 自带，宿主 cmake 不认 OHOS 平台
    ninja      = '1.13.2'
    sdk        = 'HarmonyOS 26.0.0 (API 26)'
    sdl3       = 'main@a24429c192 (含 src/video/openharmony + src/audio/ohaudio)'
    sdl3_mixer = '3.2.4'
    libopenmpt = '0.8.7'
    libpng     = '1.6.59'
    jpeg_turbo = '3.2.1'
    zlib       = '1.4'
}

# ---------------------------------------------------------------- 路径推导
if (-not $RepoRoot)  { $RepoRoot  = Split-Path -Parent $PSScriptRoot }
if (-not $BuildRoot) { $BuildRoot = Join-Path $RepoRoot "build\ohos" }
$Prefix   = Join-Path $BuildRoot "deps\$Arch"
$CMake    = Join-Path $SdkRoot 'build-tools\cmake\bin\cmake.exe'
$Ninja    = Join-Path $SdkRoot 'build-tools\cmake\bin\ninja.exe'
$Toolchain= Join-Path $SdkRoot 'build\cmake\ohos.toolchain.cmake'
$DevEco   = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $SdkRoot))
$Hvigor   = Join-Path $DevEco 'tools\hvigor\bin\hvigorw.bat'

# ---------------------------------------------------------------- 工具函数
function Write-Step([string]$m) { Write-Host "`n==> $m" -ForegroundColor Cyan }

function Invoke-Timed([string]$Name, [scriptblock]$Action) {
    $sw = [Diagnostics.Stopwatch]::StartNew(); & $Action
    Write-Host ("    [{0}] {1:N1}s" -f $Name, $sw.Elapsed.TotalSeconds) -ForegroundColor DarkGray
}

function Test-Toolchain {
    foreach ($p in @($CMake,$Ninja,$Toolchain)) {
        if (-not (Test-Path -LiteralPath $p)) { throw "缺少工具链文件: $p" }
    }
    $v = (& $CMake --version | Select-Object -First 1)
    Write-Host "  cmake  : $v"
    Write-Host "  ninja  : $(& $Ninja --version)"
    Write-Host "  target : $Arch -> $(if($Arch -eq 'arm64-v8a'){'aarch64-linux-ohos'}elseif($Arch -eq 'x86_64'){'x86_64-linux-ohos'}else{'arm-linux-ohos'})"
    if (-not (Test-Path (Join-Path $SdkRoot 'llvm\bin\clang++.exe'))) { throw 'NDK clang++ 缺失' }
}

# 统一的 CMake 配置参数
function Get-OhosCMakeArgs {
    $a = @(
        '-G','Ninja',
        "-DCMAKE_MAKE_PROGRAM=$Ninja",
        "-DCMAKE_TOOLCHAIN_FILE=$Toolchain",
        "-DOHOS_ARCH=$Arch",
        "-DOHOS_STL=$Stl",
        "-DCMAKE_BUILD_TYPE=$Configuration",
        "-DCMAKE_INSTALL_PREFIX=$Prefix",
        '-DBUILD_SHARED_LIBS=OFF',              # 依赖统一静态，最后只产 libmain.so(+可选 libSDL3.so)
        '-DOHOS_ALLOW_UNDEFINED_SYMBOLS=ON'     # 移植期先放宽 --no-undefined
    )
    if ($SdkApi) { $a += "-DOHOS_COMPATIBLE_SDK_VERSION=$SdkApi" }
    return $a
}

# 编译 + 安装单个依赖
function Build-Dep([string]$Name, [string]$Src, [string[]]$ExtraArgs = @()) {
    $bld = Join-Path $BuildRoot $Name
    if ($Clean -and (Test-Path $bld)) { Remove-Item $bld -Recurse -Force }
    Write-Step "构建依赖: $Name  ($Src)"
    & $CMake -S $Src -B $bld @(Get-OhosCMakeArgs) @ExtraArgs
    if ($LASTEXITCODE -ne 0) { throw "$Name configure 失败" }
    & $CMake --build $bld --target install --parallel $(if($Jobs -gt 0){$Jobs}else{8})
    if ($LASTEXITCODE -ne 0) { throw "$Name build 失败" }
}

# ---------------------------------------------------------------- 主流程
Write-Step '0/7 工具链自检'
Test-Toolchain

if (-not $SkipDeps) {
    # zlib 优先（libpng 依赖）
    Write-Step '1/7 zlib'
    # zlib 用 CMake 路径即可（configure 也可，但 CMake 与整体一致）
    Build-Dep 'zlib' (Join-Path $RepoRoot 'third_party\zlib') @('-DZLIB_BUILD_EXAMPLES=OFF')

    Write-Step '2/7 libjpeg-turbo'
    # 关键: WITH_SIMD=0 —— 鸿蒙上平台识别失败会导致 SIMD 汇编链接失败
    Build-Dep 'libjpeg-turbo' (Join-Path $RepoRoot 'third_party\libjpeg-turbo') @(
        '-DWITH_SIMD=0','-DWITH_TURBOJPEG=OFF','-DENABLE_SHARED=OFF','-DENABLE_STATIC=ON')

    Write-Step '3/7 libpng'
    Build-Dep 'libpng' (Join-Path $RepoRoot 'third_party\libpng') @(
        "-DZLIB_ROOT=$Prefix","-DPNG_SHARED=OFF","-DPNG_STATIC=ON","-DPNG_TESTS=OFF")

    Write-Step '4/7 libopenmpt'
    # 关键: 关掉全部可选依赖（先例 0.7.13 即如此）；若需要 ogg/mp3 再去掉对应 NO_*
    Build-Dep 'libopenmpt' (Join-Path $RepoRoot 'third_party\libopenmpt') @(
        '-DBUILD_SHARED_LIBS=OFF',
        '-DLIBOPENMPT_ENABLE_MPG123=OFF','-DLIBOPENMPT_ENABLE_OGG=OFF',
        '-DLIBOPENMPT_ENABLE_VORBIS=OFF','-DLIBOPENMPT_ENABLE_FLAC=OFF',
        '-DLIBOPENMPT_ENABLE_PORTAUDIO=OFF','-DLIBOPENMPT_ENABLE_SNDFILE=OFF',
        '-DLIBOPENMPT_ENABLE_PULSEAUDIO=OFF','-DLIBOPENMPT_BUILD_TESTS=OFF',
        '-DLIBOPENMPT_BUILD_EXAMPLES=OFF','-DLIBOPENMPT_BUILD_OPENMPT123=OFF')

    # SDL3 必须最后（SDL3_mixer 依赖它），或先编 SDL3 再编 mixer
    Write-Step '5/7 SDL3 (含 OHOS 后端)'
    Build-Dep 'sdl' (Join-Path $RepoRoot 'third_party\SDL') @(
        '-DSDL_SHARED=ON','-DSDL_STATIC=ON','-DSDL_TESTS=OFF','-DSDL_EXAMPLES=OFF',
        '-DSDL_INSTALL=ON')

    Write-Step '6/7 SDL3_mixer'
    Build-Dep 'sdl_mixer' (Join-Path $RepoRoot 'third_party\SDL_mixer') @(
        "-DSDL3_DIR=$Prefix\lib\cmake\SDL3",
        '-DSDLMIXER_SAMPLES=OFF','-DSDLMIXER_TESTS=OFF',
        # 若需要 mp3/ogg 且不想依赖系统 codec，改成 -DSDLMIXER_VENDORED=ON
        '-DSDLMIXER_VENDORED=OFF')
}

# ---------------------------------------------------------------- PvZ 主程序
Write-Step '7/7 PvZ-Portable -> libmain.so'
$PvzSrc = Join-Path $RepoRoot 'third_party\PvZ-Portable'
$PvzBld = Join-Path $BuildRoot 'pvz'
if ($Clean -and (Test-Path $PvzBld)) { Remove-Item $PvzBld -Recurse -Force }
# 说明: PvZ 的 CMakeLists 用 find_package(SDL3 3.2.12 CONFIG REQUIRED) / find_package(SDL3_mixer CONFIG REQUIRED)
#       所以只需把 $Prefix 塞进 CMAKE_PREFIX_PATH，无需改 PvZ 的依赖查找代码。
& $CMake -S $PvzSrc -B $PvzBld @(Get-OhosCMakeArgs) @(
    "-DCMAKE_PREFIX_PATH=$Prefix",
    '-DPVZP_OHOS=ON'                     # ← 需要在 PvZ CMakeLists 里新增的开关（见 §7.1）
)
if ($LASTEXITCODE -ne 0) { throw 'PvZ configure 失败' }
& $CMake --build $PvzBld --parallel $(if($Jobs -gt 0){$Jobs}else{8})
if ($LASTEXITCODE -ne 0) { throw 'PvZ build 失败' }

# ---------------------------------------------------------------- 组装 HAP
Write-Step '8/8 组装 DevEco 工程并打包 HAP'
$OhosProj = Join-Path $RepoRoot 'ohos'
$AbiDir   = Join-Path $OhosProj "entry\libs\$Arch"
New-Item -ItemType Directory -Force -Path $AbiDir | Out-Null
Copy-Item (Join-Path $PvzBld 'libmain.so') $AbiDir -Force
Copy-Item (Join-Path $Prefix 'lib\libSDL3.so') $AbiDir -Force -ErrorAction SilentlyContinue
if ($Stl -eq 'c++_shared') {
    Copy-Item (Join-Path $SdkRoot 'llvm\lib\aarch64-linux-ohos\libc++_shared.so') $AbiDir -Force
}
if (-not $SkipHap) {
    Push-Location $OhosProj
    try { & $Hvigor assembleHap; if ($LASTEXITCODE -ne 0) { throw 'hvigorw assembleHap 失败' } }
    finally { Pop-Location }
}

Write-Host "`n完成。产物: $OhosProj\entry\build\default\outputs\default\*.hap" -ForegroundColor Green
```

### 6.4 PvZ `CMakeLists.txt` 需要的改动（路线 A，共约 10 行）

```cmake
# (1) 平台分支：OHOS 复用 default/（SDL3 实现），但要产出 shared lib 供 ohos 加载
if(NINTENDO_SWITCH)
    ...
elseif(EMSCRIPTEN)
    ...
elseif(OHOS)                                    # ← 新增
    list(APPEND SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/SexyAppFramework/platform/default/Window.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/SexyAppFramework/platform/default/Input.cpp)
    list(APPEND PLAT_INCLUDES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/SexyAppFramework/platform/default)
else()
    ...
endif()

# (2) 目标类型：OHOS 必须是共享库，且名字必须是 main（→ libmain.so）
if(ANDROID)
    add_library(pvz-portable SHARED ${SOURCES})
elseif(OHOS)                                    # ← 新增
    add_library(pvz-portable SHARED ${SOURCES})
    set_target_properties(pvz-portable PROPERTIES OUTPUT_NAME main)
elseif(IOS)
    ...
```

> `main.cpp` 无需改动（`SDL_MAIN_NEEDED` 会自动把 `main` 改名 `SDL_main`），但 **`main()` 末尾不要 `return`**（见 R6）。

---

## 7. 最短可行验证路径（spike）

> 原则：**每一步都要有「可观测的验收物」**，任何一步失败就停下重新评估，不带病往下走。

| # | 步骤 | 验收标准 | 人日 |
|---|---|---|---|
| **S0** | 工具链自检（本方案已基本完成） | `cmake --version`=3.28.2；clang 15.0.4；`aarch64-linux-ohos` 能编出 ELF64 的 `.so`（§1.6 已达成） | **0.5**（已完成） |
| **S1** | 交叉编译 SDL3 `main` @ pin commit | `nm libSDL3.so \| grep -i OPENHARMONY` 有符号；`nm`/`readelf` 显示 `SDL_VIDEO_DRIVER_OPENHARMONY`、OHAudio 后端存在；`libSDL3.so` 无未定义符号 | **2** |
| **S2** | 用 SDL 模板工程跑通「XComponent + EGL 清屏」 | 真机上屏幕出现纯色（`glClearColor`）并保持 60fps；`hdc hilog` 能打到 `SDL_Log` | **2** |
| **S3** | 依赖链交叉编译（zlib/libpng/libjpeg-turbo/libopenmpt/SDL3_mixer） | 5 个 `.a` 全部产出，`libopenmpt.a` 能被 `nm` 找到 `openmpt_module_ext_create_from_memory` | **3** |
| **S4** | PvZ-Portable 交叉编译出 `libmain.so` | `readelf -d libmain.so \| grep NEEDED` 只剩系统库 + `libc++_shared`；`nm -D` 有 `SDL_main` | **3** |
| **S5** | 素材导入 + **第一帧游戏画面** | 真机看到 PvZ 主菜单（哪怕卡顿/无音）；资源导入流程走通一次 | **3** |
| **S6** | 音频 | 主菜单 BGM + 点击音效可听；切后台自动静音（`MuteOnLostFocus`） | **2** |
| **S7** | 输入/触摸 + 文本输入 | 点击/拖拽种植、选卡、暂停均正确；存档名输入能拉起软键盘并回填 | **2** |
| **S8** | 生命周期 + 存档 | 切后台→回前台不黑屏/不崩；`userdata/*.dat` 在重启后保留 | **2** |
| **S9** | 性能与 GPU 兼容 | 中端机稳定 55-60fps；`glGetString(GL_RENDERER)` 不同机型无异常；无每帧 `glFinish` | **3** |
| **S10** | 打包/签名/提测 | 签名 HAP 可装到「非开发者模式」设备；`ohpm` 依赖已 vendored（离线可构建） | **3** |

**汇总**
- **到「真机第一帧」= S0~S5 = 13.5 人日**
- **到「可交付测试包」= S0~S10 = 25.5 人日**
- **含 30% 风险缓冲 → 33 人日**（单人串行）；若 S1/S2 与 S3 并行（两人），关键路径约 **20 人日** **[推测]**

---

## 8. 风险清单

| # | 风险 | 等级 | 证据/说明 | 缓解方案 |
|---|---|---|---|---|
| **R1** | **SDL3 OHOS 后端不在任何 release tag 里**，只能 pin `main` 开发线 | **高** | §2.2：3.2.12~3.4.20、3.4.x/3.2.x 分支全部 404，只有 `main` 有 **[已验证]** | ①pin 死 commit（`a24429c192`）并记录；②vendor 到 `third_party/SDL`，不跟 `main` 漂移；③每季度复查是否进 tag，进 tag 立即切 tag；④把「SDL3 版本」写进 `KnownGood` 表并让脚本告警 |
| **R2** | **`SDL_ShowSimpleMessageBox` 在 OHOS 上是 TODO** → PvZ 缺素材/致命错误时弹不出 FATAL ERROR 对话框 | **高** | §2.3 支持矩阵「Message boxes: TODO」；`SexyAppBase.cpp` 用了 `SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,...)` **[已验证]** | 加 `#ifdef __OHOS__` 兜底：写 `OH_LOG_Print(LOG_ERROR)` + 画一屏纯色错误文案（或通过 NAPI 回调 ArkTS `promptAction.showDialog`）；**把「错误可见」列为 S5 验收项** |
| **R3** | **DevEco 模拟器在中国大陆以外无法下载**，且真机（Huawei Mate 80 级）采购困难 | **高** | SDL 官方文档：「will not let you download them outside of mainland China（除手表模拟器）」 **[已验证-文档]** | ①提前落实真机（国内同事/代理采购）；②先用 `x86_64` 模拟器 ABI 做「能编过」验证（本机已实测 x86_64 configure+build 通过），但**画面只能真机验**；③考虑 Oniro/OpenHarmony 树莓派 4b 镜像做兜底验证 **[推测]** |
| **R4** | 签名/证书需要**华为开发者账号**，`.p7b/.cer/.p12` 生成在纯命令行下未完全解决 | 中高 | SDL 文档：「you need to sign apps to run them on a real device, even for local debugging」「this is probably doable without the GUI, but I have not entirely solved how」**[已验证-文档]** | 提前注册账号；首次用 DevEco GUI 自动签名生成证书，之后把 `build-profile.json5`/`.ohos` 拷走复用；把「签名」列为 S10 前必须打通的前置 |
| **R5** | **生命周期/EGL surface 重建**：切后台、熄屏、旋转都会销毁/重建 XComponent surface，而 PvZ 的 `MakeWindow()` 只在启动时跑一次 | 高 | `platform/default/Window.cpp` 只在 `mGLInterface == nullptr` 时初始化；OHOS 会 `OnSurfaceDestroyed`/`OnSurfaceCreated` **[推测，基于 XComponent 语义]** | 在 OHOS 分支里监听 surface 重建（SDL 会重发 `SDL_EVENT_WINDOW_*`），重做 `eglMakeCurrent` + `ReInitImages()`；验收放进 S8 |
| **R6** | **`main()` 返回会被 SDL `exit()`**，鸿蒙上表现为「看起来崩了」；且 ANSI main 走后台线程，SDL 自己标注 "at their own risk" | 中高 | §2.4：`SDL_MAIN_NEEDED`+`SDL_MAIN_EXPORTED`；文档原文「please don't return」**[已验证]** | ①`main()` 末尾改成不返回（挂起或被 SDL 回收）；②中期迁移到 `SDL_MAIN_USE_CALLBACKS`（`SDL_AppInit`/`SDL_AppIterate`），把 `LawnApp::Start()` 的主循环拆进 `AppIterate`；③S4 就把这条列成验收 |
| **R7** | **光标 API 无 OHOS 后端** | 中 | `SDL_CreateSystemCursor` 等 8 个符号在 `SexyAppBase.cpp` 出现 **[已验证]** | `#ifdef __OHOS__` 空实现（触摸设备无光标）；若接鼠标/平板笔再考虑自绘 |
| **R8** | **`SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS)` 行为未在 OHOS 文档中保证** → 资源导入/存档目录选择可能失效 | 中 | 文档只保证 `SDL_GetPrefPath()`/`SDL_GetBasePath()` **[已验证]** | 一律走 `SDL_GetPrefPath()`；目录选择改用 ArkTS `@ohos.file.picker` |
| **R9** | **`__linux__` 与 `__OHOS__` 同时被定义**，仓库里既有的 `#ifdef __linux__` 分支（含 `SDL_PLATFORM_LINUX` 类判断）可能误触发 | 中 | §1.3 实测 `-dM` **[已验证]** | 全仓 grep `__linux__` / `__unix__` / `__ANDROID__`，OHOS 分支一律显式优先判断 `__OHOS__` |
| **R10** | 音频卡顿/爆音：OHAudio 回调线程模型与 `MIX_*` 混音线程不同；`OpenMptMusic` 的 `SDL_SetAudioStreamGetCallback` 是拉模式 | 中 | 上游 `SDL_openharmonyopengl.c` 里带 FIXME「Android has locking here; maybe it isn't necessary for OpenHarmony? What happens if we're in a background thread?」**[已验证]** | S6 专门测：后台播放、暂停恢复、长时间运行无漂移；必要时提高 OHAudio buffer 或换 `AUDIOSTREAM_LATENCY_MODE_NORMAL` |
| **R11** | **libopenmpt 交叉编译可选依赖探测失败** | 中 | 先例 0.7.13 是「可选依赖全禁用」才过 **[已验证-先例]** | §6.3 脚本已预置全 `OFF`；先跑通「只解 module」版本，再按需加回 |
| **R12** | **libjpeg-turbo SIMD 编译/链接失败** | 低 | 先例明确：「SIMD 模块编译会失败，需 `-DWITH_SIMD=0`」「E096: SIMD 链接失败」**[已验证-先例]** | 脚本固定 `-DWITH_SIMD=0`；后续想开 NEON 加速再单独调 |
| **R13** | **API 26 SDK vs 目标设备 API 不匹配**（SDK 是 API 26，最低支持 API 16+） | 中 | 本机 SDK `apiVersion 26`；SDL 文档「支持 HarmonyOS 5.0.4（API 16）及以上」**[已验证]** | 构建传 `-DOHOS_COMPATIBLE_SDK_VERSION=16.0.0`（已实测该路径需要 `libdeviceinfo_ndk.z.so`，该库存在）；确定目标机型后按其 API 收敛 |
| **R14** | **ohpm 网络依赖**（构建期拉包失败） | 中 | 本机 `ohpm 26.0.0.630`；国内源可达性未测 **[推测]** | 首次 `ohpm install` 后提交 `ohpm.lock` + `oh_modules`；配 `~/.ohpm/.ohpmrc` 指向国内镜像；CI 用离线 cache |
| **R15** | SDL3_mixer 若用 `-DSDLMIXER_VENDORED=OFF`，则 `.ogg`/`.mp3` 解码依赖系统或外部 codec；PvZ 的音乐格式若不在其中会静音 | 中 | 先例用 `VENDORED=OFF` **[已验证]**；PvZ 用 libopenmpt 解 MOD，其余格式待确认 **[推测]** | **S3 前先清点 PvZ 素材的音频格式**；需要则改 `-DSDLMIXER_VENDORED=ON`（自带 dr_mp3/dr_flac/stb_vorbis，无需额外交叉编译） |
| **R16** | 包体与 C++ 运行时：`c++_shared` 要手动打进 HAP，`c++_static` 体积变大 | 低 | §1.5 `libc++_shared.so` 1.2 MB / `libc++_static.a` 10.7 MB **[已验证]** | 默认 `c++_static`（少一个 `.so`，避免忘记打包）；用 `strip` + `-Oz` 压体积 |
| **R17** | 旋转/分辨率：`SDL_EVENT_DISPLAY_ORIENTATION` 未实现；`SDL_HINT_ORIENTATION` 运行时不可用 | 低 | §2.3 **[已验证]** | `module.json5` 固定 `landscape`；S5 就锁死横屏，不做动态旋转 |
| **R18** | 触屏 → 鼠标映射的手感（PvZ 是鼠标操作的游戏） | 中 | `default/Input.cpp` 走 finger→`RemapMouse` **[已验证]** | S7 专项调：拖拽种植的命中区、`RemapMouse` 的 letterbox 换算（与 02-widescreen 方案的视口改造联动） |
| **R19** | SDL3 开发线未来 API 漂移（`MIX_*` 是 SDL3_mixer 新 API，PvZ 用了 30+ 处） | 中 | `SDLMusicInterface.cpp` 用 `MIX_CreateTrack`/`MIX_SetTrackAudioStream`/`MIX_TagTrack` 等 **[已验证]** | pin SDL3 + SDL3_mixer 两个版本号，升级走单独 PR + 回归；不要一个升一个不升 |

---

## 9. 时间线建议

| 阶段 | 内容 | 人日 | 关键产出 |
|---|---|---|---|
| P0（第 1 周） | S0 工具链（已完成）+ S1 SDL3 交叉编译 + S2 XComponent 清屏 | 4.5 | `libSDL3.so` + 真机纯色画面 |
| P1（第 2 周） | S3 依赖链 + S4 `libmain.so` | 6 | 依赖 prefix + 链接通过的 `libmain.so` |
| P2（第 3 周） | S5 素材导入 + 第一帧 | 3 | **真机看到主菜单**（里程碑 M1） |
| P3（第 4 周） | S6 音频 + S7 输入 + S8 生命周期 | 6 | 可玩（里程碑 M2） |
| P4（第 5 周） | S9 性能 + S10 打包签名 | 6 | 可交付测试包（里程碑 M3） |
| 缓冲 | 30% | ~7.5 | |
| **合计** | | **≈ 33 人日** | |

---

## 10. 一句话结论

**能移植，而且比预期容易得多**：鸿蒙工具链本机完备且已实测出 `.so`；SDL3 官方（Outfit7 赞助、真机验证）已经写好完整的 OHOS video/EGL/事件/OHAudio 后端并附带 DevEco 工程模板；PvZ-Portable 的平台层只有 6 个函数、SDL 耦合极浅。**唯一硬伤是这个后端还没进任何 release tag，必须 pin `main` 自建**；配套要处理 6 处 OHOS 未实现 API 的兜底（最关键是 `SDL_ShowSimpleMessageBox`），并提前落实真机与华为开发者账号。**推荐路线 A，到真机第一帧 13.5 人日，到可交付 33 人日（含缓冲）。**

---

## 附录 A：本次调研的可复现命令

```powershell
# ---- 工具链 ----
$ndk = "D:\DevEco Studio\sdk\default\openharmony\native"
& "$ndk\llvm\bin\clang.exe" --version
& "$ndk\llvm\bin\clang.exe" --target=aarch64-linux-ohos -dumpmachine
& "$ndk\llvm\bin\clang.exe" --target=aarch64-linux-ohos --sysroot="$ndk\sysroot" -dM -E -x c NUL |
    Select-String 'OHOS|MUSL|__linux__'
& "$ndk\build-tools\cmake\bin\cmake.exe" --version
(Get-ChildItem "$ndk\sysroot\usr\lib\aarch64-linux-ohos" -Filter *.so).Count     # → 139
Get-Content "$ndk\oh-uni-package.json"                                          # → apiVersion 26
& "D:\DevEco Studio\tools\hvigor\bin\hvigorw.bat" --version                     # → 6.26.4
& "D:\DevEco Studio\tools\ohpm\bin\ohpm.bat" --version                          # → 26.0.0.630

# ---- SDL3 OHOS 后端存在性（raw，不受 API 限流） ----
curl.exe -s -o NUL -w "%{http_code}`n" https://raw.githubusercontent.com/libsdl-org/SDL/main/src/video/openharmony/SDL_openharmonyvideo.c   # 200
curl.exe -s -o NUL -w "%{http_code}`n" https://raw.githubusercontent.com/libsdl-org/SDL/main/src/audio/ohaudio/SDL_ohaudio.c               # 200
curl.exe -s -o NUL -w "%{http_code}`n" https://raw.githubusercontent.com/libsdl-org/SDL/main/docs/README-harmonyos.md                     # 200

# ---- 「不在任何 release tag」的证据（Contents API，404=不存在） ----
foreach ($t in 'release-3.2.12','release-3.4.0','release-3.4.20') {
  "$t -> " + (curl.exe -s -o NUL -w "%{http_code}" -H "User-Agent: pwd" `
     "https://api.github.com/repos/libsdl-org/SDL/contents/src/video/openharmony?ref=$t")
}   # 全部 404

# ---- commit 证据 ----
curl.exe -s -H "User-Agent: pwd" https://api.github.com/repos/libsdl-org/SDL/commits/a24429c192 |
  Select-String '"sha"|"date"|harmonyos'
```

## 附录 B：关键外部链接

| 内容 | URL |
|---|---|
| SDL3 HarmonyOS 移植 commit | <https://github.com/libsdl-org/SDL/commit/a24429c192cfee5ae92697f12f219cad27635fb4> |
| SDL3 HarmonyOS PR #16281 | <https://github.com/libsdl-org/SDL/pull/16281> |
| SDL3 HarmonyOS 官方文档（872 行） | <https://github.com/libsdl-org/SDL/blob/main/docs/README-harmonyos.md> |
| SDL3 应用工程模板 | <https://github.com/libsdl-org/SDL/tree/main/openharmony-project> |
| SDL3 OHOS video 后端 | <https://github.com/libsdl-org/SDL/tree/main/src/video/openharmony> |
| SDL3 OHAudio 后端 | <https://github.com/libsdl-org/SDL/tree/main/src/audio/ohaudio> |
| SDL3 OHOS core（NAPI/XComponent 注册） | <https://github.com/libsdl-org/SDL/blob/main/src/core/openharmony/SDL_openharmony.c> |
| Phoronix 报道 | <https://www.phoronix.com/news/SDL3-Ported--To-HarmonyOS> |
| Tech AI Wire 报道（3.6.0 计划，二手） | <https://techaiwire.com/articles/sdl3-harmonyos-openharmony-port-merged/> |
| OpenHarmony SIG SDL2 移植（Gitee） | <https://gitee.com/openharmony-sig/ohos_sdl2> |
| XComponent 官方文档 | <https://developer.huawei.com/consumer/cn/doc/harmonyos-guides/use-xcomponent> |
| OHAudio 播放官方文档 | <https://developer.huawei.com/consumer/cn/doc/harmonyos-guides/using-ohaudio-for-playback> |
| NAPI 官方文档 | <https://developer.huawei.com/consumer/cn/doc/harmonyos-guides/napi-introduction> |
| 华为开发者工具下载 | <https://developer.huawei.com/consumer/en/download/> |
| 鸿蒙资源分类与访问 | <https://developer.huawei.com/consumer/en/doc/harmonyos-guides/resource-categories-and-access> |

## 附录 C：本方案引用的仓库内代码位置

| 文件 | 作用 |
|---|---|
| `third_party/PvZ-Portable/CMakeLists.txt` L86-110 | 平台分支（switch/emscripten/default） |
| `third_party/PvZ-Portable/CMakeLists.txt` L137-139 | `find_package(SDL3 3.2.12 CONFIG REQUIRED)` / `find_package(SDL3_mixer CONFIG REQUIRED)` |
| `third_party/PvZ-Portable/CMakeLists.txt` L153-158 | `if(ANDROID) add_library(pvz-portable SHARED ...)` |
| `third_party/PvZ-Portable/src/main.cpp` | `int main(int argc, char** argv)`，需 `SDL_main.h` |
| `third_party/PvZ-Portable/src/SexyAppFramework/platform/default/Window.cpp` | `SexyAppBase::MakeWindow()`（SDL3 实现，OHOS 复用） |
| `third_party/PvZ-Portable/src/SexyAppFramework/platform/default/Input.cpp` | `InitInput` / `ProcessDeferredMessages` / `StartTextInput` / `StopTextInput` / `SetTextInputRect` |
| `third_party/PvZ-Portable/src/SexyAppFramework/platform/switch/{Window,Input}.cpp` | 无 SDL 的 EGL 参考实作（路线 B 的模板） |
| `third_party/PvZ-Portable/src/SexyAppFramework/SexyAppBase.cpp` | 66 处 SDL 引用（光标/剪贴板/路径/消息框/时间） |
| `third_party/PvZ-Portable/src/SexyAppFramework/sound/SDLMusicInterface.cpp` | `MIX_*` 30+ 处（音乐） |
| `third_party/PvZ-Portable/src/SexyAppFramework/sound/OpenMptMusic.cpp` | libopenmpt → `SDL_AudioStream` 拉模式 |
| `third_party/PvZ-Portable/android/app/src/main/java/.../ResourceImportActivity.java` | Android SAF 导入设计（鸿蒙侧对齐参照） |
| `scripts/build-windows.ps1` | 本方案 §6.3 脚本的写法模板（`KnownGood`/`Invoke-Timed`/分步日志） |
