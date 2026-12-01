#!/usr/bin/env python3
"""Génère les icônes de Hello Math+ (92 x 64, format des add-ins CG).

    python tools/make_hello_icons.py

Écrit apps/hello/assets/icon-uns.png (non sélectionnée) et icon-sel.png.
Dessin original : un « + » dans un écran arrondi.
"""
from pathlib import Path
from PIL import Image, ImageDraw

W, H = 92, 64
ACCENT = (40, 116, 232)
OUT = Path(__file__).resolve().parent.parent / "apps" / "hello" / "assets"


def icon(selected: bool) -> Image.Image:
    bg = (255, 214, 64) if selected else (255, 255, 255)
    img = Image.new("RGB", (W, H), bg)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((14, 6, W - 15, H - 7), radius=8, fill=ACCENT)
    cx, cy = W // 2, H // 2
    d.rectangle((cx - 4, cy - 16, cx + 4, cy + 16), fill="white")
    d.rectangle((cx - 16, cy - 4, cx + 16, cy + 4), fill="white")
    return img


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    icon(False).save(OUT / "icon-uns.png")
    icon(True).save(OUT / "icon-sel.png")
    print(f"Icônes écrites dans {OUT}")


if __name__ == "__main__":
    main()
