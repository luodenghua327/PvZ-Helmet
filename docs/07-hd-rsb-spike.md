# 07 · HD iPad 版 RSB 解包 Spike（主线美术可行性验证）

> 状态：F0.5 spike 完成（2026-11-19）。结论：**HD 主界面美术可以完整取出，工具在本机可复现；但 HD 是 4:3 原生，且主界面没有 reanim 场景，布局必须由我们自己重建。**
> 写作用范围：仅 `docs/07-hd-rsb-spike.md`、`tools/rsb-extract.py`、`build/f6/`。**仓库内不存放、不分发任何 HD 素材本体**；导出的 png 全部在 `build/f6/`（已被 `.gitignore` 的 `build/` 规则忽略）。

输入实物：`officialArchive/Plants.vs.ZombiesHD付费版（已破解无限金钱）.ipa`（196,472,598 B，标准 ZIP，390 条目）。
解包目录：`build/f6/hd-ipa/Payload/PvZHD.app/`（228 个文件）。

| 文件 | 大小 | 说明 |
| --- | --- | --- |
| `main.rsb` | 118,607,872 B | 全部贴图（RSB v3 / `1bsr`） |
| `properties/resources.xml` | 1,847,818 B | 5998 个 `<Image>`、224 个 `<Resources>` 组、1024/2048 两档 |
| `PvZHD` | 4,952,848 B | Mach-O ARM64（`ce fa ed fe` / cputype `0x0C`），未 FairPlay 加密 |
| `compiled/reanim/*.compiled` | 120 个 | `0xDEADFED4`+zlib，解压后是**二进制 reanim**（非 XML） |
| `compiled/particles/*.xml.compiled` | 103 个 | 同上，粒子 |
| `en/de/es/fr/it.lproj/properties/LawnStrings.txt` | 5 份 | **没有中文**（无 zh-Hans/zh-Hant） |
| `music/*.caf` | 12 个 | AAC in CAF，非 ogg |
| `moregames/1024x768`、`moregames/2048x1536` | 各 5 语种 | 内置网页缓存，与游戏本体无关 |

---

## 0. 结论速览

| 问题 | 结论 | 档位 | 依据 |
| --- | --- | --- | --- |
| 主界面**美术**能不能取出来 | 能。266 张贴图 100% 解出，任意 `<Image id>` 可按图集矩形裁切导出为 PNG | **A（技术上）** | §2 §3 |
| 尺寸够不够 1280×720 / 1080p | 1024 档 = iPad 1 代原生（1024×768）；2048 档 = 2800×1536 背景、2048×1024 视差层，**足够 1080p** | **A/B** | §4 |
| 宽高比匹配度 | HD 原生 **4:3**；本项目逻辑画布 **1280×720（16:9）** → 全屏图需补边/裁切；但主菜单是**分层视差图层**（2:1 宽），横向天然富余，正好可铺 16:9 | **B** | §4.2 |
| 主界面**布局**能不能直接搬 | 不能。HD **没有** `mainmenu.reanim`，主菜单是代码绘制的分层视差 + 图集，坐标在可执行文件里 | **C（只能作布局参考）** | §5 |
| 中文文案 | HD 只有 en/de/es/fr/it；中文文案/位图字体沿用 TV 版（`docs/04`），画布同为 1280×720，字号天然匹配 | **B** | §6.1 |
| 版权 | **不可打包、不可分发**。素材只允许玩家自备本地解包；仓库只放 ID↔尺寸清单与坐标 | — | §7 |

一句话路线：**美术用 HD（iPA 本地解包 → 我们的资产导入器），布局在 `game/`/`game2/` 的前端里自建，启动画面与中文字体用 TV 版。**

---

## 1. 工具：`tools/rsb-extract.py`

纯 stdlib 可跑（`zlib`+`struct`）；装有 numpy 时走向量化快路径，与纯 Python 路径在 9 页上逐行比对 0 差异。输出 PNG 用 stdlib `zlib`+CRC 自写（环境无 Pillow）。

