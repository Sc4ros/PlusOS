# Site PlusOS et Studio

Le dossier `studio/` contient le site public : une vitrine (`index.html` avec
le catalogue et la FAQ), le guide `install.html` et le Studio `studio.html`.
C'est du HTML, du CSS et du JavaScript simples, sans framework, sans
traceur ni ressource externe.

## Assembler le site

```sh
python tools/build_site.py --dist dist --out site
```

L'outil copie `studio/`, les captures de `docs/img`, le `PlusOS_cw.g3a` le
plus récent trouvé dans `dist/`, et les fichiers de PlusOS Lite. Il écrit
ensuite `data/catalog.json` et `data/catalog.js` : ce sont les jeux (nom,
touches lues dans le code C, image), les fiches, les outils et la taille de
chaque fichier.

Le site s'ouvre tel quel dans un navigateur (`site/index.html`). Le bouton
de téléchargement du Studio a besoin d'un vrai serveur web, parce qu'il
télécharge le `.g3a`. Pour un essai local :

```sh
python -m http.server -d site 8000
```

La CI assemble le site à chaque compilation (artefact `site-plusos-studio`).
À chaque push sur `main`, le job « Déploiement du site » le publie sur
GitHub Pages : https://sc4ros.github.io/PlusOS/ . Pour le republier à la
main : onglet Actions > Build > Run workflow, sur la branche `main`.

Pages est réglé sur la source « GitHub Actions » (Settings > Pages). Ça
marche parce que le dépôt est public ; un dépôt privé demanderait une offre
GitHub payante.

## Le Studio (version 1)

- On coche les jeux voulus. Les jeux décochés sont écrits dans `PLUSOS.CFG`
  (`hide = SNAKE G2048 ...`) : le lanceur les masque. L'add-in reste le même,
  si bien que sa taille ne change pas.
- Options : l'add-in PlusOS, PlusOS Lite (dossier `lite/`), un code secret
  vérifié avec les mêmes règles que `launcher/src/config.c`.
- La jauge compare la taille du pack aux 4,5 Mo de stockage.
- Le zip est fabriqué dans le navigateur (`js/zip.js`, fichiers stockés sans
  compression, avec les CRC). Il contient aussi un `LISEZMOI.txt`.
- `mpm.bin` n'est **pas** dans le zip, parce que sa licence n'est pas
  claire (voir RESEARCH.md, C11). Le guide renvoie vers Planète Casio.

## Pas fait (pour plus tard)

- **Version 2** : l'édition de liens dans le navigateur (ld en WebAssembly),
  pour un add-in qui ne contient que les jeux choisis. Masquer par
  `PLUSOS.CFG` est plus simple et suffit tant que l'add-in reste petit
  (moins de 5 % du stockage).
- **Émulateur web** : il faut compiler le SDK SDL avec emscripten. Ce n'est
  pas commencé, faute d'emsdk sur la machine de développement.

## Tests

`tests/test_site.py` assemble le site dans un dossier temporaire et vérifie
le catalogue. Avec Node.js, il vérifie aussi que le zip produit par
`zip.js` se relit avec le `zipfile` de Python (CRC, noms UTF-8, dates) et
que `PLUSOS.CFG` est correct.
