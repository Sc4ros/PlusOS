# PlusOS — Recherche (phase 1)

Date de la recherche : **30/11/2026**. Chaque fait indique sa source. Mention **[lu]** quand j'ai lu le code ou la page moi-même, **[rapporté]** quand l'info vient d'un résumé de page, **[déduit]** quand c'est une déduction à confirmer sur la calculatrice.

Rien ici n'a été testé sur une vraie Graph Math+.

---

## 1. Contradictions avec le prompt (à lire en premier)

| # | Le prompt dit | Ce que j'ai trouvé | Conséquence pour PlusOS |
|---|---|---|---|
| C1 | OS compatibles MPM : 02.00.0202 / 02.00.2202 ; 02.10 et 02.20 demandent un downgrade | Le `mpm.bin` 1.1 (branche `main`, 17/08/2026) reconnaît les OS internes **01.00.0000, 02.00.0000 et 02.10.0000**. 02.00.0010 est un TODO. 02.20 n'est pas dans le dépôt public. CGDoom utilise un « port 02.20 » de MPM **privé** (`casio-mpm-220`). | Cibler d'abord **OS 02.00**. 02.20 seulement via le fork gint de cheparukhin, et sans MPM public pour l'instant. 02.10 : MPM oui, gint non (voir C2). |
| C2 | « gint branche `dev` » fonctionne | gint `dev` upstream ne choisit la table d'appels CG100 que si l'OS commence par `02.00`. Sur 02.10/02.20 il retombe sur la table CG50 (API 0), ce qui va probablement planter. Le fork `cheparukhin/gint` ajoute 02.00.0000 et 02.20.0000 **exacts** (API 2 et 3). Aucun des deux ne gère 02.10. | Utiliser le **fork cheparukhin épinglé sur un commit** (`4562f2a`, 16/10/2026), comme CGDoom. Afficher « OS non testé » et quitter sur tout autre OS. |
| C3 | Touche HOME = retour propre au menu Casio | Dans gint, `gint_osmenu_native()` **ne fait rien sur CG100** (retour immédiat), et `gint_restart` est désactivé sur CG100. | Impossible d'ouvrir le menu Casio en plein jeu et de revenir. « Quitter » = sortir de `main()` proprement et laisser MPM rendre la main. À documenter dans l'UX : HOME = quitter PlusOS. |
| C4 | RAM : ~6 Mo depuis `0x8c200000`, KhiCAS cite `0x8c700000–0x8c780000` | MPM passe à l'add-in un bloc « RAM disponible » **de `0x8c200000` jusqu'à l'adresse où il a copié le binaire**. Le binaire est copié à la fin de la RAM (sous `0x8c7f0000` ou `0x8c770000`). Le code est mappé à `0x00300000`, 512 Kio de RAM utilisateur à `0x08100000`. Binaire max `0x370000` (≈3,4 Mio). CGDoom parle d'≈5,5 Mio (lu dans le source, non mesuré). La plage KhiCAS n'a pas été retrouvée. | **Ne coder aucune adresse en dur.** Utiliser les arènes de gint (`kmalloc`), qui récupèrent ce bloc. RAM réelle ≈ 5,5 Mio **moins la taille de l'add-in** : un gros `PlusOS.g3a` réduit la RAM. |
| C5 | Overclock : préréglages F1 à F5 | Sur CG100, gint rend **F5 identique à F4** (« le bus ne tient pas »). F4 ≈ 236 MHz CPU (CGDoom). | Proposer « Normal / F2 / F3 / F4 » seulement. Désactivé par défaut. |
| C6 | Écran 384 × 216 | 384 × 216 est la zone OS (MPM écrit dans la VRAM OS avec un pas de 384). gint et CGDoom utilisent un panneau **396 × 224** sur CG. En Python, la zone dessinable est **384 × 192** (coins 0,0 à 383,191) [rapporté, blog edspi31415]. | Le SDK expose 396 × 224 sous gint, avec une « zone sûre » de 384 × 216 centrée. À confirmer par le test d'écran (phase 2). |
| C7 | MPM est inactif en mode examen ; le lanceur « détecte le mode examen » | Le `mpm.bin` ne contient **aucun code** lié au mode examen : le blocage est dans le patch de l'OS (non lu, installeur fermé). Je n'ai trouvé **aucune méthode documentée** pour détecter le mode examen depuis un add-in sur Math+. | Comme MPM ne peut pas être lancé en mode examen, PlusOS ne tourne jamais en examen. Pas de détection inventée : à re-chercher plus tard, sans deviner d'adresse. |
| C8 | NumPlay : une trentaine de jeux dans `NumPlay.nwa` | README : **27 jeux** dans l'appli, **51** à part. Le Studio est sur `mason363.github.io/NumPlay/customize/` (numplay.games renvoie une page vide). `tools/ldwasm.sh` compile bien `ld` et `objcopy` en WebAssembly (Emscripten 3.1.74, binutils 2.43). | Rien de bloquant. |
| C9 | (implicite) NumPlay ne vise que NumWorks | NumPlay a **déjà un port Casio fx-CG50** (`platform/casio-cg`), mais avec **libfxcg (PrizmSDK)**, donc **incompatible avec la Math+ sous MPM**. Taille max d'un add-in citée : 2 Mo. | PlusOS a une place réelle (Math+). Ne pas reprendre leur couche Casio. |
| C10 | `fxsdk build-cg -c -DPLATFORM=cw` | `PLATFORM=cw` n'est **pas une option de fxSDK** : c'est une variable CMake des projets (Prizoop, fxcraft). Ils utilisent tous le toolchain `FXCG50.cmake`. | Définir notre propre `-DPLATFORM=cw|cg` dans `CMakeLists.txt`. |
| C11 | Licences : « gint … en GPL » | gint n'est **pas GPL** : licence libre maison (« use it for any purpose… credit not required »). Le dépôt MPM n'a **pas de fichier LICENSE**. CGDoom = **GPL-2.0**, C.Basic = GPL-2.0, Lo-Fi Player = GPL-2.0, gpSP = GPL-3.0, Prizoop = non indiquée. | Pour PlusOS en GPL-3.0 : on peut lier gint. **Ne pas copier de code CGDoom** si sa licence est « GPL-2.0-only » (incompatible GPL-3.0) : s'en inspirer seulement. Ne pas redistribuer `mpm.bin` sans clarifier sa licence → lien vers Planète Casio. |
| C12 | sh-elf-gcc 14.x | CGDoom est passé à **GCC 16.2** (16/10/2026), gpSP utilise 14.1, Prizoop prend le `gcc-sh-elf` d'Ubuntu 24.04. | Choisir une version et l'épingler (voir §4). |

