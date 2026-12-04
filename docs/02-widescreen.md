# 02 宽屏适配方案（16:9 / 大屏）

> 状态：方案稿（基于 PvZ-Portable `main @ 730dbce` 实际代码核对）
> 结论标记：**[已验证]** = 已在代码/本机核实；**[推测]** = 需实机或素材到位后验证

---

## 0. 摘要（先看这里）

1. **现状不是拉伸，是 4:3 信箱（letterbox）**。逻辑画布固定 800×600，渲染层在 `GLInterface::UpdateViewport()` 里硬编码 4:3 黑边，窗口再大也只是居中显示一块 4:3 画面。**[已验证]**
2. 所以宽屏改造**不能只改一处**，必须同时改三层，否则会穿帮：
   - **A. 视口/输入层**：去掉 4:3 硬裁，逻辑画布改成 16:9，输入坐标跟着换。
   - **B. 布局锚点层**：把散落在 `LawnApp`/各 Widget 里的 `BOARD_WIDTH/2`、`SEED_CHOOSER_OFFSET_Y` 之类固定坐标，换成"相对画布/安全区"的锚点。
   - **C. 棋盘世界层**：草坪网格坐标保持不变（保证兼容原版关卡），但把**可见背景范围**和**僵尸出生边界**扩展到新画布宽度。
3. **TV 版素材的定位（已修正）**：TV 版 = 渡维科技（Transmension）移植自 Xbox 360 的安卓 TV/机顶盒版（16:9、10 卡槽）。它的 **16:9 布局**是最好的参照；但它的资源容器（`.TEX`？png+xml？）与贴图尺寸**还没实测**，加上当前引擎 `ImageLib` 不支持 `.TEX`（只认 png/jpg/gif/tga），所以**不能假设"把 TV 图直接搬过来就能用"**。本方案代码侧只做锚点定位；素材侧先做盘点 spike，失败则退到"TV 布局参考 + 原版素材放大/自绘 UI"。**[部分已验证]**
4. 保留 **4:3 经典模式**开关（配置/命令行），原版关卡数据一行不改。
5. **主界面**（标题/主菜单/模式选择/对话框）将按 `03-frontend-rewrite.md` 用自研前端重写，是 `LayoutContext` 的第一个真实使用方；游戏内 HUD 的锚点化沿用同一套锚点规范。

---

## 1. 现状（代码级证据）

| 项 | 事实 | 位置 |
|---|---|---|
| 逻辑画布 | `mWidth = BOARD_WIDTH`、`mHeight = BOARD_HEIGHT`，即 **800×600** | `src/LawnApp.cpp:129-130` |
| 常量 | `BOARD_WIDTH=800`、`BOARD_HEIGHT=600`、`WIDE_BOARD_WIDTH=800`、`BOARD_OFFSET=220`、`BOARD_IMAGE_WIDTH_OFFSET=1180`、`LAWN_XMIN=40`、`LAWN_YMIN=80` | `src/GameConstants.h:29-36` |
| 视口 | `UpdateViewport()` 注释即 "Letterbox to 4:3"，`glViewport` 只覆盖 4:3 区域，`mPresentationRect` 按黑边换算 | `src/SexyAppFramework/graphics/GLInterface.cpp:1221-1262` |
| 屏幕边界 | `mScreenBounds` 居中：`(mWidth - mGLInterface->mWidth)/2` | `src/SexyAppFramework/SexyAppBase.cpp:2862-2877` |
| 窗口 | SDL3 `RESIZABLE \| HIGH_PIXEL_DENSITY`，全屏/窗口切换已支持 | `src/SexyAppFramework/platform/default/Window.cpp:56-57` |
| 输入映射 | 窗口坐标 → 逻辑坐标的换算统一走 `mPresentationRect`，只有一处实现 | `src/SexyAppFramework/platform/default/Input.cpp:521-528`、`601/630` |
| 背景绘制 | 背景图按 `x = -BOARD_OFFSET`（-220）绘制，说明背景原图宽于屏幕：`BOARD_IMAGE_WIDTH_OFFSET=1180` | `src/Lawn/Board.cpp:5899` |
| 场景平移 | 过场/开场平移距离直接依赖 `mApp->mWidth` | `src/Lawn/CutScene.cpp:968, 1138, 1168` |
| 对话框居中 | `CenterDialog` 用常量：`(BOARD_WIDTH - w)/2` | `src/LawnApp.cpp`（CenterDialog 实现） |
| 选卡界面 | `aBoardX = BOARD_IMAGE_WIDTH_OFFSET - mApp->mWidth` | `src/Lawn/Widget/SeedChooserScreen.cpp:440` |
| 种子栏 | 宽度 = `IMAGE_SEEDBANK->GetWidth() + GetSeedBankExtraWidth()`，本身已支持"加宽" | `src/Lawn/SeedPacket.cpp:919-927`、`1147+`（`UpdateWidth`） |
| 世界边界 | 僵尸出生、小推车、子弹销毁都用 `WIDE_BOARD_WIDTH` | `src/Lawn/Zombie.cpp:383,421,462,472,555,595,8151`、`src/Lawn/LawnMower.cpp:267`、`src/Lawn/Projectile.cpp:272` |

