# 20 · 素材管线调研：pak 格式、散文件覆盖、TV 版素材、HD 卡片可行性、版权边界

> 目录规范（2026-11-20 起）：产物统一落在 `game2/mods/assets/art/<类别>/<场景>/`，详见 `docs/21-asset-layout.md`。

- 调研对象：`D:\PvZModified\third_party\PvZ-Portable`（main @ `730dbce`）
- 调研日期：2026-11-18
- 调研范围：只读源码 + 外部公开资料。**未下载、未保存任何版权素材本体**；文中所有尺寸/格式结论均来自源码常量、官方许可文本或公开页面描述。
- 标注约定：`[已验证]` = 本仓库代码 file:line 或已抓取到的公开页面正文可直接证实；`[未验证]` = 仅拿到标题/二手描述/未抓取到正文，需后续实测；`[推测]` = 由已验证事实推导，无直接证据。
- 本文件是**方案文档**，不修改 `third_party/PvZ-Portable` 源码；所有补丁以伪代码/片段形式给出。

---

## 0. 结论速览（先看这 12 行）

1. `[已验证]` **"同名散文件覆盖 pak" 不成立**。`PakInterface::FOpen` 先查 `mPakRecordMap`，命中即返回 pak 记录（`src/SexyAppFramework/paklib/PakInterface.cpp:215-233`），散文件只在该路径**不在** pak 中时才兜底（`PakInterface.cpp:235-257`）。
2. `[已验证]` main.pak 全文件按字节 `XOR 0xF7` 混淆，magic `0xBAC04AC0`（LE 字节序 `c0 4a c0 ba`），version 必须为 `0`（`PakInterface.cpp:106-108, 132-162`；`PakInterface.h:72-75`）。
3. `[已验证]` **存在一个零侵入的覆盖机制**：`ResourceManager::ReparseResourcesFile()` 会临时打开 `mAllowAlreadyDefinedResources`（`src/SexyAppFramework/misc/ResourceManager.cpp:589-600`），此时重复声明的 `Image`/`Sound` 会用新条目**覆盖已有 id 的 `mPath` 与 `mXMLAttributes`**（`ResourceManager.cpp:264-280, 213-233`）。→ 追加 3 行代码即可实现"清单重定向"（`IMAGE_*` → 我们自己的散文件），这是**推荐主线**。
4. `[已验证]` 追加挂载的 pak **后者优先**：`AddPakFile` 对已存在的 key 仍会无条件重写 `mCollection/mStartPos/mSize/mFileTime`（`PakInterface.cpp:191-198`）。→ 多 pak 优先级只需在 `SexyAppBase.cpp:3326` 后加一行（**备选主线**）。
5. `[已验证]` **卡片不是独立文件**：卡底 = `IMAGE_SEEDS` 的 cel（`src/Lawn/SeedPacket.cpp:305-322`，暗化时二次绘制 `:557`），卡面植物 = `IMAGE_PACKET_PLANTS` 的 cel **或** reanim 实时渲染帧（`SeedPacket.cpp:211-283`；`src/Lawn/Plant.cpp:4099-4182`，其中 `:4160` 走 `ReanimatorCache::DrawCachedPlant`）。→ "HD 卡片逐张替换" 必须做**覆盖表 + 绘制钩子**，不能靠文件同名覆盖。
6. `[已验证]` PvZ-Portable 画布是**固定 4:3、800×600 绝对坐标**（`src/GameConstants.h:28-29`；`README.md:114` 明确 Android 保留 4:3）。→ TV 版的 16:9 宽屏 UI 图**不能直接套用**，套用必定错位，除非重做布局。
7. `[已验证]` "TV 版" 指：**渡维科技（Transmension）移植自 Xbox 360 的安卓 TV/机顶盒版**（社区改版沿用 `com.trans.pvz`/`com.trans.pvztv` 同族包名，TV-1.1.1 / TV-1.1.5）；社区 "TV 改版/TV 触控版" 都基于它二次修改。
8. `[已验证 · 2026-11-19 实测更正]` **TV 版资源容器 = 散装 XML + PNG/JPG，不是 `.TEX`**。APK 解包后 `assets/files/` 与 GOTY 同构：`images/` 3943 张 png/jpg（68.8 MB）、`properties/resources.xml`(50 KB)、`LawnStrings.txt`(105 KB 中文)、`reanim/`、`particles/`、`sounds/`、`levels/`（详见 `05-official-archive-inventory.md`）。→ **TV 图可直接用，无需转码**；但 TV 的 `resources.xml` 是一套老/改版 id 清单，比本引擎少 300 个 id，**不能整树替换**，正确用法是"挑图给自研前端用"。
9. `[已验证 · 2026-11-19]` **HD 版资源在 `main.rsb`**（PopCap RSB v3，`"1bsr"`，118.6 MB）：`resources.xml` 1.85 MB / 6686 id / 1024 与 2048 两档；卡片相关 id（`IMAGE_SEEDPACKET_*` 等）存在，但贴图全在 RSB 里，**需要解包器**才能验证分辨率/风格。`[未验证]` 具体单卡尺寸。
10. `[已验证]` 授权结构：代码 LGPL-3.0-or-later（`README.md` License 段），246 个源文件中 **104 个** SPDX 为 `LGPL-3.0-or-later AND LicenseRef-PopCap`；`src/SexyAppFramework/LICENSE` 是 PopCap 框架许可（4 条：附全文、文档致谢原句、**不得以 PopCap 命名产品**、违约自动终止）。
11. `[已验证]` 原版素材、TV 版素材、HD 材质包**全部不可随包分发**；放大/重绘/转码原图**仍属衍生作品**，不能因为"是社区做的"就变成可分发。
12. `[推测]` 推荐路线：**P0 先落"清单重定向"覆盖层（3~10 行代码）→ P1 用 TV 版做 UI 布局参考而非素材来源 → P2 只做少量 HD 卡试点并 A/B 验收**；TV 素材直采作为"二期可选、待格式实测后再定"。

---

## 1. 基线与授权结构（先看清我们在改什么）

| 项 | 值 | 证据 |
|---|---|---|
| 版本基线 | `main @ 730dbce`（"Docs: correct MSYS2 package names in README"） | `git log --oneline -3` |
| 目标资产版本 | GOTY 1.2.0.1073 EN（推荐）；1.2.0.1096 / 1093 / 1056 亦可 | `README.md:64-68` |
| 代码许可 | LGPL-3.0-or-later | `README.md` "License & Acknowledgments"；`LICENSE`（LGPL-3.0 全文）、`COPYING`（GPL-3.0 全文） |
| 派生的 PopCap 部分 | 104/246 个 `.c/.h` 文件标注 `LGPL-3.0-or-later AND LicenseRef-PopCap` | `grep -c "LicenseRef-PopCap"`（本机实测 104） |
| PopCap 框架许可 | 4 条义务，含"产品名不得出现 PopCap" | `src/SexyAppFramework/LICENSE:1-22` |
| 素材是否随仓库 | 否，必须玩家自备 `main.pak` + `properties/` | `README.md:16,64` |

> `[已验证]` 结论：本仓库**自身就是被许可方**（LGPL 库本体），不是"只链接库的应用"。因此分发修改版时的义务比 LGPL §4（Combined Work）更重，见 §8。

---

## 2. main.pak 格式（可据此写解包/打包工具）

### 2.1 文件布局

```
偏移 0            4            8
+----------------+------------+--------------------------------------------+
| magic u32 LE   | version u32| header: 变长记录序列，直到 flags & 0x80     |
| 0xBAC04AC0     | 必须 == 0  |  (整个文件在读取前已 XOR 0xF7)              |
+----------------+------------+--------------------------------------------+
| header 结束后的第一字节 = 数据区起点（记录里的 mStartPos 再加这个 anOffset）  |
| 数据区：按 header 中出现顺序首尾相接拼接的原始文件字节                        |
+---------------------------------------------------------------------------+
```

- `[已验证]` magic：`0xBAC04AC0`，读入后 `Sexy::FromLE32`（`PakInterface.cpp:132-146`）；Python 侧等价判断是 `read_xor(pak,4) == b"\xc0\x4a\xc0\xba"`（`scripts/make-compat-overrides.py:16`）。
- `[已验证]` version 必须为 `0`，否则 `AddPakFile` 返回 false（`PakInterface.cpp:148-162`；`make-compat-overrides.py:18-19`）。
- `[已验证]` 记录结构（`PakInterface.cpp:164-201`）：
  - `flags u8`（bit7 `0x80` = `FILEFLAGS_END`，`PakInterface.cpp:31-34, 167-170`）
  - `nameWidth u8`，随后 `name[nameWidth]`（反斜杠统一换成 `/`，`:185-189`）
  - `size i32 LE`（`:178-180`）
  - `fileTime i64 LE`（`:181-183`）
  - 记录里**不存绝对偏移**，而是相对数据区起点的累计偏移 `aPos`（`:200`），最后统一加 `anOffset`（`:203-209`）。
