# PlusOS Lite : Snake. Fleches pour tourner, BACK pour quitter.
# On ne redessine que la tete et la queue : set_pixel est lent.
from pl import *
from random import randint

SN_C = 12
SN_W = 32
SN_H = 14
SN_Y = 20


def sn_cell(x, y, c):
  rect(x * SN_C + 1, SN_Y + y * SN_C + 1, SN_C - 2, SN_C - 2, c)


def sn_food(body):
  while True:
    f = (randint(0, SN_W - 1), randint(0, SN_H - 1))
    if f not in body:
      return f


def sn_step(body, d, food):
  # Avance d'une case. Retourne (corps, mange, mort).
  hx = body[0][0] + d[0]
  hy = body[0][1] + d[1]
  if hx < 0 or hy < 0 or hx >= SN_W or hy >= SN_H:
    return body, False, True
  eat = (hx, hy) == food
  rest = body if eat else body[:-1]
  if (hx, hy) in rest:
    return body, False, True
  return [(hx, hy)] + rest, eat, False


def snake(speed=6):
  body = [(8, 7), (7, 7), (6, 7)]
  d = (1, 0)
  food = sn_food(body)
  score = 0
  screen("Snake", "0")
  box(0, SN_Y - 1, SN_W * SN_C, SN_H * SN_C + 2, GRAY)
  for b in body:
    sn_cell(b[0], b[1], GREEN)
  sn_cell(food[0], food[1], RED)
  show_screen()
  t = 0
  while True:
    k = key()
    if k == K_BACK:
      return score
    if k == K_UP and d[1] == 0:
      d = (0, -1)
    elif k == K_DOWN and d[1] == 0:
      d = (0, 1)
    elif k == K_LEFT and d[0] == 0:
      d = (-1, 0)
    elif k == K_RIGHT and d[0] == 0:
      d = (1, 0)
    t += 1
    if t < speed:
      continue
    t = 0
    tail = body[-1]
    body, eat, dead = sn_step(body, d, food)
    if dead:
      message("Perdu", ["Score : " + str(score), "OK pour revenir"])
      return score
    sn_cell(body[1][0], body[1][1], GREEN)
    sn_cell(body[0][0], body[0][1], YELLOW)
    if eat:
      score += 10
      food = sn_food(body)
      sn_cell(food[0], food[1], RED)
      rect(W - 60, 0, 60, 16, NAVY)
      text(W - 4 - 8 * len(str(score)), 1, str(score), WHITE)
      if speed > 2 and score % 50 == 0:
        speed -= 1
    else:
      sn_cell(tail[0], tail[1], WHITE)
    show_screen()
