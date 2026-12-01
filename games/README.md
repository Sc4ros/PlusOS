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

Les graphismes, les couleurs et les textes sont originaux, faits pour PlusOS. Blocs reprend un genre de jeu connu (des pièces de 4 cases qui tombent), mais pas le nom, les couleurs ni l'apparence d'un jeu existant.

## Ajouter un jeu

1. Créer `games/<nom>/<nom>.c` avec un `plus_game_t const game_<nom>`.
2. Le déclarer dans `game.h` et ajouter le fichier à `LAUNCHER_CORE_SOURCES` (`launcher/CMakeLists.txt`).
3. Ajouter une ligne dans le tableau `apps` de `launcher/src/catalog.c`, avec une icône.
4. Écrire des tests dans `tests/c/test_games.c`.