- `[已验证]` 混淆：整文件逐字节 `XOR 0xF7`，两种实现——非 LOW_MEMORY 在加载时一次性解密（`PakInterface.cpp:106-108`），LOW_MEMORY 在读时解密（`PakInterface.h:72-75`）。
- `[已验证]` pak 自身也是一条记录：`AddPakFile` 先把 `<pak 路径>` 作为记录插入 `mPakRecordMap`，再从这条记录读 header（`PakInterface.cpp:111-119`）。
  - 副作用：若玩家目录里同时有 `override.pak` 散文件，pak 内同名条目会遮蔽它（对设计无影响，但别用同名路径再次 `p_fopen`）。
- `[已验证]` 路径归一化 `NormalizePakPath`（`PakInterface.cpp:47-79`）：绝对路径 → 相对资源目录；`lexically_normal()`；去掉前导 `./`；**整体转大写**。→ 查表大小写不敏感，写 pak 时大小写随意但要与运行时调用一致。

### 2.2 现成的三个参考实现（不要重复造轮子）

| 工具 | 语言 | 用途 | 位置/URL |
|---|---|---|---|
| `tools/decrypt.c` | C | 44 行，整包 XOR 成 `main.unpak` | 本仓库 `tools/decrypt.c` |
| `tools/metadata.c` | C | 解 header + 释放全部文件（`defs[4096]` 上限） | 本仓库 `tools/metadata.c` |
| `make-compat-overrides.py` | Python | 最小可用的 pak 读取器（XOR+记录遍历+按名取文件） | 本仓库 `scripts/make-compat-overrides.py:7-39` |
| `pkt` | Rust | 解包/打包/REPL/正则搜索 | https://github.com/axh-xecoy/pvz-pak-tool |
| `pvztoolkit` | C++ | PC 版综合修改器，含 PAK Archive Utility | https://github.com/lmintlcx/pvztoolkit |
| `unpak` / `pak` | C#? | 解包/打包 | https://github.com/Mzying2001/unpak 、 https://github.com/Mzying2001/pak |
| `pot`/`unpak` 系列 | 多 | 社区解包 | https://github.com/coder114514/pvz-pak-extract |

> `[已验证]` 我们自己实现只需要 60 行 Python（下面 §9.1 给了现成 lister）。

---

## 3. 资源加载全链路（这是所有方案的锚点）

### 3.1 启动顺序

| 步骤 | 代码 | 说明 |
|---|---|---|
| 1. 定资源目录 | `SexyAppBase.cpp:3320-3324` | `-resdir` 参数或可执行文件同目录；`SetResourceFolder()` |
| 2. 挂载 **唯一** 的 pak | `SexyAppBase.cpp:3326` `gPakInterface->AddPakFile(GetResourcePath("main.pak"));` | **硬编码只挂一个**，多 pak 必须改代码 |
| 3. 解析资源清单 | `LawnApp.cpp:1177` `ParseResourcesFile("properties/resources.xml")` | 注意：`SexyAppBase::LoadResourceManifest()`（`SexyAppBase.cpp:2967-2971`）**声明了但全仓库无人调用**，真实入口在 `LawnApp.cpp:1177` |
| 4. 加载分组 `Init` | `LawnApp.cpp:1183` `PvzpLoadResources("Init")` | 图片/字体真正 `ImageLib::GetImage` 的时机 |
| 5. 读取字符串 | `LawnApp.cpp:1640-1641` `Properties/LawnStrings.txt`、`ZombatarTOS.txt` | 注意大写 `Properties`（路径归一化大写，等价） |
| 6. 加载 properties（顺序敏感） | `LawnApp.cpp:1644-1646` `default.xml` → `Layout.xml` → `pvz-portable.xml` | `:1643` 注释明确"后加载者可覆盖前者 string 值"，这是**文本覆盖的既有先例** |

### 3.2 `FOpen` 的两种来源（决定性事实）

`[已验证]` `PakInterface::FOpen`（`PakInterface.cpp:215-258`）：

```cpp
PFILE* PakInterface::FOpen(const char* theFileName, const char* anAccess)
{
    if (/* access 是 r / rb / rt */) {
        std::string aKey = NormalizePakPath(theFileName);
        auto anItr = mPakRecordMap.find(aKey);
        if (anItr != mPakRecordMap.end()) {
            /* 命中 pak：返回 mRecord 指针，mFP = nullptr —— 散文件永远没机会 */
            return aPFP;                                  // :219-232
        }
    }
    /* 只有 pak 未命中才落盘 */
    if (资源目录非空 && 路径非绝对) aFP = fcaseopenat(resourceBase, theFileName, access);
    else                            aFP = fcaseopen(theFileName, access);   // :235-244
    ...
}
```

推论（`[已验证]`）：
- "同名散文件覆盖 pak 条目" **在正常读取路径上不可能发生**，Lead 初查结论正确。
- 但 **pak 不含该路径时，散文件可被正常加载**。这正是"清单重定向"方案成立的全部前提。
- 附注：`Definition.cpp:637-646` 的 `IsFileInPakFile()` 用 `pFile && !pFile->mFP` 判断"来自 pak"，可作为我们后续诊断的探针。

### 3.3 各类资源的具体来源

| 资源 | 加载器 | 名字/来源 | 证据 |
|---|---|---|---|
| 图片（绝大多数 UI/卡/背景） | `ResourceManager::DoLoadImage` → `GetSharedImage(mPath)` → `ImageLib::GetImage` | `properties/resources.xml` 里 `<Image id=... path=.../>`；路径 = `mDefaultPath + path` | `ResourceManager.cpp:172-211, 430-442, 678-712, 744-745`；`ImageLib.cpp:1126-1155` |
| 支持的图片格式 | `.png` / `.jpg` / `.gif` / `.tga`（仅此 4 种） | **没有 `.TEX`** | `ImageLib.cpp:1124-1131` |
| reanim 定义（XML→二进制） | `DefinitionLoadXML` → `DefinitionCompileAndLoad` | `reanim/<Name>.reanim`（表见 `Reanimator.cpp:46-189`） | `Reanimator.cpp:221-224, 1176-1206`；`Definition.cpp:373-376, 1290-1318` |
| reanim 定义的编译缓存 | `DefinitionReadCompiledFile` | **优先** `%APPDATA%/.../cache64/compiled/reanim/xxx.reanim.compiled`，其次相对路径 | `Definition.cpp:560-569, 578-590` |
| reanim 用图片 | `DefinitionLoadImage` | 先按 `IMAGE_*` 资源 id 找；否则按目录前缀映射试 `"" `、`particles/`、`reanim/`、`images/` | `Definition.cpp:172, 332-364` |
| particle | 同 reanim 机制 | `particles/<Name>.xml`（表见 `PvzpParticle.cpp:66+`） | `PvzpParticle.cpp:66-94`；`Definition.cpp:560-562` |
| 音效 | `SDLSoundManager` 逐后缀尝试 | `.wav/.mp3/.ogg/.au`（`SDLSoundManager.cpp:79,127-130`），路径来自 `resources.xml` 的 `<Sound>` | 同左 |
| 音乐 | `Music::LoadSong` | `sounds/mainmusic.mo3`、`sounds/ZombiesOnYourLawn.ogg` 等 | `Music.cpp:67-68, 164-179` |
| 字符串 | `PvzpStringListLoad` | `Properties/LawnStrings.txt`（**该文件确实在 main.pak 内**） | `LawnApp.cpp:1640`；`make-compat-overrides.py:35-39` |
| 字体 | `<Font path=.../>`（含 `!sys:` 系统字体） | `resources.xml` | `ResourceManager.cpp:377-428` |
| properties | `LoadProperties` | `default.xml`（必填）、`Layout.xml`、`pvz-portable.xml`、`partner.xml` | `SexyAppBase.cpp:2932-2965`；`LawnApp.cpp:1644-1646`；`SexyApp.cpp:114` |

### 3.4 `properties/` 目录的作用（一句话版）

