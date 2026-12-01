# PlusOS Lite : 2048. Fleches pour glisser, BACK pour quitter.
from pl import *
from random import randint

G_T = 40
G_X = 100
G_Y = 22
G_COL = [LIGHT, (236, 242, 255), (204, 222, 255), (140, 190, 255), (90, 160, 250),
         (60, 120, 230), (110, 90, 220), (160, 80, 210), (210, 70, 170),
         (240, 90, 120), (250, 140, 70), (240, 190, 40), (40, 190, 140)]


def g_slide_line(line):
  # Glisse une ligne vers le debut. Retourne (ligne, points).
  vals = [v for v in line if v]
  out = []
  pts = 0
  i = 0
  while i < len(vals):
    if i + 1 < len(vals) and vals[i] == vals[i + 1]:
      out.append(vals[i] * 2)
      pts += vals[i] * 2
      i += 2
    else:
      out.append(vals[i])
      i += 1
  return out + [0] * (4 - len(out)), pts


def g_move(g, d):
  # d : 0 gauche, 1 droite, 2 haut, 3 bas. Retourne (grille, points, bouge).
  n = [row[:] for row in g]
  pts = 0
  for a in range(4):
    if d < 2:
      line = n[a][:] if d == 0 else n[a][::-1]
    else:
      line = [n[b][a] for b in range(4)]
      if d == 3:
        line = line[::-1]
    res, p = g_slide_line(line)
    pts += p
    if d == 1 or d == 3:
      res = res[::-1]
    for b in range(4):
      if d < 2:
        n[a][b] = res[b]
      else:
        n[b][a] = res[b]
  return n, pts, n != g


def g_add(g):
  free = [(x, y) for y in range(4) for x in range(4) if g[y][x] == 0]
  if free:
    x, y = free[randint(0, len(free) - 1)]
    g[y][x] = 4 if randint(0, 9) == 0 else 2


def g_can_move(g):
  for d in range(4):
    if g_move(g, d)[2]:
      return True
  return False


def g_tile(x, y, v):
  e = 0
  t = v
  while t > 1:
    t //= 2
    e += 1
  c = G_COL[e if e < len(G_COL) else len(G_COL) - 1]
  px = G_X + x * (G_T + 4)
  py = G_Y + y * (G_T + 4)
  rect(px, py, G_T, G_T, c)
  if v:
    s = str(v)
    text(px + (G_T - 8 * len(s)) // 2, py + 12, s, BLACK if v < 8 else WHITE)


def jeu2048():
  g = [[0] * 4 for i in range(4)]
  g_add(g)
  g_add(g)
  score = 0
  screen("2048", "0")
  old = [[-1] * 4 for i in range(4)]
  while True:
    for y in range(4):
      for x in range(4):
        if g[y][x] != old[y][x]:
          g_tile(x, y, g[y][x])
    old = [row[:] for row in g]
    rect(W - 80, 0, 80, 16, NAVY)
    text(W - 4 - 8 * len(str(score)), 1, str(score), WHITE)
    show_screen()
    if not g_can_move(g):
      message("Fini", ["Score : " + str(score), "OK pour revenir"])
      return score
    k = wait_key()
    if k == K_BACK:
      return score
    d = {K_LEFT: 0, K_RIGHT: 1, K_UP: 2, K_DOWN: 3}.get(k, -1)
    if d < 0:
      continue
    g2, pts, moved = g_move(g, d)
    if moved:
      g = g2
      score += pts
      g_add(g)
