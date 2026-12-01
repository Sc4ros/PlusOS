# Contribuer à PlusOS

Merci ! Quelques règles simples.

## Règles du projet

1. **Aucun risque pour la calculatrice.** PlusOS est un add-in. Il n'écrit
   jamais dans la flash de l'OS, ne modifie pas le système de fichiers
   interne et ne patche pas l'OS. Une contribution qui le ferait est refusée.
2. **Le mode examen est respecté.** Rien ne doit contourner, désactiver,
   masquer ou simuler le mode examen, ni aider à cacher du contenu.
3. **Vérifier avant d'affirmer.** Un fait sur la calculatrice est noté dans
   [docs/RESEARCH.md](docs/RESEARCH.md) avec sa source et sa date.
4. **Licences.** Pas de code, de textes ni de dessins copiés d'un autre
   projet sans licence compatible avec la GPL-3.0. Pas de copie de jeux
   existants (noms, personnages, dessins, apparence).
5. **Tout se teste sur PC** grâce au SDK.

## Langue

Les commentaires, la documentation et les messages de commit sont en
français. Les noms dans le code (fonctions, variables, types) sont en
anglais.

## Avant d'envoyer

```sh
cmake -S . -B build-pc && cmake --build build-pc
build-pc/tests/c/plus_tests
python -m unittest discover tests
```

Le code C compile sans aucun avertissement : `-Wall -Wextra -Werror` avec
GCC, `/W4 /WX` avec MSVC. Le style est décrit dans `.clang-format`
(4 espaces, accolade de fonction sur sa propre ligne).

## Ajouter un jeu ou une fiche

- Un jeu : [docs/make-a-game.md](docs/make-a-game.md).
- Une fiche de cours : [docs/COURS.md](docs/COURS.md). Depuis un fichier
  Markdown : `python tools/md2pmd.py source.md content/cours/fiche.pmd`.
