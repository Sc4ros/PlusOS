#!/usr/bin/env python3
"""Génère les icônes des add-ins (92 x 64, format des add-ins CG).

    python tools/make_icons.py

Écrit apps/<app>/assets/icon-uns.png (non sélectionnée) et icon-sel.png.
Dessins originaux faits pour PlusOS.
"""
from pathlib import Path
from PIL import Image, ImageDraw

W, H = 92, 64
ACCENT = (40, 116, 232)
ROOT = Path(__file__).resolve().parent.parent


def base(selected: bool) -> tuple[Image.Image, ImageDraw.ImageDraw]:
    bg = (255, 214, 64) if selected else (255, 255, 255)
    img = Image.new("RGB", (W, H), bg)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((14, 6, W - 15, H - 7), radius=8, fill=ACCENT)
    return img, d


def hello(selected: bool) -> Image.Image:
    """Un « + » dans un écran arrondi."""
    img, d = base(selected)
    cx, cy = W // 2, H // 2
    d.rectangle((cx - 4, cy - 16, cx + 4, cy + 16), fill="white")
    d.rectangle((cx - 16, cy - 4, cx + 16, cy + 4), fill="white")
    return img


def sdkdemo(selected: bool) -> Image.Image:
    """Quatre pièces de couleur : les briques du SDK."""
    img, d = base(selected)
    colors = [(230, 60, 60), (240, 200, 40), (60, 180, 80), (255, 255, 255)]
    for i, c in enumerate(colors):
        x = 26 + (i % 2) * 22
        y = 14 + (i // 2) * 19
        d.rectangle((x, y, x + 17, y + 14), fill=c)
    return img


def launcher(selected: bool) -> Image.Image:
    """Une grille de tuiles dont la première porte le « + » de PlusOS."""
    img, d = base(selected)
    for i in range(6):
        x = 22 + (i % 3) * 17
        y = 14 + (i // 3) * 19
        fill = (255, 255, 255) if i == 0 else (120, 170, 245)
        d.rectangle((x, y, x + 13, y + 14), fill=fill)
    d.rectangle((22 + 5, 14 + 2, 22 + 8, 14 + 12), fill=ACCENT)
    d.rectangle((22 + 1, 14 + 6, 22 + 12, 14 + 8), fill=ACCENT)
    return img


DRAWERS = {
    "apps/hello": hello,
    "apps/sdkdemo": sdkdemo,
    "launcher": launcher,
}


def main() -> None:
    for folder, draw in DRAWERS.items():
        out = ROOT / folder / "assets"
        out.mkdir(parents=True, exist_ok=True)
        draw(False).save(out / "icon-uns.png")
        draw(True).save(out / "icon-sel.png")
        print(f"Icônes écrites dans {out}")


if __name__ == "__main__":
    main()
