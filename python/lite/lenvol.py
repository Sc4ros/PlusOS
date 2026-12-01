# PlusOS Lite : Envol. OK ou haut pour remonter, BACK pour quitter.
# Les colonnes sont de simples traits : on efface et redessine peu de pixels.
from pl import *
from random import randint

E_X = 60
E_GAP = 64
E_TOP = 18


def e_col(x, gap_y, c):
  for y in range(E_TOP, H):
    if y < gap_y - E_GAP // 2 or y > gap_y + E_GAP // 2:
      set_pixel(x, y, c)
      set_pixel(x + 1, y, c)


def e_plane(y, c):
  rect(E_X - 5, y - 2, 10, 4, c)


def e_hit(y, cols):
  if y < E_TOP + 2 or y > H - 3:
    return True
  for cx, gy in cols:
    if cx - 6 <= E_X <= cx + 7 and (y < gy - E_GAP // 2 + 2 or y > gy + E_GAP // 2 - 2):
      return True
  return False


def envol():
  screen("Envol", "0")
  y = 96.0
  vy = 0.0
  cols = [[W + 40 * i * 3, randint(60, 150)] for i in range(3)]
  score = 0
  started = False
  e_plane(int(y), BLUE)
  text(110, 90, "OK pour decoller", GRAY)
  show_screen()
  while True:
    k = key()
    if k == K_BACK:
      return score
    if k == K_OK or k == K_UP or k == K_EXE:
      if not started:
        rect(110, 90, 140, 14, WHITE)
      started = True
      vy = -2.6
    if not started:
      continue
    e_plane(int(y), WHITE)
    vy += 0.25
    y += vy
    for c in cols:
      e_col(c[0], c[1], WHITE)
      c[0] -= 3
      if c[0] < -4:
        c[0] = max(cc[0] for cc in cols) + 120
        c[1] = randint(60, 150)
        score += 1
        rect(W - 60, 0, 60, 16, NAVY)
        text(W - 4 - 8 * len(str(score)), 1, str(score), WHITE)
      if 0 <= c[0] < W - 2:
        e_col(c[0], c[1], GREEN)
    if e_hit(int(y), cols):
      message("Crash", ["Score : " + str(score), "OK pour revenir"])
      return score
    e_plane(int(y), BLUE)
    show_screen()
