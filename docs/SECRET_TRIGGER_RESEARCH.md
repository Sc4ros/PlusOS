# Recherche 6C : changer le déclencheur du menu secret au niveau de l'OS

> **Rapport seulement.** Aucun patch d'OS n'a été écrit, téléchargé ni exécuté.
> Rien ne sera fait dans cette direction sans un accord explicite du
> propriétaire du projet dans le chat.

Date de la recherche : 01/12/2026.

## 1. La question

Aujourd'hui, PlusOS se lance par **HOME → TOOLS**. Ce raccourci est ajouté par
le patch d'OS de MPM. Le menu secret s'ouvre ensuite par un code tapé dans
PlusOS (6A) ou dans PlusOS Lite (6B). La section 6C demande si l'on pourrait
aller plus loin, par exemple :

- changer la touche qui lance MPM ;
- ouvrir PlusOS (ou son menu secret) en tapant un code dans l'appli Calculs.

Ces deux idées demandent de modifier l'OS de la calculatrice.

## 2. Ce que l'on sait de l'installeur MPM

| Fait | Source | Statut |
|---|---|---|
| L'installeur `mpm-installer-1.0bw.exe` (Windows, lancé en ligne de commande) **patche le système d'exploitation** pour ajouter un raccourci qui lance `mpm.bin`. | [Planète Casio, bêta-test public MPM](https://www.planet-casio.com/Fr/forums/topic18626-1-beta-test-public-mpm-mod-graph-math-et-fx-cg100-pour-lancer-add-ins-g3a.html) ; [TI-Planet](https://tiplanet.org/forum/viewtopic.php?f=51&t=26948) | rapporté |
| Il passe par le mode « Mise à jour SE » de la calculatrice, avec une confirmation sur la calculatrice et un redémarrage. | page bêta, [fil MPM](https://www.planet-casio.com/Fr/forums/topic18534-1-mpm-mod-add-ins-math.html) | rapporté |
| Le menu des add-ins (`mpm.bin`) est un fichier à part, à la racine du stockage. On le met à jour en le remplaçant. | page bêta | rapporté |
| Raccourci : **TOOLS** depuis le menu principal. | fil MPM | rapporté |
| OS supporté : **2.00**. Le dépôt public de `mpm.bin` 1.1 reconnaît les versions internes 01.00, 02.00 et 02.10 ; il ne contient pas le patch. | page bêta ; dépôt `PlaneteCasio/mpm` (`start.c`, `cbd1a41`) | lu |
| **Le code source de l'installeur et du patch n'est pas publié.** Les pages ne donnent que des binaires en zip. Le dépôt public ne contient que `mpm.bin`. | les trois pages ; dépôt `PlaneteCasio/mpm` | lu |
| La zone de la flash modifiée n'est décrite nulle part. | les trois pages | inconnu |
| La désinstallation et le retour à l'OS d'origine ne sont décrits nulle part. Il est rapporté qu'une mise à jour Casio efface MPM, mais sans procédure officielle de retour. | les trois pages ; README de CGDoom-cg100 | rapporté, non vérifié |
| Mode examen : selon les auteurs, MPM « respecte le mode examen » : le menu `mpm.bin` n'est pas lancé dans ce contexte. | page bêta ; fil MPM | rapporté |
| Un utilisateur a vu sa calculatrice se figer après l'installeur. Il a dû la réinitialiser. Un développeur pense qu'on ne peut « rien casser », mais c'est un avis, pas une garantie. | page bêta, commentaires de janvier 2026 | rapporté |

Le dépôt public `PlaneteCasio/mpm` contient `start.c`, `main.c`, `loader.c`,
`addins.c` et une table d'appels système par version d'OS
(`casiowin.yaml`). On n'y trouve **aucun code** de patch, d'installation ni de
détection du mode examen. Tout cela est dans l'installeur fermé (voir aussi
RESEARCH.md, C7).

## 3. Faisabilité

Pour changer le déclencheur, il faudrait :

1. obtenir le binaire de l'installeur et le **désassembler** pour trouver ce
   qu'il écrit et où ;
2. comprendre comment l'OS 2.00 gère le clavier dans le menu principal ou
   dans Calculs, ce qui demande d'analyser une image d'OS de plusieurs Mo
   sans documentation ;
3. écrire un nouveau patch, puis un installeur capable de l'appliquer en mode
   « Mise à jour SE » ;
4. le tester sur une vraie calculatrice.

**Verdict : techniquement possible, mais pas raisonnable pour PlusOS.**

- **Risque de brick réel.** Une erreur dans le patch ou pendant l'écriture
  peut rendre la calculatrice inutilisable. Sans procédure de retour
  documentée, on ne peut pas promettre de la réparer.
- **Pas réversible de façon sûre.** Le retour à l'OS officiel n'est pas
  décrit. Sur les modèles récents, le retour à une version plus ancienne
  n'est possible qu'avec l'ancien écran (README de CGDoom-cg100).
- **Spécifique à une version.** Un patch vise une version exacte de l'OS
  (2.00 ici). Chaque mise à jour Casio l'efface, et les adresses changent
  d'une version à l'autre (`casiowin.yaml` le montre pour les appels système).
- **Licence et confiance.** L'installeur est fermé et sans licence connue. Un
  installeur modifié diffusé par PlusOS demanderait aux utilisateurs de faire
  confiance à un binaire qui réécrit leur OS.
- **Mode examen.** Le blocage en mode examen est fait par le patch de MPM. Un
  autre patch devrait refaire ce blocage à l'identique, sans erreur possible.
  Une erreur ici irait contre une règle absolue du projet.

Ce que PlusOS fait déjà **sans toucher à l'OS** couvre le besoin :

- **6A** : un code tapé sur l'écran d'accueil de PlusOS, ou dans Réglages >
  Code, ouvre le menu secret. Le code se choisit dans `PLUSOS.CFG` ou dans le
  Studio.
- **6B** : un code dans PlusOS Lite (Python officiel).
- Dans les deux cas, le menu secret est **inaccessible en mode examen**,
  parce que ni MPM ni les scripts ajoutés ne servent pendant un examen.

## 4. Recommandation

1. **Ne rien patcher.** Garder TOOLS (le raccourci de MPM) et les codes 6A/6B.
2. Si l'idée revient un jour, la seule voie acceptable serait de demander aux
   auteurs de MPM, sur Planète Casio, s'ils veulent rendre le raccourci
   configurable dans **leur** patch officiel. Ce serait leur projet, leur
   choix et leurs tests, pas une modification maison de PlusOS.
3. Ne jamais proposer de télécharger ou de lancer un installeur modifié.

## 5. Questions ouvertes

- Quelle zone de la flash l'installeur modifie-t-il ? (installeur fermé)
- Existe-t-il une procédure officielle pour revenir à un OS sans MPM ?
- Comment le patch détecte-t-il le mode examen ? (installeur fermé)