**关键结论**：`WIDE_BOARD_WIDTH` 这个常量名说明上游本来就预留了"加宽棋盘"的概念，但当前值等于 800，实际未启用。宽屏化正好落在这个缝上。**[已验证]**

---

## 2. 目标规格

| 项 | 目标值 | 说明 |
|---|---|---|
| 逻辑画布 | **1280×720**（16:9） | 所有 UI 坐标按这个空间写；实际窗口按比例缩放，不再出现黑边 |
| 宽高比策略 | 16:9 铺满；21:9 超宽时"高度贴合 + 左右露出更多背景"；4:3/16:10 时高度贴合、左右收窄（不裁 UI） | 具体规则见 §3.1 |
| 棋盘可见宽度 | ≥ **1180**（原背景图宽），建议 1280 | 草坪网格 9×5 坐标**不变**（兼容原版关卡） |
| 安全区 | 逻辑空间内四周 24px；Android 刘海/手势区、TV 过扫描区另算 | 用 `LayoutContext::safeArea` 统一 |
| 触控热区 | 最小 44×44 逻辑像素 | 选卡/按钮/铲子优先适配 |
| 4:3 兼容 | 保留 `--classic43` 开关，回退到当前行为 | 用于对照原版与排查回归 |

---

## 3. 三层改造

### 3.1 A 层：视口与输入

**改动点**
1. 新增全局布局上下文（建议 `src/SexyAppFramework/graphics/LayoutContext.h/.cpp` 或放在 `SexyAppBase`）：

```cpp
struct LayoutContext {
    int canvasW = 1280, canvasH = 720;   // 逻辑画布
    int safeL = 0, safeT = 0, safeR = 0, safeB = 0;
    float ScaleX() const { return canvasW / 1280.0f; }
    float ScaleY() const { return canvasH / 720.0f; }
    int Left(int base)  const { return base; }
    int Right(int base) const { return canvasW - base; }
    int CenterX(int w)  const { return (canvasW - w) / 2; }
    int Bottom(int base)const { return canvasH - base; }
};
```

2. `GLInterface`：构造时不再取 `mApp->mWidth`，而是取 `LayoutContext` 画布尺寸；`UpdateViewport()` 删除 4:3 计算，改为整窗 `glViewport(0,0,w,h)`，`mPresentationRect = 整窗`。超宽/窄屏策略用一个函数 `ComputePresentationRect(windowW, windowH)` 集中决定（便于后续加侧栏/过扫描）。
3. 输入：`WidgetManager::Resize(mScreenBounds, mPresentationRect)` 这条链路不需要改逻辑，只要 `mScreenBounds` 用画布尺寸，坐标换算自动正确（`Input.cpp:521-528` 已按比例映射）。
4. `mScreenBounds.mX/Y` 归零。

