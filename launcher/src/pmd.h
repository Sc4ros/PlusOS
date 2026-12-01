// PlusOS : fiches de cours au format .pmd (Markdown simplifié) et petit
// moteur de formules.
//
// Une ligne du fichier = un bloc :
//   # Titre             titre de la fiche (première ligne)
//   ## Section          titre de section (sommaire)
//   - élément           élément de liste
//   > texte             encadré « À retenir » (lignes consécutives)
//   $$formule$$         formule centrée
//   (ligne vide)        espace entre deux paragraphes
//   autre               paragraphe
// Dans le texte : **gras** et $formule$.
//
// Formules (sous-ensemble de LaTeX) : \frac{a}{b}, \sqrt{x}, x^{2}, u_{n},
// \bar{A}, \vec{v}, \binom{n}{k}, \cup, \cap,
// \pi \theta \alpha \beta \lambda \mu \sigma \Delta \Omega \infty \leq \geq
// \neq \approx \times \div \pm \to \Rightarrow \iff \in \R \N \sum \int \cdot
// et « \ » pour une espace.
#ifndef PLUSOS_PMD_H
#define PLUSOS_PMD_H

#include <plus/plus.h>

/* Dimensions d'une formule ou d'un mot : largeur, hauteur au-dessus et
   au-dessous de la ligne de base. */
struct pmd_metrics { int w, asc, desc; };

/* Mesure (draw = false) ou dessine la formule [s, end) avec sa ligne de base
   en y. Retourne ses dimensions. */
struct pmd_metrics pmd_math(char const *s, char const *end, int x, int y,
    plus_color_t color, bool draw);

/* --- Mise en page d'une fiche --- */

enum pmd_kind {
    PMD_TITLE, PMD_SECTION, PMD_PARA, PMD_ITEM, PMD_BOX, PMD_DISPLAY, PMD_GAP,
};

/* Une ligne affichée : un morceau d'une ligne du texte source. */
struct pmd_line {
    char const *start;     /* début du morceau dans le texte source */
    uint16_t len;          /* longueur en octets */
    int16_t y;             /* haut de la ligne, depuis le haut de la fiche */
    uint8_t h;             /* hauteur */
    uint8_t base;          /* ligne de base, depuis le haut de la ligne */
    uint8_t kind;          /* enum pmd_kind */
    uint8_t first;         /* première ligne de son bloc (puce, encadré) */
    uint8_t last;          /* dernière ligne de son bloc */
    uint8_t bold;          /* le morceau commence en gras */
};

#define PMD_MAX_LINES 600
#define PMD_MAX_SECTIONS 24

struct pmd_doc {
    char const *text;
    char title[48];
    struct pmd_line lines[PMD_MAX_LINES];
    int count;
    int height;                         /* hauteur totale (pixels) */
    int sections[PMD_MAX_SECTIONS];     /* indice de ligne de chaque section */
    int section_count;
};

/* Met en page text sur la largeur width. */
void pmd_layout(struct pmd_doc *doc, char const *text, int width);
/* Dessine les lignes visibles : la fiche défilée de scroll pixels, dans la
   bande [top, top + height) de l'écran, à partir de x. */
void pmd_draw(struct pmd_doc const *doc, int x, int top, int height, int scroll);
/* Texte d'une section (sans les « ## »), copié dans buf. */
char const *pmd_section_name(struct pmd_doc const *doc, int i, char *buf, size_t size);

/* Vérifie une fiche : commandes inconnues, $ non fermés, caractères absents
   de la police. Retourne le nombre de problèmes ; le premier est décrit
   dans err. */
int pmd_check(char const *text, char *err, size_t size);

#endif /* PLUSOS_PMD_H */
