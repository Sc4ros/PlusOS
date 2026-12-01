# PlusOS Lite : Morpion contre la calculatrice.
# Fleches pour choisir la case, OK pour jouer, BACK pour quitter.
from pl import *
from random import randint

M_LINES = [(0, 1, 2), (3, 4, 5), (6, 7, 8), (0, 3, 6), (1, 4, 7), (2, 5, 8),
           (0, 4, 8), (2, 4, 6)]
M_X = 120
M_Y = 24
M_C = 50


def m_winner(b):
  # 1 joueur, 2 calculatrice, 3 nul, 0 en cours.
  for a, c, d in M_LINES:
    if b[a] and b[a] == b[c] == b[d]:
      return b[a]
  return 3 if 0 not in b else 0


def m_best(b, who):
  # Minimax : (score, case). La calculatrice joue 2.
  w = m_winner(b)
  if w == 2:
    return 1, -1
  if w == 1:
    return -1, -1
  if w == 3:
    return 0, -1
  best = (-2, -1) if who == 2 else (2, -1)
  for i in range(9):
    if b[i] == 0:
      b[i] = who
      s = m_best(b, 3 - who)[0]
      b[i] = 0
      if (who == 2 and s > best[0]) or (who == 1 and s < best[0]):
        best = (s, i)
  return best


def m_cpu(b):
  # Une fois sur quatre, un coup au hasard : on peut gagner.
  free = [i for i in range(9) if b[i] == 0]
  if randint(0, 3) == 0:
    return free[randint(0, len(free) - 1)]
  return m_best(b, 2)[1]


def m_draw(b, cur):
  screen("Morpion")
  for k in range(1, 3):
    rect(M_X + k * M_C - 1, M_Y, 2, 3 * M_C, GRAY)
    rect(M_X, M_Y + k * M_C - 1, 3 * M_C, 2, GRAY)
  for i in range(9):
    x = M_X + (i % 3) * M_C
    y = M_Y + (i // 3) * M_C
    if b[i] == 1:
      line(x + 12, y + 12, x + M_C - 12, y + M_C - 12, BLUE)
      line(x + M_C - 12, y + 12, x + 12, y + M_C - 12, BLUE)
    elif b[i] == 2:
      box(x + 13, y + 13, M_C - 26, M_C - 26, RED)
    if i == cur:
      box(x + 3, y + 3, M_C - 6, M_C - 6, YELLOW)
  show_screen()


def morpion():
  b = [0] * 9
  cur = 4
  while True:
    m_draw(b, cur)
    w = m_winner(b)
    if w:
      msg = ["Tu as gagne !", "Perdu.", "Match nul."][w - 1]
      message("Fin", [msg, "OK pour revenir"])
      return 1 if w == 1 else 0
    k = wait_key()
    if k == K_BACK:
      return 0
    if k == K_LEFT and cur % 3 > 0:
      cur -= 1
    elif k == K_RIGHT and cur % 3 < 2:
      cur += 1
    elif k == K_UP and cur > 2:
      cur -= 3
    elif k == K_DOWN and cur < 6:
      cur += 3
    elif (k == K_OK or k == K_EXE) and b[cur] == 0:
      b[cur] = 1
      if not m_winner(b):
        b[m_cpu(b)] = 2