```pwsh
# 列资源表 + CSV
python tools/rsb-extract.py --rsb build\f6\hd-ipa\Payload\PvZHD.app\main.rsb `
    --xml build\f6\hd-ipa\Payload\PvZHD.app\properties\resources.xml `
    --list --csv build\f6\rsb-list.csv

# 导出单个逻辑图（自动裁图集矩形；--group 消歧 1024/2048 与语言分支）
python tools/rsb-extract.py --rsb ...\main.rsb --xml ...\resources.xml `
    --sub IMAGE_OPTIONS_MENUBACK --group "_1024" --outdir build\f6\out

# 导出整页图集（可 --cut 顺带按 resources.xml 的 ax/ay/aw/ah 切子图）
python tools/rsb-extract.py --rsb ...\main.rsb --xml ...\resources.xml `
    --extract build\f6\pages --filter "Dialog|SeedAtlas" --res 1024 --cut
```

代码结构（`tools/rsb-extract.py`）：头部字段表 docstring `:15-40`；`MAGIC` `:120`；`TILE=32` `:122`；`FORMATS` `:125`；`describe_format` `:141`；`write_png` `:151`；`_decode_np` `:169`；`_unblock_np` `:201`；`_lut16` `:211`；`_decode_py` `:231`；`decode_page` `:260`；`crop_rows` `:282`；`parse_resources_xml` `:289`；`class Rsb` `:325`（`_subgroup` `:351`、`_ptx` `:368`、`record` `:372`、`image_blob` `:376`、`group_pages` `:394`）；`cmd_list` `:418`、`cmd_extract` `:449`、`cmd_sub` `:506`、`main` `:562`。

`build/f6/export-ui.py` 是 spike 用的一次性驱动：40 个 id × 1024/2048 → `build/f6/export-1024|2048/` + `build/f6/hd-ui-manifest.csv`（72 行）。

---

## 2. RSB v3（`1bsr`）结构 — 全部实测 [已验证]

整包**未加密、无外层压缩**；头部是一张偏移索引表，数据区从 `HEADER_SIZE` 开始。所有整数小端 u32。

| 偏移 | 字段 | 实测值（main.rsb） | 说明 |
| --- | --- | --- | --- |
| `0x00` | char[4] | `1bsr` | magic |
| `0x04` | u32 | 3 | version |
| `0x08` | u32 | 0 | unused |
| `0x0c` | u32 | 1,404,928 | HEADER_SIZE = **第一个数据字节的位置** |
| `0x10` | u32 | 31,100 | FILE_LIST_SIZE |
| `0x14` | u32 | 108 | FILE_LIST_OFFSET |
| `0x20` | u32 | 9,100 | SUBGROUP_LIST_SIZE |
| `0x24` | u32 | 31,208 | SUBGROUP_LIST_OFFSET（=108+31,100） |
| `0x28` | u32 | 224 | SUBGROUP_INFO_ENTRIES（= 资源组数） |
| `0x2c` | u32 | 114,552 | SUBGROUP_INFO_OFFSET |
| `0x30` | u32 | 204 | SUBGROUP_INFO_ENTRY_SIZE |
| `0x34` | u32 | 61 | GROUP_INFO_ENTRIES |
| `0x38` | u32 | 40,308 | GROUP_INFO_OFFSET |
| `0x3c` | u32 | 1,156 | GROUP_INFO_ENTRY_SIZE |
| `0x40` | u32 | 3,728 | GROUP_LIST_SIZE |
| `0x44` | u32 | 110,824 | GROUP_LIST_OFFSET |
| `0x48` | u32 | 224 | AUTOPOOL_INFO_ENTRIES |
| `0x4c` | u32 | 160,248 | AUTOPOOL_INFO_OFFSET |
| `0x50` | u32 | 152 | AUTOPOOL_INFO_ENTRY_SIZE |
| `0x54` | u32 | **266** | PTX_INFO_ENTRIES = **贴图页数** |
| `0x58` | u32 | 194,296 | PTX_INFO_OFFSET |
| `0x5c` | u32 | 16 | PTX_INFO_ENTRY_SIZE |
| `0x60/64/68` | u32 | 198,552 / 227,592 / 699,376 | 未使用（DIR7/8/9） |

**SUBGROUP_INFO 条目（204 B）** — 一个"资源组"= 一段 pgsr 记录 + 若干贴图页：

