# PlusOS

**Des jeux, des cours et des outils pour la Casio Graph Math+, dans un seul menu.**

PlusOS est un lanceur pour la Graph Math+ (fx-CG100) :

- un écran d'accueil en grille, des thèmes et des réglages ;
- des petits jeux originaux, avec leurs records sauvegardés ;
- un menu secret.

Tout le projet est libre (GPL-3.0) et écrit en C avec [gint](https://git.planet-casio.com/Lephenixnoir/gint).

<p align="center">
  <img src="docs/img/demo.gif" width="792" alt="Animation de démarrage de PlusOS, puis visite du menu et partie de Blocs">
</p>

> **Statut : en développement.** Tout compile et passe les tests automatiques sur PC. Mais PlusOS **n'a pas encore été testé sur une vraie calculatrice** : les premiers essais sont en cours.

## Ce qu'il y a dedans

### Jeux vitrines : 3D et plateformes

| | | |
|---|---|---|
| ![Dédale 3D](docs/img/dedale.png) | ![Cubes 3D](docs/img/cubes.png) | ![Cubes, paysage](docs/img/cubes_paysage.png) |
| **Dédale 3D** : un labyrinthe vu à la première personne, nouveau à chaque niveau | **Cubes 3D** : un monde en cubes où tu poses et casses des blocs | Relief, arbres, plages, ciel |

| | | |
|---|---|---|
| ![Sauts](docs/img/sauts.png) | ![Sauts, niveau de nuit](docs/img/sauts_nuit.png) | |
| **Sauts** : un jeu de plateformes en 3 niveaux, avec défilement et décor en relief | Le 3e niveau, de nuit | |

- **Sauts** : Pix, un petit robot à écharpe, court vers le drapeau. Pièces, bloups à écraser, pics, trous, planches et balises de reprise. Un saut tenu va plus haut. Un robot de test finit les 3 niveaux sans perdre de vie : ils sont donc jouables.
- **Dédale** : murs texturés (pierre, briques, mousse), brume au loin, cristaux à ramasser et portail de sortie, contre la montre. La mini-carte se dévoile au fil de l'exploration.
- **Cubes** : 9 sortes de blocs, gravité et saut, viseur. Le rendu en vraie 3D se fait pixel par pixel. Sur la calculatrice, il démarre en mode rapide (gros pixels) ; SHIFT passe en mode détaillé.

La calculatrice n'a pas de calcul en virgule flottante : toute la 3D est faite avec des entiers, comme dans CGDoom. Sa vitesse réelle sur la Graph Math+ reste à mesurer.

### Jeux

| | | |
|---|---|---|
| ![Snake](docs/img/snake.png) | ![2048](docs/img/2048.png) | ![Blocs](docs/img/blocs.png) |
| **Snake** : le serpent accélère à chaque baie | **2048** : fais glisser, fusionne, vise 2048 | **Blocs** : remplis les lignes avec des pièces qui tombent |
| ![Casse-briques](docs/img/bricks.png) | ![Démineur](docs/img/mines.png) | ![Aligne 4](docs/img/aligne4.png) |
| **Casse-briques** : 3 vies, des niveaux de plus en plus rapides | **Démineur** : la première case n'est jamais une mine | **Aligne 4** : quatre en ligne contre l'ordinateur |
| ![Envol](docs/img/envol.png) | ![Sudoku](docs/img/sudoku.png) | ![Mémoire](docs/img/memoire.png) |
| **Envol** : un avion en papier entre les nuages et les immeubles | **Sudoku** : des grilles générées, toujours à solution unique | **Mémoire** : retiens la suite de couleurs, elle s'allonge à chaque manche |
| ![Raquettes](docs/img/pong.png) | ![Morpion](docs/img/morpion.png) | |
| **Raquettes** : renvoie la balle, le premier à 7 points gagne | **Morpion** : contre l'ordinateur, en série de manches | |
| ![Orbite](docs/img/orbite.png) | ![Caisses](docs/img/caisses.png) | ![Solitaire](docs/img/solitaire.png) |
| **Orbite** : tir spatial, une vague après l'autre | **Caisses** : 8 niveaux à pousser, tous prouvés solubles par un solveur | **Solitaire** : la réussite classique, avec annulation |

En tout : **17 jeux**, la **démo du SDK** et un jeu bonus caché.

Chaque jeu a :

- un écran titre avec ton record ;
- une pause (BACK : Reprendre, Recommencer, Quitter) ;
- un écran de fin de partie.

Les graphismes, les couleurs et les noms sont originaux. Quand un jeu reprend un genre connu, il n'en reprend ni le nom ni l'apparence.

### Cours

| | | |
|---|---|---|
| ![Onglet Cours](docs/img/cours.png) | ![Fiche Pythagore et Thalès](docs/img/cours_pythagore.png) | ![Fiche Second degré](docs/img/cours_second_degre.png) |
| L'onglet Cours : niveau et progression sur chaque fiche | 3e : Pythagore et Thalès | 1re : le second degré |

**58 fiches, de la 3e à la 1re**, en maths et en physique-chimie, rangées par niveau :

- **3e** (17) : nombres et calculs, arithmétique, calcul littéral, équations, fonctions, Pythagore et Thalès, trigonométrie, transformations, espace, statistiques et probabilités ; atomes et ions, transformations chimiques et pH, mouvement, énergie, électricité, gravitation, son et lumière.
- **2de** (21) : intervalles et valeur absolue, puissances et racines, équations et signes, fonctions de référence, variations, fonctions affines, vecteurs, droites, systèmes, statistiques, probabilités, échantillonnage, Python ; atome et tableau périodique, mole, solutions, transformations, mouvement et forces, son, lumière, circuits.
- **1re** (19) : second degré, suites, dérivées, exponentielle, trigonométrie, produit scalaire, géométrie repérée, probabilités conditionnelles, variables aléatoires ; oxydoréduction, dosages, structure des molécules, cohésion et solubilité, travail et énergie, champs, ondes, lentilles et couleurs, énergie électrique, combustions.
- En bonus, les **lois de Newton** (Terminale).

- Le défilement est doux, ← → passe d'une section à l'autre et OK ouvre le sommaire.
- La position de lecture est gardée pour chaque fiche.
- Tu peux écrire tes propres fiches dans un Markdown simplifié avec des formules façon LaTeX : voir [docs/COURS.md](docs/COURS.md).

### Outils

| | | |
|---|---|---|
| ![Outils](docs/img/outils.png) | ![Chronomètre](docs/img/chrono.png) | ![Convertisseur](docs/img/convertisseur.png) |
| L'onglet Outils | Chronomètre avec tours | Convertisseur d'unités |

- **Chronomètre** : jusqu'à 6 tours. Il continue de tourner quand tu quittes l'écran.
- **Minuteur** : tape la durée sur le pavé numérique. L'écran clignote à la fin, car la calculatrice n'a pas de son.
- **Convertisseur** : longueur, masse, température, vitesse, durée, données et énergie.
- **Fichiers** : la liste des fichiers de la calculatrice avec leur taille. DEL supprime un fichier, après confirmation.
- **À propos** : versions, mémoire libre, combinaisons de secours.

### Le lanceur

| | | |
|---|---|---|
| ![Accueil](docs/img/home.png) | ![Réglages en thème sombre](docs/img/settings_dark.png) | ![Menu secret](docs/img/secret.png) |
| Accueil : 4 catégories, grille de tuiles | Réglages : langue, thèmes, animation | Le menu secret |

- **Navigation** : les flèches, OK pour ouvrir, TAB ◀ ▶ pour changer de catégorie, HOME pour quitter. Aucune touche F1 à F6 n'est nécessaire.
- **Thèmes** : Clair, Sombre et Rétro, plus deux thèmes cachés.
- **Français et anglais.**
- **Animations** : démarrage en moins d'une seconde, sélection qui glisse d'une tuile à l'autre, écrans qui glissent quand on les ouvre. Elles se désactivent dans les réglages (« Animations »).
- **Menu secret** : tape ↑ ↑ ↓ ↓ ← → ← → OK sur l'accueil. Il contient :
  - un mode développeur (images par seconde, mémoire) ;
  - le journal ;
  - les jeux et thèmes cachés ;
  - un test du clavier et un test de l'écran.

  Le code se change dans `PLUSOS.CFG`.

### Robustesse

- **Sauvegardes sûres.** Un seul fichier `PLUSOS.SAV` garde tout. Il est écrit d'abord dans un fichier temporaire, puis renommé : une coupure pendant l'écriture ne fait pas perdre la sauvegarde précédente. Si la sauvegarde d'un jeu est abîmée, tu peux effacer **seulement ce jeu**.
- **Démarrage sûr** : maintenir **DEL** au lancement remet les réglages à zéro, sans toucher aux sauvegardes des jeux.
- **Sortie d'urgence** : maintenir **SHIFT** et **ALPHA**, puis appuyer sur **AC**, ferme PlusOS tout de suite et revient au menu Casio.
- **Aucun risque pour la calculatrice** : PlusOS ne modifie jamais l'OS de Casio. Il ne fait que lire et écrire ses propres fichiers dans la mémoire de stockage.

## Mode examen

PlusOS **ne peut pas être lancé en mode examen**, et il ne cherche ni à le contourner, ni à le cacher, ni à le simuler. MPM, qui lance les add-ins, est inactif pendant un examen.

Avant un examen, copie sur ton ordinateur tes fichiers `.g3a` et `PLUSOS.SAV` : ce que devient la mémoire de stockage après un examen n'est pas encore vérifié sur la Graph Math+.

## PlusOS Lite : sans MPM

Pour qui ne veut pas installer MPM, **PlusOS Lite** tourne dans l'**application Python officielle** de la calculatrice. Il contient Snake, 2048, Morpion, Démineur, Envol et les fiches de cours en texte. On copie simplement des fichiers `.py` : voir [docs/LITE.md](docs/LITE.md) et l'artefact `plusos-lite` de la CI.

## PlusOS Studio : compose ton pack

Le dossier [`studio/`](studio) contient le site de PlusOS : une vitrine avec le catalogue, un guide d'installation, une FAQ et le **Studio**. Dans le Studio, on coche ses jeux, on choisit un code secret, et on télécharge un **zip prêt à copier** sur la calculatrice. Une jauge montre la place prise sur les 4,5 Mo. Le zip est fabriqué dans le navigateur, sans rien envoyer.

| | |
|---|---|
| ![Accueil du site](docs/img/site_index.png) | ![Studio](docs/img/site_studio.png) |

Les jeux décochés sont masqués par le fichier `PLUSOS.CFG` (`hide = SNAKE G2048`). **Le site est en ligne : https://sc4ros.github.io/PlusOS/** (mis à jour par la CI à chaque push sur `main`). Détails : [docs/STUDIO.md](docs/STUDIO.md).

## Installer

Il faut une **Graph Math+ (fx-CG100) avec l'OS 02.00** et un **ordinateur Windows** (pour installer MPM une fois).

1. **Installe MPM** avec l'installeur de [Planète Casio](https://www.planet-casio.com/). C'est lui qui permet de lancer des add-ins sur la Graph Math+. **Ne mets plus à jour l'OS de la calculatrice ensuite**, sinon MPM ne marchera plus.
2. **Télécharge `PlusOS_cw.g3a`** dans la [dernière version](https://github.com/Sc4ros/PlusOS/releases) (ou dans les artefacts de la CI, onglet *Actions*).
3. **Branche la calculatrice** en USB et choisis le mode clé USB.
4. **Copie `PlusOS_cw.g3a` à la racine** de la calculatrice, puis éjecte-la proprement.
5. Sur la calculatrice : **HOME → TOOLS → PlusOS**.

Facultatif : copie aussi [`launcher/PLUSOS.CFG`](launcher/PLUSOS.CFG) à la racine pour choisir ton propre code secret ou masquer des jeux. Le guide complet, avec quoi faire en cas de problème : [INSTALL.md](INSTALL.md).

Une version pour **Graph 90+E** (`PlusOS_cg.g3a`) est aussi compilée. Sur ce modèle, F1 sert de OK, et F5/F6 servent de TAB.

## Essayer sur PC

PlusOS tourne aussi sur PC avec le même code. Il faut CMake, un compilateur C, et SDL2 pour avoir une fenêtre :

```
cmake -S . -B build-pc
cmake --build build-pc --config Debug
ctest --test-dir build-pc -C Debug
build-pc/launcher/plusos
```

Sur PC, le clavier imite celui de la calculatrice : flèches, Espace = OK, Échap = BACK, Origine = HOME, F1/F2 = TAB. La table complète est dans [docs/SDK.md](docs/SDK.md).

Sans SDL2, seuls les tests sont compilés.

## Pour les développeurs

Un jeu PlusOS n'inclut que `<plus/plus.h>` et ne parle jamais directement à la calculatrice. Le même code compile en `.g3a` et sur PC, avec **un rendu identique au pixel près**. Des tests comparent chaque écran à une image de référence, sous Windows et sous Linux.

```
sdk/        PlusSDK : dessin, clavier, temps, fichiers, sauvegardes, interface, fr/en
launcher/   le lanceur (accueil, réglages, menu secret)
games/      les jeux intégrés (un dossier par jeu)
apps/       add-ins de test (Hello Math+, démo du SDK)
tests/      tests automatiques et images de référence
tools/      toolchain, compilation des .g3a, captures d'écran
docs/       documentation
```

- [docs/SDK.md](docs/SDK.md) : l'API de PlusSDK
- [docs/make-a-game.md](docs/make-a-game.md) : écrire un jeu (`python tools/new_game.py course "Course folle"` crée le squelette)
- [games/README.md](games/README.md) : les jeux intégrés
- [docs/STUDIO.md](docs/STUDIO.md) : le site et le Studio
- [CONTRIBUTING.md](CONTRIBUTING.md) et [CHANGELOG.md](CHANGELOG.md)
- [docs/LAUNCHER.md](docs/LAUNCHER.md) : le lanceur, le démarrage sûr, la sortie d'urgence, le menu secret
- [docs/SAVE_FORMAT.md](docs/SAVE_FORMAT.md) : le format de `PLUSOS.SAV`
- [docs/TOOLCHAIN.md](docs/TOOLCHAIN.md) : compiler les `.g3a`
- [docs/RESEARCH.md](docs/RESEARCH.md) : recherches sur la Graph Math+, MPM et gint, avec leurs sources
- [docs/SECRET_TRIGGER_RESEARCH.md](docs/SECRET_TRIGGER_RESEARCH.md) : pourquoi PlusOS ne patche pas l'OS pour changer le raccourci (rapport 6C)

Les captures de ce README sont produites automatiquement :

```
python tools/make_screenshots.py build-pc/tools/shots/plus_shots
```

## Feuille de route

- [x] SDK commun calculatrice / PC, avec tests
- [x] Lanceur : accueil, réglages, thèmes, menu secret, démarrage sûr, sortie d'urgence
- [x] 11 jeux : Snake, 2048, Blocs, Casse-briques, Démineur, Aligne 4, Morpion, Raquettes, Envol, Sudoku, Mémoire
- [x] Encore des jeux : Orbite (tir spatial), Caisses (puzzle), Solitaire
- [x] Cours : fiches de maths et de physique, avec formules
- [ ] Plus de fiches, et lecture de fiches copiées sur la calculatrice
- [x] Outils : chronomètre, minuteur, convertisseur, explorateur de fichiers
- [x] PlusOS Lite : une version en Python, sans MPM
- [x] Jeux en 3D : labyrinthe (Dédale), monde en cubes (Cubes)
- [x] Jeu de plateformes : Sauts (3 niveaux)
- [ ] 3D : sauvegarde du monde de Cubes, ennemis dans Dédale
- [x] Site web (Studio) pour choisir ses jeux et télécharger un zip prêt à copier
- [ ] Émulateur web, Studio v2 (add-in sur mesure)
- [ ] **Tests sur une vraie Graph Math+**

## Licence

PlusOS est un logiciel libre sous licence [GPL-3.0](LICENSE).

- Il utilise [gint](https://git.planet-casio.com/Lephenixnoir/gint) et le [fxSDK](https://git.planet-casio.com/Lephenixnoir/fxsdk) de Lephenixnoir, ainsi que le fork de gint pour la fx-CG100 de cheparukhin.
- MPM est un projet séparé, à télécharger sur Planète Casio.

PlusOS n'est ni affilié ni approuvé par Casio. « Casio », « Graph Math+ » et « fx-CG100 » sont des marques de leurs propriétaires.
