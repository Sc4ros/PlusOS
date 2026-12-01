# Format de PLUSOS.SAV (version 1)

Un seul fichier, à la racine du stockage utilisateur, regroupe les sauvegardes de tout PlusOS. L'implémentation est dans `sdk/src/save.c`, et les tests dans `tests/c/test_save.c`.

Tous les entiers sont en **petit-boutiste** et écrits octet par octet. Le fichier est donc identique sur la calculatrice (SuperH, gros-boutiste) et sur PC.

## Structure

```
en-tête    16 octets
table      24 octets × nombre de sections
données    sections dans l'ordre de la table, chacune complétée par des zéros
           jusqu'à un multiple de 4 octets
```

### En-tête

| Décalage | Taille | Contenu |
|---|---|---|
| 0 | 4 | `PLSV` |
| 4 | 2 | version du format (1) |
| 6 | 2 | nombre de sections (32 au plus) |
| 8 | 4 | taille totale du fichier, en octets (64 Kio au plus) |
| 12 | 4 | CRC32 des octets 0 à 11, puis de la table |

### Entrée de table

| Décalage | Taille | Contenu |
|---|---|---|
| 0 | 12 | identifiant de la section : 1 à 11 caractères `A-Z a-z 0-9 _ -`, complété par des `\0` |
| 12 | 2 | version des données, choisie par le jeu |
| 14 | 2 | réservé (0) |
| 16 | 4 | longueur des données, sans le bourrage |
| 20 | 4 | CRC32 des données |

Le CRC32 est celui de zlib et de PNG (polynôme `0xEDB88320`). La valeur de contrôle `CRC32("123456789")` vaut `0xCBF43926`.

## Lecture

- Un en-tête ou une table invalide (signature, version, tailles ou CRC) rend le fichier **illisible** (`PLUS_SAVE_BROKEN`). La sauvegarde en mémoire est alors vide, mais le fichier n'est pas effacé.
- Une section dont le CRC des données est faux est **corrompue** (`PLUS_SAVE_PARTIAL`) :
  - elle n'est jamais rendue au jeu ;
  - les autres sections restent utilisables ;
  - elle est réécrite telle quelle, avec son CRC d'origine, tant qu'elle n'a pas été réinitialisée (`plus_save_reset(id)`). Le lanceur peut ainsi proposer de réinitialiser **seulement ce jeu**.

## Écriture atomique

1. Écrire tout le fichier dans `PLUSOS.TMP`.
2. Relire `PLUSOS.TMP` et le comparer à ce qui devait être écrit.
3. Supprimer `PLUSOS.SAV`, puis renommer `PLUSOS.TMP` en `PLUSOS.SAV`.

Au chargement, un `PLUSOS.TMP` **valide** vient forcément d'une écriture coupée entre les étapes 2 et 3. Il est plus récent que `PLUSOS.SAV` : on le récupère (`PLUS_SAVE_RECOVERED`). Un `PLUSOS.TMP` invalide vient d'une coupure pendant l'étape 1 : il est supprimé et `PLUSOS.SAV` est lu.

## Évolution

- Le contenu d'une section appartient au jeu, qui gère son propre numéro de version (champ « version des données »).
- Un changement de structure du fichier lui-même augmentera la version du format. L'ancien format devra alors rester lisible.