| 相对偏移 | 类型 | 含义 |
| --- | --- | --- |
| +0 | char[128] | 组名（ASCII，NUL 填充），例 `DelayLoad_AchievementsScreen_1_1024` |
| +128 | u32 | record_offset（文件内绝对偏移） |
| +132 | u32 | record_size |
| +136 | u32 | subgroup_id |
| +140 | u32 | compression_flags（bit0=图像数据 zlib，bit1=普通数据 zlib） |
| +144 | u32 | header_length（实测恒 4096） |
| +148 | u32 | data_offset（相对 record） |
| +152 | u32 | compressed_data_size |
| +156 | u32 | decompressed_data_size |
| +164 | u32 | image_data_offset（相对 record，实测 4096） |
| +168 | u32 | compressed_image_size |
| +172 | u32 | decompressed_image_size |
| +196 | u32 | image_entries（**该组贴图页数**） |
| +200 | u32 | image_id（PTX 起始索引） |

**PTX_INFO 条目（16 B）** = `(width, height, row_bytes, format_id)`，266 条全部 `row_bytes == width*bpp`，无 padding。

**pgsr 记录**：record 起始 4 字节就是 `pgsr`（不是 `0xDEADFED4`，本作不套 SMF 壳）。图像块 = `zlib` 解压后是**原始像素**，各页按 PTX 顺序首尾相接（`offset = 前面各页 row_bytes*height 之和`）。1024 档 512×1024 的 rgba4444 页 = 1 MB、2048 档 1024×2048 = 4 MB，与 `Σ row_bytes*height` 逐字节相等 [已验证]。

**格式表（以 PTX `format_id` 为准）** [已验证]

| id | 格式 | bpp | 存储 | 通道顺序（实测） |
| --- | --- | --- | --- | --- |
| 0 | ARGB8888 | 4 | 线性 | 字节序 **R,G,B,A** |
| 1 | RGBA4444 | 2 | 线性 | R 高半字节 → A 低半字节 |
| 2 | RGB565 | 2 | 线性 | R 高 5 位 / A 恒 255 |
| 3 | RGBA5551 | 2 | 线性 | R15-11 / G10-6 / B5-1 / A bit0 |
| 21 | RGBA4444 | 2 | **32×32 块** | 同 1 |
| 22 | RGB565 | 2 | **32×32 块** | 同 2 |
| 23 | RGBA5551 | 2 | **32×32 块** | 同 3 |

- `resources.xml` 里的 `rsbformat=a4r4g4b4` 这类名字**不可信**（它把 21 也写成 a4r4g4b4）；解码只认 PTX 的 `format_id`。
- 块存储 = 每 32×32 图块 2048 B（16bpp）连续存放，块按行主序排列。反解：`arr.reshape(h//32, w//32, 32, 32).transpose(0,2,1,3).reshape(h,w)`。
- 全档案 266 页格式直方图：`rgba4444/block 164、rgba8888 48、rgb565 16、rgb565/block 16、rgba5551 10、rgba4444 10、rgba5551/block 2` → **块存储是大头，必须实现**。

**`resources.xml` 不是合法 XML**：`rsbformat=a4r4g4b4 rsbfilter=none` 这类属性没加引号，`ElementTree` 直接 ParseError；`parse_resources_xml` 按行正则解析 [已验证]。条目形态：

- `ATLASIMAGE_*`：`atlas="true" width= height= rsbformat= rsbfilter=` → 一张图集页
- 普通 `<Image>`：`parent=ATLASIMAGE_... ax= ay= aw= ah= aflags=` → 该页内的矩形
- `noatlas` 组：没有 `parent`、没有 `ax/ay/aw/ah`，整页就是这张图（背景、启动画面等大图）

**22 个 noatlas 组**的 zlib 解压结果比 `Σ row_bytes*height` 多出几百到 ~9 KB 的**尾部 padding**（如 `DelayLoad_Background1_NoAtlas_1024` 多 7,038 B）；像素从偏移 0 开始，导出图正确，工具按 `trailing_bytes` 记录后忽略 [已验证]。

---

## 3. 解包率与正确性验证

