# Fiches de cours

Les fiches sont dans [`content/cours/`](../content/cours), au format `.pmd`, un Markdown simplifié. Elles sont compilées dans `PlusOS.g3a` et s'affichent dans l'onglet **Cours**.

## Dans PlusOS

| Touche | Effet |
|---|---|
| ↑ ↓ | Défiler, en douceur |
| PAGE ▲ ▼ | Une page plus haut ou plus bas |
| ← → | Section précédente ou suivante |
| OK | Sommaire : choisir une section, puis OK pour y aller |
| BACK | Retour à l'accueil |

- La **position de lecture** est gardée pour chaque fiche, dans la section `COURS` de `PLUSOS.SAV`.
- La tuile de chaque fiche indique « Nouveau », « Lu à 40 % » ou « Terminé ».

## Écrire une fiche

```
@ordre: 5
@sujet: maths
# Fonction exponentielle

## Définition
La fonction **exponentielle** est la seule fonction $f$ dérivable sur $\R$ telle que $f' = f$ et $f(0) = 1$.

> Pour tous réels $a$ et $b$ : $e^{a+b} = e^{a} \times e^{b}$

$$e^{x} = \lim ...$$
- un élément de liste
```

### En-tête

Ces lignes sont facultatives et sont retirées du texte affiché.

| Ligne | Rôle |
|---|---|
| `@niveau: 2de` | `3e`, `2de`, `1re` ou `Tle` : les fiches sont rangées par niveau, affiché sur la tuile |
| `@ordre: 5` | Position dans le niveau |
| `@sujet: maths` | `maths` ou `physique` : choisit l'icône de la tuile |
| `@lite: oui` | La fiche va aussi dans PlusOS Lite (quelques fiches seulement : 300 lignes par script) |

### Blocs

Chaque ligne du fichier est un bloc :

| Début de ligne | Bloc |
|---|---|
| `# ` | Titre de la fiche (une seule fois, au début) |
| `## ` | Section : elle apparaît dans le sommaire |
| `- ` | Élément de liste |
| `> ` | Encadré « À retenir ». Plusieurs lignes `>` qui se suivent forment un seul encadré. |
| `$$...$$` | Formule centrée, seule sur sa ligne |
| ligne vide | Espace |
| autre | Paragraphe, coupé automatiquement à la largeur de l'écran |

Dans le texte, `**gras**` met en gras et `$...$` insère une formule.

### Formules

Les formules utilisent un sous-ensemble de LaTeX :

| Écriture | Résultat |
|---|---|
| `\frac{a}{b}` | Fraction |
| `\sqrt{x}` | Racine carrée |
| `x^{2}`, `u_{n}` | Exposant, indice (petite police pour les chiffres et quelques lettres) |
| `\bar{A}`, `\vec{v}`, `\widehat{A}` | Trait au-dessus, flèche de vecteur, angle |
| `\binom{n}{k}` | Coefficient binomial |
| `\pi \theta \alpha \beta \lambda \mu \sigma \Delta \Omega` | Lettres grecques |
| `\leq \geq \neq \approx \pm \times \div \cdot` | Comparaisons et opérations |
| `\to \Rightarrow \iff \in \subset \cup \cap \infty \sum \int \R \N` | Autres symboles |
| `\rho \omega \varphi \varepsilon \perp \parallel` | Physique et géométrie |
| `\ ` | Une espace (les autres espaces sont ignorées, comme en LaTeX) |

Pour les fonctions comme `ln` ou `cos`, il faut écrire `ln\ x` ou `cos\ x`.

### Caractères

La police de PlusOS a :

- l'ASCII ;
- les accents du français : `àâçéèêëîïôùû ÀÂÇÉÈÊÎÔ` et `œ` ;
- les symboles ci-dessus, et `« » ° ² ³ ± · × ÷`.

Il manque les guillemets courbes, les points de suspension en un seul caractère et les lettres grecques non listées (δ, γ, τ, η). Écris `'`, `...` ou un mot à la place.

## Compiler

Après avoir ajouté ou modifié une fiche :

```
python tools/pmd2c.py
```

Le script régénère `launcher/src/courses_data.c` ; il ne faut pas modifier ce fichier à la main. Les tests vérifient trois choses :

- ce fichier est à jour ;
- chaque fiche est valide : `$` fermés, commandes connues, caractères présents dans la police ;
- chaque fiche se met en page sans problème.

Au plus 64 fiches (58 aujourd'hui). Plus tard, PlusOS pourra aussi lire des fiches `.pmd` copiées directement sur la calculatrice.
