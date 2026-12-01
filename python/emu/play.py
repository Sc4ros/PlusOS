"""Joue à PlusOS Lite sur PC, dans une fenêtre (tkinter).

    python python/emu/play.py            # lance plusos.py
    python python/emu/play.py lsnake     # un autre script de python/lite

Clavier : flèches, Entrée = EXE, Espace = OK, Échap = BACK, chiffres.
"""
import runpy
import sys
import threading
import tkinter as tk
from pathlib import Path

HERE = Path(__file__).resolve().parent
LITE = HERE.parent / "lite"
sys.path[:0] = [str(HERE), str(LITE)]
import casioplot  # noqa: E402  (le faux module, trouvé grâce à sys.path)

SCALE = 2
KEYMAP = {"Up": 14, "Down": 34, "Left": 23, "Right": 25, "space": 24, "Return": 95,
          "Escape": 22, "0": 91, "1": 81, "2": 82, "3": 83, "4": 71, "5": 72,
          "6": 73, "7": 61, "8": 62, "9": 63}
SIZES = {"small": 8, "medium": 10, "large": 14}


def main():
    script = sys.argv[1] if len(sys.argv) > 1 else "plusos"
    root = tk.Tk()
    root.title("PlusOS Lite - " + script)
    canvas = tk.Canvas(root, width=casioplot.W * SCALE, height=casioplot.H * SCALE, bg="white")
    canvas.pack()
    image = tk.PhotoImage(width=casioplot.W, height=casioplot.H)
    held = {"key": 0}

    root.bind("<KeyPress>", lambda e: held.update(key=KEYMAP.get(e.keysym, 0)))
    root.bind("<KeyRelease>", lambda e: held.update(key=0))
    casioplot.key_source = lambda: held["key"]

    def refresh():
        rows = ["{" + " ".join("#%02x%02x%02x" % p for p in row) + "}" for row in casioplot.fb]
        image.put(" ".join(rows))
        big = image.zoom(SCALE, SCALE)
        canvas.delete("all")
        canvas.create_image(0, 0, image=big, anchor="nw")
        canvas.big = big
        for x, y, s, c, size in casioplot.shown:
            canvas.create_text(x * SCALE, y * SCALE, text=s, anchor="nw",
                               fill="#%02x%02x%02x" % c, font=("Courier", SIZES[size] * SCALE // 2))

    casioplot.on_show = lambda: root.after(0, refresh)

    def run():
        try:
            runpy.run_path(str(LITE / (script + ".py")), run_name="__main__")
        finally:
            root.after(0, root.destroy)

    threading.Thread(target=run, daemon=True).start()
    root.mainloop()


if __name__ == "__main__":
    main()