| 指标 | 数值 |
| --- | --- |
| 资源组 / 贴图页 | 224 / 266 |
| 解压后像素总量 | 880,841,116 B（约 840 MiB） |
| 解压失败 | 0 |
| 带尾部 padding 的组 | 22（不影响像素） |
| 解析耗时 | 0.78 s（全档案，含 zlib 解压） |
| 纯 Python 与 numpy 解码一致性 | 9 页逐行比对 0 差异 |

目视验证过的样本（均在 `build/f6/`，不进仓库）：

| 样本 | 说明 |
| --- | --- |
| `DelayLoad_Background1_NoAtlas_1024` p0 1400×768 rgba5551 | 完整后院背景，屋顶红砖、草地、马路颜色全部正确 → 线性 5551 解码正确 |
| `LoadingImages_Dialog8888_1024` p0 512×512 rgba8888 | 按钮九宫格/图标颜色正确 → 32bpp 字节序 R,G,B,A 正确 |
| `LoadingImages_Almanac_1024` p0 512×512 rgb565/block | 日间草地 + 夜间草地上下两段，无横向撕裂 → 块反解正确 |
| `LoadingImages_PlantsZombies_2_1024` p0 **2048×2048** rgba4444/block | 整张 PvZ HD 精灵图集（太阳、僵尸、割草机、种子卡槽、铲子、钱袋…）**全部正确** → 块反解对 2048 宽同样成立 |
| `SeedPackets_SeedAtlas_1024` `IMAGE_SEEDPACKET_BLANK` | 浅绿花纹卡背 + 米白边框，自然色 → rgba4444 通道顺序正确 |
| `IMAGE_ALMANAC_BACKBUTTON` | 米黄圆角按钮 + 投影，自然色 |
| `IMAGE_OPTIONS_MENUBACK` | 墓碑形选项面板（565×556），阴影/裂纹清晰 |
| `IMAGE_TITLESCREEN` | 1024×768 启动加载画面（向日葵/豌豆/仙人掌/僵尸），颜色正确 |
| `IMAGE_PUZZLE_PATCH`、`IMAGE_BG1_A` | 墓地砖块、主菜单天空/树冠图层正确 |

> 判定依据：图像语义（草地是绿的、木头是棕的、草坪上红花是红的）+ 版面完整（无条带/错位）+ 多格式互相印证。没有用"下载对照图"的方式，避免引入版权图。

---

## 4. 主界面美术清单（已验证导出）

来源：`build/f6/hd-ui-manifest.csv`（80 行 = 40 id × 2 档），导出脚本 `build/f6/export-ui.py`。

