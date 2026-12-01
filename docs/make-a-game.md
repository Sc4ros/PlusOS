# Écrire un jeu pour PlusOS

Ce guide va de zéro à un jeu jouable dans le lanceur, testé sur PC.

## 1. Créer le squelette

```sh
python tools/new_game.py course "Course folle" "Crazy race"
```

L'outil crée `games/course/` (code C, `README.md`, `game.json`) et inscrit le
jeu à trois endroits, aux lignes repères `tools/new_game.py` :

| Fichier | Ce qui est ajouté |
|---|---|
| `games/game.h` | `extern plus_game_t const game_course;` |
| `launcher/CMakeLists.txt` | le fichier source |
| `launcher/src/catalog.c` | la fonction d'ouverture et la tuile de l'onglet Jeux |

Le squelette est déjà jouable : un point à attraper avant la fin du temps.

L'identifiant fait 2 à 15 caractères (lettres minuscules et chiffres). Il sert
aussi de nom de section pour le record dans `PLUSOS.SAV` (en majuscules,
11 caractères au plus).

## 2. Compiler et jouer sur PC

```sh
cmake -S . -B build-pc
cmake --build build-pc
build-pc/launcher/plusos            # SDL2 requis pour la fenêtre
```

Le jeu apparaît à la fin de l'onglet Jeux. Les touches du clavier sont
listées dans [KEYS.md](KEYS.md).

## 3. Ce que fait le lanceur, ce que fait le jeu

Le lanceur gère l'écran titre (avec le record), la pause (BACK), l'écran de
fin et la sauvegarde du record. Le jeu ne remplit qu'une structure
`plus_game_t` (voir `games/game.h`) :

| Champ | Rôle |
|---|---|
| `start()` | nouvelle partie ; le hasard (`plus_rand`) est déjà initialisé |
| `key(key, repeat)` | une touche appuyée, ou répétée si on la garde enfoncée |
| `step(now_ms)` | avance le jeu jusqu'à `now_ms` ; retourne `true` s'il faut redessiner |
| `draw()` | dessine tout l'écran |
| `score()` | le score, comparé au record |
| `over()` | `true` quand la partie est finie |
| `won()` | facultatif : la partie finie est gagnée |

`now_ms` part de 0 au début de la partie et s'arrête pendant la pause. Ne
lis pas l'horloge toi-même : passe toujours par `now_ms`, sinon la pause et
les tests ne marchent plus.

## 4. Règles à respecter

- **Pas de virgule flottante dans les boucles.** La calculatrice n'a pas de
  FPU. Utilise les entiers, ou `<plus/fixed.h>` (sinus et cosinus en Q14).
- **Pas d'accès direct au matériel ni aux fichiers.** Tout passe par le SDK
  (`plus_gfx_*`, `plus_text*`, `plus_ui_*`). Le record est sauvé par le
  lanceur.
- **Reste dans la zone sûre** (`PLUS_SAFE_X`, `PLUS_SAFE_W`) pour le texte
  important : les bords de l'écran de 396×224 peuvent être coupés.
- **Un jeu original.** Un genre connu (un serpent, des blocs qui tombent) est
  permis. Le nom, les personnages, les dessins et l'apparence d'un jeu
  existant ne le sont pas.
- **Textes en deux langues** avec `PLUS_TR("français", "English")`.
- **Pas de grosse mémoire statique.** Garde les tableaux sous quelques
  dizaines de Kio : tout le lanceur tient dans 1,5 Mio.

## 5. Tester

Ajoute au moins un test dans `tests/c/` : une partie jouée avec des touches
fixes et une graine de hasard fixe, puis une image de référence.

```sh
build-pc/tests/c/plus_tests.exe games            # un groupe
PLUS_UPDATE_GOLDEN=1 build-pc/tests/c/plus_tests  # nouvelles images de référence
```

Puis la taille :

```sh
bash tools/build_g3a.sh cw
python tools/size_report.py --build build/launcher-cw   # Kio par fichier source
```

## 6. Changer l'icône

Le squelette utilise l'icône de la démo (`ICON_DEMO`). Pour la tienne, ajoute
une valeur à l'énumération `ICON_*` de `launcher/src/lc.h`. Dessine-la ensuite
dans la fonction des icônes de `launcher/src/catalog.c`. Les icônes sont
dessinées en code, pas en image.
