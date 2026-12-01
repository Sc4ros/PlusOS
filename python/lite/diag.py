# PlusOS Lite : diagnostic de l'application Python (a lancer une fois).
# 1. Compteur : s'il augmente sans toucher au clavier, getkey() ne bloque pas.
# 2. Codes : chaque touche affiche son code (a recopier dans docs/KEYS.md).
# 3. Vitesse : dessine 20 lignes de 384 pixels ; chronometre la duree.
# EXE passe a l'etape suivante, BACK deux fois quitte.
from casioplot import *


def step1():
  n = 0
  while True:
    k = getkey()
    n += 1
    if n % 50 == 0:
      clear_screen()
      draw_string(0, 0, "1. Compteur : " + str(n), (0, 0, 0))
      draw_string(0, 20, "Derniere touche : " + str(k), (0, 0, 0))
      draw_string(0, 40, "EXE (95) : etape suivante", (100, 100, 100))
      show_screen()
    if k == 95:
      return


def step2():
  last = 0
  while getkey() == 95:
    pass
  clear_screen()
  draw_string(0, 0, "2. Appuie sur chaque touche", (0, 0, 0))
  show_screen()
  while True:
    k = getkey()
    if k and k != last:
      clear_screen()
      draw_string(0, 0, "2. Code de la touche :", (0, 0, 0))
      draw_string(0, 30, str(k), (0, 0, 200), "large")
      draw_string(0, 70, "EXE : etape suivante", (100, 100, 100))
      show_screen()
      if k == 95:
        return
    last = k


def step3():
  while getkey() == 95:
    pass
  clear_screen()
  draw_string(0, 0, "3. Chronometre a partir de maintenant", (0, 0, 0))
  show_screen()
  for y in range(40, 60):
    for x in range(384):
      set_pixel(x, y, (40, 116, 232))
  show_screen()
  draw_string(0, 80, "Fini : 7680 pixels dessines.", (0, 0, 0))
  draw_string(0, 100, "Note la duree, puis envoie-la.", (0, 0, 0))
  show_screen()


step1()
step2()
step3()
