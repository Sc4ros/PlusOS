# PlusOS Lite : outils communs (dessin, clavier, couleurs).
# MicroPython 1.9.4 de la Graph Math+ : pas de f-string, ASCII seulement.
from casioplot import *

W = 384
H = 192

# Codes de getkey() : rangee x 10 + colonne (voir docs/RESEARCH.md).
K_UP = 14
K_DOWN = 34
K_LEFT = 23
K_RIGHT = 25
K_OK = 24
K_EXE = 95
K_BACK = 22
DIGITS = {91: 0, 81: 1, 82: 2, 83: 3, 71: 4, 72: 5, 73: 6, 61: 7, 62: 8, 63: 9}

BLACK = (0, 0, 0)
WHITE = (255, 255, 255)
BLUE = (40, 116, 232)
NAVY = (28, 40, 72)
GRAY = (150, 156, 170)
LIGHT = (234, 238, 246)
RED = (220, 60, 70)
GREEN = (70, 180, 90)
YELLOW = (250, 196, 60)


def rect(x, y, w, h, c):
  # Rectangle plein (casioplot n'a que set_pixel).
  for j in range(y, y + h):
    for i in range(x, x + w):
      set_pixel(i, j, c)


def box(x, y, w, h, c):
  # Contour d'un rectangle.
  for i in range(x, x + w):
    set_pixel(i, y, c)
    set_pixel(i, y + h - 1, c)
  for j in range(y, y + h):
    set_pixel(x, j, c)
    set_pixel(x + w - 1, j, c)


def line(x0, y0, x1, y1, c):
  dx = abs(x1 - x0)
  dy = -abs(y1 - y0)
  sx = 1 if x0 < x1 else -1
  sy = 1 if y0 < y1 else -1
  e = dx + dy
  while True:
    set_pixel(x0, y0, c)
    if x0 == x1 and y0 == y1:
      return
    e2 = 2 * e
    if e2 >= dy:
      e += dy
      x0 += sx
    if e2 <= dx:
      e += dx
      y0 += sy


def text(x, y, s, c=BLACK, size="medium"):
  draw_string(x, y, s, c, size)


def header(title, right=""):
  # Bandeau du haut : 16 pixels.
  rect(0, 0, W, 16, NAVY)
  text(4, 1, title, WHITE)
  if right:
    text(W - 4 - 8 * len(right), 1, right, WHITE)


def screen(title, right=""):
  clear_screen()
  header(title, right)


def key():
  # Touche enfoncee maintenant, ou 0 (getkey ne bloque pas : a verifier).
  k = getkey()
  return k if k else 0


def wait_key():
  # Attend un appui, puis le relachement (un appui = une action).
  k = 0
  while k == 0:
    k = key()
  n = 0
  while key() == k and n < 2000:
    n += 1
  return k


def message(title, lines):
  # Fenetre au centre ; OK ou BACK pour fermer.
  rect(40, 50, 304, 20 + 14 * len(lines), WHITE)
  box(40, 50, 304, 20 + 14 * len(lines), BLUE)
  rect(41, 51, 302, 15, BLUE)
  text(48, 52, title, WHITE)
  y = 70
  for s in lines:
    text(48, y, s, BLACK, "small")
    y += 14
  show_screen()
  while True:
    k = wait_key()
    if k == K_OK or k == K_EXE or k == K_BACK:
      return


def menu(title, items, sel=0):
  # Liste verticale : fleches, OK pour choisir, BACK pour quitter (-1).
  while True:
    screen(title)
    for i in range(len(items)):
      y = 24 + 18 * i
      if i == sel:
        rect(8, y - 2, W - 16, 17, LIGHT)
        rect(8, y - 2, 3, 17, BLUE)
      text(18, y, items[i], BLUE if i == sel else BLACK)
    text(4, H - 14, "OK choisir  BACK retour", GRAY, "small")
    show_screen()
    k = wait_key()
    if k == K_UP:
      sel = (sel - 1) % len(items)
    elif k == K_DOWN:
      sel = (sel + 1) % len(items)
    elif k == K_OK or k == K_EXE:
      return sel
    elif k == K_BACK:
      return -1
