# PlusOS Lite (Python officiel, sans MPM)

PlusOS Lite est une petite version de PlusOS écrite en MicroPython pour l'**application Python officielle** de la Graph Math+. Elle ne demande ni MPM ni aucune modification de la calculatrice : on copie des fichiers `.py`, c'est tout.

## Contenu

| Script | Contenu |
|---|---|
| `plusos.py` | Écran d'accueil, menu, lecteur de fiches, code secret (niveau 6B) |
| `pl.py` | Outils communs : rectangles, lignes, texte, clavier, menus |
| `lsnake.py`, `l2048.py`, `lmorp.py`, `lmines.py`, `lenvol.py` | Snake, 2048, Morpion, Démineur, Envol |
| `lfiches.py` | Les fiches de cours, converties en ASCII par `tools/pmd2lite.py` |
| `diag.py` | Diagnostic à lancer une fois : lecture du clavier, codes des touches, vitesse |

**Installer** : `python tools/pack_lite.py` prépare `dist/plusos-lite/` (fins de ligne CR+LF et `LISEZMOI.txt`). On peut aussi prendre l'artefact `plusos-lite` de la CI. Copie les fichiers à la racine de la calculatrice, ouvre l'appli Python, puis lance `plusos.py`.

## Code secret (niveau 6B)

Sur l'écran d'accueil, tape **1 7 2 9** (la variable `CODE` en haut de `plusos.py`). Le menu secret s'ouvre : test du clavier, champ d'étoiles en bonus, « À propos ».

La variante « script au nom banal qui ouvre le menu » n'est **pas** faite. Ce serait un moyen de cacher du contenu, ce que PlusOS s'interdit (pas d'aide pour cacher du contenu pendant un examen). PlusOS Lite s'affiche toujours sous son nom.

## Contraintes de l'appli Python

D'après le manuel Casio de la fx-CG100 v2.20, lu le 01/12/2026 (voir [RESEARCH.md](RESEARCH.md)) :

| Contrainte | Conséquence dans PlusOS Lite |
|---|---|
| MicroPython 1.9.4 | Pas de f-string ni d'opérateur `:=` ; les tests le vérifient |
| 300 lignes de 255 caractères par script | Un fichier par jeu ; les fiches sont coupées en lignes courtes |
| Texte de `draw_string` en ASCII seulement | Pas d'accents (« Demineur ») |
| Noms de fichiers en ASCII ; au-delà de 8 caractères, ils sont raccourcis à l'affichage | Noms de 8 caractères au plus |
| Fins de ligne CR+LF, indentation de 2 espaces | `pack_lite.py` convertit ; le code est indenté de 2 espaces |
| `casioplot` : `set_pixel`, `get_pixel`, `draw_string` (3 tailles), `clear_screen`, `show_screen`, `getkey` ; zone de 384 × 192 | Pas de rectangle plein : on ne redessine que ce qui change (tête et queue du serpent, tuiles modifiées, traits des colonnes d'Envol) |
| Import entre scripts : `from fichier import *` | Le menu importe chaque jeu de cette façon |
| Pas de module `time` | Les vitesses se règlent en nombre de tours de boucle |

**Non vérifié** :
- `getkey()` rend-il 0 tout de suite quand aucune touche n'est enfoncée, ou attend-il un appui ? PlusOS Lite suppose la première réponse. L'étape 1 de `diag.py` le montre : le compteur doit tourner sans toucher au clavier.
- Les codes de BACK et de quelques autres touches sont déduits, pas vérifiés : l'étape 2 de `diag.py` les affiche.
- La vitesse de `set_pixel` : l'étape 3 de `diag.py`, à chronométrer.
- La taille du tas : le menu importe tous les jeux d'un coup. S'il manque de mémoire, il faudra charger les jeux un par un.

## Essayer sur PC

```
python python/emu/play.py
```

Ce script ouvre une fenêtre avec un faux module `casioplot` (`python/emu/casioplot.py`). Clavier : flèches, Espace = OK, Entrée = EXE, Échap = BACK, chiffres.

Les tests (`tests/test_lite.py`) utilisent le même faux module : ils vérifient les contraintes ci-dessus, la logique des jeux et des parties entières jouées avec des touches préparées.