`[已验证]` `properties/` = **纯数据/配置区**，与 `main.pak` 并列：`resources.xml` 是资源清单（id→路径+rows/cols+渲染属性），`default.xml`/`Layout.xml` 是字符串与布局常量，`pvz-portable.xml` 是本项目新增的**玩家侧覆盖文件**（`README.md:70-74` 由脚本生成），`LawnStrings.txt`/`ZombatarTOS.txt` 是文本。注意 pak 里**也**可能带同名 properties 文件（`LawnStrings.txt` 已证实），此时 pak 优先（§3.2），这对"改文本"是陷阱，对"新增清单文件"无影响。

### 3.5 三个必须知道的坑

1. `[已验证]` **编译缓存会让"改了 reanim XML 却不生效"**：release 构建 `aRequireCompiledUpToDate = false`（`Definition.cpp:1293-1300`），`DefinitionReadCompiledFile` 优先读 `cache64/` 缓存且**不比对 XML mtime**（`:583-622` 只比 schema hash）。→ 任何素材替换验收前，**先删 `%APPDATA%\io.github.wszqkzqk\PvZPortable\cache64\`**。
2. `[已验证]` **覆盖清单必须抄全 `rows/cols` 等属性**：`Image` 的 `mNumRows/mNumCols` 来自 XML（`ResourceManager.cpp:310-326, 744-745`），缺省是 `1×1`。用 1×1 去画 `cel=5` 的 `IMAGE_SEEDS` 会越界/错图。
3. `[已验证]` **图片按"路径字符串"缓存**：`DoLoadImage` 走 `gSexyAppBase->GetSharedImage(mPath)`（`ResourceManager.cpp:689`），所以重定向同时换了缓存 key；反过来，**同名路径的不同尺寸图**会命中旧缓存（同一进程内）。验收时重启进程。

---

## 4. 假设复核：「同名散文件覆盖 TV 版 pak」是否成立？

### 4.1 结论

**不成立**（`[已验证]`，见 §3.2）。用户的直觉来自"散文件优先"的一般印象，但本引擎的查找顺序是反的。

更关键的是：**即使它成立，对 TV 版也没用**——

- `[已验证]` TV 版不是 GOTY 的 pak 布局：TV 版是 Xbox 360 移植（§5.1），分辨率/宽高比/图集切法都不同；同名替换会得到"同名不同内容"的错位图（例如 `IMAGE_SEEDS` 的 cel 数、卡面比例、背景尺寸都变）。
- `[未验证]` TV 版是否存在 `main.pak` 这一容器都待定（可能是 APK `assets/` 下的 `.TEX`/XML 散装）。

### 4.2 "能覆盖"的三种**合法**情形（这是我们要用的）

| 情形 | 机制 | 代价 | 适用 |
|---|---|---|---|
| A. 路径不在 pak 中 | 改清单把 id 指到新路径（新路径 pak 里没有），散文件兜底命中 | 3~10 行代码 + 一张清单 | 图片/音效的**单条/批量**替换（首选） |
| B. 后挂载的 pak | `AddPakFile` 对重复 key 覆盖记录（`PakInterface.cpp:191-198`） | 1 行代码（`SexyAppBase.cpp:3326` 后） | 整套素材替换、大批量、不便逐条列 id |
| C. 新增 override 目录查找 | 改 `FOpen` 开头先查目录 | 改热路径 + 维护集合 | 不推荐（除需要"逐字节同名覆盖"） |

### 4.3 与 Lead 三条结论的逐条核实

| Lead 结论 | 核实结果 | 修正/补充 |
|---|---|---|
| ① `FOpen` 先查 `mPakRecordMap`，散文件只兜底 | ✅ **成立** | 复核代码 `PakInterface.cpp:215-233`（pak）vs `:235-257`（散文件）；另补一条：`IsFileInPakFile()` 用 `mFP == nullptr` 区分来源（`Definition.cpp:637-646`） |
| ② `ReparseResourcesFile` + `mAllowAlreadyDefinedResources` 可做"清单重定向" | ✅ **成立**，是推荐主线 | **一处修正**：入口不是 `SexyAppBase::LoadResourceManifest()` —— 该函数虽定义于 `SexyAppBase.cpp:2967-2971`，但**全仓库无调用**；真实入口是 `LawnApp.cpp:1177` 的 `ParseResourcesFile("properties/resources.xml")`，补丁要插在这里（且在 `PvzpLoadResources("Init")` 之前）。另补两个坑：覆盖条目必须照抄 `rows/cols`（`ResourceManager.cpp:310-326,744-745`），且覆盖不重登记 ResourceGroup（`:202-209` 重复时早退） |
| ③ 卡片不是独立文件：底框 = `IMAGE_SEEDS` cel，图标 = `IMAGE_PACKET_PLANTS` cel | ✅ **成立，且需加强** | 图标还有一条**更重要**的路径：多数植物的卡面图标是 **reanim 实时渲染**（`Plant.cpp:4160` `ReanimatorCache::DrawCachedPlant`），只有无 reanim 的才用图集 cel（`:4179`）；暗化时底框会被**二次绘制**（`SeedPacket.cpp:557`）。→ 单张全卡 PNG + `DrawSeedPacket` 钩子是唯一干净解法，详见 §7.3 |

---

## 5. 推荐落地方案（含伪代码）

### 5.1 方案 A：清单重定向（推荐主线，零侵入）

**原理**（`[已验证]`）：`ReparseResourcesFile()` 置 `mAllowAlreadyDefinedResources = true`（`ResourceManager.cpp:589-600`），`ParseCommonResource` 遇重复 id 时 `Fail()` 但保留错误标志（`:202-207`），`ParseImageResource`/`ParseSoundResource` 检测到该标志就用**新条目的 `mPath`/`mXMLAttributes` 覆盖已有资源对象**（`:264-280, 213-233`）。由于 `DoLoadImage` 是**加载时才读 `mPath`**（`:689`），在 `LawnApp.cpp:1177` 之后、`PvzpLoadResources("Init")` 之前插入重定向即可。

**补丁（`src/LawnApp.cpp`，`1177-1181` 之后插入 6 行）**：

```cpp
	if (!mResourceManager->ParseResourcesFile("properties/resources.xml"))
	{
		ShowResourceError(true);
		return;
	}

	// ===== MOD: 可选覆盖清单（mods/resources.override.xml） =====
	// 说明：路径走 p_fopen 归一化 → 相对资源目录、大小写不敏感。
	// 该文件由玩家/发行包自带，属于我们自己的文件（不含原版素材）。
	if (FileExists("mods/resources.override.xml"))
	{
		if (!mResourceManager->ReparseResourcesFile("mods/resources.override.xml"))
			PvzpLogLn("mods/resources.override.xml parse warning: {}", mResourceManager->GetErrorText());
	}
	// ===== /MOD =====
```

**覆盖清单骨架（`mods/resources.override.xml`）**：

```xml
<?xml version="1.0" encoding="UTF-8"?>
<ResourceManifest>
	<Resources id="ModOverride">
		<!-- 必须是“重复声明”的写法：id 与原始 resources.xml 完全一致 -->
		<!-- rows/cols 必须照抄原条目，否则会变成 1x1（ResourceManager.cpp:310-326,744-745） -->
		<Image id="IMAGE_SEEDS"        path="mods/hd/Seeds.png"        rows="1" cols="13"/>
		<Image id="IMAGE_PACKET_PLANTS" path="mods/hd/PacketPlants.png" rows="1" cols="13"/>
		<!-- 新增 id 也可以（全新资源，不覆盖任何东西），供绘制钩子使用 -->
		<Image id="IMAGE_MOD_CARD_1"   path="mods/hd/card_sunflower.png" rows="1" cols="1"/>
	</Resources>
</ResourceManifest>
```

**自动生成覆盖清单的脚本（`tools/gen-override-manifest.py` 伪代码，60 行内）**：

```python
# 输入：玩家自己的 properties/resources.xml（或 pak 内提取出的同名文件） + 我们的映射表 mods/map.csv
# 输出：mods/resources.override.xml（属性整体照抄，只改 path）
import xml.etree.ElementTree as ET
KEEP = ("id", "rows", "cols", "alphaimage", "alphacolor", "alphagrid",
        "variant", "anim", "framedelay", "begindelay", "enddelay",
        "perframedelay", "framemap", "nopal", "a4r4g4b4", "ddsurface",
        "nobits", "nobits3d", "nobits2d", "a8r8g8b8", "minsubdivide", "noalpha")
orig = {}   # id -> dict(attrs)
for e in ET.parse("properties/resources.xml").iter():
    if e.tag in ("Image", "Sound", "Font") and e.get("id"):
        orig[e.get("id")] = e
