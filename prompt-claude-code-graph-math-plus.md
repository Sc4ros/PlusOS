# PROMPT CLAUDE CODE — « PlusOS » : une plateforme de jeux, cours et outils pour la Casio Graph Math+

> Copie tout ce fichier dans Claude Code, dans un dossier vide. Remplace le nom « PlusOS » si tu veux un autre nom.

---

## 0. Ton rôle et ta mission

Tu es un ingénieur embarqué senior, spécialiste des calculatrices Casio (SuperH SH-4, gint, fxSDK) et du développement de jeux en C bas niveau. Tu vas concevoir et construire **PlusOS**, une plateforme pour la **Casio Graph Math+** (version française de la fx-CG100) qui donne à la calculatrice ce que la communauté NumWorks a déjà avec NumPlay :

- un **lanceur** (shell) avec écran d'accueil, icônes, navigation au clavier, thème et réglages ;
- une **bibliothèque de jeux** (petits jeux intégrés dans le lanceur + gros jeux séparés) ;
- un module **Cours / fiches** (lecteur de fiches de révision en Markdown simplifié, avec formules et images) ;
- des **outils** (explorateur de fichiers, chrono/minuteur, convertisseur, infos système) ;
- un **système de sauvegardes** commun à tous les jeux ;
- un **« menu secret »** qui s'ouvre quand on tape un code (voir section 6) ;
- un **Studio web** pour composer sa propre version du pack, inspiré de NumPlay Studio ;
- une **version 100 % Python** de secours qui fonctionne sans jailbreak.

Ce n'est pas un vrai système d'exploitation qui remplace celui de Casio : c'est une couche qui tourne **par-dessus** l'OS officiel. Ne réécris jamais le firmware et n'écris jamais dans la flash système. Le but est d'avoir l'expérience d'un OS sans le risque de bloquer la calculatrice (brick).

Travaille en **français** dans les commentaires, la doc et les messages de commit. Le code (noms de variables, fonctions) reste en anglais.

---

## 1. Règles absolues (à respecter à chaque étape)

