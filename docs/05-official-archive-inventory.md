# 05 官方素材归档盘点 + 实机运行验证（F0）

> 生成：2026-11-19 · 对象：`D:\PvZModified\officialArchive\`（用户提供的正版素材，**不入库、不分发**）
> 结论标记：**[已验证]** 实际执行/截图 · **[未验证]** 有依据未实测

---

## 0. 三句话结论

1. **中文年度加强版（GOTY 中文）可以直接跑通我们的 Windows 构建**：用它的 `main.pak` 启动，已经进到**中文主界面**（冒险/迷你/益智/生存石碑 + 僵尸大头贴），不是 FATAL。**[已验证，截图 `build/logs/screen-cn-title-20261119-004804.png`]**
2. **TV 版素材不是 `.TEX`，而是和 GOTY 同构的散装资源树**（3943 张 png/jpg + resources.xml + reanim + particles + 中文 LawnStrings）——**背景/面板/图标可直接当图片用**；但主菜单本身是 **reanim 场景**（`mainmenu.reanim` + 252 张分层 PNG），需要提取布局；且它是一套"老/改版 id"清单，缺 300 个我们引擎要的资源 id，**不能整树替换**。正确用法是"挑图给自研前端用"（与 `03-frontend-rewrite.md` 的 C 档一致），档位 **B（背景 A / 主菜单 B1 / 按钮 disabled B2）**，F0.5 约 2-3 人日。**[已验证，详见 `04-tv-ui-inventory.md`]**
3. **HD 卡片在 `main.rsb` 里**（PopCap RSB v3，118 MB，6686 个资源 id，1024/2048 两档分辨率）——卡片图客观存在且分辨率很高，但**必须先写/找 RSB 解包器**才能验证；这是 HD 卡片路线唯一的硬门槛。**[已验证格式，未验证提取]**

---

## 1. 归档清单

| 文件/目录 | 大小 | 是什么 | 状态 |
|---|---|---|---|
| `中文年度加强版完整版\main.pak` | 171.0 MB | 中文年度加强版资源包；magic `0xBAC04AC0`、version 0、整包 XOR 0xF7 | **[已验证]** 可被 PvZ-Portable 直接加载 |
| `中文年度加强版完整版\PlantsVsZombies.exe` | 3.7 MB | 原版启动器（仅供参考，不用） | — |
| 同目录 `Awesomium/BrowserLib/bass/icudt38.dll` | ~21 MB | 原版内置浏览器/音频库（不用） | — |
| `PvZ-TV触控版_V1.1.5.Apk` | 149.3 MB | TV 版 APK（标准 ZIP） | **[已验证]** 解包 4582 文件 |
| `Plants.vs.ZombiesHD付费版…ipa` | 196.5 MB | iPad HD 版（标准 ZIP） | **[已验证]** 资源在 `main.rsb` |
| `PLlants Vs Zombies` | 87.7 MB | magic = `"LIVE"`，非 zip/pak，疑似某启动器/安装包 | **[未验证]** 暂不影响 |
| `PvZ相关字体整理(30件)\` | ~100 MB | 30 个 TTF/TTC/OTF（NotoSansHans、方正/华康、Continuum、Brianne's Hand、DwarvenStonecraft 等）+ 字体预览 | **[已验证]** 见 §5 版权注意 |

工具：`tools/pak-list.py`（自研 pak 列表/提取）、`tools/asset-compat-check.py`（素材清单 ↔ 引擎资源 id 差异）、`scripts/smoke-assets.ps1`、`scripts/probe-assets.ps1`。

---

## 2. 实机验证：中文 GOTY 素材 + 我们的 Windows 构建

### 2.1 步骤（已验证，可复现）

```powershell
# 1) 复制构建产物与素材
mkdir run\cn-pak
copy build\windows\dist\pvz-portable.exe run\cn-pak\
copy "officialArchive\中文年度加强版完整版\main.pak" run\cn-pak\

