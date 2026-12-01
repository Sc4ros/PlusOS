#!/usr/bin/env python3
"""Captures d'écran de PlusOS pour le README : PNG agrandis et GIF animé.

    python tools/make_screenshots.py build-pc/tools/shots/plus_shots[.exe]

Lance plus_shots (PlusOS sans fenêtre, touches scriptées) dans un dossier
temporaire, puis écrit dans docs/img/ :
  - une image PNG agrandie x2 par écran ;
  - demo.gif : animation de démarrage et visite du menu.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "img"
SCALE = 2


def load(path: Path) -> Image.Image:
    return Image.open(path).convert("RGB")


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    exe = Path(sys.argv[1]).resolve()
    OUT.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run([str(exe), tmp], check=True)
        tmp = Path(tmp)

        for ppm in sorted(tmp.glob("*.ppm")):
            if ppm.stem.startswith("anim_"):
                continue
            img = load(ppm)
            img = img.resize((img.width * SCALE, img.height * SCALE), Image.NEAREST)
            img.save(OUT / f"{ppm.stem}.png", optimize=True)
            print(f"{ppm.stem}.png")

        frames, durations = [], []
        for line in (tmp / "anim.txt").read_text(encoding="utf-8").splitlines():
            name, ms = line.split()
            frames.append(load(tmp / f"{name}.ppm"))
            durations.append(int(ms))
        # Palette commune, calculée sur un échantillon de toutes les images :
        # les couleurs restent stables d'une image à l'autre.
        sample = frames[::3]
        mosaic = Image.new("RGB", (sample[0].width, sample[0].height * len(sample)))
        for i, f in enumerate(sample):
            mosaic.paste(f, (0, i * f.height))
        palette = mosaic.quantize(colors=255, method=Image.MEDIANCUT)
        gif = [f.quantize(palette=palette, dither=Image.Dither.NONE) for f in frames]
        gif[0].save(OUT / "demo.gif", save_all=True, append_images=gif[1:],
                    duration=durations, loop=0, optimize=True, disposal=1)
        print(f"demo.gif ({len(frames)} images)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
