"""Faux module casioplot pour essayer et tester PlusOS Lite sur PC.

Mêmes fonctions que le module de la Graph Math+ : clear_screen, show_screen,
set_pixel, get_pixel, draw_string, getkey. L'écran fait 384 x 192 pixels.

- Tests : press(...) prépare des touches ; getkey() les rend une par une,
  puis 0. Après IDLE_LIMIT appels sans touche, Stop est levée (pour qu'un
  test ne tourne pas sans fin).
- Fenêtre : python python/emu/play.py (tkinter).
"""

W, H = 384, 192
IDLE_LIMIT = 20000


class Stop(Exception):
    """Plus de touches à jouer : le test s'arrête là."""


fb = [[(255, 255, 255)] * W for _ in range(H)]
texts = []           # textes de l'image en cours : (x, y, texte, couleur, taille)
shown = []           # textes de la dernière image affichée
frames = 0
_keys = []
_idle = 0
on_show = None       # rappel de la fenêtre (play.py)
_released = True     # la dernière touche rendue a été relâchée
key_source = None    # rappel qui fournit la touche enfoncée (play.py)


def reset():
    global frames, _idle, _released
    for row in fb:
        row[:] = [(255, 255, 255)] * W
    texts.clear()
    shown.clear()
    _keys.clear()
    frames = 0
    _idle = 0
    _released = True


def press(*codes):
    _keys.extend(codes)


def _check_color(c):
    if len(c) != 3 or any(not 0 <= v <= 255 for v in c):
        raise ValueError("couleur invalide : %r" % (c,))


def clear_screen():
    for row in fb:
        row[:] = [(255, 255, 255)] * W
    texts.clear()


def set_pixel(x, y, color=(0, 0, 0)):
    _check_color(color)
    if 0 <= x < W and 0 <= y < H:       # hors écran : ignoré, comme sur la calculatrice
        fb[y][x] = tuple(color)


def get_pixel(x, y):
    if 0 <= x < W and 0 <= y < H:
        return fb[y][x]
    return None


def draw_string(x, y, s, color=(0, 0, 0), size="medium"):
    _check_color(color)
    if size not in ("small", "medium", "large"):
        raise ValueError("taille inconnue : %r" % size)
    if any(ord(ch) > 126 for ch in s):
        raise ValueError("texte non ASCII : %r" % s)
    # Le texte efface ce qui était dessous à cet endroit.
    texts[:] = [t for t in texts if not (t[0] == x and t[1] == y)]
    texts.append((x, y, s, tuple(color), size))


def show_screen():
    global frames
    frames += 1
    shown[:] = list(texts)
    if on_show:
        on_show()


def getkey():
    # Chaque touche préparée est « enfoncée » pendant un appel, puis
    # « relâchée » (0) pendant au moins un appel avant la suivante.
    global _idle, _released
    if key_source:
        return key_source()
    if _keys and _released:
        _idle = 0
        _released = False
        return _keys.pop(0)
    if not _released:
        _released = True
        return 0
    _idle += 1
    if _idle > IDLE_LIMIT:
        raise Stop()
    return 0