---

## 2. Matériel et OS (Graph Math+ / fx-CG100)

- **Détection du modèle** [lu, gint `src/kernel/hardware.c`] : gint sépare CG50 et CG100 par le numéro de modèle. `810A`, `811A` (Graph 90+E) et `810F` = CG50. Tout le reste en CG = `HWCALC_FXCG100` (« also Graph Math+ »).
- **Version d'OS** [lu, MPM `start.c` et gint `kernel.c`] : chaîne interne lue à `0xa0020020` (MPM) ou `0x80020020` (gint). Exemples : `02.00.0000`, `02.10.0000`, `02.20.0000`. La version affichée par l'OS est différente (ex. 02.20.0202 → interne 02.20.0000 selon CGDoom).
- **Contrôleurs d'écran** [lu, fork gint FORK.md] : les IDs `0x32` et `0x52` (« nouvel écran ») demandent un traitement spécial lors des changements de contexte. CGDoom n'a testé que le nouvel écran.
- **Clavier gint** [lu, `include/gint/keycodes.h` et `src/keysc/keydev.c`] : `KEY_HOME`(=MENU), `KEY_BACK`(=EXIT), `KEY_OK`, `KEY_PREVTAB`, `KEY_NEXTTAB`, `KEY_PAGEUP`, `KEY_PAGEDOWN`, `KEY_SETTINGS`, `KEY_CATALOG`, `KEY_TOOLS`(=OPTN), `KEY_VARS`. Les trois premières rangées CG100 :
  ```
  ON       HOME   PREVTAB  UP    NEXTTAB  PAGEUP
  SETTINGS BACK   LEFT     OK    RIGHT    PAGEDOWN
  SHIFT    ALPHA  VARS     DOWN  CATALOG  TOOLS
  ```
  Ensuite : X,θ,T / Frac / √ / ^ / x² / EXP, puis `,` / sin / cos / tan / ( / ).
