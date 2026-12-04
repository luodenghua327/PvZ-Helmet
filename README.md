# PvZ-Helmet

《植物大战僵尸》一代的同人改版源码仓库。

当前主线基于 [PvZ-Portable](https://github.com/wszqkzqk/PvZ-Portable)（C++ / SDL3），采用「只改代码、不改 pak 美术」的方式实现玩法改版。仓库中的 `third_party/PvZ-Portable` 是当前唯一的主线源码快照。

## 已实现内容

- 紫卡体系：机枪射手、忧郁菇、香蒲、双发射手与豌豆/投手基底的合并继承。
- 玉米加农炮拆成两张独立卡：单格迫击炮、双格加农炮；右键/卡面区分，迫击炮发射放射状基底载荷，加农炮保留玉米炮弹并散射基底弹药。
- 钢地刺、冰瓜、杨桃、仙人掌、星星果、卷心菜投手等植物的机制与数值调整。
- 僵尸防具：掉落、拾取、替换、冰冻、受击反馈；扶梯/巨人碾压、舞王跳舞免疫等。
- 冒险模式第五章 5-10 改为传送带；新增第六章黑夜屋顶、6-10 两阶段僵王战。
- 游戏内调试面板（F1-F8）、设置面板、启动器 `PvZModLauncher.exe`。
- 中文图鉴/提示文本、菜单与关卡节奏调整。

## 仓库结构

```
third_party/PvZ-Portable/   当前主线 C++ 源码（含修改）
tools/pvz-mod-build.ps1     一键配置 + 编译脚本
```

## 构建（Windows）

需要：Visual Studio 2022 C++ 桌面工具链、CMake、Ninja、Git、vcpkg。

```powershell
# 设置 vcpkg 根目录（只需一次）；脚本会自动查找 VS 自带的 CMake/Ninja
$env:VCPKG_ROOT = 'D:\vcpkg'

# 在本仓库根目录执行；首次运行会自动 configure 并安装 vcpkg 依赖
powershell -NoProfile -ExecutionPolicy Bypass -File tools\pvz-mod-build.ps1 -Dist
```

如果 vcpkg 不在 `VCPKG_ROOT`，脚本还会尝试 `tools\vcpkg`、`D:\vcpkg`、`C:\vcpkg`。

产物：`build/windows/dist/pvz-portable.exe`。

## 运行与素材

本仓库**不包含**《植物大战僵尸》原版素材。运行前请把你合法持有的原版 `main.pak` 和 `properties/` 放到 exe 同目录；`main.pak` 被 `.gitignore` 排除。

## 许可

- `third_party/PvZ-Portable` 及其修改：LGPL-3.0-or-later，见 `LICENSE` / `COPYING` 与上游仓库。
- 本仓库新增的原创代码/文档：同样按 LGPL-3.0-or-later 提供。
- 《植物大战僵尸》的游戏素材、商标与角色版权归 PopCap / EA 所有，本仓库不分发任何原版素材。

## 说明

这是一个非官方同人项目，与 PopCap / EA 无关。请勿将本仓库用于商业用途，也不要分发原版游戏素材。