# 2) 启动并截图（脚本会等待、截图、结束进程）
powershell -File scripts\smoke-assets.ps1 -ResDir run\cn-pak -Tag cn-title -WaitSeconds 22
```

### 2.2 结果

| 项 | 实测 |
|---|---|
| 进程 | 启动后存活，窗口标题 `Plants vs. Zombies 0.1` |
| 画面 | 依次出现 PopCap logo → **中文主界面**（欢迎回来 / 更改用户 / 僵尸大头贴 / 右侧冒险·迷你·益智·生存石碑）**[已验证]** |
| 交互 | 模拟点击"冒险"石碑 → 切到 **标题画面**（植物大战僵尸 logo + 向日葵/豌豆/僵尸），说明鼠标输入与屏幕切换正常 **[已验证]** |
| 中文文本 | 正常渲染（字体来自 pak 内 `properties/LawnStrings.txt` + 字体资源） |
| 窗口 | 以 **1707×1067 全屏**打开（client 1706×1066）；实测**左侧有黑边、右侧内容被窗口裁切**（标题画面尤其明显）→ 首帧视口/letterbox 处理不完整，正是 `02-widescreen.md` 要重做的部分 |
| 素材完整性 | pak 内含 `properties/resources.xml`（59.5 KB）、`properties/LawnStrings.txt`（110 KB 中文）、`sounds/mainmusic.mo3`、603 张图、2118 个 reanim、195 个 particle、251 个 compiled —— 引擎所需基本齐全 |

截图：`build/logs/screen-cn-title-20261119-004804.png`（主界面）、`build/logs/screen-cn-after-click.png`（点击后标题画面）。

**意义**：M1 的"原版素材跑通"目标**提前达成**；后续宽屏/前端/玩法改动都可以直接在这个基线上验证。

> 备注：这是 **1.1.0.1056 中文版** 系（上游 README 有说明）。目前只验证到主界面；正式进关卡若遇到字符串 key 差异，按上游 `scripts/make-compat-overrides.py` 生成 `pvz-portable.xml` 兼容覆盖即可。

---

## 3. TV 版 APK 盘点（详见 `04-tv-ui-inventory.md`，由素材调研 agent 深化）

### 3.1 结构（已验证）

```
assets/
  defaultSetting.xml
  userdata.zip
  levels/                      # 关卡数据
  paks/                        # 6 个社区样式 zip（B&D 卡槽、Xbla 贴图、Logo 等）
  files/                       # ← 游戏资源根（与 GOTY 同构！）
    images/   3943 张 (68.8 MB)：png 为主 + 少量 jpg
    properties/ resources.xml(50KB)、LawnStrings.txt(105KB 中文)、Layout.xml(1.8KB)、levels.xml(23KB)…
    reanim/    particles/    sounds/    music/(xm)    compiled/    data/
