# Petits jeux intégrés à PlusOS

Chaque jeu est un dossier qui fournit un `plus_game_t` (voir [`game.h`](game.h)). Le lanceur s'occupe de tout le reste :

- l'écran titre, avec le record et les touches ;
- la pause (BACK : Reprendre, Recommencer, Quitter) ;
- la fin de partie ;
- le meilleur score, gardé dans `PLUSOS.SAV`. Il n'est écrit que lorsqu'il est battu.

Le jeu ne gère que la partie en cours. Son horloge part de 0 et s'arrête pendant la pause, ce qui rend ses tests reproductibles.

| Jeu | Dossier | Section de sauvegarde | Touches |
|---|---|---|---|
| Snake | `snake/` | `SNAKE` | Flèches |
| 2048 | `g2048/` | `G2048` | Flèches |
| Blocs | `blocs/` | `BLOCS` | ← → bouger, ↓ descendre, ↑ ou OK tourner, ALPHA tourner à l'envers, EXE lâcher |
| Casse-briques | `bricks/` | `BRICKS` | Maintenir ← → pour la raquette, OK pour lancer |
| Démineur | `mines/` | `MINES` | Flèches, OK ouvrir, EXE drapeau |
| Aligne 4 | `aligne4/` | `ALIGNE4` | ← → puis OK, ou 1 à 7 |
| Morpion | `morpion/` | `MORPION` | Flèches ou pavé numérique, puis OK |
| Raquettes | `pong/` | `PONG` | Maintenir ↑ ↓ |
| Envol | `envol/` | `ENVOL` | OK, ↑ ou EXE : remonter |
| Sudoku | `sudoku/` | `SUDOKU` | Flèches, 1 à 9, DEL ou 0 pour effacer |
| Mémoire | `memoire/` | `MEMOIRE` | Flèches (ou 8 6 2 4) |
| Orbite | `orbite/` | `ORBITE` | Maintenir ← → et OK (tir) |
| Caisses | `caisses/` | `CAISSES` | Flèches, DEL annuler, EXE recommencer |
| Solitaire | `solitaire/` | `SOLITAIR` | Flèches, OK prendre/poser, ↑ ↓ nombre de cartes, EXE vers les fondations |
| Dédale 3D | `dedale/` | `DEDALE` | ↑ ↓ avancer, ← → tourner, 4 6 pas de côté, OK carte |
| Cubes 3D | `cubes/` | `CUBES` | ↑ ↓ ← → marcher et tourner, 8 2 regarder, 4 6 pas de côté, EXE sauter, OK poser, DEL casser, TAB bloc, SHIFT qualité |
| Sauts | `sauts/` | `SAUTS` | ← → courir, OK, ↑ ou EXE sauter (tenir = plus haut) |

Les jeux 3D utilisent `<plus/fixed.h>` : sinus et cosinus en entiers (Q14), angles de 0 à 1023.

Pour Morpion et Aligne 4, on joue une série de manches contre l'ordinateur : une victoire rapporte 3 points, un nul 1 point, et la série s'arrête à la première défaite. L'ordinateur de Morpion se trompe une fois sur quatre (sinon il est imbattable). Celui d'Aligne 4 prévoit 4 coups d'avance.

Les graphismes, les couleurs et les textes sont originaux, faits pour PlusOS. Caisses a des niveaux originaux, et un test prouve que chacun a une solution (solveur en largeur dans `tests/c/test_more.c`). De même, un robot joue les 3 niveaux de Sauts avec la vraie physique et doit les finir sans perdre de vie. Blocs reprend un genre de jeu connu (des pièces de 4 cases qui tombent), mais pas le nom, les couleurs ni l'apparence d'un jeu existant.

## Ajouter un jeu

`python tools/new_game.py <id> "Nom"` fait tout : dossier, code jouable, inscription dans `game.h`, `launcher/CMakeLists.txt` et `launcher/src/catalog.c`. Sauts a été créé ainsi. La suite est dans [docs/make-a-game.md](../docs/make-a-game.md).
