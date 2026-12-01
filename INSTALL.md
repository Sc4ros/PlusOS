# Installer PlusOS

> PlusOS n'a **pas encore été testé sur une vraie calculatrice**. Avant tout
> essai, copie sur ton ordinateur les fichiers de ta calculatrice que tu veux
> garder.

## Ce qu'il te faut

- une **Casio Graph Math+ (fx-CG100)**. Pour voir sa version : menu
  Paramètres, puis Version. Il faut l'**OS 02.00**.
- son câble USB ;
- un **ordinateur Windows**, seulement pour installer MPM, une seule fois.

Avec l'OS 02.10 ou 02.20, MPM ne s'installe pas pour l'instant. Prends alors
**PlusOS Lite** (plus bas).

## 1. Installer MPM (une seule fois)

MPM est le mod de la communauté [Planète Casio](https://www.planet-casio.com/)
qui permet de lancer des add-ins `.g3a` sur la Graph Math+. Il n'est **pas**
fourni avec PlusOS.

1. Suis le guide du sujet MPM sur Planète Casio : installeur Windows, puis
   fichier `mpm.bin` à copier à la racine de la calculatrice.
2. L'installeur modifie le système de la calculatrice. C'est l'outil de
   Planète Casio, pas celui de PlusOS : lis bien leurs explications et leurs
   avertissements.
3. **Ne mets plus à jour l'OS de la calculatrice** : une mise à jour Casio
   efface MPM.

Si tu as déjà un `mpm.bin` (venu de KhiCAS ou de gpSP, par exemple), garde-le.
Les versions ne sont pas interchangeables.

## 2. Copier PlusOS

1. Récupère `PlusOS_cw.g3a` dans la [dernière version](../../releases), ou
   compose un pack avec le **Studio** (voir [docs/STUDIO.md](docs/STUDIO.md)).
2. Branche la calculatrice en USB et choisis le mode **clé USB**.
3. Copie `PlusOS_cw.g3a` **à la racine**, pas dans un dossier.
4. Facultatif : copie aussi `PLUSOS.CFG` à la racine. Il sert à choisir ton
   code secret (`secret = ...`) ou à masquer des jeux (`hide = SNAKE PONG`).
5. **Éjecte** la calculatrice sur l'ordinateur avant de débrancher.

## 3. Lancer

Sur la calculatrice : **HOME**, puis **TOOLS**, puis choisis PlusOS.

| Touche | Rôle |
|---|---|
| Flèches | se déplacer |
| OK | ouvrir |
| touches d'onglet (TAB) | changer d'onglet : Jeux, Cours, Outils, Réglages |
| BACK | revenir, ou mettre un jeu en pause |
| HOME | quitter PlusOS |
| SHIFT + ALPHA + AC | sortie d'urgence |

Les records et les réglages sont gardés dans `PLUSOS.SAV`, à la racine.

## PlusOS Lite (sans MPM)

1. Copie à la racine tous les fichiers `.py` du dossier `plusos-lite` (dans
   la version, ou dans le zip du Studio).
2. Ouvre l'appli **Python**, puis lance `plusos.py`.
3. La première fois, lance aussi `diag.py` : il vérifie la lecture du
   clavier. Note ce qu'il affiche.

## Mode examen

PlusOS ne se lance pas en mode examen (MPM y est inactif) et ne cherche
jamais à contourner, cacher ou imiter ce mode. Avant un examen, sauvegarde
tes fichiers sur ton ordinateur. On ne sait pas encore ce que devient la
mémoire de stockage après un examen sur la Graph Math+.

## Si quelque chose ne va pas

| Problème | Que faire |
|---|---|
| PlusOS n'apparaît pas dans le menu de MPM | Le fichier est-il bien à la racine, et nommé `.g3a` ? As-tu éjecté proprement ? |
| L'écran se fige | SHIFT + ALPHA + AC. Sinon, redémarre la calculatrice comme l'explique le manuel Casio. |
| Un jeu plante | Note le jeu et ce que tu faisais, prends l'écran en photo. |
| Les records ont disparu | `PLUSOS.SAV` a peut-être été effacé. Réglages > Sauvegardes montre son état. |

Pour signaler un problème, donne : la version de l'OS, la version de
`mpm.bin` (affichée dans le menu de MPM), une photo de l'écran, et ce que tu
faisais.