out = ['<?xml version="1.0" encoding="UTF-8"?>', '<ResourceManifest>', '<Resources id="ModOverride">']
for id_, newpath in load_map("mods/map.csv"):        # id, 新路径
    src = orig[id_]                                   # 必须存在，否则跳过并告警
    attrs = {k: v for k, v in src.attrib.items() if k in KEEP}
    attrs["path"] = newpath
    out.append("  <{0} {1}/>".format(src.tag, " ".join(f'{k}="{v}"' for k, v in attrs.items())))
out += ["</Resources>", "</ResourceManifest>"]
```

**注意点**：
- `[已验证]` `DoParseResources` 只接受 `<Resources id="...">` 区块内的 `Image/Sound/Font/SetDefaults`（`ResourceManager.cpp:516-553`），别写成 `<Images>`。
- `[已验证]` 覆盖**只更新 `mPath`/`mXMLAttributes`**，不重新登记 `mCurResGroupList`（`ResourceManager.cpp:202-209` 在重复时早退）→ 原来属于哪个 ResourceGroup 就还在哪个组，`LoadGroup` 行为不变。
- `[已验证]` 不要跨类型覆盖（Image→Sound），否则会生成一个新 Sound 而 Image 仍在。
- `[已验证]` 清单里的路径必须是**相对路径**（`FOpen` 只对非 rooted 路径做 `fcaseopenat`，`PakInterface.cpp:237-240`），且不要与 pak 内已有路径重名（否则命中 pak）。
- `[已验证]` `FileExists()` 也走 `p_fopen`（`SexyAppBase.cpp:1475-1509`），所以"pak 内有同名文件"时会误判为存在——本方案要求文件名带 `mods/` 前缀即可规避。
- `[已验证]` Android 上资源目录来自导入的资源包（`README.md:105-113`），需确认 `mods/` 目录随资源包一起落入资源目录（`SexyAppBase.cpp:3343-3350` 设置 `Android/data/.../files` 为 AppData，资源目录是另一个位置）——`[未验证]` 需要在真机确认 `GetResourceFolder()` 与 `mods/` 的相对关系，必要时用 `-resdir`。

### 5.2 方案 B：多 pak 优先级（推荐备选，1 行）

```cpp
	// src/SexyAppFramework/SexyAppBase.cpp:3326 之后
	gPakInterface->AddPakFile(GetResourcePath("main.pak"));
	// ===== MOD: 覆盖 pak，后挂载者优先（PakInterface.cpp:191-198 会重写重复 key 的记录） =====
	gPakInterface->AddPakFile(GetResourcePath("mods/override.pak")); // 不存在时返回 false，无副作用
