# PlusOS Lite : Demineur. Fleches, OK ouvrir, EXE drapeau, BACK quitter.
from pl import *
from random import randint

D_W = 16
D_H = 9
D_N = 18
D_C = 20
D_X = 32
D_Y = 18


def d_place(fx, fy):
  # Les mines evitent la premiere case et ses voisines.
  mines = set()
  while len(mines) < D_N:
    x = randint(0, D_W - 1)
    y = randint(0, D_H - 1)
    if abs(x - fx) > 1 or abs(y - fy) > 1:
      mines.add((x, y))
  return mines


def d_near(mines, x, y):
  n = 0
  for dy in (-1, 0, 1):
    for dx in (-1, 0, 1):
      if (x + dx, y + dy) in mines:
        n += 1
  return n


def d_open(mines, opened, x, y):
  # Ouvre la case et la zone vide autour (pile, pas de recursion).
  todo = [(x, y)]
  while todo:
    cx, cy = todo.pop()
    if (cx, cy) in opened:
      continue
    opened.add((cx, cy))
    if d_near(mines, cx, cy) == 0:
      for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
          nx = cx + dx
          ny = cy + dy
          if 0 <= nx < D_W and 0 <= ny < D_H and (nx, ny) not in opened:
            todo.append((nx, ny))


def d_cell(mines, opened, flags, x, y, cur, boom):
  px = D_X + x * D_C
  py = D_Y + y * D_C
  if (x, y) in opened or (boom and (x, y) in mines):
    rect(px, py, D_C - 1, D_C - 1, RED if (x, y) in mines else LIGHT)
    n = d_near(mines, x, y)
    if (x, y) not in mines and n:
      text(px + 6, py + 3, str(n), BLUE)
  else:
    rect(px, py, D_C - 1, D_C - 1, (110, 150, 210))
    if (x, y) in flags:
      text(px + 6, py + 3, "F", RED)
  if cur:
    box(px, py, D_C - 1, D_C - 1, YELLOW)


def demineur():
  mines = None
  opened = set()
  flags = set()
  cx = D_W // 2
  cy = D_H // 2
  screen("Demineur", str(D_N))
  for y in range(D_H):
    for x in range(D_W):
      d_cell(set(), opened, flags, x, y, x == cx and y == cy, False)
  show_screen()
  while True:
    k = wait_key()
    ox, oy = cx, cy
    if k == K_BACK:
      return 0
    if k == K_LEFT and cx > 0:
      cx -= 1
    elif k == K_RIGHT and cx < D_W - 1:
      cx += 1
    elif k == K_UP and cy > 0:
      cy -= 1
    elif k == K_DOWN and cy < D_H - 1:
      cy += 1
    elif k == K_EXE and (cx, cy) not in opened:
      if (cx, cy) in flags:
        flags.discard((cx, cy))
      else:
        flags.add((cx, cy))
    elif k == K_OK and (cx, cy) not in flags:
      if mines is None:
        mines = d_place(cx, cy)
      if (cx, cy) in mines:
        for (x, y) in mines:
          d_cell(mines, opened, flags, x, y, False, True)
        show_screen()
        message("Boum !", ["Perdu.", "OK pour revenir"])
        return 0
      d_open(mines, opened, cx, cy)
      for y in range(D_H):
        for x in range(D_W):
          if (x, y) in opened:
            d_cell(mines, opened, flags, x, y, False, False)
      if len(opened) == D_W * D_H - D_N:
        message("Bravo !", ["Toutes les mines", "sont evitees."])
        return 1
    m = mines if mines else set()
    d_cell(m, opened, flags, ox, oy, False, False)
    d_cell(m, opened, flags, cx, cy, True, False)
    show_screen()
