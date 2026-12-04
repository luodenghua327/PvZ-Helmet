"""R3 主菜单背景合成：把 iPad HD（`main.rsb`）的素材按原版构图拼成 1280×720 背景。

## 为什么需要这个脚本

iPad HD 版的主菜单是"组合画面 + 独立按钮"，`main.rsb` 里**没有**整块岩石素材：

* 岩石体 —— 只有 `IMAGE_PUZZLE_PATCH`（石墙 + 三块墓碑 + 草地，1229×592）形态最接近；
* `ADVENTURE` 拱石、`MORE WAYS TO PLAY` 石板、木牌、图标都是独立图片；
* 布局坐标在加密二进制里（`compiled/reanim/` 只有植物/僵尸，没有主菜单 reanim）。

所以流程是：本脚本把**静态部分**（背景 + 岩石 + 草叶/土堆压边 + 宣传牌）
烘焙成一张 `menu_bg.png`，可交互部分（刻字石、图标、用户木牌）由
`game2/scripts/ui/hd_main_menu.gd` 叠在上面。

## 素材准备

先跑 `tools/hd-ui-assets.py`（导出 2048 档主菜单素材到 `game2/mods/assets/art/ui/menu/`），
再用 `tools/rsb-extract.py` 导出下面这些附加件到 `--art2` 目录：

    IMAGE_PUZZLE_PATCH                         （在 MAINMENUATLAS 图集里，--extract 可整页导出）
    IMAGE_REANIM_BUTTON_MOREWAYSTOPLAY(+_LIT)  ← 交互按钮，脚本不用
    IMAGE_REANIM_SELECTORSCREEN_DOWNLOADPVZ2
    IMAGE_REANIM_WOODSIGN6                     （LEADERBOARDS 木牌）
    IMAGE_REANIM_SELECTORSCREEN_LEAVES
    IMAGE_TOMBSTONE_MOUNDS                     （5×4 土堆图集）

命令示例（`--group '_2048'` 必须给，否则拿到 1024 英文档）：

    python tools/rsb-extract.py --rsb <ipad HD>/Payload/PvZHD.app/main.rsb \\
        --xml <...>/properties/resources.xml --sub IMAGE_REANIM_WOODSIGN6 \\
        --group '_2048' --outdir build/f6/r3/art2

## 用法

    python tools/hd-menu-compose.py [--hd game2/mods/assets/art/ui/menu] [--art2 build/f6/r3/art2]

产出覆盖 `<hd>/menu_bg.png`（1280×720），并把清理过的岩石贴图缓存为
`<hd>/puzzle_patch_clean.png`（供调试复用）。
"""

import argparse
import os

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# ---- 版式参数（1280×720 逻辑空间，参照 iPad HD 原版截图） -------------------
ROCK_POS = (500, 250)     # 岩石体（PUZZLE_PATCH）左上角
ROCK_SCALE = 0.95         # 缩放到约占右半屏
PROMO_POS = (52, 150)     # "Get Plants vs. Zombies 2" 宣传牌
PROMO_SCALE = 0.58
BOARD_POS = (58, 338)     # LEADERBOARDS 木牌
BOARD_SCALE = 0.54

# 草叶压边：(x, y, 缩放, 旋转角度) —— 用来弱化岩石贴图的直切边
LEAF_EDGES = [
    (452, 292, 0.34, -22),
    (432, 392, 0.36, -10),
    (372, 492, 0.40, -6),
    (356, 624, 0.34, 4),
]

# 土堆散点：(x, y, 缩放)
MOUND_SPOTS = [
    (452, 624, 1.5),
    (566, 654, 1.7),
    (900, 666, 1.6),
    (1180, 652, 1.4),
]


def first_existing(*candidates):
    """返回第一个存在的图片路径。"""
    for path in candidates:
        if os.path.exists(path):
            return path
    raise FileNotFoundError("找不到素材: %s" % (candidates,))


def load_rgba(path):
    """读图并统一成 RGBA。"""
    return Image.open(path).convert("RGBA")


def place(canvas, img, xy, scale=1.0, angle=0.0):
    """缩放（可选旋转）后贴到 canvas 的 xy（左上角）。"""
    if scale != 1.0:
        size = (max(1, int(round(img.width * scale))), max(1, int(round(img.height * scale))))
        img = img.resize(size, Image.LANCZOS)
    if angle:
        img = img.rotate(angle, expand=True, resample=Image.BICUBIC)
    canvas.alpha_composite(img, (int(xy[0]), int(xy[1])))


