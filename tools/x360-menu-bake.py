"""Bake the Xbox-360 style front-end rooms (main menu / graveyard / garage).

The TV APK (Android TV port of the Xbox 360 build) ships the whole front-end as ONE
reanim scene: `compiled/reanim/mainmenu3/mainmenu.reanim.compiled` (232 tracks, 477
frames). The scene is three 1280x720 rooms laid out along x:

    camera.x =    0  -> graveyard "MORE WAYS TO PLAY" (puzzle / minigames / survival / vs / back)
    camera.x = 1280  -> main menu
    camera.x = 2560  -> garage (shop / almanac / zen garden / mail / back)

Pipeline:
  1. tools/tv-reanim-decode.py turns the .compiled into tracks JSON.
  2. This script replays a chosen frame, composites every non-button layer of one room
     into a static 1280x720 PNG and copies that room's button art (idle/hover/pressed).

Usage:
  python tools/x360-menu-bake.py --decode            # decode + bake all rooms
  python tools/x360-menu-bake.py --room garage       # bake one room

Outputs (art is git-ignored: game2/mods/assets/):
  game2/mods/assets/art/ui/x360/x360_<room>_bg.png
  game2/mods/assets/art/ui/x360/<button>_idle|_hover|_pressed.png
  game2/data/ui/x360_<room>.json     (committed layout data)
"""

import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(r"D:\PvZModified")
COMPILED = ROOT / "build/f0/tv-apk/assets/files/compiled/reanim/mainmenu3/mainmenu.reanim.compiled"
TRACKS_JSON = ROOT / "build/f16/tv-mainmenu-tracks.json"
IMG_DIR = ROOT / "build/f0/tv-apk/assets/files/reanim/mainmenu3"
OUT_ART = ROOT / "game2/mods/assets/art/ui/x360"
OUT_DATA = ROOT / "game2/data/ui"

FRAME = 340
PH = -10000.0

# id -> (中文名, idle track/art, hover, pressed)
BUTTONS = {
    # main menu
    "start_adventure": ("开始冒险模式", "start adventure", "start adventure selected", "start adventure pressed"),
    "more_ways": ("更多游戏方式", "more ways", "more ways selected", "more ways pressed"),
    "leaderboards": ("排行榜", "leaderboards button", "leaderboards selected", "leaderboards pressed"),
    "achievements": ("成就", "achievements", "achievements selected", "achievements pressed"),
    "unlock": ("解锁", "unlock", "unlock selected", "unlock pressed"),
    "help": ("帮助与选项", "help", "help selected", "help pressed"),
    "return": ("返回街机", "return", "return selected", "return pressed"),
    "more": ("额外", "more", "more selected", "more pressed"),
    # graveyard (MORE WAYS TO PLAY)
    "back_stone": ("返回", "back stone button", "back stone selected", "back stone pressed"),
    "vs": ("对战", "VS button", "VS selected", "VS pressed"),
    "vs_coop": ("对战合作", "vs coop", "vs coop selected", "vs coop pressed"),
    "minigames": ("迷你游戏", "minigames button", "minigames selected", "minigames pressed"),
    "survival": ("生存模式", "survival button", "survival selected", "survival pressed"),
    "puzzle": ("益智模式", "puzzle button", "puzzle selected", "puzzle pressed"),
    # garage
    "back_ball": ("返回", "Back ball button", "Back ball button selected", "Back ball button pressed"),
    "mail": ("邮件", "mail button", "mail selected", "mail pressed"),
    "shop": ("商店", "shop button", "shop selected", "shop pressed"),
    "almanac": ("图鉴", "almanac button", "almanac selected", "almanac pressed"),
    "zengarden": ("禅境花园", "zengardenbutton", "zengardenbutton selected", "zengardenbutton pressed"),
}

# room id -> camera.x / background name / layout name / buttons in this room
ROOMS = {
    "main": {
        "camera": 1280.0,
        "bg": "x360_menu_bg.png",
        "layout": "x360_main_menu.json",
        "buttons": ["start_adventure", "more_ways", "leaderboards", "achievements",
                    "unlock", "help", "return", "more"],
    },
    "graveyard": {
        "camera": 0.0,
        "bg": "x360_graveyard_bg.png",
        "layout": "x360_graveyard.json",
        "buttons": ["back_stone", "vs", "vs_coop", "minigames", "survival", "puzzle"],
    },
    "garage": {
        "camera": 2560.0,
        "bg": "x360_garage_bg.png",
        "layout": "x360_garage.json",
        "buttons": ["back_ball", "mail", "shop", "almanac", "zengarden"],
    },
}

# Layers that stay in the background even though a button shares their position
# (the stone/wood backing of "start adventure").
BG_EXTRA = {"adventure"}


def load_rgba(path: Path) -> Image.Image:
    return Image.open(path).convert("RGBA")


def replay(track, frame):
    st = {"x": 0.0, "y": 0.0, "kx": 0.0, "ky": 0.0, "sx": 1.0, "sy": 1.0, "alpha": 1.0, "image": ""}
    for fr in track["frames"][: frame + 1]:
        for k, v in zip(("x", "y", "kx", "ky", "sx", "sy"), fr["t"]):
            if v != PH:
                st[k] = v
        a = fr["t"][7]
        if a != PH:
            st["alpha"] = a
        img = fr["fix"][0] or fr["fix"][1]
        if img:
            st["image"] = img
    return st


