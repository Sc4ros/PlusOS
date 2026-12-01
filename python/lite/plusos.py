# PlusOS Lite : menu principal (application Python officielle, sans MPM).
# Lancer ce script : les jeux et les fiches s'ouvrent depuis ce menu.
# Code secret (niveau 6B) : taper les chiffres de CODE sur l'ecran d'accueil
# pour ouvrir le menu secret (bonus et test du clavier).
from pl import *
from lsnake import *
from l2048 import *
from lmorp import *
from lmines import *
from lenvol import *
from lfiches import *

CODE = "1729"
VERSION = "0.1.0"


def wrap(s, n):
  # Coupe une ligne en morceaux de n caracteres au plus, aux espaces.
  out = []
  while len(s) > n:
    cut = s.rfind(" ", 0, n)
    if cut <= 0:
      cut = n
    out.append(s[:cut])
    s = s[cut:].lstrip()
  out.append(s)
  return out


def read_fiche(title, lines):
  rows = []
  for s in lines:
    rows += wrap(s, 46)
  top = 0
  per = 11
  while True:
    screen(title, str(top + 1) + "/" + str(len(rows)))
    for i in range(per):
      if top + i < len(rows):
        r = rows[top + i]
        c = BLUE if r[:2] == "==" else (GREEN if r[:1] == "|" else BLACK)
        text(6, 20 + 15 * i, r, c, "small")
    text(4, H - 12, "Haut/bas : defiler  BACK : retour", GRAY, "small")
    show_screen()
    k = wait_key()
    if k == K_BACK:
      return
    if k == K_DOWN and top + per < len(rows):
      top += 1
    elif k == K_UP and top > 0:
      top -= 1
    elif k == K_RIGHT:
      top = min(top + per, max(0, len(rows) - per))
    elif k == K_LEFT:
      top = max(0, top - per)


def fiches():
  sel = 0
  while True:
    sel = menu("Fiches de cours", [f[0] for f in FICHES], sel)
    if sel < 0:
      return
    read_fiche(FICHES[sel][0], FICHES[sel][1])


def key_test():
  # Affiche le code de chaque touche : utile pour verifier docs/KEYS.md.
  last = 0
  screen("Test du clavier")
  text(6, 24, "Appuie sur une touche.", BLACK)
  text(6, 44, "BACK deux fois pour quitter.", GRAY, "small")
  show_screen()
  while True:
    k = wait_key()
    if k == K_BACK and last == K_BACK:
      return
    last = k
    rect(6, 70, 300, 40, WHITE)
    text(6, 70, "Code : " + str(k), BLUE, "large")
    show_screen()


def stars():
  # Bonus : un champ d'etoiles. BACK pour quitter.
  from random import randint
  pts = [[randint(-180, 180), randint(-90, 90), randint(10, 100)] for i in range(40)]
  while True:
    clear_screen()
    for p in pts:
      p[2] -= 2
      if p[2] <= 2:
        p[0] = randint(-180, 180)
        p[1] = randint(-90, 90)
        p[2] = 100
      x = 192 + p[0] * 40 // p[2]
      y = 96 + p[1] * 40 // p[2]
      set_pixel(x, y, BLACK)
    show_screen()
    if key() == K_BACK:
      return


def secret():
  while True:
    s = menu("Menu secret", ["Test du clavier", "Etoiles (bonus)", "A propos"])
    if s < 0:
      return
    if s == 0:
      key_test()
    elif s == 1:
      stars()
    else:
      message("PlusOS Lite " + VERSION, ["Python officiel, sans MPM.",
                                         "Logiciel libre (GPL-3.0)."])


def home():
  # Ecran d'accueil : OK ouvre le menu ; les chiffres forment le code.
  typed = ""
  while True:
    screen("PlusOS Lite", VERSION)
    text(110, 60, "PlusOS Lite", BLUE, "large")
    text(80, 96, "Jeux et fiches pour la Graph Math+", BLACK, "small")
    text(120, 130, "OK : ouvrir le menu", GRAY, "small")
    text(120, 146, "BACK : quitter", GRAY, "small")
    show_screen()
    k = wait_key()
    if k in DIGITS:
      typed = (typed + str(DIGITS[k]))[-len(CODE):]
      if typed == CODE:
        typed = ""
        secret()
      continue
    if k == K_BACK:
      return
    if k == K_OK or k == K_EXE:
      main_menu()


def main_menu():
  items = ["Snake", "2048", "Morpion", "Demineur", "Envol", "Fiches de cours"]
  games = [snake, jeu2048, morpion, demineur, envol, fiches]
  sel = 0
  while True:
    sel = menu("PlusOS Lite", items, sel)
    if sel < 0:
      return
    games[sel]()


home()