- **Stockage** : ≈4,5 Mo [rapporté, CGDoom : budget WAD 4 050 000 octets]. Les fichiers vont **à la racine** du stockage via le mode clé USB.
- **Port série** [rapporté, Lo-Fi Player] : points d'entrée OS 2.00 à `0x8030A358` (Open), `0x8030A3F6` (Close), `0x8030A89E` (IsOpen). Piste pour un multijoueur futur, sur OS 2.00 seulement.
- **Fréquence de base 118 MHz** : non vérifié.

## 3. MPM (Math Plus Mod)

Source : `git clone https://git.planet-casio.com/PlaneteCasio/mpm.git` [lu]. Branches `main`, `dev`, `dynload`. Dernier commit `cbd1a41` du 17/08/2026, « bump minor version to 1.1 ». Le site web de la forge renvoie 403 aux robots, mais `git clone` fonctionne.

- Le README dit : « Currently compatible with Math+ OS 2.00 ». Compilé avec fxSDK, **sans gint**.
- **Recherche des add-ins** : `\\fls0\*.g3a` via `CW_BFile_FindFirst/Next`, avec un en-tête g3a complet et une somme de contrôle exigés.
- **Chargement** : on saute l'en-tête de `0x7000` octets, puis le code est copié en RAM et mappé par la MMU à `0x00300000`. Entrée : `code(0x4d504d30 /* 'MPM0' */, loadinfo)`. gint reconnaît cette signature et lit `loadinfo` (zone RAM libre).
- **Mode développeur** : chargement direct par USB (`fxlink -pw build-cg/xxx.bin`, touche SETTINGS dans MPM selon CGDoom).
- **Branche `dynload`** (21/02/2025) : « dynamically select load address, with 3.5 MB limit ». C'est le `mpm.bin` livré avec gpSP. Les versions de `mpm.bin` ne sont pas interchangeables (confirmé par CGDoom : le patch OS 02.20 refuse les autres `mpm.bin`).
- **Installeur** : `mpm-installer-1.0bw-199064.zip` sur `planet-casio.com/storage/forums/` [rapporté, page d'installation de KhiCAS]. Windows uniquement. Lancement : **TOOLS** depuis l'écran principal.
- **Une mise à jour Casio efface MPM** [rapporté, CGDoom].
- **Pas de LICENSE** dans le dépôt.

## 4. Chaîne de compilation

| Projet | Méthode | GCC | gint |
|---|---|---|---|
| Prizoop (CI) | Ubuntu 24.04 + apt `gcc-sh-elf binutils-sh-elf libnewlib-sh-elf-dev` + `giteapc install` fxsdk, OpenLibm, fxlibc, gint ; cache `~/.local` | Ubuntu | upstream |
| CGDoom | `tools/build-toolchain.sh` (écrit pour macOS/Homebrew) : binutils 2.42, GCC 16.2, fxSDK `dev`@`a6e46eb`, fxlibc `dev`@`a690306`, OpenLibm@`9828d2e` | 16.2 | fork cheparukhin@`4562f2a` |
| gpSP | script + Docker (`build-docker.sh cg100`) | 14.1 | upstream |

Commande de CI Prizoop [lu] :
```bash
cmake -B build-cw -S . -DCMAKE_TOOLCHAIN_FILE="$HOME/.local/lib/cmake/fxsdk/FXCG50.cmake" -DPLATFORM=cw
cmake --build build-cw -j2
```
Artefacts : `prizoop_cw.g3a` (Math+) et `prizoop_cg.g3a` (Graph 90+E).

**Proposition :** CI sur Ubuntu comme Prizoop (le plus simple), mais avec le **fork gint épinglé** comme CGDoom. Docker en option pour le développement local sous Windows.

## 5. gint (upstream et fork CG100)

- Upstream : `git.planet-casio.com/Lephenixnoir/gint`. Branche `master` (v2.11.0, 06/07/2024), branche `dev` (dernier commit 09/10/2026). [lu]
- Fork : `github.com/cheparukhin/gint`, branche `main`, `4562f2a` du 16/10/2026. Il part de l'upstream `dev`@`463f180` et ajoute : 02.00.0000/02.20.0000 exacts (API 2 et 3), le marqueur `GINT_CG100_OS_COMPAT`, la gestion des écrans 0x32/0x52, et des correctifs pour GCC 16. Le fork demande d'**épingler un commit**. [lu]
- Overclock CG100 : 5 réglages, F5 = F4. [lu, `src/cpg/overclock.c`]
- Pas de retour au menu OS sur CG100 (voir C3). [lu]

## 6. Projets de référence : ce qu'on retient

- **CGDoom-cg100** (GPL-2.0, 16/10/2026) [rapporté] :
  - **démarrage sûr** : maintenir **DEL** au lancement (pas d'overclock, pas de pile privée) ;
  - **sortie d'urgence** : **SHIFT + 7 + 3 + AC/ON** (sauvegardes conservées ; si le jeu est figé plus de 2 s, il quitte sans écrire) ;
  - quitte tout seul après une longue inactivité, avec un avertissement 60 s avant ;
  - refuse proprement un OS non supporté (« Unsupported calculator ») ;
  - mémoire : `_uram` 512 Kio + arène `_ld1` annoncée par MPM ;
  - tests « golden frame » sur PC ;
  - touches : BACK = menu (fixe), PageUp = pause, flèches et TABs pour bouger.
  
  **C'est notre modèle de robustesse.**
- **Prizoop** (v1.1) [lu] : modèle de CI. Touches : SHIFT = A, ALPHA = B, NEXTTAB = Select, PGUP = Start, HOME = pause. Supporte OS 02.00.0202/2202 **et 02.10** (avec quel gint ? non vérifié). L'overclock est désactivé sur CG100.
- **fxcraft** [rapporté] : `-DPLATFORM=cw`. Assets copiés dans un dossier sur la calculatrice.
- **C.Basic** (GPL-2.0) [rapporté] : `set(MPM 1)`. Envoi par `fxlink -pw build-cg/CBASIC.bin`.
- **gpSP** (GPL-3.0) [rapporté] : `mpm.bin` de la branche `dynload`, overclock F5 au lancement (gint restaure la fréquence en sortie). Le README avertit qu'un réglage trop rapide fige la calculatrice.
- **Lo-Fi Player** (GPL-2.0) [rapporté] : OS 2.00 seulement. MPM copie toute l'image en SDRAM. Tas ≈130 Kio pour ses buffers.
- **PythonExtra** [lu, clone] : `ports/sh` contient `modcasioplot.c` (émulation de `casioplot`) et `modgint.c`. Dernier commit 18/04/2025. **Aucune mention CG100/Math+ trouvée** dans le port : le support Math+ n'est pas confirmé.
- **SquishIt** (SlyVTT) [rapporté, `git-slyvtt.duckdns.org/sylvain/SquishIt/releases`] : compresse et décompresse des `.g3a` (zlib 1.2.5). **Math+ seulement**. Version 1.21. Le format G3Z 1.20 ajoute un CRC32. MPM accepte les `.g3a` créés par un add-in (commentaire dans `main.c`).
- **KhiCAS** [rapporté, page d'installation Parisse] : demande le MPM de Lephe + un `mpm.bin` adapté + `khicasmp.g3a` + `mpcasa.mzs` / `mpcasb.mzs`. Aucune info trouvée sur la mémoire, l'overclock ou le plantage après un changement d'add-in.

## 7. Python officiel (`casioplot`) — pour PlusOS Lite

- La fx-CG100 **ajoute `getkey()`** à `casioplot` [rapporté, edspi31415, 18/05/2025]. Code = rangée × 10 + colonne.

| Touche | Code | Source |
|---|---|---|
| ↑ | 14 | blog |
| SETTINGS | 21 | blog |
| ← | 23 | blog |
| OK | 24 | blog |
| → | 25 | blog |
| ↓ | 34 | blog |
| 7 / 8 / 9 | 61 / 62 / 63 | blog |
| 4 / 5 / 6 | 71 / 72 / 73 | blog |
| 1 / 2 / 3 | 81 / 82 / 83 | blog |
| 0 | 91 | blog |
| EXE | 95 | blog |
| BACK | 22 | **[déduit]** (prompt `K_ESC = 22` + matrice gint) |
| HOME / PREVTAB / NEXTTAB / PAGEUP | 12 / 13 / 15 / 16 | **[déduit]** |
| PAGEDOWN | 26 | **[déduit]** |
| SHIFT / ALPHA / VARS / CATALOG / TOOLS | 31 / 32 / 33 / 35 / 36 | **[déduit]** |

  ON et AC n'ont pas de code. Les codes **[déduit]** seront confirmés par un script de test du clavier en phase 7.
- Fonctions vues : `set_pixel`, `get_pixel`, `clear_screen`, `show_screen`, `draw_string(x, y, texte, couleur)`, `getkey`.
- Zone dessinable : 384 × 192 [rapporté].
- **Non vérifié** (le manuel Casio en ligne a un **certificat TLS expiré**, la page n'a pas pu s'ouvrir) :
  - liste complète des fonctions ;
  - version de MicroPython ;
  - taille maximale d'un script ;
  - taille du tas ;
  - import d'un script depuis un autre ;
  - vitesse de dessin.
  
  À mesurer sur la calculatrice avec un script de diagnostic (phase 7).

## 8. NumPlay (modèle d'organisation)

[rapporté, `github.com/Mason363/NumPlay`, dernier commit 29/11/2026, GPL-3.0]

- **Arborescence** :
  - code : `games/`, `launcher/`, `platform/` (casio-cg, nspire, sdl, ti84ce, common), `sdk/template/` (un jeu complet en un fichier) ;
  - outils et tests : `tools/` (≈40 scripts), `tests/` ;
  - site et doc : `customize/` (le Studio), `docs/` ;
  - fichiers racine : `LICENSES/`, `CHANGELOG.md`, `CONTRIBUTING.md`, `VERSION`, `README.fr.md`.
- **Outils** :
  - `new_game.py` copie le template ;
  - `build.py` accepte `--game` et `--watch` ;
  - `emu.py` est un émulateur sans fenêtre (touches scriptées, captures, GIF) ;
  - `emulator.py --live` recompile à chaque sauvegarde ;
  - `sizes.py` donne les tailles ;
  - `ldwasm.sh` sert au Studio.
- **Choix des jeux** : `games/games.json`. Le jeu de base est dans `"default"`, et chaque jeu liste ses fichiers de sauvegarde dans `"records"`.
- **i18n** : `T("...")` + `lang/fr.txt`. Langues : EN, FR, ZH.
- **Sauvegardes** : sur NumWorks, une copie dans un script Python survit aux réinstallations. Sur Casio, le port écrit `<jeu>.sav` dans le stockage. **Pour PlusOS** : un seul `PLUSOS.SAV` à la racine, conservé quand on remplace le `.g3a`.

## 9. Calcade (modèle de site vitrine)

[lu dans le navigateur, `https://jeux.w-production.fr/#/accueil`, 30/11/2026]

- **Accueil** : grand titre en tutoiement, fond bleu nuit, boutons jaunes, image d'une calculatrice qui montre un jeu. Le badge « Voir les 32 jeux » donne le nombre de jeux.
- **Arguments** : gratuit, sans compte, appli native, ne touche pas aux scripts Python, garde la progression.
- **« Comment ça marche »** : 3 étapes annoncées en 2 minutes (choisir, brancher, jouer), avec une jauge de place.
- **Catalogue** :
  - cartes avec un titre et une phrase d'accroche ;
  - étiquettes de catégorie : Action, Sport, Course, Réflexion, Arcade, Cartes, Révisions… ;
  - badges « Nouveau » et « Léger » ;
  - votes 👍/👎 ;
  - on y trouve aussi des cours et des fiches.
- **FAQ** : gratuité, modèles compatibles, nombre de jeux, jeux perso, prérequis, scripts Python, progression, téléchargement.
- **Non vérifié** : la couleur exacte #1D3FBF.
- **Pour PlusOS** : identité **différente** (pas de bleu nuit + jaune), mêmes principes (mobile d'abord, 3 étapes, jauge, fiches). Gros écart : sur Casio, on **copie des fichiers** (zip). Ce n'est pas une installation directe depuis le navigateur.

---

## 10. Décisions proposées pour la suite

1. **Cible n°1 : Math+ sous OS 02.00 + MPM 1.1 public.** OS 02.20 en second, via le fork gint (une fois qu'un MPM 02.20 public existe).
2. **gint = fork cheparukhin épinglé** (`4562f2a`), avec fxSDK et fxlibc épinglés comme dans CGDoom.
3. **Zéro adresse en dur dans PlusOS.** Mémoire via `kmalloc` gint, OS via les API gint.
4. **HOME = quitter PlusOS** (il n'y a pas de retour temporaire au menu Casio).
5. **Sortie d'urgence et démarrage sûr** sur le modèle de CGDoom, avec une combinaison propre à nous, documentée dans `docs/KEYS.md`.
6. **Budget** : `PlusOS.g3a` ≤ 1,5 Mo **aussi pour la RAM** (le binaire est copié en RAM, il réduit le tas d'autant).
7. **Licence** : GPL-3.0 ; s'inspirer de CGDoom (GPL-2.0) sans copier son code ; ne pas redistribuer `mpm.bin`.

## 10 bis. Réponses du propriétaire (30/11/2026)

- **OS de la calculatrice : 02.00.xxxx**. C'est la meilleure cible : MPM 1.1 public + gint.
- **MPM : pas encore installé.** Il faut l'installer avant le premier test `.g3a` (fin de phase 2). Installeur Windows, lien Planète Casio. **Ne pas mettre à jour l'OS Casio** : on perdrait la compatibilité 02.00.
- **PC : Windows seul** (pas de WSL2). Les `.g3a` seront compilés par la **CI GitHub (Ubuntu)**, ou en local via Docker/WSL2 si on les installe. La version PC (SDL2) doit compiler nativement sous Windows (MSYS2/MinGW ou MSVC).

## 10 ter. Vérifications de la phase 4 (01/12/2026)

Toutes lues dans le fork `cheparukhin/gint`, commit `4562f2a` (le commit épinglé par la toolchain).

- **Quitter avec `exit()`** [lu, `src/kernel/start.c`] : le code de démarrage appelle `exit(main())` derrière un `setjmp(gint_exitbuf)`. `_Exit()` (appelé par `exit()` de fxlibc) range le code de sortie et fait `longjmp(gint_exitbuf, 1)`. Un `exit()` en plein programme suit donc le même chemin qu'un retour de `main()`. La sortie d'urgence de PlusOS s'en sert.
  https://github.com/cheparukhin/gint/blob/4562f2a/src/kernel/start.c
- **Heure** [lu, `include/gint/rtc.h`] : `rtc_get_time(rtc_time_t *)` remplit `hours` (0 à 23) et `minutes` (0 à 59). PlusOS l'affiche dans la barre du haut. **Non vérifié sur la Math+** : que l'horloge soit à l'heure dépend du réglage de la calculatrice.
  https://github.com/cheparukhin/gint/blob/4562f2a/include/gint/rtc.h
- **Mémoire libre** [lu, `include/gint/kmalloc.h`] : `kmalloc_get_gint_stats(arena)->free_memory`. PlusOS additionne les arènes `_uram` et `_ld1`, celle-ci étant le bloc annoncé par MPM.
  https://github.com/cheparukhin/gint/blob/4562f2a/include/gint/kmalloc.h
- **État d'une touche** [lu, `include/gint/keyboard.h`] : `keydown()` suit les événements déjà lus. Après `clearevents()` au lancement, il donne l'état réel : c'est ce qui permet le démarrage sûr (DEL maintenue).
- **Batterie** : aucune fonction de lecture trouvée dans les en-têtes de gint. La barre du haut n'affiche donc pas la batterie. À rechercher plus tard, sans deviner de registre.
- **Mode examen et données** [rapporté, manuel Casio fx-CG100 v2.20, lu le 01/12/2026] : la mémoire principale est sauvegardée à l'entrée et restaurée à la sortie ; ce qui est créé pendant l'examen est effacé ; sortie automatique au bout d'environ 12 h, ou en branchant puis débranchant un ordinateur. Le manuel ne dit **pas** ce que deviennent les fichiers de la mémoire de stockage (où sont `PlusOS.g3a`, `PLUSOS.SAV`), ni le patch MPM. Non vérifié : à tester sur la calculatrice avec une sauvegarde sur PC.
  https://support.casio.com/global/en/calc/manual/fx-CG100_1AUGRAPHv220_en/BONDSYaooxarfm.html
- **Fichiers et bascule vers l'OS** [lu le 01/12/2026] :
  - Le commentaire de `include/gint/bfile.h` dit que BFile ne marche pas depuis le monde de gint. Les fonctions Unix et C99 de gint (`open`, `fopen`, `rename`…) l'appellent sans basculer d'elles-mêmes : il faut les appeler dans `gint_world_switch(GINT_CALL(f, …))`, sinon l'add-in risque de planter. La doc de CGDoom-cg100 (`docs/PLATFORM.md` §4) le confirme.
  - **Correction** : jusqu'au commit `fc7fc05`, PlusSDK et Hello Math+ appelaient `fopen` sans bascule. Maintenant, chaque opération passe par `plus_fs_batch()`. Un chargement de sauvegarde, une écriture de sauvegarde et le démarrage de PlusOS (sauvegarde + `PLUSOS.CFG`) font **une seule bascule** chacun.
    https://github.com/cheparukhin/gint/blob/4562f2a/include/gint/bfile.h
- **Risque restant : la MMU pendant une bascule** [rapporté, CGDoom-cg100 `docs/DEVELOPMENT.md` §2.5 et `docs/PLATFORM.md` §4, lu le 01/12/2026] :
  - MPM place l'add-in à `0x00300000` avec des entrées UTLB de 64 Kio. Pendant une bascule, l'OS exécute `LDTLB` et peut écraser une entrée de notre code ; le gestionnaire de gint saute alors vers la passerelle d'appels système de la fx-CG50, morte sur la CG100, et l'add-in plante.
  - CGDoom s'en protège avec son propre gestionnaire d'échec TLB et un « épinglage » des entrées sous URB, réparé après chaque bascule. Le fork de gint ne contient pas de correctif : aucun commit après `4562f2a`, vérifié le 01/12/2026.
  - **Décision** : PlusOS fait le moins de bascules possible (tests : 1 par opération) et n'écrit rien en mémoire basse. Ce code MMU ne sera écrit qu'avec des essais sur la vraie calculatrice : il touche au matériel, et un plantage n'abîme rien, mais il faut le bouton RESTART.
  - **Ce n'est pas un risque de brick** : rien n'est écrit dans la mémoire flash de l'OS, et un plantage se règle avec RESTART.
    https://github.com/cheparukhin/cgdoom-cg100/blob/main/docs/DEVELOPMENT.md
- **Liste des fichiers** [lu le 01/12/2026, `src/fs/fugue/fugue_dir.c` et `fugue_stat.c`] : `opendir` lit tout le dossier d'un coup (BFile_FindFirst/FindNext) ; `stat` donne la taille (BFile_Ext_Stat). PlusOS fait les deux dans une seule bascule. **Non vérifié** : que `opendir("/")` liste bien la racine `\fls0` sur la Math+.
- **Application Python de la fx-CG100** [lu le 01/12/2026, manuel Casio v2.20 : page « Python App »] :
  - MicroPython 1.9.4 ; modules casioplot, matplotlib.pyplot, turtle, math, random ;
  - scripts de 300 lignes de 255 caractères au plus ; noms de fichiers en ASCII ; fins de ligne CR+LF et indentation de 2 espaces ;
  - `casioplot` : `show_screen()`, `clear_screen()`, `set_pixel(x, y[, couleur])` avec x de 0 à 383 et y de 0 à 191, `get_pixel(x, y)`, `getkey()`, `draw_string(x, y, s[, couleur[, taille]])` (tailles small, medium, large ; texte ASCII) ;
  - couleurs en triplets RVB de 0 à 255 ; un dessin hors de l'écran est ignoré, sans erreur ;
  - un script en importe un autre avec `from fichier import *`.
  - **Non dit** dans le manuel : si `getkey()` bloque ou rend 0 sans appui (le tableau des codes est une image). `python/lite/diag.py` sert à le vérifier.
    https://support.casio.com/global/en/calc/manual/fx-CG100_1AUGRAPHv220_en/BONDSYlkjdoxxc.html
- **Mode examen** : rien de nouveau. Aucune détection n'est inventée, et le menu secret est inaccessible parce que PlusOS ne peut pas être lancé en examen (C7).

## 11. Questions ouvertes (à vérifier plus tard)

- Méthode fiable pour détecter le mode examen depuis un add-in.
- Licence de MPM.
- Contenu du patch OS de l'installeur : toujours inconnu (installeur fermé). Voir [SECRET_TRIGGER_RESEARCH.md](SECRET_TRIGGER_RESEARCH.md).
- Support 02.10 côté gint (Prizoop dit le supporter : avec quel gint ?).
- PythonExtra sur Math+.
- Manuel `casioplot` officiel (certificat Casio expiré au 30/11/2026).
- Fréquence de base réelle.
- Comportement après « quitter puis lancer un autre add-in ».

## Recherche 6C : installeur MPM (01/12/2026)

- [rapporté, pages Planète Casio et TI-Planet ci-dessous] L'installeur `mpm-installer-1.0bw.exe` patche l'OS via le mode « Mise à jour SE ». Il ajoute le raccourci qui lance `mpm.bin`. Le menu `mpm.bin` n'est pas lancé en mode examen.
- [lu, dépôt `PlaneteCasio/mpm`] Le dépôt public ne contient ni l'installeur ni le patch. Les sources de ceux-ci ne sont pas publiées.
- [non trouvé] Ni la zone de flash modifiée ni une procédure de désinstallation ne sont documentées.
- Conclusion : aucun patch d'OS dans PlusOS. Rapport complet : [SECRET_TRIGGER_RESEARCH.md](SECRET_TRIGGER_RESEARCH.md).

## Sources

- MPM : `https://git.planet-casio.com/PlaneteCasio/mpm.git` (clone, `cbd1a41`)
- gint : `https://git.planet-casio.com/Lephenixnoir/gint.git` (clone, `dev`@`463f180`)
- Fork gint : https://github.com/cheparukhin/gint (clone, `4562f2a`)
- PythonExtra : `https://git.planet-casio.com/Lephenixnoir/PythonExtra.git` (clone, `8f2faccc`)
- CGDoom-cg100 : https://github.com/cheparukhin/cgdoom-cg100 (README, `docs/USER-GUIDE.md`, `docs/DEVELOPMENT.md`, `tools/build-toolchain.sh`)
- Prizoop : https://github.com/sprx2k/prizoop (+ `.github/workflows/build-g3a.yml`)
- fxcraft : https://github.com/0v0katai/fxcraft · C.Basic : https://github.com/0v0katai/C.Basic
- gpSP : https://github.com/KaraRyougi/gpsp-sh4-jit · Lo-Fi Player : https://github.com/KaraRyougi/fx-CG-lofi-player
- SquishIt : https://git-slyvtt.duckdns.org/sylvain/SquishIt/releases
- KhiCAS : https://www-fourier.univ-grenoble-alpes.fr/~parisse/install_fr.html
- casioplot `getkey` : https://edspi31415.blogspot.com/2025/05/casio-fx-cg100-getkey-command-in-python.html
- NumPlay : https://github.com/Mason363/NumPlay (clone, `f540746`) · Studio : https://mason363.github.io/NumPlay/customize/
- Calcade : https://jeux.w-production.fr/
- Manuel Casio fx-CG100 (inaccessible, certificat expiré) : https://support.casio.com/global/en/calc/manual/fx-CG100_1AUGRAPHv220_en/BONDSYlkjdoxxc.html
- MPM, bêta-test public (Critor, 09/02/2025) : https://www.planet-casio.com/Fr/forums/topic18626-1-beta-test-public-mpm-mod-graph-math-et-fx-cg100-pour-lancer-add-ins-g3a.html (lu le 01/12/2026)
- MPM, fil principal (Lephenixnoir) : https://www.planet-casio.com/Fr/forums/topic18534-1-mpm-mod-add-ins-math.html (page 1 sur 24, lue le 01/12/2026)
- TI-Planet, annonce MPM : https://tiplanet.org/forum/viewtopic.php?f=51&t=26948 (lu le 01/12/2026)
