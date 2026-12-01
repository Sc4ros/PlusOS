# Clavier de la Graph Math+ (NON CONFIRMÉ)

Ce tableau est une **hypothèse** tirée du code de gint et d'un blog pour Python.
Il sera remplacé par le relevé de Hello Math+ (test guidé → `KEYS.TXT` →
`python tools/keys_to_md.py KEYS.TXT`).

| Touche | Constante gint | Code gint | Code `casioplot.getkey()` |
|---|---|---|---|
| ON | `KEY_ON` | 0xa6 | aucun |
| HOME | `KEY_HOME` | 0x84 | 12 (déduit) |
| TAB < | `KEY_PREVTAB` | 0xa7 | 13 (déduit) |
| FLECHE HAUT | `KEY_UP` | 0x86 | 14 |
| TAB > | `KEY_NEXTTAB` | 0xa8 | 15 (déduit) |
| PAGE HAUT | `KEY_PAGEUP` | 0xa9 | 16 (déduit) |
| SETTINGS | `KEY_SETTINGS` | 0xab | 21 |
| BACK | `KEY_BACK` | 0x74 | 22 (déduit) |
| FLECHE GAUCHE | `KEY_LEFT` | 0x85 | 23 |
| OK | `KEY_OK` | 0xac | 24 |
| FLECHE DROITE | `KEY_RIGHT` | 0x76 | 25 |
| PAGE BAS | `KEY_PAGEDOWN` | 0xaa | 26 (déduit) |
| SHIFT | `KEY_SHIFT` | 0x81 | 31 (déduit) |
| ALPHA | `KEY_ALPHA` | 0x71 | 32 (déduit) |
| VARIABLE | `KEY_VARS` | 0x83 | 33 (déduit) |
| FLECHE BAS | `KEY_DOWN` | 0x75 | 34 |
| CATALOG | `KEY_CATALOG` | 0xad | 35 (déduit) |
| TOOLS (...) | `KEY_TOOLS` | 0x82 | 36 (déduit) |
| 7 | `KEY_7` | 0x41 | 61 |
| 8 | `KEY_8` | 0x42 | 62 |
| 9 | `KEY_9` | 0x43 | 63 |
| 4 | `KEY_4` | 0x31 | 71 |
| 5 | `KEY_5` | 0x32 | 72 |
| 6 | `KEY_6` | 0x33 | 73 |
| 1 | `KEY_1` | 0x21 | 81 |
| 2 | `KEY_2` | 0x22 | 82 |
| 3 | `KEY_3` | 0x23 | 83 |
| 0 | `KEY_0` | 0x11 | 91 |
| EXE | `KEY_EXE` | 0x15 | 95 |

AC/ON n'a pas de code en Python. En C, gint l'appelle `KEY_ACON` (0x07).
Les touches de la ligne X,θ,t … EXP et sin/cos/tan/( ) restent à relever.

## Combinaisons de PlusOS

Ces combinaisons ont été choisies pour PlusOS. Elles ne sont pas encore testées sur la calculatrice. Détails dans [LAUNCHER.md](LAUNCHER.md).

| Combinaison | Effet |
|---|---|
| Maintenir **DEL** au lancement | Démarrage sûr : réglages du lanceur remis à zéro, sauvegardes des jeux gardées |
| Maintenir **SHIFT** et **ALPHA**, puis **AC** | Sortie d'urgence : PlusOS se ferme sans rien écrire et revient au menu Casio |
| ↑ ↑ ↓ ↓ ← → ← → OK sur l'accueil | Menu secret (code modifiable dans `PLUSOS.CFG`) |

Les identifiants de touches utilisés dans `PLUSOS.CFG` (`UP`, `TAB_NEXT`, `7`…) sont donnés par `plus_key_id()` et affichés par le test du clavier du menu secret.