def clean_patch(patch, cache_path):
    """去掉 `IMAGE_PUZZLE_PATCH` 石墙顶部那条"绿色透光"（原版这里透出对岸绿光）。

    做法：在顶部墙带里找"绿通道明显高于红蓝"的像素，用同行最近的石墙色填充。
    结果缓存到 cache_path，之后直接复用。
    """
    if os.path.exists(cache_path):
        return load_rgba(cache_path)
    img = patch.copy()
    px = img.load()
    band_h = min(210, img.height)
    for y in range(band_h):
        for x in range(img.width):
            r, g, b, a = px[x, y]
            if a < 8 or not (g > 150 and g - r > 40 and g - b > 40):
                continue
            ref = None
            for dx in range(1, 260):
                for nx in (x + dx, x - dx):
                    if 0 <= nx < img.width:
                        nr, ng, nb, na = px[nx, y]
                        if na > 200 and not (ng > 150 and ng - nr > 40):
                            ref = (nr, ng, nb)
                            break
                if ref:
                    break
            px[x, y] = (ref or (150, 146, 142)) + (a,)
    img.save(cache_path)
    return img


def mound_cell(sheet):
    """从 5×4 的土堆图集里切一格（第 2 行第 2 个，形态最完整）。"""
    cw, ch = sheet.width // 5, sheet.height // 4
    return sheet.crop((cw, ch, cw * 2, ch * 2))


def main():
    parser = argparse.ArgumentParser(description="合成 R3 HD 主菜单背景")
    parser.add_argument("--hd", default=os.path.join(ROOT, "game2", "mods", "assets", "ui", "hd"))
    parser.add_argument("--art2", default=os.path.join(ROOT, "build", "f6", "r3", "art2"))
    args = parser.parse_args()

    hd = args.hd
    art2 = args.art2

    # 1) 16:9 底图（hd-ui-assets.py 已把 BG1_A/B 拼成 1280×720）。
    canvas = load_rgba(first_existing(os.path.join(hd, "bg1_only.png"),
                                      os.path.join(hd, "menu_bg.png"))).resize((1280, 720), Image.LANCZOS)

    # 2) 岩石体。
    patch_src = first_existing(
        os.path.join(art2, "IMAGE_PUZZLE_PATCH_1229x592.png"),
        os.path.join(ROOT, "build", "f6", "r3", "atlas", "cut",
                     "Selector_Backgrounds_MAINMENUATLAS_1_2048", "IMAGE_PUZZLE_PATCH_1229x592.png"),
    )
    patch = clean_patch(load_rgba(patch_src), os.path.join(os.path.dirname(args.hd), "hd", "puzzle_patch_clean.png"))
    place(canvas, patch, ROCK_POS, ROCK_SCALE)

    # 3) 岩石左缘/顶缘用草叶压边。
    leaves = load_rgba(first_existing(os.path.join(art2, "IMAGE_REANIM_SELECTORSCREEN_LEAVES_897x251.png")))
    for xy, scale, angle in [(e[0:2], e[2], e[3]) for e in LEAF_EDGES]:
        place(canvas, leaves, xy, scale, angle)

    # 4) 底部土堆。
    sheet = load_rgba(first_existing(os.path.join(art2, "IMAGE_TOMBSTONE_MOUNDS_860x248.png")))
    mound = mound_cell(sheet)
    for x, y, scale in MOUND_SPOTS:
        place(canvas, mound, (x, y), scale)

    # 5) 左列宣传牌与排行榜木牌。
    promo = load_rgba(first_existing(os.path.join(art2, "IMAGE_REANIM_SELECTORSCREEN_DOWNLOADPVZ2_400x300.png")))
    place(canvas, promo, PROMO_POS, PROMO_SCALE)
    board = load_rgba(first_existing(os.path.join(art2, "IMAGE_REANIM_WOODSIGN6_574x154.png")))
    place(canvas, board, BOARD_POS, BOARD_SCALE)

    out = os.path.join(hd, "menu_bg.png")
    canvas.convert("RGB").save(out, quality=95)
    print("compose -> %s (%dx%d)" % (out, canvas.width, canvas.height))


if __name__ == "__main__":
    main()
