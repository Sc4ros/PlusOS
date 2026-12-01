# Chaîne de compilation PlusOS

## En bref

| Ce que tu veux | Comment |
|---|---|
| Obtenir les `.g3a` sans rien installer | Pousser sur GitHub : la CI (`.github/workflows/build.yml`) les produit en artefacts |
| Compiler en local sous Linux / WSL2 | `tools/setup_toolchain.sh` une fois, puis `tools/build_g3a.sh` |
| Compiler en local avec Docker | `docker build -t plusos-sdk .` puis `docker run --rm -v "$PWD:/src" plusos-sdk tools/build_g3a.sh` |
| Tester les outils Python | `python -m unittest discover tests` |
| Lancer PlusOS sur PC (avec SDL2) | Même build PC, puis `build-pc/launcher/plusos` (option `--safe` pour le démarrage sûr) |
| Compiler et tester le SDK sur PC | `cmake -S . -B build-pc`, `cmake --build build-pc --config Debug`, puis `ctest --test-dir build-pc -C Debug` (voir [SDK.md](SDK.md)) |

Le PC de développement actuel est sous **Windows sans WSL2 ni Docker**. Les `.g3a` passent donc par la CI GitHub. Le SDK et ses tests se compilent directement sous Windows avec MSVC (Build Tools 2022).

## Versions

Toutes les versions sont dans [`tools/toolchain.env`](../tools/toolchain.env) :

- **gint** : fork CG100 `cheparukhin/gint` épinglé sur `4562f2a`. Il accepte les OS internes 02.00.0000 et 02.20.0000, et gère les nouveaux écrans.
- **sh-elf-gcc** : 14.1.0, via GiteaPC (Planète Casio).
- **fxSDK** : `dev` (référence `a6e46eb`, la même que CGDoom). **fxlibc** : `dev`. **OpenLibm** : `master`.

La CI affiche les commits réellement installés. Pour changer de version, modifie `toolchain.env` : la clé du cache change et la toolchain est reconstruite.

## Plateformes

`-DPLATFORM=cw` (Graph Math+ / fx-CG100) ou `-DPLATFORM=cg` (Graph 90+E). C'est une variable de **nos** `CMakeLists.txt`, pas une option de fxSDK. gint détecte le modèle à l'exécution : seuls le nom du fichier et une macro changent.

## Envoyer un add-in sur la calculatrice

1. Installer MPM (une seule fois) : installeur Windows de Planète Casio (voir `docs/RESEARCH.md` §3). **Ne pas mettre à jour l'OS Casio ensuite.**
2. Brancher la calculatrice en USB et choisir le mode clé USB.
3. Copier le `.g3a` **à la racine** du stockage, puis éjecter proprement.
4. HOME → TOOLS → choisir l'add-in.