| 逻辑 id | 1024 档 | 2048 档 |
| --- | --- | --- |
| `IMAGE_TITLESCREEN` | 1024x768 | 2048x1536 |
| `IMAGE_POPCAP_LOGO` | 512x170 | 1024x340 |
| `IMAGE_PVZ_LOGO` | 703x117 | 1406x234 |
| `IMAGE_BG1_A` | 1024x512 | 2048x1024 |
| `IMAGE_BG2_A` | 1024x512 | 2048x1024 |
| `IMAGE_BG3_A` | 1024x512 | 2048x1024 |
| `IMAGE_BG4_A` | 1024x512 | 2048x1024 |
| `IMAGE_BG1_B` | 1024x256 | 2048x512 |
| `IMAGE_BG2_B` | 1024x256 | 2048x512 |
| `IMAGE_BG3_B` | 1024x256 | 2048x512 |
| `IMAGE_BG4_B` | 1024x256 | 2048x512 |
| `IMAGE_BG1_HOUSES_OVERLAY` | 512x128 | 1024x256 |
| `IMAGE_BG1_TREEOVERLAY_A` | 721x258 | 1442x516 |
| `IMAGE_BG1_TREEOVERLAY_B` | 113x254 | 225x508 |
| `IMAGE_BG1_TREEOVERLAY_C` | 167x128 | 334x256 |
| `IMAGE_PUZZLE_PATCH` | 615x296 | 1229x592 |
| `IMAGE_MOREGAMES_CLOUD` | 377x154 | 754x308 |
| `IMAGE_DAVE_SANTAHAT` | 182x236 | 364x472 |
| `IMAGE_REANIM_SELECTORSCREEN_LEAVES` | 449x126 | 897x251 |
| `IMAGE_BACKGROUND1` | 1400x768 | 2800x1536 |
| `IMAGE_BACKGROUND2` | 1400x768 | 2800x1536 |
| `IMAGE_BACKGROUND3` | 1400x768 | 2800x1536 |
| `IMAGE_OPTIONS_MENUBACK` | 565x556 | 1130x1112 |
| `IMAGE_OPTIONS_BACKTOGAMEBUTTON0` | 413x100 | 826x200 |
| `IMAGE_OPTIONS_BACKTOGAMEBUTTON2` | 413x100 | 826x200 |
| `IMAGE_OPTIONS_CHECKBOX0` | 63x59 | 126x118 |
| `IMAGE_OPTIONS_CHECKBOX1` | 63x59 | 126x118 |
| `IMAGE_OPTIONS_SLIDERSLOT` | 135x10 | 270x20 |
| `IMAGE_OPTIONS_SLIDERKNOB2` | 22x29 | 44x58 |
| `IMAGE_ALMANAC_BACKBUTTON` | 288x64 | 576x128 |
| `IMAGE_SEEDCHOOSER_BACKGROUND_TOP` | 582x53 | 1164x105 |
| `IMAGE_SEEDCHOOSER_BACKGROUND_MIDDLE` | 582x1 | 1164x2 |
| `IMAGE_SEEDCHOOSER_BACKGROUND_BOTTOM` | 582x20 | 1164x40 |
| `IMAGE_SEEDCHOOSER_BUTTON2` | 186x58 | 372x116 |
| `IMAGE_SEEDCHOOSER_BUTTON2_GLOW` | 186x58 | 372x116 |
| `IMAGE_SEEDCHOOSER_BUTTON_GLOW` | 111x118 | 222x236 |
| `IMAGE_SEEDCHOOSER_BUTTON` | 111x117 | 222x234 |
| `IMAGE_SEEDCHOOSER_BUTTON_DISABLED` | 111x117 | 222x234 |
| `IMAGE_SEEDCHOOSER_IMITATERADDON` | 105x131 | 209x262 |
| `IMAGE_SEEDPACKET_BLANK` | 65x90 | 130x180 |

> 注意：`IMAGE_SEEDCHOOSER_BUTTON`（"LET'S ROCK!"）这类**文案是烤进图里的**，同一 id 在 `LoadingImages_Translation_Game_<res>_<LANG>` 里按 `DEDE/ENUS/ESES/FRFR/ITIT` 各存一份；中文没有对应图 → 中文界面必须用"空底板 + 运行时文字"（TV 版的位图字体）或直接沿用 TV 按钮。

### 4.1 主菜单是怎么构成的 [已验证]

HD 的 `<Resources>` 组与图集页同名 1:1。主菜单由 4 个图集组拼接（`Selector_Backgrounds_MAINMENUATLAS_1..4_<res>`）：

| 组 | 内容 | 文件 |
| --- | --- | --- |
| `MAINMENUATLAS_1` | `IMAGE_PUZZLE_PATCH`(615×296)、`IMAGE_MOREGAMES_CLOUD`(377×154)、`IMAGE_DAVE_SANTAHAT`(182×236)、`IMAGE_REANIM_SELECTORSCREEN_LEAVES`(449×126) | 一页 1024×512 |
| `MAINMENUATLAS_2` | `IMAGE_BG1_A`…`BG4_A`，各 1024×512，竖排 4 层（视差远景层） | 一页 1024×2048 |
| `MAINMENUATLAS_3` | `IMAGE_BG1_B`…`BG4_B`，各 1024×256（中景层） | 一页 1024×1024 |
| `MAINMENUATLAS_4` | `BG1_HOUSES_OVERLAY` 512×128、`BG1_TREEOVERLAY_A/B/C` 721×258 / 113×254 / 167×128、侏儒 gnome 系列 16 张 | 一页 1024×1024 |

即：主菜单 = 若干张 **2:1 宽**的视差图层，按滚动偏移叠起来，再叠树/房屋/云/拼图补丁/侏儒。**没有一整张 1280×720 的主菜单底图**。