lib/armeabi-v7a/  libGameMain.so 等（TV 引擎，不用）
```

### 3.2 与"我们引擎"的兼容度（`tools/asset-compat-check.py` 实测）

| 指标 | 数值 |
|---|---|
| TV 清单定义 id | 757 |
| PvZ-Portable 源码按 id 请求的资源 | 879 |
| **TV 缺失（会 FATAL）** | **300**（成就页/快速游戏/图鉴部分按钮/Zombatar 等 TV 未实现的模块；也缺 `PARTNER_LOGO`、`POPCAP_LOGO`） |
| TV 独有 | 有（改版 UI/新增图） |

> 实测：直接 `-resdir` 指向 TV 资源树 → FATAL `Image resource not found: IMAGE_PARTNER_LOGO`；补上后又报 `IMAGE_POPCAP_LOGO`。说明**方向对但清单差异大**，不是逐张补能解决的成本。

### 3.3 结论（与 `04-tv-ui-inventory.md` 对齐）

- 作为**图片素材**：背景/面板/图标是 A 档——**无需转码**，PNG/JPG 直接可读；全屏背景（`titlescreen.jpg`、`Challenge_Background.jpg`、`Store_Background.jpg`、`Almanac_*Back.jpg`）实测就是 **1280×720**，与目标逻辑画布 1:1。
- 作为**整套资源树**替换：D 档——清单不兼容（少 300 个 id）。
- **主菜单是 reanim 场景**（`mainmenu.reanim.compiled` + 252 张分层 PNG，按钮是 reanim track 的 idle/selected/pressed 三态），不是一张背景图；因此"拼接主界面"要先从 reanim/`menu/*.menu.txt` 提取布局与状态 → 归入 B1。
- 按钮通用九宫格族**缺 disabled 态** → B2，需要派生。
- 正确用法：**为自研前端（C 档）挑图 + 提取布局**，用我们自己的 `IMAGE_UI_*` id + JSON 布局；游戏内资源继续用中文 GOTY pak。
- 中文可用：`LawnStrings.txt` 19,264 个汉字；12 个位图字体各内置 1,435-2,870 汉字字形（无 TTF）。

---

## 4. HD 版 IPA 盘点

### 4.1 结构（已验证）

| 项 | 值 |
|---|---|
| 主资源 | `Payload/PvZHD.app/main.rsb` — **118.6 MB**，头部 `31 62 73 72` = `"1bsr"`（小端 `rsb1`），version=3 → **PopCap RSB v3**（ResourceGen3 打包） |
| 清单 | `properties/resources.xml` — **1.85 MB / 6686 个 id**；含 1024 与 2048 两档 `CompositeResources`（iPad Retina 2048×1536） |
| 图片 | 只有 84 张独立 png（图标/moregames 广告图），**游戏贴图全部在 main.rsb 内**（清单里 856 处路径指向 rsb，0 处 png） |
| 卡片相关 id | `IMAGE_SEEDPACKET_*`、`IMAGE_SEEDCHOOSER_*`、`IMAGE_SELECTED_PACKET` 等存在 → 卡面/卡底确实在 HD 资源里 |
| 其它 | `video/credits.mp4`、`music/*.caf`、5 语言 LawnStrings |

### 4.2 可行性判断

- **图存在、分辨率够**：2048 档对应 iPad Retina，卡片视觉上相当于 GOTY 的 2-3 倍像素；**[推测]** 具体单卡尺寸要解包后量。
- **硬门槛**：RSB v3 需要解包器。社区有 PvZ2/RSB 工具链（PopCap ResourceGen3 的 `.rsb` 有公开解析实现），也可自研（结构 = 头 + 资源表 + 数据块）。**[未验证]** 需要 1-3 天 spike。
- **风格**：HD 是"重绘高清版"（与 TV 的 X360 移植风格更接近，都偏厚涂），与中文 GOTY 的手绘风**可能不完全一致**——需解出 1-2 张卡做 A/B（`20-asset-pipeline.md` §7.4 的判据）。
- **合规**：HD 素材不可分发；只能本地验证/自绘替代。

---

## 5. 字体包（30 件）

- 内容：Noto Sans Hans（中/粗/细，OFL）、Continuum（中/粗/细）、Brianne's Hand、DwarvenStonecraft、House of Terror、Pico12、方正系列（像素/卡通/少儿/粗倩/粗圆/艺黑/剪纸/姚体）、华康流行（简/繁）、文鼎流行、庞中华钢笔等。
- **用途**：TV 风前端/中文 UI 字体替换；原版 PvZ 使用的正是 Continuum / Brianne's Hand / Dwarven Stonecraft / House of Terror / Pico 等。
- **版权注意（重要）**：
  - Noto Sans（OFL）可随包分发；
  - **方正/华康/文鼎/庞中华等商业字体不可随包分发**（仅本地样式参考），发版前必须换成可授权字体或自绘位图字；
  - 游戏内字体最终以 pak 内原版字体为准。

---

## 6. 对既有文档/方案的影响

| 文档 | 变化 |
|---|---|
| `20-asset-pipeline.md` | TV 容器"待实测"→ **实测为散装 png/xml，非 .TEX**；"整套替换"不可行，改为"挑图给自研前端"；HD 素材确认在 RSB v3 |
| `03-frontend-rewrite.md` | F0 结论提前拿到：TV 图可直接用（A 档）；`Layout.xml` 不是布局定义；F0 剩余工作转为"资产映射表 + 尺寸测量" |
| `02-widescreen.md` | 实机确认：4:3 letterbox 黑边真实存在（宽屏问题复现） |
| `design/31-decisions.md` | 新增 D-03：素材使用策略（GOTY pak 做游戏基线、TV 图只进前端、HD 卡本地验证） |

---

## 7. 下一步（按优先级）

1. **把中文 pak 作为开发基线**：跑进第 1 关，确认玩法/存档/回放无回归（需人工点几下，或我写脚本模拟点击）。
2. **TV 前端资产映射**：从 `assets/files/images` 里挑标题/主菜单/模式选择图，量尺寸 → 填 `mods/ui/frontend/assets-map.md` → 开工 F1。
3. **HD 卡片 spike**：写 RSB v3 解包器（或先找现成工具），解 1-2 张 `IMAGE_SEEDPACKET`，量分辨率、做与 TV/GOTY 的 A/B。
4. **字体策略**：发版用 Noto/OFL；商业字体只做本地预览。
5. `PLlants Vs Zombies`（LIVE 格式）暂时搁置，不影响主线。