def image_path(name: str):
    base = name
    for pfx in ("IMAGE_REANIM_LAYER_", "IMAGE_REANIM_", "IMAGE_"):
        if base.upper().startswith(pfx):
            base = base[len(pfx):]
            break
    if base.upper().startswith("LAYER_"):
        base = base[len("LAYER_"):]
    if base.lower().startswith("reanim/mainmenu3/"):
        base = base[len("reanim/mainmenu3/"):]
    if base.lower().endswith(".png"):
        base = base[:-4]
    path = IMG_DIR / (base + ".png")
    if path.exists():
        return path
    low = base.lower()
    for f in IMG_DIR.glob("*.png"):
        if f.stem.lower() == low:
            return f
    return None


def bake_room_bg(tracks, camera_x: float):
    """合成本房间的背景（排除所有按钮的三态层）。"""
    button_tracks = set()
    for _label, idle, hover, pressed in BUTTONS.values():
        button_tracks.update({idle, hover, pressed})
    button_tracks -= BG_EXTRA

    canvas = Image.new("RGBA", (1280, 720), (0, 0, 0, 255))
    drawn, missing = 0, []
    for track in tracks:
        name = track["name"]
        if name == "camera" or name.startswith("anim_"):
            continue
        if name.endswith(" selected") or name.endswith(" pressed"):
            continue
        if name in button_tracks:
            continue
        st = replay(track, FRAME)
        if not st["image"] or st["alpha"] <= 0.004:
            continue
        path = image_path(st["image"])
        if path is None:
            missing.append((name, st["image"]))
            continue
        img = load_rgba(path)
        sw = max(1, int(round(img.width * abs(st["sx"]))))
        sh = max(1, int(round(img.height * abs(st["sy"]))))
        scaled = img.resize((sw, sh), Image.BICUBIC) if (sw, sh) != img.size else img
        if st["alpha"] < 0.999:
            scaled = scaled.copy()
            scaled.putalpha(scaled.getchannel("A").point(lambda v: int(v * st["alpha"])))
        x, y = int(round(st["x"] - camera_x)), int(round(st["y"]))
        # 只贴落在本房间画布附近的层（避免把别房间的东西贴进来）
        if x > 1400 or y > 800 or x + sw < -120 or y + sh < -80:
            continue
        canvas.alpha_composite(scaled, (x, y))
        drawn += 1
    for m in missing:
        print("  missing art:", m)
    return canvas, drawn


def bake(room_id: str, tracks) -> dict:
    room = ROOMS[room_id]
    camera_x = float(room["camera"])
    by_name = {t["name"]: t for t in tracks}

    bg, drawn = bake_room_bg(tracks, camera_x)
    bg_path = OUT_ART / str(room["bg"])
    bg.convert("RGB").save(bg_path)
    print(f"[{room_id}] bg: {drawn} layers -> {bg_path.name}")

    layout = {
        "room": room_id,
        "source": "TV APK compiled/reanim/mainmenu3/mainmenu.reanim.compiled (Xbox 360 build)",
        "frame": FRAME,
        "camera_x": camera_x,
        "size": [1280, 720],
        "bg": f"res://mods/assets/art/ui/x360/{room['bg']}",
        "buttons": [],
    }
    for bid in room["buttons"]:
        label, idle, hover, pressed = BUTTONS[bid]
        st = replay(by_name[idle], FRAME)
        img = load_rgba(IMG_DIR / f"{idle}.png")
        rect = [
            int(round(st["x"] - camera_x)),
            int(round(st["y"])),
            int(round(img.width * abs(st["sx"]))),
            int(round(img.height * abs(st["sy"]))),
        ]
        files = {}
        for kind, stem in (("idle", idle), ("hover", hover), ("pressed", pressed)):
            src = IMG_DIR / f"{stem}.png"
            if not src.exists():
                print(f"  WARN missing {src.name}")
                continue
            dst = OUT_ART / f"{bid}_{kind}.png"
            shutil.copyfile(src, dst)
            files[kind] = f"res://mods/assets/art/ui/x360/{bid}_{kind}.png"
        layout["buttons"].append({"id": bid, "label": label, "rect": rect, "art": files})
        print(f"  {bid:<16} {label:<8} rect={rect}")

    out = OUT_DATA / str(room["layout"])
    out.write_text(json.dumps(layout, ensure_ascii=False, indent=1), encoding="utf-8")
    print(f"[{room_id}] layout -> {out.name}")
    return layout


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tracks", default=str(TRACKS_JSON))
    ap.add_argument("--decode", action="store_true", help="run tools/tv-reanim-decode.py first")
    ap.add_argument("--room", default="", help="bake only this room (main/graveyard/garage)")
    args = ap.parse_args()

    if args.decode:
        subprocess.run(
            [sys.executable, "-X", "utf8", str(ROOT / "tools/tv-reanim-decode.py"),
             "--compiled", str(COMPILED), "--out", str(TRACKS_JSON)],
            check=True,
        )

    data = json.loads(Path(args.tracks).read_text(encoding="utf-8"))
    tracks = data["tracks"]

    OUT_ART.mkdir(parents=True, exist_ok=True)
    OUT_DATA.mkdir(parents=True, exist_ok=True)

    rooms = [args.room] if args.room else list(ROOMS.keys())
    for room_id in rooms:
        bake(room_id, tracks)


if __name__ == "__main__":
    main()