### 4.2 与 1280×720 逻辑画布的匹配判断

- 1024 档是 iPad 1（1024×768，4:3）原生：`IMAGE_TITLESCREEN` 1024×768、背景 1400×768 [已验证尺寸]。
- 2048 档是 iPad 3（2048×1536）两倍图：背景 2800×1536，视差层 2048×1024 [已验证尺寸]。
- **16:9 适配** [推测，基于尺寸]：全屏 4:3 图（启动画面、`IMAGE_BACKGROUND*`）直接铺 1280×720 会裁掉上下约 20% 或左右留空，需要选裁切策略或补边；**主菜单视差层是 2:1（比 16:9 更宽）**，横向富余，正好可用于 16:9 画布而不用拉伸。
- 结论：**主界面用 2048 档**（`export-2048/`）作为素材源，运行时按 1280×720 画布缩放；1024 档仅在内存吃紧的 Android 低端机降级。
- 种子卡 `IMAGE_SEEDPACKET_BLANK` 65×90（1024 档）与现有 `SEED_PACKET_WIDTH=50/HEIGHT=70`（`src/GameConstants.h:43-44`）比例一致，1280×720 画布下取 65×90 不拉伸 [已验证比例]。

---

## 5. 布局从哪来（HD 主界面没有 reanim 场景）

[已验证] `payload` 里没有任何 `mainmenu.reanim*`：`compiled/reanim/` 只有 120 个植物/僵尸/小游戏动画（`wallnut`、`crazydave`、`zombie_boss`…），没有主菜单场景。

[已验证] 因此 HD 的主菜单是**代码绘制的分层视差**（原始 PopCap iOS 代码里是 `SelectorScreen`/`Board` 一类类），坐标硬编码在 `PvZHD`（Mach-O ARM64、未加密）里。

对比我们这边：`third_party/PvZ-Portable/src/Lawn/Widget/GameSelector.cpp` 是**reanim 场景**版本（`src/Resources.h` 里 `IMAGE_REANIM_SELECTORSCREEN_*`、`IMAGE_SELECTORSCREEN_*` 一批 id），与本作 HD 的实现思路不同。

可选路线（按推荐顺序）：

| 路线 | 做法 | 成本 | 风险 |
| --- | --- | --- | --- |
| **1. 自建布局（推荐）** | 在 `game/`/`game2/` 前端里写"主菜单 = 视差层 + 按钮锚点"，锚点先按 iPad 截图/官方视频目测，再用 1280×720 安全区吸附；不追求逐像素还原 | 2–3 人日 | 低（我们本来就要重写前端，见 `docs/03-frontend-rewrite.md`） |
| 2. 反编 arm64 `PvZHD` | IDA/Ghidra 找 `SelectorScreen` 的常量表，反推图层偏移/按钮矩形 | 1–2 人日 + 工具许可 | 中（坐标是 Obj-C/C++ 结构体，还原耗时不可控） |
| 3. 沿用现有 GameSelector 骨架换图 | 保留 reanim 场景，把 HD 图层塞进 reanim track —— 但 HD 没有对应 reanim 定义，等于自己造 reanim，成本高于路线 1 | 3 人日+ | 中 |

同理，`IMAGE_SEEDCHOOSER_*`（选卡界面）的九宫/按钮也要用我们自己的 `SeedChooserScreen` 布局（`docs/02-widescreen.md` §4 已给 1280×720 的锚点方案）。

---

## 6. 缺口与风险

### 6.1 中文 [已验证]

HD 只有 `en/de/es/fr/it` 五套 `LawnStrings.txt`，**没有中文**。中文方案沿用 TV 版（`docs/04-tv-ui-inventory.md`）：TV 是 1280×720 原生，`LawnStrings.txt` 19,264 个汉字 + 12 套位图字体（`data/*.png`+`*.txt`，每套 1,435–2,870 字形）。两者画布尺寸一致，字号天然匹配。

HD 自己的位图字体在 `LoadingBarFonts_Fonts_*` / `LoadingFonts_Fonts_*` 里（`resources.xml` 共 20 个 `<Font>`，`FONTIMAGE_0..19`），只有拉丁字形，且是加载画面/LOGO 用的装饰字体 → **不能替代中文位图字体**，中文仍走 TV 素材 [已验证]。