```

**为什么"后挂载者优先"成立**（`[已验证]`，代码阅读）：`AddPakFile` 用 `mPakRecordMap.emplace(key, ...).first` 取到**已存在**的元素后，**无条件**重写 `mCollection/mFileName/mStartPos/mSize/mFileTime`（`PakInterface.cpp:192-198`），随后 `:205-209` 只给"属于新 collection"的记录补 `anOffset`。所以后挂载的 pak 会覆盖同名条目，且偏移计算正确。**建议补一个单测锁死该行为**（两个 3 文件的小 pak，验证后者生效）。

**代价/风险**：
- `[已验证]` 非 LOW_MEMORY 构建会把**整个 pak 读进内存**（`PakInterface.cpp:93-104`），多挂一个大 pak 会线性增加常驻内存；Android 低端机要评估。
- `[已验证]` 覆盖 pak 也要 `XOR 0xF7` + `magic 0xBAC04AC0` + `version 0`，否则 `AddPakFile` 直接返回 false（`:132-162`）——**调试时"没生效"多半是忘了 XOR**。
- `[已验证]` pak 内路径查表会**大写归一化**（`:75-78`），自建 pak 时文件名大小写不影响命中。
- `[已验证]` 覆盖 pak 自身会以 `MODS/OVERRIDE.PAK` 进入记录表（`:111-117`），之后 `p_fopen("mods/override.pak")` 会拿到 pak 记录而不是散文件——别再以该路径读文件。

### 5.3 方案 C：override 目录（不推荐，仅供完整性）

```cpp
// PakInterface::FOpen 开头（:218 之前）插入
if (读模式) {
    std::string aKey = NormalizePakPath(theFileName);
    if (gModOverrideSet.count(aKey) /* 预扫描 mods/override/ 得到 */) {
        FILE* aFP = fcaseopenat("mods/override", theFileName, anAccess); // 或拼相对路径
        if (aFP) return MakePFILEFromFP(aFP);   // mRecord=nullptr
    }
}
```

问题（`[已验证]`）：`FOpen` 是所有资源读取的单一入口（`p_fopen` 调用点 13 处，覆盖 ImageLib/XMLParser/Sound/Music/Definition），改它影响面大且每次读都要多一次集合查找；`IsFileInPakFile`（`Definition.cpp:637-646`）的语义会被污染（散文件会被判成"非 pak"）。**除非必须"逐字节同名覆盖"，否则不要选**。

### 5.4 三方案对比

| 维度 | A 清单重定向 | B 多 pak | C override 目录 |
|---|---|---|---|
| 改动量 | ~6 行 + 一张 XML | 1 行 | 改热路径 + 集合维护 |
| 粒度 | 单条 id（可按图覆盖） | 整个 pak 内所有同名条目 | 单文件 |
| 可逆性 | 删 XML 即回到原状 | 删 pak 即回原状 | 删目录即回原状 |
| 需要玩家提供 | 只有我们的 XML + 我们的图 | 需生成/下载 pak | 散文件目录 |
| 性能 | 启动时一次 parse | 常驻内存 ↑ | 每次 open +1 查找 |
| 与 pak 语义冲突 | 无 | 无 | 有（`IsFileInPakFile`） |
| **结论** | **推荐** | 大批量时推荐 | 不推荐 |

---

## 6. TV 版素材：到底是什么、能不能用

### 6.1 "TV 版"的确切所指（先钉死身份）

`[已验证]`（多页面交叉）：

- **官方 TV 版 = 渡维科技（Transmension）把 Xbox 360 版移植到 Android TV / 智能电视 / 机顶盒的版本**。社区改版沿用同族包名：`com.trans.pvz`（TV-1.1.1 系）、`com.trans.pvztv`（TV-1.1.5 系），存档在 `Android/data/<包名>/files/userdata`。
  - 来源：https://www.caimogu.cc/post/2248549.html （正文："主机游戏 XBOX360移植版本"；"存档文件位置已被修改为『Android/data/com.trans.pvztv/files/userdata』（这是 TV-1.1.5 触控版包名，TV-1.1.1 触控版包名则为 com.trans.pvz）"——**注：该页描述的是 TV 触控版包名，官方 TV 版本体包名未在本页直接给出，`[未验证]`**）
  - 来源：https://www.9k9k.com/shouyou/zwdzjsckb/ （Q1 正文："TV版作为主机 Xbox 360 版的移植……十卡槽、智慧树、对战/结盟模式，再加上高视野和宽屏体验"）
  - 来源：https://github.com/ZombieYetis/PlantsVsZombies-AndroidTV （README：基于植物大战僵尸 TV 版的改版；"本项目与渡维科技、宝开或艺电无关"；工程内 Java 包名为 `com.transmension.mobile`，`app/src/v115`、`app/src/w111` 对应 1.1.5 / 1.1.1 → `[已验证]` "Transmension = 渡维" 这条链）
- **社区所谓 "TV 触控版/TV 改版/TV Plus" ≠ 官方 TV 版**，是基于 TV-1.1.1/1.1.5 的民间改版：加触控、双人对战/结盟、Mod Menu、改贴图/音乐/机制。
  - 来源：https://dl.3dmgame.com/pc/146948.html （"由 B 站 UP 主'宫水一个半叶'基于官方 TV 版改编"）
  - 来源：https://www.caimogu.cc/post/2248549.html （"TV 改版往往会修改游戏贴图、游戏音乐和游戏机制"）
- **宽屏/16:9 + 高视野 + 10 卡槽**是 TV 版的核心差异（同一 9k9k Q1）；官方还"魔改"了冒险难度（1-7 出铁门等）。
- 逆向资料：https://github.com/WuDi-ZhanShen/PvZ-TV-Touch （反编译的 Java 层，仅 Java 非全量源码）；https://github.com/ZombieYetis/PlantsVsZombies-AndroidTV （GPL-3.0 的 native hook 工程，含 `PvZ/SexyAppFramework/*` 头文件 → 证明 **TV 版同样是 SexyAppFramework 引擎**）。

> `[已验证]` 由此得出一条重要判断：TV 版**不是** GOTY 的另一套贴图，而是**另一个平台派生版（Xbox 360）+ 另一套布局**。

### 6.2 TV 版资源容器的两种互斥证据（必须实测才能定）

| 假说 | 证据 | 等级 |
|---|---|---|
| H1：`*.TEX`（SexyAppFramework 纹理页图集） | 论坛帖标题：*"Plants VS. Zombies (Android TV China) \*.TEX (SEXYAppFramework TEXture)"* https://www.aluigi.zenhax.com/viewtopic.php?t=15065 （页面 403，仅取得标题） | `[未验证]` |
| H2：APK `assets/` 下散装 XML + 图片（有 `level.xml`、贴图可直接改） | 贴吧教程标题："【详解】PVZTV 修改中 level.xml 中的所有代码解析 & 修图解析" https://tieba.baidu.com/p/6531649644 ；"【TV修改教程】修改隐藏贴图方法全面公开！" https://tieba.baidu.com/p/6685916611 （两页均 403，仅取得标题） | `[未验证]` |

`[推测]` 二者可并存：Mobile 构建可能把大图打成 `.TEX` 图集、逻辑数据放 XML。**无论哪种，都与 GOTY 的 `main.pak`（PNG 散图 + PNG 图集）不同构。**

### 6.3 用 TV 素材的三条硬约束（为什么不能"直接搬"）

1. `[已验证]` **PvZ-Portable 只认 `.png/.jpg/.gif/.tga`**（`ImageLib.cpp:1124-1131`）。若 TV 版是 `.TEX`，必须写转码器（`.TEX` → PNG，含调色板/压缩方式/预乘 alpha），工作量与风险都不小。
2. `[已验证]` **画布是固定 800×600、绝对坐标**（`GameConstants.h:28-29`；界面里到处是 `BOARD_WIDTH/2` 之类硬编码，见 `AlmanacDialog.cpp:49,260`、`AwardScreen.cpp:269-422`）。TV 版是 16:9 宽屏 → 背景、种子栏、菜单、对话框的**尺寸和锚点全军覆没**，不是"换图"能解决的。`README.md:114` 也明确 Android 版保留 4:3。
3. `[未验证]` **命名对应关系未知**：TV 版为 X360 派生，资源 id（`IMAGE_*`）是否与 GOTY 完全一致、cel 顺序是否一致、`IMAGE_SEEDS` 有几列，都没有公开确认。若不一致，覆盖表要逐张手工映射，成本陡增。

### 6.4 宽屏 UI 由哪些图组成（`[推测]`，附实测清单）

按 GOTY 版结构与 PvZ-Portable 的 id 命名推断，TV 版宽屏 UI 大致由这些独立图/图集组成（**每一项都要在合法 APK 上核对**）：

| 组成 | GOTY 对应 id（供对照） | PvZ-Portable 使用处 |
|---|---|---|
| 主菜单背景 | `IMAGE_TITLESCREEN` / `IMAGE_BACKGROUND1..6` | `CreditScreen.cpp:890-938` 等 |
| 卡槽/种子栏底 | `IMAGE_SEEDBANK` / `IMAGE_SEEDS`（卡底 cel） | `SeedPacket.cpp:321,557` |
| 卡片图标图集 | `IMAGE_PACKET_PLANTS` | `SeedPacket.cpp:213` |
| 卡槽放大版 | `IMAGE_SEEDPACKET_LARGER` | `SeedPacket.cpp:317` |
| 选卡遮罩/剪影/闪光 | `IMAGE_SEEDPACKETSILHOUETTE`、`IMAGE_SEEDPACKETFLASH` | `SeedChooserScreen.cpp:372,383`；`StoreScreen.cpp:446` |
| 关卡背景/草坪 | `IMAGE_BACKGROUND*`、`IMAGE_POOL` 等 | `Board`/`PoolEffect.cpp:150` |
| 对话框/按钮 | `IMAGE_DIALOG_*`、`IMAGE_BUTTON_*` | 各 Widget |
| 字体 | `FONT_*`（位图字体 + `fonts/*.txt` 描述） | `ImageFont.cpp:1061` |

> 结论：**"宽屏 UI" 不是一张图，而是一整套布局 + 一批独立图 + 图集 cel 顺序**。只换图不改布局 = 必错位。

### 6.5 解包/查看 TV 版的工具链（合法前提：只用自己拥有的 APK）

| 工具 | 用途 | URL |
|---|---|---|
| `pvztoolkit` | PC 版 PAK 解包/改图 | https://github.com/lmintlcx/pvztoolkit |
| `pvz-pak-tool`（`pkt`） | 解包/打包/REPL/正则筛文件 | https://github.com/axh-xecoy/pvz-pak-tool |
| `unpak` / `pak` | 解包/打包 | https://github.com/Mzying2001/unpak |
| PvZ Studio 2022 | 中文社区 GUI 解包（闭源） | https://tieba.baidu.com/p/7689253008 （发布帖，403） |
| PvZ-TV-Touch | TV 版 Java 层反编译 | https://github.com/WuDi-ZhanShen/PvZ-TV-Touch |
| AndroidTV（ZombieYetis） | TV 版 native hook / 改版骨架（GPL-3.0） | https://github.com/ZombieYetis/PlantsVsZombies-AndroidTV |
| `ec50n9/pvz2godot` | PvZ1 资源→Godot 完整管线（reanim 解析可参考） | https://github.com/ec50n9/pvz2godot |

**TV 版格式实测步骤（10 分钟，零下载）**：

```powershell
# 用你自己合法拥有的 APK；不要上传/分享
unzip -l .\PvZ-TV.apk | Select-String -Pattern "assets/" | Select-Object -First 80
# 关注：assets/ 下是 main.pak？*.tex？*.xml？*.png？目录名（images/reanim/compressed/）
```
判定表：出现 `main.pak` → 按 §2 解包；出现 `*.tex` → 需写 `.TEX` 转码器（先去 zenhax 帖找现成脚本）；出现 `*.xml + *.png` → 直接可用（但仍受 §6.3 布局约束）。

### 6.6.1 compiled reanim 已可解析（2026-11-19 更新）

上文 §6.2/§6.3 曾把 `compiled/*.compiled` 当成"只能读、不能复用定义"的二进制缓存，前提是**只考虑 PvZ-Portable 的读取器**。
实际按字节试探后发现：外层 `[u32 0xDEADFED4][u32 解压大小][zlib]` + 内层 32 位 ARM 原生布局
（track 结构 20 B、transform 结构 48 B、每 transform 6 个 length-prefixed string）可以完整走通，
判据是"解析消耗的字节数 = 解压大小"（`mainmenu.reanim.compiled` = 7,995,957 B）。

这直接解决了 **RW-2**（"TV 主菜单 animation 不能直接用"）：
`tools/tv-reanim-decode.py` 还原 232 条轨道 × 477 帧，`tools/x360-menu-bake.py` 据此烘出 Xbox 360 版主菜单的
1280×720 背景与 8 个按钮的 idle/selected/pressed 原画，坐标来自 reanim 本身而非截图目测。
细节见 `docs/08-rewrite-plan.md` §4.6。

### 6.6 TV 部分的结论

`[推测]` **把"以 TV 版素材/界面为主"作为一期目标不现实**。现实目标应为：
- **TV 版只做"设计参考"**：宽屏构图、10 卡槽排布、菜单留白、配色；
- **素材自绘/重制**（我们自己的版权），或先用 GOTY 原图做布局验证；
- 若二期仍要 TV 素材，先完成 §6.5 的格式判定，再评估转码器工作量（`.TEX` 情况预计 3~5 人日 + 每图集逐张核对）。

---

## 7. HD 卡片：能不能提取、能不能用、怎么验证

### 7.1 卡片不是独立文件（这是最硬的约束）

`[已验证]` 一张卡是**代码合成**出来的（`DrawSeedPacket`，`SeedPacket.cpp:286-604`）：

| 图层 | 来源 | 证据 |
|---|---|---|
| 卡底框 | `IMAGE_SEEDS` 的 cel，索引 `aPacketBackground` ∈ {0..8}（模仿者 0、升级卡 1、普通 2、beghouled 3/4、slot machine 5/6、zombiquarium 7/8） | `SeedPacket.cpp:305-322` |
| 卡底（暗化重绘） | 同一 cel + `ClipRect` 上半部 + 灰化 | `SeedPacket.cpp:550-562` |
| 植物图标（少数种类） | `IMAGE_PACKET_PLANTS` 的固定 cel 0..12（土豆雷/大嘴花/魅惑菇/高坚果/三叶草/南瓜/双子/玉米炮/投手系列…） | `SeedPacket.cpp:225-276` |
| 植物图标（其余） | **reanim 实时渲染** → `ReanimatorCache::DrawCachedPlant`；无 reanim 的才用 `Plant::GetImage()` 的 cel | `SeedPacket.cpp:277-283`；`Plant.cpp:4152-4180`（`:4160` reanim、`:4179` image） |
| 费用数字 | 字体绘制，随价格/加速定价变化 | `SeedPacket.cpp:564-604` |
| 冷却灰化/闪光 | `SetColorizeImages` + 暗化遮挡层；就绪闪光 `FlashIfReady` 播放 `PARTICLE_SEED_PACKET_FLASH` | `SeedPacket.cpp:294-303`；`SeedPacket.cpp:109-133`；`PvzpParticle.cpp:90` |

→ `[已验证]` **"HD 卡片 = 覆盖 `IMAGE_SEEDS`/`IMAGE_PACKET_PLANTS` 的某张图"这个想法不成立**：图标是运行时渲染的，不是图集里的 cel；同名文件覆盖更不可能（§4）。

### 7.2 HD 卡片素材：存在、被提取过、但不可分发

- `[已验证]` 社区存在成熟 HD 工程：https://github.com/nasiftanjim/PVZHD （README："This mod changes almost every asset to match PvZ HD. Bringing the experience of PvZ HD on your PC!"），依赖 `BULL3TB0T/PvZ-Quality-Enhanced-Wide`（https://github.com/BULL3TB0T/PvZ-Quality-Enhanced-Wide）。
- `[未验证]` **具体分辨率**：PvZ HD 是 iPad 版（1024×768 级别画布），卡面按 2× 重制更合理（GOTY 卡底 cel 约 50×70 逻辑尺寸，见 `GameConstants.h:43-44` 的 `SEED_PACKET_WIDTH=50 / HEIGHT=70`）。需在合法 HD 资源上实测 `Seeds.png` / `PacketPlants.png` 的像素尺寸。
- `[已验证]` **不可随包分发**：PVZHD 内是 EA/PopCap 美术的放大/重制版（衍生作品），不能进我们的仓库，也不能放进 Release。

### 7.3 单张替换实现方案（覆盖表 + 绘制钩子 + 缺省回退）

**数据结构**：`SeedType → 全卡 PNG 资源 id`，用「新增长 id」而不是覆盖原图集（原图集继续服务未覆盖的卡）。

```
mods/cards.map                  # 一行一张：种子类型, 资源 id, 对齐偏移(可选)
1,IMAGE_MOD_CARD_SUNFLOWER,0,0
2,IMAGE_MOD_CARD_PEASHOOTER,0,0
...
```

**资源侧**（走 §5.1 的 override 清单，新增 id，不覆盖）：

```xml
<Image id="IMAGE_MOD_CARD_SUNFLOWER" path="mods/cards/card_1.png" rows="1" cols="1"/>
```

**绘制钩子（`src/Lawn/SeedPacket.cpp`，`DrawSeedPacket` 开头）**：

```cpp
// ===== MOD: HD 卡片覆盖表（全卡贴图），缺省回退原逻辑 =====
Image* ModCardImage(SeedType theSeedType, SeedType theImitaterType);  // 自己实现，内部查表
// ...
void DrawSeedPacket(Graphics* g, float x, float y, SeedType theSeedType, SeedType theImitaterType,
                    float thePercentDark, int theGrayness, bool theDrawCost, bool theUseCurrentCost)
{
    if (Image* aCard = ModCardImage(theSeedType, theImitaterType))
    {
        // 1) 原逻辑的灰化/颜色化状态已经设好，直接画会一起被 colorize → 冷却表现自动保留
        PvzpDrawImageScaledF(g, aCard, x, y, g->mScaleX, g->mScaleY);
        // 2) 暗化不再需要 ClipRect + 重绘底框：改用半透明遮罩，避免重复画图标
        if (thePercentDark > 0.0f)
        {
            g->SetColor(Color(0, 0, 0, FloatRoundToInt(160 * thePercentDark)));
            g->FillRect(x, y, SEED_PACKET_WIDTH * g->mScaleX,
                        (68.0f * thePercentDark + 2) * g->mScaleY);
            g->SetColor(Color::White);
        }
        // 3) 费用数字仍走原逻辑（复制 :564-604 的绘制代码，或抽出 helper 复用）
        ModDrawSeedPacketCost(g, x, y, theSeedType, theImitaterType, theUseCurrentCost);
        return;   // 跳过 IMAGE_SEEDS / IMAGE_PACKET_PLANTS / reanim 绘制
    }
    // ... 原实现 ...
}
```

**关键实现细节（都能从现有代码直接复用）**：
- `[已验证]` 所有卡面绘制入口都收敛到 `DrawSeedPacket`：`SeedChooserScreen.cpp:367,406,417`、`StoreScreen.cpp:404`、`SeedPacket.cpp:628-629,682` → **钩一个函数即可覆盖全场景**（种子栏、选卡、商店、僵尸卡）。
- `[已验证]` `theGrayness != 255` 时上游已 `SetColorizeImages(true)` + `SetColor(gray,gray,gray)`（`SeedPacket.cpp:294-303`），全卡 PNG 会跟着变灰 → 冷却/不可用表现**无需额外实现**。
- `[已验证]` 缩放：`g->mScaleX > 1` 时原逻辑切到 `IMAGE_SEEDPACKET_LARGER`（`:315-318`）→ 我们的全覆盖方案天然没有这个分支问题（但需提供 2× 资产或依赖缩放绘制）。
- `[已验证]` 模仿者卡：`theSeedType == SEED_IMITATER` 时图标是"被模仿植物 + `FilterEffectGetImage` 洗白滤镜"（`SeedPacket.cpp:215-223`）；**首版直接回退原逻辑**，避免滤镜叠加问题。
- `[未验证]` **绘制顺序陷阱**：全卡 PNG 若不透明，会遮住原底框边缘的阴影/描边；建议卡面 PNG 自带 1~2 px 透明边或按 `x-1, y-1` 偏移绘制，逐张对齐后再固化偏移（覆盖表里留 `offsetX/offsetY`）。

### 7.4 A/B 验证 checklist（可操作，逐张过）

**准备**

- [ ] 清缓存：删除 `%APPDATA%\io.github.wszqkzqk\PvZPortable\cache64\`（§3.5-1）
- [ ] 备份：`mods/` 目录整体可删；`resources.override.xml` 可单独删 → 回退零成本
- [ ] 固定环境：同一窗口尺寸、同一关卡（建议 Adventure 1-1 或 Zen Garden）、关闭动态分辨率/缩放
- [ ] 用固定随机种子/同一存档（README:97 `userdata/` 存档可复制）保证卡序一致

**每张卡的 6 项判定**

| # | 检查项 | 通过标准 | 怎么测 |
|---|---|---|---|
| 1 | 尺寸/比例 | 卡面内容在 50×70 安全区内，四边透明留白 ≤ 2 px 且四边一致 | 截图裁切量像素 |
| 2 | 对齐 | 与相邻未替换卡的底框边缘 X/Y 偏差 ≤ 1 px | 放大 8× 叠图对比 |
| 3 | 色温/饱和度 | 与同屏 `IMAGE_SEEDS` 底框相比，主色相偏移 ≤ 5°、平均饱和度差 ≤ 8% | 取卡面主色与底框主色做 HSV 对比 |
| 4 | 明度/对比 | 卡面平均亮度与同屏其他卡差 ≤ 10/255；无"发灰"或"过曝" | 直方图均值/标准差 |
| 5 | 风格一致性 | 描边粗细、发光/高光方向、噪点质感与原图同源（放大 400% 目视 + 边缘梯度方向） | 目视 + 边缘检测对比 |
| 6 | 状态齐全 | 正常/冷却灰化/不可用/闪光/费用文本（含 `cost+` 加速定价）5 种状态下都不破图 | 逐状态截图（选卡界面可一次看全） |

**客观"风格不搭"判据（任一条即判不搭，退回重做）**
- 卡面自绘描边 ≥ 2× 原版粗细，或完全没有原版的深色轮廓；
- 高光方向与阳光/阴影方向相反（原版统一"左上打光"）；
- 使用了原版不存在的渐变/投影强度（原版是硬边 + 少量内阴影）；
- 图标占卡比例与同批卡相差 > 5%；
- 出现抗锯齿软边而原版是像素硬边（或反之）；
- 颜色超出 GOTY 调色板（可用 20 张原卡取样聚类作参考）。

**回归范围**：`DrawSeedPacket` 改动会影响 4 个场景 + 5 种状态，验收必须覆盖：种子栏、选卡界面、商店卡、僵尸/小游戏卡（beghouled/slot machine/zombiquarium 走的是特殊 cel 0/1/3-8，见 `SeedPacket.cpp:305-313`）。

### 7.5 退路（HD 不可用时）

1. `[已验证]` **不做 HD，只做 UI 换肤**：只替换 `IMAGE_SEEDS` 底框、背景、菜单（这些是真正的独立图，方案 A 直接搞定）。
2. `[推测]` **自绘 HD 卡**（我们自己的版权）：按 §7.4 的判据绘制，唯一成本是美术工时；技术侧已有覆盖表。
3. `[已验证]` **不引入社区 HD 包**（PVZHD/PVZ2PAK 等）——版权不允许，见 §8。

---

## 8. 版权与分发（直接可执行的边界）

### 8.1 LGPL-3.0-or-later 对我们的具体义务（`[已验证]` 依据本仓库 `LICENSE`）

| 义务 | 内容 | 依据 |
|---|---|---|
| 提供源码 | 分发二进制时必须提供**完整对应源码**（含我们的修改），可放同一服务器/书面承诺 | LGPL-3.0 §4/§5；`LICENSE` |
| 附许可全文 | 必须随分发附带 LGPL-3.0 与 GPL-3.0 全文 | `LICENSE:79-127` 的 §4(b) 要求 "a copy of the GNU GPL and this license document" |
| 显著声明 | 说明使用了该库、按 LGPL 授权、提供获取源码的方式 | §4(a) |
| **可重链接权** | 必须让用户能把我们的程序与**修改后的库**重新组合/重链接：用**共享库**链接（4d1），或提供 **Minimal Corresponding Source + 应用目标码**（4d0） | `LICENSE:79-123`（4d0/4d1 原文） |
| 安装信息 | **仅当** GPLv3 §6 适用（"User Product"）时，须提供安装/替换信息；手机、电视、机顶盒属于 User Product 的风险较高 | `LICENSE:116-127`（4e） |
| 修改声明 | 我们自己的修改要显著标注"已修改"及日期 | GPLv3 §5 |
| 不得加限制 | 不得对接收者行使 LGPL 权利附加额外限制（EULA/DRM 条款要小心） | LGPL §( ) / GPLv3 §10 |

`[已验证]` 外加 **PopCap 框架许可**（`src/SexyAppFramework/LICENSE`）：
1. 二进制/源码分发必须附该许可全文（`:8`）；
2. 终端用户文档必须出现原句：*"This product includes portions of the PopCap Games Framework, © 2005-2009 PopCap Games, Inc. All rights reserved. (http://popcapframework.sourceforge.net/)."*（`:10-14`）；
3. **产品名不得出现 PopCap / PopCap Games / logo，也不得暗示背书**（`:16-18`）；
4. 违约自动终止授权（`:20`）。
`[已验证]` 本仓库 104 个文件是 `LGPL-3.0-or-later AND LicenseRef-PopCap` → **两个许可的义务同时成立**，不能只贴 LGPL。

`[推测]`（需法务确认）实操建议：**优先动态链接/共享库**（4d1）以免除"提供目标码"；Android/iOS 若必须静态链接，则准备好 `.o` 或完整源码 + 构建脚本 + 明确的"可重链接"说明；不建议锁定 bootloader/签名校验，以免触发 §4(e)。

### 8.2 素材：谁能打包、谁不能

| 文件/素材 | 能否随包分发 | 说明 |
|---|---|---|
| 我们的 C/C++ 代码、脚本、文档 | ✅ | LGPL-3.0-or-later（+ PopCap 许可声明） |
| 我们**原创**的美术/音效/字体 | ✅ | 建议明确许可（CC BY 4.0 / CC0），并在 `CREDITS.md` 记录作者与生成方式 |
| 我们自己的 `mods/resources.override.xml`、清单、构建脚本 | ✅ | 只是"索引"，不含原版像素 |
| `main.pak`、`properties/`（GOTY 原版） | ❌ | EA/PopCap 版权，玩家自备（`README.md:16,64`） |
| 任何从原版提取/放大/重绘/转码的图（含 HD 材质包） | ❌ | 衍生作品；"社区免费"不等于授权 |
| TV 版 APK / TV 版 assets / TV 改版贴图 | ❌ | 渡维 + EA/PopCap 权利；TV 改版作者也无权转授权 |
| 游戏内截图（宣传用） | ⚠️ | 用于说明/评论通常可接受；**不要**用作商店页主视觉或暗示官方授权；发布页建议只放自绘 UI 或纯代码截图 |
| 我们重绘的 UI（从零画，不描摹原图） | ✅ | 需在文档声明"独立创作，未使用原版素材" |

> `[已验证]` 一句话：**仓库/Release 里只放代码 + 我们自己创作的素材；原版素材永远走"玩家自备"。**

### 8.3 "用玩家的合法文件运行"三平台落地

| 平台 | 落地方式 | 证据/风险 |
|---|---|---|
| Windows | `main.pak` + `properties/` 放可执行文件同目录；或 `-resdir <path>` 指向玩家自己的安装目录（可与官方 GOTY 共存） | `README.md:89,170`；`SexyAppBase.cpp:3320-3326` |
| Android | 首次启动进入资源导入界面，玩家从 SAF 选择 ZIP（含 `main.pak`+`properties/`）或目录；数据落在 `Android/data/io.github.wszqkzqk.pvzportable/files/`；长按图标 → Manage Data 可重导入 | `README.md:101-114`；`SexyAppBase.cpp:2989-2993` |
| 鸿蒙（HarmonyOS NEXT） | `[未验证]` 无官方支持。两条路：① 通过兼容层（如卓易通）跑 Android APK；② 原生 NDK/ArkTS 移植（SDL3 视鸿蒙支持情况）。素材一律"玩家自备 + 应用沙箱内导入"（走系统文件选择器读 ZIP，解到 `filesDir`，再 `-resdir` 指过去） | `[推测]`；需在真机确认 SDL3 的 HarmonyOS 后端可用性 |
| iOS | Files/iTunes 拷入 Documents 目录（`README.md:116-121`） | 可作为"沙箱内自备素材"的参考实现 |

**通用原则**：我们的发行包 = 程序 + 覆盖层 + 我们自己创作的素材；程序启动时若找不到 `main.pak`/`properties/`，走既有 `ShowResourceError()` 引导（`SexyAppBase.cpp:2973-3003`），文案改成"请提供你合法拥有的 GOTY 素材（或 TV 版素材，若你有）"。

### 8.4 署名与免责声明模板（可直接用）

```markdown
## 版权与素材声明 / Copyright & Assets Notice

本项目的**源代码**以 GNU Lesser General Public License v3.0 or later（LGPL-3.0-or-later）授权。
本项目的**原创美术/音效**由本项目作者创作，按 CC BY 4.0 授权（逐项见 CREDITS.md）。

This product includes portions of the PopCap Games Framework,
© 2005-2009 PopCap Games, Inc. All rights reserved.
(http://popcapframework.sourceforge.net/).

本项目**不包含**任何 PopCap Games / Electronic Arts 的素材（图形、音频、字体、文本）。
游玩所需的 `main.pak` 与 `properties/` 请自备，来源须为你合法拥有的
*Plants vs. Zombies: GOTY Edition*（Steam / EA 商店）。
本项目不含、也不分发 TV 版（渡维科技移植版）的任何资源。

*Plants vs. Zombies* 及其全部原作素材的著作权归 PopCap Games / Electronic Arts 所有。
本项目与 PopCap Games、Electronic Arts、渡维科技均无关联，未获其授权或背书。
本项目为非商业、教育目的的技术研究（跨平台移植与引擎现代化），
名称中不含 "PopCap"/"PopCap Games"，亦不使用其 logo。

第三方素材来源与非官方声明详见 NOTICE.md / CREDITS.md。
```

`[已验证]` 命名红线：`src/SexyAppFramework/LICENSE:16-18` 明确"PopCap 不得出现在产品名中" → 项目/Release/APK 的显示名**不能**叫 "PopCap …"，也不要用 PopCap logo。

---

## 9. 推荐路线与验收

### 9.1 分阶段路线

| 阶段 | 内容 | 产出 | 验收 |
|---|---|---|---|
| **P0** | 落"清单重定向"覆盖层（§5.1，6 行）+ 覆盖清单生成脚本 + 单测（两个小 pak 验证 B 方案） | `mods/` 约定 + 补丁 + 脚本 | 放一张自绘 50×70 图，替换 `IMAGE_SEEDS` 卡底能正确显示且可一键回退 |
| **P1** | 素材清单：按 TV 版**布局**设计我们自己的 UI；逐 id 决定"保留 GOTY / 自绘替换" | `assets-plan.csv`（id → 来源：GOTY/自绘/TV 参考） | 清单覆盖全部 `IMAGE_*`，无遗漏；每组有截图对比 |
| **P2** | HD 卡试点 3 张（向日葵/豌豆/坚果）+ 绘制钩子 + A/B 流程 | 钩子补丁 + 3 张自绘/授权卡 + 对比图 | §7.4 的 6 项判定全过；5 种状态无破图 |
| **P2.5** | 若 HD 卡判不搭 → 退化为 UI 换肤（卡底/背景/菜单） | 换肤包 | 视觉一致 + 无版权素材 |
| **P3（可选）** | TV 素材转码可行性验证（§6.5）：先判定 `.TEX`/XML，再评估转码器 | 结论报告 | 能稳定解出 ≥1 张图并正确显示在 PvZ-Portable 中 |

### 9.2 风险清单

| 风险 | 等级 | 缓解 |
|---|---|---|
| TV 素材是 `.TEX`，需自写转码器 | 高 | 先做 §6.5 实测再决定是否投入；P3 前不动手 |
| TV 版 16:9 布局与 800×600 冲突 | 高 | TV 只作设计参考；自绘按 4:3 重排 |
| 覆盖清单 `rows/cols` 漏抄 → 越界/错图 | 中 | 用生成脚本从原 XML 抄属性（§5.1） |
| `cache64` 缓存导致"改了没生效" | 中 | 验收脚本第一步删缓存（§3.5-1） |
| HD 素材版权侵权 | **高** | 禁止引入 PVZHD/任何提取包；只允许自绘/明确授权素材 |
| LGPL 静态链接 + 安装信息义务 | 中 | 优先共享库；否则备好可重链接材料（§8.1） |
| 产品名含 PopCap / 暗示背书 | 中 | 命名审查 + 免责声明模板（§8.4） |
| 多 pak 内存占用 | 低 | 只在必要时机挂载；LOW_MEMORY 构建按需 |

### 9.3 待办实测清单（交给下一棒）

1. `[未验证]` 用合法 GOTY 包跑 §9.4 的 lister，确认 `properties/*` 是否在 pak 内（决定"改文本"要不要走 pak 覆盖）。
2. `[未验证]` 用合法 TV 版 APK 跑 §6.5，判定资源容器（`main.pak` / `.TEX` / XML+PNG）。
3. `[未验证]` 实测 HD 版 `Seeds.png`/`PacketPlants.png` 尺寸与 cel 数，判断 2× 是否成立。
4. `[未验证]` Android 上 `mods/` 目录相对 `GetResourceFolder()` 的落点（决定 A 方案在安卓的路径写法）。
5. `[未验证]` HarmonyOS 上 SDL3 后端可用性（决定鸿蒙是走兼容层还是原生移植）。

### 9.4 附录：验证命令

**A. pak 列表器（Python，只读，不导出素材本体）**

```python
#!/usr/bin/env python3
# usage: python pak-list.py main.pak [filter]
import sys, struct
def rd(f, n):
    d = f.read(n)
    if len(d) != n: raise SystemExit("unexpected EOF")
    return bytes(b ^ 0xF7 for b in d)
pak, flt = sys.argv[1], (sys.argv[2].lower() if len(sys.argv) > 2 else "")
with open(pak, "rb") as f:
    if rd(f, 4) != b"\xc0\x4a\xc0\xba": raise SystemExit("bad magic")
    ver = struct.unpack("<I", rd(f, 4))[0]
    print("version =", ver)
    off, recs = 0, []
    while True:
        flags = rd(f, 1)[0]
        if flags & 0x80: break
        nw = rd(f, 1)[0]; name = rd(f, nw).decode("utf-8", "replace")
        size = struct.unpack("<i", rd(f, 4))[0]; rd(f, 8)   # filetime
        key = name.replace("\\", "/")
        recs.append((key, off, size)); off += size
    data0 = f.tell()
print(f"{len(recs)} entries, data starts at {data0}")
for k, o, s in recs:
    if flt in k.lower(): print(f"{o:>10} {s:>9}  {k}")
```

**B. 一键回退检查**

```powershell
# 覆盖层是否生效：删除 mods/ 后行为应与基线完全一致
Rename-Item .\mods .\mods.off
.\pvz-portable.exe            # 应回到原版表现
Rename-Item .\mods.off .\mods
```

**C. 缓存清理（每次改 reanim/资源前）**

```powershell
Remove-Item "$env:APPDATA\io.github.wszqkzqk\PvZPortable\cache64" -Recurse -Force -ErrorAction SilentlyContinue
```

**D. 启动日志（PVZ_DEBUG 构建）**

```
%APPDATA%\io.github.wszqkzqk\PvZPortable\userdata\log.txt   # LawnApp.cpp:1170-1174（仅 PVZ_DEBUG）
```
看 `LOADING:Long reanim ...` / `compile ... ms` 判断有没有命中编译缓存（`Reanimator.cpp:1206`、`Definition.cpp:1309`）。

### 9.5 附录：URL 汇总

| 主题 | URL | 等级 |
|---|---|---|
| 官方 TV 版身份（X360 移植/包名/版本） | https://www.caimogu.cc/post/2248549.html | `[已验证]` |
| TV 版特性（宽屏/十卡槽/对战） | https://www.9k9k.com/shouyou/zwdzjsckb/ | `[已验证]` |
| TV 触控版（民间改版，UP 主"宫水一个半叶"） | https://dl.3dmgame.com/pc/146948.html | `[已验证]` |
| TV 版改版工程（渡维声明） | https://github.com/ZombieYetis/PlantsVsZombies-AndroidTV | `[已验证]` |
| TV 版 Java 层反编译 | https://github.com/WuDi-ZhanShen/PvZ-TV-Touch | `[已验证]` |
| TV 版资源格式（`.TEX`） | https://www.aluigi.zenhax.com/viewtopic.php?t=15065 | `[未验证]`（403，仅标题） |
| TV 版修改教程（level.xml/修图） | https://tieba.baidu.com/p/6531649644 、 https://tieba.baidu.com/p/6685916611 | `[未验证]`（403，仅标题） |
| TV 版简述 | https://tieba.baidu.com/p/5879837559 | `[未验证]`（403） |
| PvZ Studio 2022（解包 GUI） | https://tieba.baidu.com/p/7689253008 | `[未验证]`（403） |
| PAK 工具（Rust） | https://github.com/axh-xecoy/pvz-pak-tool | `[已验证]` |
| PAK 工具（综合修改器） | https://github.com/lmintlcx/pvztoolkit | `[已验证]` |
| 解包/打包 | https://github.com/Mzying2001/unpak | `[已验证]`（仓库存在） |
| 资源→Godot 管线 | https://github.com/ec50n9/pvz2godot | `[已验证]`（仓库存在） |
| HD 素材工程（**不可引入**） | https://github.com/nasiftanjim/PVZHD | `[已验证]` |
| HD 工程上游（QoL/Wide） | https://github.com/BULL3TB0T/PvZ-Quality-Enhanced-Wide | `[已验证]` |
| LGPL-3.0 官方文本 | https://www.gnu.org/licenses/lgpl-3.0.html | `[已验证]`（本仓库 `LICENSE` 同文） |
| GPL-3.0 官方文本 | https://www.gnu.org/licenses/gpl-3.0.html | `[已验证]`（本仓库 `COPYING` 同文） |

---

## 10. 术语表

- **pak**：PopCap SexyAppFramework 的资源归档（`main.pak`），XOR 0xF7 混淆，见 §2。
- **cel**：图集里的一格（`PvzpDrawImageCelScaledF(img, x, y, ceilCol, celRow, ...)`，`PvzpCommon.cpp:736`）。
- **reanim**：PopCap 的骨骼/关键帧动画定义（XML），运行时编译为二进制定义并缓存。
- **compiled cache**：`cache64/compiled/<原路径>.compiled`（`Definition.cpp:560-569`），zlib 压缩 + 结构 CRC。
- **resources.xml**：资源 id → 路径/rows/cols 的清单（`properties/resources.xml`）。
- **override 清单**：本方案新增的 `mods/resources.override.xml`，用"重复声明 id"改写路径（§5.1）。
- **TV 版**：渡维科技基于 Xbox 360 移植的安卓 TV/机顶盒版（`com.trans.pvz` / `com.trans.pvztv`），§6.1。
