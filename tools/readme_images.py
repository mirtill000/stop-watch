#!/usr/bin/env python3
"""Make the strips of pictures of README.md from the 466x466 screenshots in docs/ui/home.

Usage (from the repository root, with pillow installed):
    .venv/bin/python tools/readme_images.py
"""
from __future__ import annotations

from pathlib import Path

from PIL import Image, ImageDraw

UI = Path(__file__).resolve().parent.parent / "docs/ui"
SCREEN = 466
SIZE = 300
RIM = 5
GAP = 20

STRIPS = {
    "home": ["dashboard", "watch", "menu", "aquarium", "snow_globe"],
    "daily": ["weather", "alarm", "assistant", "lists", "night_clock"],
    "control": ["ble_remote", "universal", "quick_keys", "remote", "ir_analyzer"],
    "lab": ["wifi_scan", "wifi_guard", "lan_devices", "lan_ports", "ble_trackers"],
    "tools": ["tuner", "spectrum", "tone", "stopwatch", "angle"],
    "games-motion": ["tiny_planet", "gone_fishing", "moon_lander", "safe_cracker", "tea_time"],
    "games-flying": ["paper_pilot", "sky_glider", "mail_plane", "final_approach", "flight_school"],
    "games-classics": ["snake", "bricks", "2048", "your_turn", "pet"],
    "games-two": ["sea_battle", "sumo", "defuse", "tug_of_worlds", "blind_pilot"],
}


def disc(margin: int) -> Image.Image:
    mask = Image.new("L", (SIZE * 4, SIZE * 4))
    ImageDraw.Draw(mask).ellipse((margin * 4, margin * 4, (SIZE - margin) * 4 - 1, (SIZE - margin) * 4 - 1), fill=255)
    return mask.resize((SIZE, SIZE), Image.Resampling.LANCZOS)


def main() -> None:
    # A rim, as on the device: a pale screen must be seen on a white page, and a black one on a dark page.
    rim, glass = disc(0), disc(RIM)
    out = UI / "readme"
    out.mkdir(exist_ok=True)
    for name, screens in STRIPS.items():
        strip = Image.new("RGBA", (len(screens) * (SIZE + GAP) - GAP, SIZE), (0, 0, 0, 0))
        for index, item in enumerate(screens):
            picture = Image.open(UI / "home" / f"{item}.png").convert("RGB")
            if picture.size != (SCREEN, SCREEN):
                raise SystemExit(f"{item}: {picture.size}")
            watch = Image.new("RGB", (SIZE, SIZE), (0x5A, 0x60, 0x70))
            inside = Image.new("RGB", (SIZE, SIZE))
            inside.paste(picture.resize((SIZE - 2 * RIM, SIZE - 2 * RIM), Image.Resampling.LANCZOS), (RIM, RIM))
            watch.paste(inside, (0, 0), glass)
            strip.paste(watch, (index * (SIZE + GAP), 0), rim)
        strip.save(out / f"{name}.png", optimize=True)


if __name__ == "__main__":
    main()
