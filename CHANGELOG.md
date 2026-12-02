# Journal des versions

## 0.1.0 (01/12/2026, préversion)

Première version complète. Elle compile et passe tous les tests automatiques
sur PC (Windows et Linux). **Elle n'a pas encore été testée sur une vraie
Graph Math+.**

### Lanceur
- Animation de démarrage, accueil en grille avec onglets (Jeux, Cours,
  Outils), sélection animée, transitions entre écrans.
- Réglages : langue (français, anglais), thèmes, animations ; écran des sauvegardes.
- Écrans communs des jeux : titre avec record, pause, fin de partie.
- Sortie d'urgence SHIFT + ALPHA + AC.
- Menu secret par code (ouverture uniquement, aucun lien avec le mode examen).
- Le fichier `PLUSOS.CFG` permet de masquer des jeux (`hide = ...`).

### Jeux (17, plus un jeu bonus)
- 3D : Dédale (labyrinthe texturé), Cubes (monde en cubes à construire).
- Plateformes : Sauts (3 niveaux, prouvés jouables par un robot de test).
- Snake, 2048, Blocs, Démineur, Morpion, Aligne 4, Casse-briques,
  Raquettes, Envol, Sudoku, Mémoire, Orbite, Caisses, Solitaire.

### Cours
- 58 fiches de maths et de physique-chimie, de la 3e à la 1re (et une de
  Terminale), rangées par niveau ; le niveau est affiché sur chaque tuile.
- Format `.pmd` avec un moteur de formules (fractions, racines, puissances,
  vecteurs, angles, sommes, intégrales).
- La progression de lecture est liée à chaque fiche, pas à sa place.

### Outils
- Chronomètre, minuteur, convertisseur d'unités, gestionnaire de fichiers.

### PlusOS Lite
- Une version en Python officiel Casio (sans MPM ni add-in) : menu, Snake,
  2048, Morpion, Démineur, Envol et fiches de cours.

### Pour les développeurs
- PlusSDK : graphismes, clavier, temps, fichiers, sauvegardes, traductions,
  interface, nombres à virgule fixe ; identique sur PC (SDL2) et sur la
  calculatrice (gint).
- `tools/new_game.py` crée un jeu prêt à compiler ; `tools/md2pmd.py`
  convertit du Markdown en fiche ; `tools/size_report.py` surveille la
  taille.
- Intégration continue : tests Python, tests C sous Linux et Windows,
  compilation des `.g3a` pour la Graph Math+ et la Graph 90+E.
