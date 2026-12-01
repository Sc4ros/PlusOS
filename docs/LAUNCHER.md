# Lanceur PlusOS

Le lanceur est l'écran d'accueil de PlusOS : `PlusOS_cw.g3a` sur la Graph Math+, `plusos` sur PC (si SDL2 est installé). Son code est dans [`launcher/`](../launcher).

## Utilisation

| Touche | Effet |
|---|---|
| Flèches | Se déplacer dans la grille (3 × 4 tuiles par page) |
| OK ou EXE | Ouvrir l'appli, ou changer le réglage de la tuile |
| TAB ◀ / TAB ▶ | Catégorie précédente / suivante : Jeux, Cours, Outils, Réglages |
| SETTINGS | Aller directement aux Réglages |
| PAGE ▲ / ▼ | Page précédente / suivante de la grille |
| BACK | Revenir en arrière (à l'accueil : catégorie Jeux) |
| HOME | Revenir à l'accueil ; depuis l'accueil, quitter PlusOS |

Aucun écran n'utilise F1 à F6. La barre du haut affiche l'heure (RTC). La batterie n'y figure pas : je n'ai trouvé aucune fonction documentée pour la lire (voir [RESEARCH.md](RESEARCH.md) §10 ter).

### Jeux

Snake, 2048, Blocs, Casse-briques, Démineur, Aligne 4, Morpion, Raquettes, Envol, Sudoku et Mémoire (voir [games/README.md](../games/README.md)), plus la démo du SDK. Chaque jeu a un écran titre avec le record, une pause (BACK) et un écran de fin de partie. Le record est gardé dans `PLUSOS.SAV`.

### Cours

Les fiches de cours (Dérivées, Suites, Probabilités, Lois de Newton) s'ouvrent dans un lecteur : défilement doux, sections, sommaire et position gardée. Voir [COURS.md](COURS.md).

### Outils

| Outil | Touches |
|---|---|
| Chronomètre | OK départ/arrêt, EXE tour (en marche) ou remise à zéro (arrêté). Il continue en arrière-plan. |
| Minuteur | Chiffres : durée (`1 0 3 0` = 10:30), ↑ ↓ ± 1 minute, OK départ/pause, EXE durée de départ. À la fin, l'écran clignote ; une touche arrête l'alerte. |
| Convertisseur | ↑ ↓ ligne (grandeur, de, vers), ← → choix, chiffres, `.` et (−) pour la valeur, DEL efface, OK inverse les unités |
| Fichiers | Liste triée de la racine du stockage avec les tailles ; DEL supprime un fichier après confirmation. Les dossiers ne sont jamais supprimés. |

Les outils repartent de zéro à chaque lancement de PlusOS.

### Transitions

Un écran qui s'ouvre glisse depuis la droite, et revient par la gauche quand on le ferme. Les boîtes de dialogue apparaissent sur place, sur un fond assombri. Le réglage « Animations » coupe les transitions et l'animation de démarrage.

### Réglages

- **Langue** : français ou anglais.
- **Thème** : Clair, Sombre, Rétro. Deux thèmes cachés (Néon, Papier) se débloquent dans le menu secret.
- **Animations** : animation de démarrage (0,9 s, une touche la passe) et transitions entre écrans.
- **Code** : saisir le code secret.
- **Sauvegardes** : état de `PLUSOS.SAV` et liste des sections. OK sur une section propose de l'effacer, **elle seule**, après confirmation.

Les réglages sont dans la section `LAUNCHER` de `PLUSOS.SAV` (8 octets, version 1). Une valeur hors limites est remplacée par sa valeur par défaut. La dernière catégorie ouverte est retenue en quittant avec HOME, et le fichier n'est écrit que si quelque chose a changé.

## Robustesse

### Démarrage sûr

Maintenir **DEL** en lançant PlusOS (sur PC : `plusos --safe`). Les réglages du lanceur reviennent à leurs valeurs par défaut (langue, thème, mode développeur, déblocages). **Les sauvegardes des jeux ne sont pas touchées.** Un message confirme l'opération.

### Sortie d'urgence

Maintenir **SHIFT** et **ALPHA**, puis appuyer sur **AC**. PlusOS se ferme aussitôt, sans rien écrire, et la calculatrice revient au menu Casio. Les sauvegardes déjà écrites restent intactes grâce à l'écriture atomique (voir [SAVE_FORMAT.md](SAVE_FORMAT.md)).

- La combinaison est surveillée par le SDK à chaque lecture du clavier, dans le lanceur comme dans les jeux.
- Sur la calculatrice, `exit()` de gint suit le même chemin qu'un retour de `main()` (vérifié dans le code de gint, voir [RESEARCH.md](RESEARCH.md) §10 ter).
- **Limite :** un programme complètement figé, qui ne lit plus le clavier, ne voit pas la combinaison. Il reste alors le bouton RESTART au dos de la calculatrice. Une surveillance par minuterie, comme dans CGDoom, pourra être étudiée plus tard.

### Autres vérifications au démarrage

- Sauvegarde **en partie abîmée** : message, puis Réglages > Sauvegardes pour effacer seulement le jeu touché.
- Sauvegarde **illisible** : message. Le fichier n'est pas effacé ; il sera remplacé à la prochaine écriture.
- **Version d'OS non testée** : avertissement avec la version lue. Seule `02.00.0000` est dans la liste pour l'instant.

## Menu secret

### L'ouvrir

- Sur l'écran d'accueil, taper le code. Par défaut : ↑ ↑ ↓ ↓ ← → ← → OK. La dernière touche du code n'ouvre pas l'appli sélectionnée.
- Ou bien Réglages > Code, puis taper le code. Les touches tapées s'affichent comme des cases, sans révéler lesquelles. EXE signale un code faux et DEL efface la dernière touche.

### Changer le code

Copier [`launcher/PLUSOS.CFG`](../launcher/PLUSOS.CFG) à la racine de la calculatrice, puis modifier la ligne `secret = ...` :

- de 4 à 16 touches, avec leurs identifiants (`UP`, `OK`, `7`, `SIN`…) ;
- HOME, AC, BACK, DEL et EXE sont interdites, car elles ont déjà un rôle partout ;
- un code invalide est ignoré et le code par défaut reste actif ; le journal l'indique.

### Contenu

| Entrée | Effet |
|---|---|
| Mode développeur | Images par seconde et mémoire libre dans la barre du haut |
| Journal | Les 32 derniers messages du SDK et du lanceur, gardés en mémoire seulement. DEL vide le journal. |
| Jeux bonus | Ajoute « Étoiles » dans Jeux (un champ d'étoiles, ↑ ↓ pour la vitesse) |
| Thèmes cachés | Ajoute Néon et Papier au réglage Thème |
| Test du clavier | Affiche les touches enfoncées, avec le nom, l'identifiant et le numéro de chacune. HOME y est testée comme les autres touches ; **BACK deux fois** pour quitter. |
| Test de l'écran | Bords de l'écran entier (rouge) et de la zone sûre (vert), barres de couleur, dégradés, damier, couleurs unies. ← → pour changer de page, BACK pour quitter. |

### Mode examen

Le menu secret est **inaccessible en mode examen**, parce que PlusOS lui-même ne peut pas être lancé : MPM est inactif en mode examen ([RESEARCH.md](RESEARCH.md) C7). PlusOS ne cherche pas à détecter, contourner ni simuler ce mode.

## Architecture

```
launcher/
├── src/lc.h        types partagés : écrans, réglages, thèmes, catalogue
├── src/nav.c       pile d'écrans, boucle principale, démarrage
├── src/home.c      accueil : onglets et grille, code secret
├── src/screens.c   animation, messages, confirmation, menu secret, code,
│                   sauvegardes, à propos, journal
├── src/extras.c    test du clavier, test de l'écran, démo du SDK, Étoiles
├── src/config.c    réglages (PLUSOS.SAV) et code secret (PLUSOS.CFG)
├── src/themes.c    palettes
├── src/catalog.c   applis par catégorie et icônes dessinées
├── src/main.c      point d'entrée (seul fichier absent des tests)
└── PLUSOS.CFG      exemple de configuration
```

- Chaque écran fournit `key`, `draw` et, s'il le veut, `enter`, `leave` et `tick`.
- Le lanceur ne redessine que si un écran l'a demandé : une touche, une animation, ou la minute qui change dans la barre. Le reste du temps, la calculatrice dort.
- Les tests (`tests/c/test_launcher.c`) pilotent le lanceur avec des touches scriptées et comparent 16 écrans à des images de référence.

Pour ajouter une appli au lanceur : une entrée dans le tableau `apps` de `catalog.c` et un écran.
