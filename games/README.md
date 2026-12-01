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

Les jeux 3D utilisent `<plus/fixed.h>` : sinus et cosinus en entiers (Q14), angles de 0 à 1023.

Pour Morpion et Aligne 4, on joue une série de manches contre l'ordinateur : une victoire rapporte 3 points, un nul 1 point, et la série s'arrête à la première défaite. L'ordinateur de Morpion se trompe une fois sur quatre (sinon il est imbattable). Celui d'Aligne 4 prévoit 4 coups d'avance.

Les graphismes, les couleurs et les textes sont originaux, faits pour PlusOS. Caisses a des niveaux originaux, et un test prouve que chacun a une solution (solveur en largeur dans `tests/c/test_more.c`). Blocs reprend un genre de jeu connu (des pièces de 4 cases qui tombent), mais pas le nom, les couleurs ni l'apparence d'un jeu existant.

## Ajouter un jeu

1. Créer `games/<nom>/<nom>.c` avec un `plus_game_t const game_<nom>`.
2. Le déclarer dans `game.h` et ajouter le fichier à `LAUNCHER_CORE_SOURCES` (`launcher/CMakeLists.txt`).
3. Ajouter une ligne dans le tableau `apps` de `launcher/src/catalog.c`, avec une icône.
4. Écrire des tests dans `tests/c/test_games.c`.