1. **Zéro risque de brick par défaut.** Interdiction d'écrire dans la flash de l'OS, de modifier le système de fichiers interne, ou de patcher l'OS sans que je l'aie demandé explicitement dans le chat. Si une fonctionnalité l'exige, arrête-toi, explique le risque et demande-moi.
2. **Respect du mode examen.** PlusOS ne doit jamais contourner, désactiver, masquer ou simuler le mode examen, ni aider à cacher du contenu pendant un examen. MPM est déjà désactivé en mode examen : garde ce comportement. Si le lanceur détecte le mode examen, il s'arrête proprement.
3. **Vérifie avant de supposer.** Les infos de la section 2 viennent de mes recherches de novembre 2026. La scène bouge vite (versions d'OS, forks de gint, versions de MPM). Avant d'écrire du code qui dépend d'une adresse mémoire, d'un code de touche, d'une version d'OS ou d'une API, **va vérifier sur le web** (forums Planète Casio et TI-Planet, Forge Planète Casio, dépôts GitHub listés en section 3). Note chaque vérification dans `docs/RESEARCH.md` avec le lien et la date.
4. **Licences.** Respecte la licence de tout code repris (gint, fxlibc, CGDoom, Prizoop, NumPlay en GPL-3.0, etc.). Ne copie aucun asset protégé (sprites, musiques, noms de marques de jeux commerciaux). Les jeux sont des **créations originales ou des clones de mécaniques** avec des graphismes faits maison.
5. **Testable sur PC.** Tout le code de jeu doit compiler et tourner sur PC (SDL2) grâce à une couche d'abstraction matérielle. Je ne veux pas devoir flasher la calculatrice pour tester chaque changement.
6. **Petits pas.** Après chaque phase : build qui passe, tests qui passent, commit git propre, et un court résumé de ce qui marche et de ce qui reste à faire. Utilise une liste de tâches et tiens-la à jour.

---

## 2. Ce que l'on sait de la cible (à revérifier)

### Matériel
- **Graph Math+** = déclinaison française de la **fx-CG100** (l'équivalent australien est la fx-1AU GRAPH). Sortie en France en 2024.
- C'est en gros une **Graph 90+E avec une autre coque** : même CPU (SuperH SH-4, SH7305 / « SH4-A ») et même MPU. Seul le **clavier** change.
- Fréquence annoncée autour de **118 MHz** (chiffre d'un atelier Casio Éducation). Un overclock est possible via gint (préréglages F1 à F5, comme dans KhiCAS ou SquishIt).
- **Écran couleur** de la gamme CG : **384 × 216 pixels**, en RGB565. À vérifier sur la Math+, avec deux contrôleurs d'écran possibles (« ancien » et « nouvel » écran selon les unités).
- **Stockage utilisateur : environ 4,5 Mo** seulement, contre 16 Mo sur la Graph 90+E. Prévois la **compression** (voir SquishIt, format G3Z, zlib/LZ4) et un budget de taille strict.
- **RAM :** une zone d'environ 6 Mo à partir de `0x8c200000` semble utilisable, mais ce n'est pas confirmé (risque de conflit avec l'OS). MPM utilise une partie de cette zone (KhiCAS mentionne `0x8c700000–0x8c780000`). Ne t'y fie qu'après vérification et utilise de préférence les allocateurs de gint.
- **Clavier :** plus de touches F1 à F6. Nouvelles touches : HOME, BACK (↶), OK, TAB précédent/suivant (|◀ ▶|), VARIABLE, CATALOG, TOOLS (•••), SETTINGS, page haut/bas (⇞ ⇟), SHIFT, ALPHA, flèches, pavé numérique, AC/ON. Les codes clavier diffèrent de la Graph 90+E : gint doit être compilé pour la bonne plateforme.
- **Port 3 broches** toujours présent. L'OS ne s'en sert plus que pour déverrouiller le mode examen, mais gint pourrait le piloter (une piste pour du multijoueur, plus tard).

### Logiciel officiel
- Applis d'origine : Calculs, Stats, Probabilités, Graph&Table, Python, Équations, Suites, Paramètres, Mode examen, Base-N, Mémoire. **Il n'y a ni tableur ni Casio Basic.**
- **Python :** MicroPython (version 1.9.4 d'après Casio Éducation), avec les modules `math`, `random`, `matplotlib.pyplot`, `turtle` et **`casioplot`**. `casioplot` dessine en **double buffer** (`show_screen()` affiche l'écran préparé). Une barre de statut de 24 px en haut est réservée. On peut lire les touches : les ateliers Casio utilisent des codes du type `K_ESC = 22`, `K_LEFT = 23`, `K_RIGHT = 25`, à vérifier dans le manuel `casioplot` de la Math+.
- **Add-ins (.g3a) : non supportés officiellement** sur la Math+ ni sur la fx-CG100, y compris en OS 2.x.

### Le jailbreak communautaire : MPM (« Math Plus Mod »)
- Développé par **Planète Casio** (Lephenixnoir et d'autres). Sources : Forge Planète Casio, dépôt `PlaneteCasio/mpm`.
- Installation : un installeur **Windows uniquement** (`mpm-installer-1.0bw.exe`) patche l'OS pour ajouter un raccourci clavier. On copie ensuite **`mpm.bin`** à la racine du stockage. Depuis l'écran HOME, la touche **TOOLS** ouvre le menu des add-ins. Ce menu est **inactif en mode examen**.
- **OS compatibles** (d'après CGDoom-cg100) : **02.00.0202 / 02.00.2202**. Une mise à jour Casio **efface MPM**. Les OS 02.10 et 02.20 demandent un downgrade, possible seulement sur les unités à l'ancien écran. Un fork de gint ajoute une « API à adresses fixes » pour l'OS 02.20 : à surveiller.
- **Compatibilité :** les add-ins compilés avec **gint (branche `dev`)** fonctionnent. Ceux du PrizmSDK ne marchent pas, parce qu'ils utilisent partout des syscalls qui ne sont pas émulés.
- Certains add-ins livrent leur propre `mpm.bin`, par exemple une branche `dynload` qui donne plus de RAM (gpSP, KhiCAS). Les versions de `mpm.bin` ne sont **pas interchangeables** : un mauvais `mpm.bin` peut faire planter.

### Chaîne de compilation
- **fxSDK + gint + fxlibc** (Lephenixnoir, Planète Casio), avec `sh-elf-gcc` (14.x utilisé dans des projets récents), installés via `giteapc`.
- Commandes repérées dans les projets compatibles Math+ :
  ```bash
  fxsdk build-cg -c -DPLATFORM=cw   # configure pour fx-CG100 / Graph Math+
  fxsdk build-cg                    # compile → .g3a
  # (PLATFORM=cg pour fx-CG50 / Graph 90+E)
  fxlink -pw build-cg/XXX.bin       # envoi direct (Add-in Push) quand c'est supporté
  ```
- Il existe des images Docker avec fxSDK, et des scripts `tools/build-toolchain.sh` dans CGDoom-cg100. Inspire-t'en pour la CI.

---

## 3. Projets de référence à étudier AVANT de coder

Clone ou lis le README et la structure de chacun de ces dépôts. Résume dans `docs/RESEARCH.md` ce que tu en retiens : build, keymaps, gestion de la RAM, overclock, sauvegardes.

**Pour la Graph Math+ / fx-CG100 :**
- `PlaneteCasio/mpm` (Forge Planète Casio) : le chargeur d'add-ins. Comprends comment il trouve et charge un `.g3a` (recherche `\\fls0\*.g3a` via `Bfile_find*`) et quelles zones mémoire il occupe.
- `github.com/cheparukhin/cgdoom-cg100` : DOOM porté sur gint pour la Math+, avec lanceur, keymaps fx-CG100, overclock, rendu en assembleur SH-4, **démarrage sûr** (maintenir DEL) et **sortie d'urgence** (combinaison de touches). C'est un très bon modèle de robustesse.
- `github.com/cheparukhin/gint` : fork de gint avec le support CG100 et l'OS 02.20.
- `github.com/sprx2k/prizoop` : émulateur Game Boy, build `PLATFORM=cw`, CI GitHub Actions qui produit les `.g3a`. **C'est le modèle de CI à reprendre.**
- `github.com/0v0katai/fxcraft` (Minecraft 3D) et `github.com/0v0katai/C.Basic` (éditions FX, CG et CW, Add-in Push).
- `github.com/KaraRyougi/gpsp-sh4-jit` (émulateur GBA, `mpm.bin` en branche `dynload`) et `github.com/KaraRyougi/fx-CG-lofi-player` (un seul `.g3a` pour CG50 et CG100).
- **PythonExtra** (SlyVTT / Lephenixnoir) : MicroPython au-dessus de gint, avec un module `gint` pour le dessin et le clavier. Il tourne sur Math+.
- **SquishIt** (SlyVTT) : compression et décompression d'add-ins sur Math+ (format G3Z, zlib/LZ4).
- **KhiCAS** (Bernard Parisse) : un gros add-in sur Math+, avec ses contraintes de mémoire et son overclock.

**L'exemple à imiter : NumPlay (NumWorks)**
- Dépôt : https://github.com/Mason363/NumPlay
- Site : https://www.numplay.games
- Ce qu'il faut reprendre de NumPlay, en l'adaptant à Casio :
  - **un fichier principal (`NumPlay.nwa`) qui regroupe une trentaine de petits jeux derrière un lanceur**, et des **« grands jeux » livrés en applis séparées** ;
  - **NumPlay Studio**, un site web où l'on coche les jeux voulus, et qui **construit le binaire dans le navigateur** (GNU ld et objcopy compilés en WebAssembly) ;
  - un **SDK** commun aux jeux (`sdk/`), un **lanceur** (`launcher/`) et des outils (`tools/new_game.py` pour créer un jeu, `tools/build.py`, un émulateur PC `tools/emulator.py`) ;
  - un **système de sauvegardes** (`numplay_saves.py`) qui protège la progression des réinstallations ;
  - la structure du dépôt : `games/<jeu>/` avec un README par jeu, `docs/make-a-game.md`, `LICENSES/`, `CHANGELOG.md`, `CONTRIBUTING.md`, `VERSION` ;
  - une interface en plusieurs langues (au moins FR et EN) ;
  - la licence **GPL-3.0**, avec les licences tierces rangées dans `LICENSES/`.
**Deuxième exemple à imiter : Calcade (NumWorks)**
- Site : https://jeux.w-production.fr/
- C'est un site de jeux gratuits pour la NumWorks : Doom, un jeu de foot, un jeu de course, des jeux d'action, avec une installation annoncée en deux minutes.
- Ouvre-le dans un vrai navigateur, car c'est une appli JavaScript monopage dont le contenu ne s'affiche pas sans exécution, et analyse :
  - l'organisation du catalogue (catégories, fiches de jeu, captures) ;
  - le parcours d'installation pas à pas ;
  - l'identité visuelle (couleur principale #1D3FBF) ;
  - le ton, qui s'adresse directement aux joueurs.
- Ce qu'il faut en reprendre pour **le site public de PlusOS** (à côté du Studio) :
  - une page d'accueil accrocheuse, en français, pensée d'abord pour le mobile ;
  - un catalogue de jeux avec une fiche par jeu (captures ou GIF, touches, taille du fichier, bouton « Télécharger ») ;
  - un tutoriel d'installation ultra simple, annoncé avec un temps clair (« installé en 5 minutes ») ;
  - une FAQ (« ma calculatrice est-elle compatible ? », « c'est autorisé en examen ? » → non, le mode examen bloque tout).
- **Ne copie ni son code, ni ses textes, ni ses visuels.** Crée une identité originale. Évite aussi les traqueurs publicitaires : pas d'analytics par défaut, ou une solution respectueuse de la vie privée.

- Différence clé : sur NumWorks, l'installation passe par le navigateur (my.numworks.com). Sur Casio, la calculatrice se monte comme une **clé USB** : on copie les fichiers. Le Studio doit donc produire un **zip prêt à copier** (`.g3a` + données + `mpm.bin` conseillé + `LISEZMOI.txt`).

---

## 4. Architecture cible

```
plusos/
├── sdk/                    # « PlusSDK » : API commune à tous les jeux
│   ├── include/plus/       # gfx.h, input.h, audio.h (stub), save.h, fs.h, time.h, ui.h, i18n.h
│   ├── hal/gint/           # implémentation calculatrice (gint)
│   └── hal/sdl/            # implémentation PC (SDL2) : même rendu au pixel près
├── launcher/               # le shell PlusOS (accueil, grille d'icônes, réglages, thèmes)
├── games/                  # un dossier par jeu : src/, assets/, README.md, game.json
├── apps/
│   ├── cours/              # lecteur de fiches (.pmd = Markdown simplifié + images)
│   ├── files/              # explorateur de fichiers
│   ├── tools/              # chrono, minuteur, convertisseur, infos système
│   └── secret/             # menu secret (section 6)
├── content/cours/          # fiches d'exemple (maths, physique) au format .pmd
├── python/                 # version Python sans jailbreak (section 7)
├── studio/                 # site web PlusOS Studio (section 8)
├── tools/                  # new_game.py, build.py, pack.py, img2plus.py, font2plus.py, size_report.py
├── tests/                  # tests unitaires PC + tests de rendu (comparaison d'images)
├── docs/                   # RESEARCH.md, ARCHITECTURE.md, make-a-game.md, INSTALL.md, KEYS.md
├── LICENSES/  CHANGELOG.md  CONTRIBUTING.md  VERSION  LICENSE (GPL-3.0)
└── .github/workflows/      # CI : build PC + tests + build .g3a (Docker fxSDK) + artefacts
```

### Principes techniques
- **Couche d'abstraction (HAL).** Les jeux n'appellent jamais gint directement, uniquement `plus/*.h`. Le même code compile pour gint (`.g3a`) et pour SDL2 (exécutable PC, fenêtre 384×216 agrandie ×2 ou ×3, avec un clavier PC qui imite les touches Math+).
- **Mode monolithique d'abord.** `PlusOS.g3a` contient le lanceur et tous les petits jeux, comme `NumPlay.nwa`. Les gros jeux sont des `.g3a` séparés, lancés par MPM. *Bonus plus tard :* charger des modules à la volée si MPM `dynload` le permet. Fais d'abord tes recherches sur ce point.
- **Budget mémoire.** Script `tools/size_report.py` qui affiche la taille de chaque jeu et de chaque asset. La CI **échoue** si `PlusOS.g3a` dépasse un seuil configurable (par exemple 1,5 Mo) : il faut laisser de la place sur les 4,5 Mo de stockage.
- **Assets.** Les images passent par le convertisseur de fxSDK (fxconv) ou par `tools/img2plus.py` (RGB565, palettes, compression RLE). Les polices sont bitmap.
- **Sauvegardes.** Un seul fichier `PLUSOS.SAV` (format binaire versionné, somme de contrôle CRC32, une section par jeu). Écriture atomique : on écrit d'abord un fichier `.tmp`, puis on renomme. Si le fichier est corrompu, le lanceur le détecte et propose de réinitialiser **seulement** ce jeu.
- **Robustesse, sur le modèle de CGDoom :**
  - **démarrage sûr :** maintenir une touche au lancement réinitialise les réglages ;
  - **sortie d'urgence :** une combinaison de touches documentée ramène toujours au menu Casio ;
  - un gestionnaire de plantage qui affiche un écran d'erreur lisible au lieu d'un gel ;
  - un **retour propre au menu Casio** (touche HOME), en testant ce qui se passe quand on relance un autre add-in juste après. KhiCAS signale des plantages dans ce cas.
- **Détection de la plateforme.** Au démarrage, vérifie le modèle et la version d'OS. Si l'OS n'est pas dans la liste testée, affiche un avertissement clair au lieu de planter.
- **Overclock.** Réglage optionnel (préréglages de gint), désactivé par défaut, avec un avertissement sur la batterie.
- **i18n.** Toutes les chaînes passent par `i18n.h`, avec le français et l'anglais au départ.

### UX du lanceur
- Écran d'accueil en grille d'icônes 3×4 (comme l'écran HOME de Casio, mais à notre style). Navigation avec les flèches, OK pour lancer, BACK pour revenir, TAB ◀▶ pour changer de catégorie (Jeux / Cours / Outils / Réglages).
- Barre du haut : heure (si le RTC est accessible), batterie, nom de la catégorie.
- Thèmes : clair, sombre et « rétro ». Animation de démarrage de moins d'une seconde, qu'on peut désactiver.
- Tous les écrans sont utilisables sans les touches F1 à F6, qui n'existent plus.

---

## 5. Contenu à livrer

### Petits jeux intégrés (dans `PlusOS.g3a`), avec graphismes originaux
Snake, Tetris-like (« Blocs »), 2048, Démineur, Sudoku (avec générateur), Pong (contre l'IA), Casse-briques, Flappy-like, Space-shooter, Sokoban (niveaux originaux), Puissance 4 (contre l'IA), Solitaire, Simon, Morpion. Chaque jeu a un écran titre, un meilleur score sauvegardé et un écran pause (BACK).

### Gros jeux (`.g3a` séparés), un exemple par phase
- **Un platformer** à défilement horizontal (tiles, physique, 3 niveaux), qui servira de jeu vitrine.
- **Un raycaster** style Wolfenstein, pour tester les performances et le rendu assembleur, en t'inspirant de CGDoom.

### Cours
- Format `.pmd` : titres, listes, gras, formules simples (fractions, exposants, racines dessinées par un mini moteur de rendu), images, liens entre fiches.
- Une table des matières, une recherche par mot-clé, et une **mémoire de la dernière page lue**.
- Exemples livrés : 3 fiches de maths du programme de lycée (dérivées, suites, probabilités) et 1 fiche de physique.
- Un script `tools/md2pmd.py` pour convertir du Markdown classique.

### Outils
Explorateur de fichiers (lister, renommer, supprimer **avec confirmation**, afficher la place libre), chronomètre et minuteur, convertisseur d'unités, « À propos » (version de PlusOS, version d'OS, RAM et stockage libres).

---

## 6. Le « menu secret » qui s'ouvre avec un code

Je veux retrouver le principe des astuces cachées qu'on voit sur d'autres calculatrices : on tape un code quelque part et un menu caché s'ouvre. Mets en place les niveaux suivants, **dans cet ordre**, et arrête-toi avant le niveau C :

**A. Dans PlusOS (sans risque) — à faire.**
- Un écran « Code » dans Réglages ou un **Konami code** au clavier sur l'écran d'accueil (par exemple ↑ ↑ ↓ ↓ ◀ ▶ ◀ ▶ puis une touche) ouvre le **menu secret**.
- Le menu secret contient : un mode développeur (FPS, RAM libre, journaux), des jeux bonus à débloquer, des thèmes cachés, un test du clavier (qui affiche le code de chaque touche, très utile pour `docs/KEYS.md`) et un test de l'écran.
- Le code est modifiable dans un fichier de configuration.

**B. Dans l'appli Python officielle (sans jailbreak, sans risque) — à faire.**
- Un script, par exemple `menu.py`, qui affiche une invite `Code ?` en `casioplot`. Le bon code ouvre le lanceur Python de la section 7.
- Variante : un script au nom banal qui lance le menu quand on tape le code.

**C. Changer le raccourci de MPM ou intercepter un code tapé dans une appli Casio (RISQUÉ) — recherche seulement.**
- Sur la Math+, c'est **le patch de MPM sur l'OS** qui injecte le raccourci (TOOLS depuis HOME). Changer ce déclencheur, ou détecter un code tapé dans l'appli Calculs, demande de **forker l'installeur MPM et de re-patcher l'OS**, avec un vrai risque de brick.
- Pour ce niveau : fais **uniquement de la recherche**. Regarde comment fonctionne l'installeur et quels octets il patche, puis écris un rapport dans `docs/SECRET_TRIGGER_RESEARCH.md` (faisabilité, risques, réversibilité, versions d'OS concernées). **N'écris et n'exécute aucun patch d'OS** sans mon accord explicite dans le chat.
- Quelle que soit la méthode, le menu secret doit rester **inaccessible en mode examen**.

---

## 7. Version Python sans jailbreak (« PlusOS Lite »)

Pour mes potes qui ne veulent pas installer MPM :
- Un lanceur en **MicroPython et `casioplot`** uniquement, sur l'appli Python officielle de la Math+ : menu en grille, navigation aux flèches, 4 ou 5 mini-jeux (Snake, 2048, Morpion, Démineur, Flappy), un lecteur de fiches en texte et le code secret de la section 6B.
- Contraintes à vérifier en premier, et à noter dans `docs/RESEARCH.md` : quelles fonctions de lecture du clavier existent, s'il est possible d'importer un script depuis un autre, la taille maximale d'un script, la mémoire du tas, la vitesse de `set_pixel` et `fill_rect`, et la zone d'écran réellement dessinable (la barre de 24 px est réservée).
- Optimisation : redessiner seulement ce qui change, appeler `show_screen()` une seule fois par image, précalculer les sprites en listes.
- Tests : un **faux module `casioplot`** pour PC (`python/emu/casioplot.py`, avec pygame ou tkinter) pour tester les scripts sans calculatrice.
- Bonus : vérifier si PythonExtra (qui tourne sur gint via MPM) peut exécuter la même base de code avec de meilleures performances.

---

## 8. Site public + PlusOS Studio (web)

Le site a deux parties :
- **la vitrine**, sur le modèle de Calcade : accueil, catalogue de jeux, fiches, guide d'installation, FAQ ;
- **le Studio**, sur le modèle de NumPlay Studio (détails ci-dessous).

Studio :
- Un site statique (HTML, CSS, JS, sans framework lourd) hébergeable sur GitHub Pages.
- On coche les jeux, cours et outils voulus. Le site affiche la **taille totale par rapport aux 4,5 Mo** disponibles, avec une jauge.
- **Version 1 :** le site assemble un **zip** à partir des `.g3a` et des fichiers de données précompilés par la CI (plusieurs variantes précompilées, ou un `.g3a` qui lit un fichier `PLUSOS.CFG` pour masquer les jeux non choisis). C'est le plus simple et le plus fiable.
- **Version 2 (option) :** faire l'édition de liens dans le navigateur, comme NumPlay avec ld et objcopy en WebAssembly. N'y passe qu'après une étude de faisabilité.
- Une page « Installer » avec le pas-à-pas illustré : vérifier la version d'OS, installer MPM (lien officiel Planète Casio, Windows seulement), brancher la calculatrice en clé USB, copier les fichiers, éjecter, puis HOME → TOOLS.
- Un émulateur web du lanceur (build SDL du SDK vers WebAssembly avec emscripten) pour essayer les jeux dans le navigateur. Bonus à garder pour la fin.

---

## 9. CI et qualité

- **GitHub Actions :**
  1. build PC (SDL2) et tests unitaires ;
  2. tests de rendu : chaque jeu affiche N images avec des entrées scriptées, et on compare à des captures de référence ;
  3. build `.g3a` pour `PLATFORM=cw` (Math+) et, si possible, `PLATFORM=cg` (Graph 90+E), dans un conteneur Docker fxSDK ;
  4. rapport de taille et échec si le budget est dépassé ;
  5. publication des `.g3a` et du zip en artefacts, puis en releases sur les tags.
- `clang-format`, warnings activés (`-Wall -Wextra`), aucun warning toléré dans le SDK.
- `tools/new_game.py <nom>` crée le squelette d'un jeu (dossier, `game.json`, boucle de jeu, écran titre, README) et l'enregistre dans le lanceur.
- `docs/make-a-game.md` : tutoriel pour écrire un jeu en 15 minutes avec PlusSDK.

---

## 10. Plan de travail (phases)

Pour chaque phase : crée les tâches, code, teste, fais un commit et un résumé. **Ne passe pas à la phase suivante si le build ou les tests échouent.**

1. **Recherche.** Lis les sources des sections 2 et 3, remplis `docs/RESEARCH.md` et liste tout ce qui contredit ce prompt. Pose-moi les questions bloquantes : version d'OS de ma calculatrice, MPM installé ou non, PC sous Windows ou non.
2. **Toolchain.** Script `tools/setup_toolchain.sh` (fxSDK, gint `dev` ou le fork le plus adapté, fxlibc, SDL2) et Dockerfile. Fais d'abord tourner un « Hello Math+ » en `.g3a` qui affiche du texte et lit le clavier, plus un écran de test du clavier qui produit `docs/KEYS.md`.
3. **PlusSDK + HAL SDL.** Graphismes, entrées, temps, sauvegardes, i18n, avec leurs tests.
4. **Lanceur.** Accueil, catégories, réglages, thèmes, menu secret (6A), démarrage sûr, sortie d'urgence.
5. **Petits jeux.** Trois pour commencer (Snake, 2048, Blocs), puis le reste.
6. **Cours et outils.**
7. **PlusOS Lite (Python)** et code secret 6B.
8. **Gros jeu vitrine** (platformer), puis raycaster.
9. **Studio web** (v1), puis l'émulateur web en bonus.
10. **Recherche 6C** (rapport seulement), puis polissage : README avec captures et GIF, `INSTALL.md`, CHANGELOG, release v0.1.0.

## 11. Ce que je dois tester moi-même sur la vraie calculatrice
À la fin de chaque phase qui produit un `.g3a`, donne-moi une **checklist courte** : quel fichier copier, quelle touche presser, ce que je dois voir, et quoi te renvoyer si ça plante (une photo de l'écran, la version d'OS, la version de `mpm.bin`). Tu ne peux pas tester sur le matériel : ne prétends jamais qu'une chose « marche sur la calculatrice » tant que je ne l'ai pas confirmé.

Commence maintenant par la **phase 1**.