**验收**：1280×720、1920×1080、2560×1080、1280×800 四种窗口下，画面无黑边/无拉伸；点击位置与控件完全对齐；切全屏后仍正确。

### 3.2 B 层：布局锚点

**原则**：只替换"以屏幕边缘为基准"的坐标，草坪网格等世界坐标不动。

| 类别 | 现状 | 改法 | 涉及文件 |
|---|---|---|---|
| 通用居中 | `CenterDialog` 用 `BOARD_WIDTH/2` | 改用 `LayoutContext` | `LawnApp.cpp` |
| 屏幕级 Widget | `Resize(0,0,mWidth,mHeight)` | 改为画布尺寸（多数随 `LawnApp` 的 `mWidth/mHeight` 自动生效） | `LawnApp.cpp` 各 `Create*` |
| 选卡界面 | `BOARD_IMAGE_WIDTH_OFFSET - mApp->mWidth` | 换成画布宽锚点 | `SeedChooserScreen.cpp:440` |
| 种子栏 | 固定左上，宽度自适应 | 保持左上，锚 `safeT/safeL`；如 TV 版素材是"左对齐加宽"，直接配 | `SeedPacket.cpp:919+` |
| 铲子/菜单/太阳计数 | 固定坐标 | 改为右上/底部锚点 | `Board.cpp`、`LawnApp.cpp`、`GameButton.cpp` |
| 文本居中 | `BOARD_WIDTH/2` 硬编码（图鉴/结算/成就等） | 统一改 `LayoutContext::CenterX` | `AlmanacDialog.cpp:260,279,359`、`AwardScreen.cpp:269,326,342...`、`AchievementsScreen.cpp` |
| 选关/商店/图鉴背景 | 800×600 图居中 | 背景居中 + 内容按安全区；宽屏两侧用 TV 版宽背景或纯色延展 | `GameSelector.cpp`、`StoreScreen.cpp`、`ChallengeScreen.cpp`、`AlmanacDialog.cpp` |
| 过场件 | `mApp->mWidth` 参与平移 | 改用画布宽 + 新棋盘宽重算 | `CutScene.cpp:968,1138,1168` |
| 选卡纵向偏移 | `SEED_CHOOSER_OFFSET_Y = 516` | 按画布高重算（720 下约 636） | `GameConstants.h:39` |

**迁移技巧**：先把 `BOARD_WIDTH/BOARD_HEIGHT` 在 UI 代码中的直接引用全量替换为 `LayoutContext::CanvasW()/CanvasH()`，让编译器报出所有落点，再逐屏人工核对。**不要**一次性改 `GameConstants.h` 的数值（世界坐标还在用）。

### 3.3 C 层：棋盘世界

| 项 | 现状 | 目标 |
|---|---|---|
| `WIDE_BOARD_WIDTH` | 800 | = 画布宽度（1280），作为"世界右边界" |
| 僵尸出生 X | `WIDE_BOARD_WIDTH + 70/45/...` | 保持"在画面右侧外出生"的观感，出生偏移按新宽度重算，避免"出生即入场" |
| 草坪网格 | `LAWN_XMIN=40`，9 列 ×5 行 | **不变**（关卡数据、坐标、判定全部不动） |
| 棋盘整体偏移 | 背景 x=-220，棋盘 0 | 宽屏下建议棋盘整体右移/居中，左侧留出更完整的房屋区域（TV 版观感），具体偏移做成常量 |
| 背景 | 1180 宽原图 | 优先 TV 版宽背景；不足时用 4:3 图 + 两侧延展（取边缘像素拉伸/模糊/纯色渐变），保证无黑边 |
| 过场/平移 | 依赖 mApp->mWidth | 用画布宽度重算，避免过场露出边界外 |
| 冰面/泳池等 | `BOARD_ICE_START=800` 等 | 检查是否随世界宽度变化，必要时改为 `WIDE_BOARD_WIDTH` 派生 |