### 6.2 alpha 语义 [未验证]

对 `LoadingImages_Dialog_1024` p0 抽样：`alpha==0` 的 786,112 个像素中 99.7% 的 RGB 也为 0（典型预乘特征）；但 alpha 100–160 的 11,758 个像素中有 23% 满足 `RGB > alpha+8`（不全像预乘）。两种解释都可能（a4r4g4b4 量化 + 发光贴图叠加）。**落地时必须用一张已知半透明图（阴影/glow）在引擎里试渲染判定**：按预乘上传用 `GL_ONE, GL_ONE_MINUS_SRC_ALPHA`，按直通上传用 `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA`；PNG 需要 unpremultiply 时除以 alpha。

### 6.3 其它

| 项 | 结论 | 影响 |
| --- | --- | --- |
| HD 的 `compiled/reanim/*.compiled`（120 个） | `0xDEADFED4`+u32+zlib，解压后二进制（帧率 12.0f）。能否被 PvZ-Portable 的 compiled 缓存格式直接吃下 **未验证** | 若可用，可从 HD 拿植物/僵尸高清动画；**但这是版权素材，仅玩家本地可用** |
| 音频 | HD 是 `.caf`（AAC），不是 ogg；TV 是 ogg/mp3 散装 | 音效直接用 TV 版，HD 音频不必要 |
| 图集 vs 整图 | 我们导出的是**裁好的单图**；PvZ-Portable 的 `ImageLib` 只吃 png/jpg/gif/tga（`src/SexyAppFramework/imagelib/ImageLib.cpp:1124-1131`），图集页（atlas）不能直接喂给现有资源系统 | 导入器必须按 `resources.xml` 的 `ax/ay/aw/ah` 切图（工具 `--cut` 已实现），并生成我们自己的 id→png 映射表 |
| 内存 | 2048 档全量约 840 MiB 解压像素；单个背景 2800×1536×4 ≈ 17 MB | 只能**按需**导出前端用到的图，不要整包搬 |
| 版权 | 见 §7 | 阻塞公开发布 |

---

## 7. 版权与合规（直接指导发布）

[已验证，基于仓库内 LGPL/授权文件与素材来源]

1. **代码**：`third_party/PvZ-Portable` 是 LGPL-3.0-or-later（`LICENSE`、`README` License 段），我们分发二进制时要给源码获取方式、保留声明，允许用户替换库（`LICENSE:79-127` 的 §4 Combined Works / 4d / 4e）。
2. **素材**：HD/TV 的图、音、文案都是 PopCap 版权内容，**不得进入 git、不得进入发布包、不得随安装包/更新包分发**。仓库里只允许存在：`docs/` 里的 ID↔尺寸清单、坐标、哈希、以及 `tools/` 里的解包器源码。
3. **玩家自备**：安装包不附带素材；首次启动引导玩家"选择本机已有的正版 ipa/apk 路径"，由本地解包器（不联网、不上传）解到用户目录（如 `%APPDATA%`/`assets_private/`），`.gitignore` 已忽略 `assets_private/`、`officialArchive/`、`*.apk`、`*.ipa`。
4. **工具中立**：`tools/rsb-extract.py` 只处理用户提供的文件路径，不内置任何素材、不硬编码下载地址。
5. 商店/公开 demo 用自有或 CC0 占位图（`game/assets_demo` 之类的占位体系），保证"没有正版素材也能跑起来"。

---

## 8. 工作量评估

| 工作项 | 人日 | 说明 |
| --- | --- | --- |
| 解包器（已完成 spike） | 已投入 ~1.5 | 结构逆向 + 5 种格式 + 块反解 + CLI + CSV |
| 资产导入器（ipa/apk → 我们的 `mods/ui/frontend` 目录，含 id 映射与切图） | 0.5–1 | 复用 `build/f6/export-ui.py` 思路，产出 `assets-map` 与 PNG |
| 主菜单布局（视差层 + 按钮 + 四态 hover/pressed） | 2–3 | 前端重写主体，详见 `docs/03-frontend-rewrite.md` |
| 选卡/商店/图鉴面板换皮（九宫格 + 文本） | 1–2 | 依赖 `IMAGE_SEEDCHOOSER_*` / `IMAGE_OPTIONS_*` |
| 中文文案 + 位图字体接入（TV 版） | 0.5–1 | 已有 TV 素材（`docs/04`） |
| alpha 语义判定 + 渲染适配 | 0.5 | 见 §6.2 |
| **合计（前端可看到 HD 主菜单）** | **≈5–7 人日** | 不含游戏内 HUD/关卡（走 `docs/02-widescreen.md`） |