**副作用（记录，暂不处理）**：可见范围变宽后，玩家会更早看到僵尸，反应时间变长，属于隐性难度变化。**当前阶段不考虑平衡**，但保留"僵尸出生点距画面右缘固定 80px"这类可配置项，后续统一调。

---

## 4. 素材需求（与 `20-asset-pipeline.md` 联动）

> **前提（已修正）**：TV 版（渡维 X360 移植的安卓 TV 版）资源容器与尺寸尚未实测，`ImageLib` 又不支持 `.TEX`；因此本表"TV 版宽屏"一列是**期望**，不是已有资源。若盘点失败，全部走"回退"列。

| 元素 | 4:3 原版 | TV 版宽屏（期望） | 缺口/回退 |
|---|---|---|---|
| 场景背景（白天/夜晚/泳池/浓雾/屋顶/ boss） | 1180 宽原图（已知） | 宽屏版更长 | 若 TV 版宽度不足：边缘延展 |
| 种子栏 | 446 左右（含加宽逻辑） | 宽屏种子栏 | 直接替换图，代码锚点不变 |
| 铲子/菜单/暂停/太阳计数 | 固定小图 | 位置随宽屏 | 位置改锚点，图可复用 |
| 选卡界面 | 800×600 布局 | 16:9 布局 | 需 TV 版选卡背景；否则背景居中+两侧延展 |
| 图鉴/商店/成就/结算 | 800×600 | 16:9 | 同上，成本最高，可后置 |
| 对话框九宫格 | 已有九宫格 | 复用 | 只需居中逻辑 |
| 过场（"一大波僵尸"、关卡名） | 全屏图 | 宽屏图 | 可先用 4:3 图居中 + 背景延展 |

---

## 5. 分阶段落地（对应里程碑）

| 阶段 | 内容 | 产出 | 预估 |
|---|---|---|---|
| **W1 视口层** | LayoutContext、16:9 视口、输入映射、`--classic43` 开关 | 能跑 16:9 但 UI 位置仍偏 | 2-3 人日 |
| **W2 锚点层** | 6 个主界面锚点化 + 种子栏/铲子/按钮 | 主流程界面正常 | 5-7 人日 |
| **W3 棋盘层** | 世界边界、出生点、背景延展、过场平移 | 关卡内宽屏正常 | 5-7 人日 |
| **W4 素材层** | TV 版宽屏 UI/背景替换、打磨、大屏触控 | 可发布观感 | 5-8 人日（依赖素材） |

**验收矩阵**：分辨率 {1280×720, 1920×1080, 2560×1080, 1280×800} × DPI {100%, 150%, 200%} × 输入 {鼠标, 触屏} × 界面 {标题, 选关, 选卡, 关卡内, 图鉴, 商店, 结算}。

---

## 6. 风险

| 风险 | 影响 | 缓解 |
|---|---|---|
| TV 版素材容器/尺寸与预期不符（`.TEX` 需转码，或根本不是 16:9 图） | B/C 层返工、M2 延期 | **先做素材盘点 spike**；拿不到就直接走"TV 布局参考 + 原版素材放大/自绘 UI" |
| 广泛硬编码坐标（几十个 Widget） | 工期超预期 | 用"常量替换 + 截图对比"机械推进；先只做 6 个主界面 |
| 宽屏改变可见范围 → 难度隐性变化 | 与原版体验不一致 | 记录为已知差异；出生点/视野留可配置参数 |
| 高 DPI + 触屏坐标偏移 | 点击错位 | 输入映射已集中在 `mPresentationRect`，加自动化点击回归 |
| 4:3 兼容模式回归 | 双模式维护成本 | 经典模式只保留最小路径，不跟着做新 UI |