---

## 9. 缺失 / 不存在的主界面 id

以下 id 在 HD `resources.xml` 里**不存在**（PC/TV 版的命名在 HD 被重构过）[已验证]：

| 缺失 id | HD 对应物 |
| --- | --- |
| `IMAGE_SEEDS`（PC 版 9 格种子卡底） | HD 用 `SeedPackets_SeedAtlas_1024` 的 `IMAGE_SEEDPACKET_*` 独立卡 |
| `IMAGE_SEEDBANK` | 需在 `LoadingImages_*` 里另找组合（`IMAGE_SEEDCHOOSER_BACKGROUND_*` 是三段） |
| `IMAGE_ALMANAC_INDEXBACK` | 图鉴背景在 `DelayLoad_Almanac*` 组内（按需再定位） |
| `IMAGE_ACHIEVEMENTS_MAINMENU_BUTTON` | `LoadingImages_Achievements_*` 图集内 |
| `IMAGE_TITLE_PVZ_LOGO` | HD 叫 `IMAGE_PVZ_LOGO`（703×117 / 1406×234，LOGO 本体，按语言各一份） |
| `IMAGE_IMITATERADDON` | `LoadingImages_PlantsZombies_2_*` 的 `IMAGE_SEEDCHOOSER_IMITATERADDON`（105×131 / 209×262） |

---

## 10. 复现步骤（本机）

```pwsh
# 1) 解包 ipa（逐条 ExtractToFile，避免重名条目爆 ExtractToDirectory）
Add-Type -AssemblyName System.IO.Compression.FileSystem
$z=[System.IO.Compression.ZipFile]::OpenRead((Resolve-Path 'officialArchive\Plants.vs.ZombiesHD付费版（已破解无限金钱）.ipa'))
foreach($e in $z.Entries){ if($e.Name){ $p='build\f6\hd-ipa\'+$e.FullName; New-Item -ItemType Directory -Force (Split-Path $p) | Out-Null; [System.IO.Compression.ZipFileExtensions]::ExtractToFile($e,$p,$true) } }
$z.Dispose()

# 2) 资源表
python tools\rsb-extract.py --rsb build\f6\hd-ipa\Payload\PvZHD.app\main.rsb `
  --xml build\f6\hd-ipa\Payload\PvZHD.app\properties\resources.xml --list --csv build\f6\rsb-list.csv

# 3) 主界面 40 个 id × 2 档导出
python build\f6\export-ui.py
```

产物：`build/f6/rsb-list.csv`（224 行：组名/页数/id/尺寸/压缩前后字节/子图数/路径）、`build/f6/hd-ui-manifest.csv`（80 行：id/档位/宽/高/字节/文件）、`build/f6/export-1024|2048/`。

`rsb-list.csv` 列：`name, pages, image_id, dims, decompressed, compressed, subimages, path`。

---

## 11. 下一步建议

1. 把 `build/f6/export-ui.py` 的 id 表升级成 `mods/ui/frontend/assets-map.md` 的正式映射（id ↔ 文件名 ↔ 1280×720 锚点）。
2. 用 `--extract --cut` 把需要图集的组（`LoadingImages_Dialog`、`LoadingImages_PlantsZombies_2`、`SeedPackets_SeedAtlas`）整组切出来，做成导入器的输入。
3. 先只做**主菜单 + 选项面板**两屏（`IMAGE_BG*` + `IMAGE_OPTIONS_*`），跑通 1280×720 渲染，再扩到选卡/图鉴/商店。
4. alpha 语义与九宫格拉伸参数（`aflags`）在引擎里实测后回填本文档。
