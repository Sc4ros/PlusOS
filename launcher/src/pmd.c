// PlusOS : formules et mise en page des fiches .pmd (voir pmd.h).
#include "pmd.h"
#include <stdio.h>
#include <string.h>

#define FW PLUS_FONT_W
#define TEXT_ASC 7    /* hauteur d'un caractère au-dessus de la ligne de base */
#define TEXT_DESC 2   /* jambages */

/* ===== Petite police 3 x 5 pour les exposants et les indices ===== */

static struct { char c; uint8_t rows[5]; } const small_font[] = {
    { '0', {7, 5, 5, 5, 7} }, { '1', {2, 6, 2, 2, 7} }, { '2', {7, 1, 7, 4, 7} },
    { '3', {7, 1, 3, 1, 7} }, { '4', {5, 5, 7, 1, 1} }, { '5', {7, 4, 7, 1, 7} },
    { '6', {7, 4, 7, 5, 7} }, { '7', {7, 1, 2, 2, 2} }, { '8', {7, 5, 7, 5, 7} },
    { '9', {7, 5, 7, 1, 7} }, { '+', {0, 2, 7, 2, 0} }, { '-', {0, 0, 7, 0, 0} },
    { '=', {0, 7, 0, 7, 0} }, { 'n', {0, 6, 5, 5, 5} }, { 'x', {0, 5, 2, 5, 0} },
    { 'k', {4, 5, 6, 5, 5} }, { 'i', {2, 0, 2, 2, 2} }, { 't', {2, 7, 2, 2, 3} },
    { 'p', {0, 6, 5, 6, 4} }, { 'a', {0, 3, 5, 5, 3} }, { 'm', {0, 6, 7, 5, 5} },
    { '(', {2, 4, 4, 4, 2} }, { ')', {2, 1, 1, 1, 2} }, { '\'', {2, 2, 0, 0, 0} },
    { 'c', {0, 3, 4, 4, 3} }, { 'j', {2, 0, 2, 2, 6} },
};

static uint8_t const *small_glyph(uint32_t c)
{
    for(size_t i = 0; i < sizeof small_font / sizeof *small_font; i++)
        if((uint32_t)(unsigned char)small_font[i].c == c) return small_font[i].rows;
    return NULL;
}

/* ===== Commandes de formule ===== */

static struct { char const *name; char const *utf8; } const symbols[] = {
    { "pi", "π" }, { "theta", "θ" }, { "alpha", "α" }, { "beta", "β" },
    { "lambda", "λ" }, { "mu", "μ" }, { "sigma", "σ" }, { "Delta", "Δ" },
    { "Omega", "Ω" }, { "infty", "∞" }, { "leq", "≤" }, { "geq", "≥" },
    { "neq", "≠" }, { "approx", "≈" }, { "times", "×" }, { "div", "÷" },
    { "pm", "±" }, { "to", "→" }, { "Rightarrow", "⇒" }, { "iff", "⇔" },
    { "in", "∈" }, { "R", "ℝ" }, { "N", "ℕ" }, { "sum", "∑" }, { "int", "∫" },
    { "cdot", "·" }, { "ldots", "..." }, { "cup", "∪" }, { "cap", "∩" },
    { "rho", "ρ" }, { "omega", "ω" }, { "varphi", "φ" }, { "phi", "φ" },
    { "varepsilon", "ε" }, { "epsilon", "ε" }, { "perp", "⊥" }, { "parallel", "∥" }, { "subset", "⊂" },
};

/* Nombre de commandes inconnues rencontrées (pour pmd_check). */
static int unknown_commands;
static char unknown_name[32];

static bool is_operator(uint32_t c)
{
    switch(c) {
    case '=': case '+': case '-': case '<': case '>':
    case 0x00d7: case 0x00f7: case 0x00b1: case 0x2264: case 0x2265:
    case 0x2260: case 0x2248: case 0x2192: case 0x21d2: case 0x21d4: case 0x2208:
        return true;
    default:
        return false;
    }
}

struct cur { char const *p, *end; };

static struct pmd_metrics expr(struct cur *c, int x, int y, plus_color_t col,
    bool draw, bool small);

static struct pmd_metrics none(void)
{
    struct pmd_metrics m = { 0, 0, 0 };
    return m;
}

/* Un caractère (normal ou petit). */
static struct pmd_metrics glyph(uint32_t ch, int x, int y, plus_color_t col,
    bool draw, bool small)
{
    struct pmd_metrics m;
    uint8_t const *sg = small ? small_glyph(ch) : NULL;
    if(sg) {
        m.w = 4; m.asc = 5; m.desc = 0;
        if(draw)
            for(int r = 0; r < 5; r++)
                for(int b = 0; b < 3; b++)
                    if(sg[r] & (4 >> b)) plus_gfx_pixel(x + b, y - 5 + r, col);
        return m;
    }
    if(ch == ' ') { m.w = 4; m.asc = 0; m.desc = 0; return m; }
    bool op = !small && is_operator(ch);
    m.w = FW + (op ? 4 : 0);
    m.asc = TEXT_ASC;
    m.desc = TEXT_DESC;
    if(draw) {
        char buf[5] = { 0 };
        /* Réencode le caractère en UTF-8 pour plus_text. */
        if(ch < 0x80) buf[0] = (char)ch;
        else if(ch < 0x800) {
            buf[0] = (char)(0xc0 | (ch >> 6));
            buf[1] = (char)(0x80 | (ch & 0x3f));
        }
        else {
            buf[0] = (char)(0xe0 | (ch >> 12));
            buf[1] = (char)(0x80 | ((ch >> 6) & 0x3f));
            buf[2] = (char)(0x80 | (ch & 0x3f));
        }
        plus_text(x + (op ? 2 : 0), y - TEXT_ASC, col, buf);
    }
    return m;
}

static void join(struct pmd_metrics *m, struct pmd_metrics a)
{
    m->w += a.w;
    if(a.asc > m->asc) m->asc = a.asc;
    if(a.desc > m->desc) m->desc = a.desc;
}

static struct pmd_metrics arg(struct cur *c, int x, int y, plus_color_t col,
    bool draw, bool small);

/* \frac, \sqrt, symbole ou commande inconnue. */
static struct pmd_metrics command(struct cur *c, int x, int y, plus_color_t col,
    bool draw, bool small)
{
    char name[24];
    int n = 0;
    while(c->p < c->end && ((*c->p >= 'a' && *c->p <= 'z') || (*c->p >= 'A' && *c->p <= 'Z'))) {
        if(n < (int)sizeof name - 1) name[n++] = *c->p;
        c->p++;
    }
    name[n] = 0;

    if(n == 0) {
        /* « \ » suivi d'un caractère : espace ou caractère littéral. */
        if(c->p >= c->end) return none();
        uint32_t ch = plus_utf8_next(&c->p);
        return glyph(ch, x, y, col, draw, small);
    }

    if(!strcmp(name, "frac")) {
        struct cur save = *c;
        struct pmd_metrics num = arg(c, 0, 0, col, false, small);
        struct pmd_metrics den = arg(c, 0, 0, col, false, small);
        int w = (num.w > den.w ? num.w : den.w) + 4;
        int axis = y - 4;
        if(draw) {
            struct cur d = save;
            arg(&d, x + (w - num.w) / 2, axis - 2 - num.desc, col, true, small);
            arg(&d, x + (w - den.w) / 2, axis + 2 + den.asc, col, true, small);
            plus_gfx_hline(x + 1, x + w - 2, axis, col);
        }
        struct pmd_metrics m = { w + 2, 4 + 2 + num.asc + num.desc,
                                 2 + den.asc + den.desc - 4 };
        if(m.desc < 0) m.desc = 0;
        return m;
    }

    if(!strcmp(name, "sqrt")) {
        struct cur save = *c;
        struct pmd_metrics b = arg(c, 0, 0, col, false, small);
        int top = y - b.asc - 2;
        if(draw) {
            struct cur d = save;
            arg(&d, x + 7, y, col, true, small);
            plus_gfx_line(x, y - 3, x + 2, y + b.desc - 1, col);
            plus_gfx_line(x + 2, y + b.desc - 1, x + 5, top, col);
            plus_gfx_hline(x + 5, x + 7 + b.w, top, col);
        }
        struct pmd_metrics m = { b.w + 9, b.asc + 3, b.desc };
        return m;
    }

    if(!strcmp(name, "bar") || !strcmp(name, "vec")) {
        /* Trait (contraire d'un événement) ou flèche (vecteur) au-dessus. */
        struct cur save = *c;
        struct pmd_metrics b = arg(c, 0, 0, col, false, small);
        int top = y - b.asc - 2;
        bool arrow = (name[0] == 'v');
        if(draw) {
            struct cur d = save;
            arg(&d, x, y, col, true, small);
            plus_gfx_hline(x, x + b.w - 1 + (arrow ? 1 : 0), top, col);
            if(arrow) {
                plus_gfx_pixel(x + b.w - 1, top - 1, col);
                plus_gfx_pixel(x + b.w - 1, top + 1, col);
            }
        }
        struct pmd_metrics m = { b.w + (arrow ? 2 : 0), b.asc + (arrow ? 4 : 3), b.desc };
        return m;
    }

    if(!strcmp(name, "widehat") || !strcmp(name, "hat")) {
        /* Chapeau d'un angle : un petit accent circonflexe centré au-dessus. */
        struct cur save = *c;
        struct pmd_metrics b = arg(c, 0, 0, col, false, small);
        int top = y - b.asc - 2;
        if(draw) {
            struct cur d = save;
            arg(&d, x, y, col, true, small);
            int cx = x + b.w / 2;
            plus_gfx_pixel(cx - 2, top + 1, col);
            plus_gfx_pixel(cx - 1, top, col);
            plus_gfx_pixel(cx, top - 1, col);
            plus_gfx_pixel(cx + 1, top, col);
            plus_gfx_pixel(cx + 2, top + 1, col);
        }
        struct pmd_metrics m = { b.w, b.asc + 4, b.desc };
        return m;
    }

    if(!strcmp(name, "binom")) {
        /* Coefficient binomial : n au-dessus de k, entre parenthèses. */
        struct cur save = *c;
        struct pmd_metrics up = arg(c, 0, 0, col, false, small);
        struct pmd_metrics k = arg(c, 0, 0, col, false, small);
        int inner = (up.w > k.w ? up.w : k.w);
        int w = inner + 8, axis = y - 4;
        int top = axis - 1 - up.asc - up.desc, bottom = axis + 1 + k.asc + k.desc;
        if(draw) {
            struct cur d = save;
            arg(&d, x + 4 + (inner - up.w) / 2, axis - 1 - up.desc, col, true, small);
            arg(&d, x + 4 + (inner - k.w) / 2, axis + 1 + k.asc, col, true, small);
            plus_gfx_vline(x + 1, top + 2, bottom - 2, col);
            plus_gfx_pixel(x + 2, top + 1, col);
            plus_gfx_pixel(x + 2, bottom - 1, col);
            plus_gfx_vline(x + w - 2, top + 2, bottom - 2, col);
            plus_gfx_pixel(x + w - 3, top + 1, col);
            plus_gfx_pixel(x + w - 3, bottom - 1, col);
        }
        struct pmd_metrics m = { w + 1, y - top, bottom - y > 0 ? bottom - y : 0 };
        return m;
    }

    for(size_t i = 0; i < sizeof symbols / sizeof *symbols; i++) {
        if(strcmp(name, symbols[i].name)) continue;
        struct pmd_metrics m = none();
        char const *s = symbols[i].utf8;
        while(*s) {
            uint32_t ch = plus_utf8_next(&s);
            struct pmd_metrics g = glyph(ch, x + m.w, y, col, draw, small);
            join(&m, g);
        }
        return m;
    }

    /* Commande inconnue : on l'écrit telle quelle, et pmd_check la signale. */
    unknown_commands++;
    snprintf(unknown_name, sizeof unknown_name, "\\%s", name);
    struct pmd_metrics m = none();
    for(int i = 0; i < n; i++) join(&m, glyph((unsigned char)name[i], x + m.w, y, col, draw, small));
    return m;
}

static struct pmd_metrics atom(struct cur *c, int x, int y, plus_color_t col,
    bool draw, bool small)
{
    if(c->p >= c->end || *c->p == '}') return none();
    if(*c->p == '{') {
        c->p++;
        struct pmd_metrics m = expr(c, x, y, col, draw, small);
        if(c->p < c->end && *c->p == '}') c->p++;
        return m;
    }
    if(*c->p == '\\') {
        c->p++;
        return command(c, x, y, col, draw, small);
    }
    uint32_t ch = plus_utf8_next(&c->p);
    return glyph(ch, x, y, col, draw, small);
}

/* Argument : {groupe} ou un seul élément. */
static struct pmd_metrics arg(struct cur *c, int x, int y, plus_color_t col,
    bool draw, bool small)
{
    while(c->p < c->end && *c->p == ' ') c->p++;
    return atom(c, x, y, col, draw, small);
}

/* Élément suivi d'exposants ou d'indices. */
static struct pmd_metrics item(struct cur *c, int x, int y, plus_color_t col,
    bool draw, bool small)
{
    struct pmd_metrics b = atom(c, x, y, col, draw, small);
    struct cur sup = { NULL, NULL }, sub = { NULL, NULL };
    struct pmd_metrics ms = none(), mb = none();
    while(c->p < c->end && (*c->p == '^' || *c->p == '_')) {
        bool is_sup = (*c->p == '^');
        c->p++;
        struct cur save = *c;
        struct pmd_metrics m = arg(c, 0, 0, col, false, true);
        if(is_sup) { sup = save; ms = m; }
        else { sub = save; mb = m; }
    }
    if(!sup.p && !sub.p) return b;

    int base_asc = b.asc ? b.asc : TEXT_ASC;
    int sup_y = y - base_asc + 3, sub_y = y + 3;
    if(draw) {
        if(sup.p) arg(&sup, x + b.w + 1, sup_y, col, true, true);
        if(sub.p) arg(&sub, x + b.w + 1, sub_y, col, true, true);
    }
    struct pmd_metrics m = b;
    m.w = b.w + 1 + (ms.w > mb.w ? ms.w : mb.w) + 1;
    if(sup.p && (y - sup_y) + ms.asc > m.asc) m.asc = (y - sup_y) + ms.asc;
    if(sub.p && 3 + mb.desc > m.desc) m.desc = 3 + mb.desc;
    if(sub.p && m.desc < 3) m.desc = 3;
    return m;
}

static struct pmd_metrics expr(struct cur *c, int x, int y, plus_color_t col,
    bool draw, bool small)
{
    struct pmd_metrics m = none();
    while(c->p < c->end && *c->p != '}') {
        if(*c->p == ' ') { c->p++; continue; }   /* espaces ignorés, comme en LaTeX */
        struct pmd_metrics i = item(c, x + m.w, y, col, draw, small);
        join(&m, i);
    }
    return m;
}

struct pmd_metrics pmd_math(char const *s, char const *end, int x, int y,
    plus_color_t color, bool draw)
{
    struct cur c = { s, end };
    struct pmd_metrics m = none();
    /* Les accolades fermantes en trop sont ignorées. */
    while(c.p < c.end) {
        join(&m, expr(&c, x + m.w, y, color, draw, false));
        if(c.p < c.end) c.p++;
    }
    if(m.asc < TEXT_ASC) m.asc = TEXT_ASC;
    if(m.desc < TEXT_DESC) m.desc = TEXT_DESC;
    return m;
}

/* ===== Texte : mots, gras et formules ===== */

enum { T_END, T_SPACE, T_WORD, T_MATH, T_BOLD };

static int next_token(char const **p, char const *end, char const **ts, char const **te)
{
    char const *s = *p;
    if(s >= end) return T_END;
    if(*s == ' ') {
        while(s < end && *s == ' ') s++;
        *p = s;
        return T_SPACE;
    }
    if(s + 1 < end && s[0] == '*' && s[1] == '*') {
        *p = s + 2;
        return T_BOLD;
    }
    if(*s == '$') {
        char const *q = s + 1;
        while(q < end && *q != '$') q++;
        if(q < end) {
            *ts = s + 1;
            *te = q;
            *p = q + 1;
            return T_MATH;
        }
    }
    *ts = s;
    s++;
    while(s < end && *s != ' ' && *s != '$' && !(s + 1 < end && s[0] == '*' && s[1] == '*'))
        s++;
    *te = s;
    *p = s;
    return T_WORD;
}

static int word_width(char const *s, char const *e)
{
    int n = 0;
    while(s < e) { plus_utf8_next(&s); n++; }
    return n * FW;
}

/* ===== Mise en page ===== */

static char const *line_end(char const *p)
{
    while(*p && *p != '\n') p++;
    return p;
}

static bool starts(char const *p, char const *prefix)
{
    return !strncmp(p, prefix, strlen(prefix));
}

static void add_line(struct pmd_doc *d, char const *start, char const *end, int h,
    int base, int kind, bool first, bool last, bool bold)
{
    if(d->count >= PMD_MAX_LINES) return;
    struct pmd_line *l = &d->lines[d->count++];
    l->start = start;
    l->len = (uint16_t)(end - start);
    l->y = (int16_t)d->height;
    l->h = (uint8_t)h;
    l->base = (uint8_t)base;
    l->kind = (uint8_t)kind;
    l->first = first;
    l->last = last;
    l->bold = bold;
    d->height += h;
}

/* Coupe un paragraphe [s, e) en lignes de largeur au plus width. */
static void wrap(struct pmd_doc *d, char const *s, char const *e, int width, int kind,
    bool block_first, bool block_last)
{
    char const *p = s, *line_start = s;
    int x = 0, asc = TEXT_ASC, desc = TEXT_DESC;
    bool bold = false, line_bold = false, first = true, break_bold = false;
    char const *last_break = NULL;

    while(1) {
        char const *before = p, *ts = NULL, *te = NULL;
        int t = next_token(&p, e, &ts, &te);
        if(t == T_END) break;
        if(t == T_BOLD) { bold = !bold; continue; }
        if(t == T_SPACE) {
            /* Coupure possible ici (jamais en début de ligne). */
            if(x > 0) { x += FW; last_break = p; break_bold = bold; }
            continue;
        }

        int w, a = TEXT_ASC, ds = TEXT_DESC;
        if(t == T_MATH) {
            struct pmd_metrics m = pmd_math(ts, te, 0, 0, 0, false);
            w = m.w; a = m.asc; ds = m.desc;
        }
        else {
            w = word_width(ts, te);
        }

        if(x > 0 && x + w > width) {
            /* La ligne est pleine : on la ferme à la dernière espace (ou juste
               avant ce mot s'il n'y en a pas), puis on relit depuis là. */
            char const *cut = before;
            bool cut_bold = bold;
            if(last_break && last_break > line_start) { cut = last_break; cut_bold = break_bold; }
            add_line(d, line_start, cut, asc + desc + 3, asc + 1, kind,
                first && block_first, false, line_bold);
            first = false;
            line_start = cut;
            line_bold = cut_bold;
            bold = cut_bold;
            x = 0;
            asc = TEXT_ASC;
            desc = TEXT_DESC;
            p = cut;
            last_break = NULL;
            continue;
        }
        x += w;
        if(a > asc) asc = a;
        if(ds > desc) desc = ds;
    }
    add_line(d, line_start, e, asc + desc + 3, asc + 1, kind, first && block_first,
        block_last, line_bold);
}

void pmd_layout(struct pmd_doc *d, char const *text, int width)
{
    memset(d, 0, sizeof *d);
    d->text = text;
    char const *p = text;

    while(*p) {
        char const *e = line_end(p);
        char const *next = *e ? e + 1 : e;

        if(starts(p, "# ")) {
            snprintf(d->title, sizeof d->title, "%.*s", (int)(e - p - 2), p + 2);
            add_line(d, p + 2, e, 26, 20, PMD_TITLE, true, true, false);
        }
        else if(starts(p, "## ")) {
            if(d->section_count < PMD_MAX_SECTIONS)
                d->sections[d->section_count++] = d->count;
            add_line(d, p + 3, e, 22, 17, PMD_SECTION, true, true, false);
        }
        else if(starts(p, "- ")) {
            wrap(d, p + 2, e, width - 14, PMD_ITEM, true, true);
        }
        else if(*p == '>') {
            /* Encadré : les lignes « > » qui se suivent forment un seul bloc. */
            bool first = true;
            if(p > text) {
                char const *prev = p - 1;
                while(prev > text && prev[-1] != '\n') prev--;
                first = (*prev != '>');
            }
            bool last = (*next != '>');
            char const *s = p + 1;
            if(s < e && *s == ' ') s++;
            int idx = d->count;
            wrap(d, s, e, width - 20, PMD_BOX, first, last);
            /* Marges intérieures en haut et en bas de l'encadré */
            if(first && idx < d->count) {
                d->lines[idx].h += 4;
                d->lines[idx].base += 4;
                for(int k = idx + 1; k < d->count; k++) d->lines[k].y += 4;
                d->height += 4;
            }
            if(last && d->count > idx) {
                d->lines[d->count - 1].h += 4;
                d->height += 4;
            }
        }
        else if(starts(p, "$$")) {
            char const *s = p + 2, *f = e;
            if(f - s >= 2 && f[-1] == '$' && f[-2] == '$') f -= 2;
            struct pmd_metrics m = pmd_math(s, f, 0, 0, 0, false);
            add_line(d, s, f, m.asc + m.desc + 10, m.asc + 5, PMD_DISPLAY, true, true, false);
        }
        else if(e == p || (e - p == 1 && *p == '\r')) {
            add_line(d, p, p, 6, 0, PMD_GAP, true, true, false);
        }
        else {
            wrap(d, p, e, width, PMD_PARA, true, true);
        }
        p = next;
    }
    d->height += 10;
}

char const *pmd_section_name(struct pmd_doc const *d, int i, char *buf, size_t size)
{
    if(i < 0 || i >= d->section_count) return "";
    struct pmd_line const *l = &d->lines[d->sections[i]];
    snprintf(buf, size, "%.*s", (int)l->len, l->start);
    return buf;
}

/* Dessine les mots et formules d'une ligne. */
static void draw_text(struct pmd_line const *l, int x, int base, plus_color_t fg,
    plus_color_t math_col)
{
    char const *p = l->start, *e = l->start + l->len;
    bool bold = l->bold;
    int cx = x;
    char buf[160];
    while(1) {
        char const *ts = NULL, *te = NULL;
        int t = next_token(&p, e, &ts, &te);
        if(t == T_END) break;
        if(t == T_BOLD) { bold = !bold; continue; }
        if(t == T_SPACE) { if(cx > x) cx += FW; continue; }
        if(t == T_MATH) {
            struct pmd_metrics m = pmd_math(ts, te, cx, base, math_col, true);
            cx += m.w;
            continue;
        }
        size_t n = (size_t)(te - ts);
        if(n >= sizeof buf) n = sizeof buf - 1;
        memcpy(buf, ts, n);
        buf[n] = 0;
        plus_text(cx, base - TEXT_ASC, fg, buf);
        if(bold) plus_text(cx + 1, base - TEXT_ASC, fg, buf);   /* gras : deux passes */
        cx += word_width(ts, te);
    }
}

void pmd_draw(struct pmd_doc const *d, int x, int top, int height, int scroll)
{
    plus_theme_t const *t = plus_ui_theme();
    plus_color_t math_col = plus_color_mix(t->fg, t->accent, 110);
    int width = PLUS_SAFE_W - 2 * (x - PLUS_SAFE_X);
    plus_gfx_clip(0, top, PLUS_W, height);

    for(int i = 0; i < d->count; i++) {
        struct pmd_line const *l = &d->lines[i];
        int y = top + l->y - scroll;
        if(y + l->h < top) continue;
        if(y >= top + height) break;
        int base = y + l->base;

        switch(l->kind) {
        case PMD_TITLE: {
            char buf[64];
            snprintf(buf, sizeof buf, "%.*s", (int)l->len, l->start);
            struct plus_text_style st = { t->accent, PLUS_NONE, PLUS_ALIGN_LEFT, 2 };
            plus_text_ex(x, y + 3, &st, buf);
            plus_gfx_fill_rect(x, y + 23, 40, 2, t->accent);
            break;
        }
        case PMD_SECTION: {
            char buf[64];
            snprintf(buf, sizeof buf, "%.*s", (int)l->len, l->start);
            plus_gfx_fill_round_rect(x, y + 8, 4, 11, 1, t->accent);
            plus_text(x + 9, y + 10, t->fg, buf);
            plus_text(x + 10, y + 10, t->fg, buf);
            plus_gfx_hline(x + 9, x + width - 1, y + 21, plus_color_mix(t->bg, t->border, 200));
            break;
        }
        case PMD_ITEM:
            if(l->first) plus_gfx_fill_circle(x + 5, base - 4, 2, t->accent);
            draw_text(l, x + 14, base, t->fg, math_col);
            break;
        case PMD_BOX: {
            plus_color_t box = plus_color_mix(t->panel, t->accent, 36);
            int bt = l->first ? y + 1 : y, bb = y + l->h - (l->last ? 1 : 0);
            plus_gfx_fill_rect(x, bt, width, bb - bt, box);
            plus_gfx_fill_rect(x, bt, 3, bb - bt, t->accent);
            draw_text(l, x + 12, base, t->fg, math_col);
            break;
        }
        case PMD_DISPLAY: {
            struct pmd_metrics m = pmd_math(l->start, l->start + l->len, 0, 0, 0, false);
            pmd_math(l->start, l->start + l->len, x + (width - m.w) / 2, base, math_col, true);
            break;
        }
        case PMD_PARA:
            draw_text(l, x, base, t->fg, math_col);
            break;
        default:
            break;
        }
    }
    plus_gfx_clip_reset();
}

/* ===== Vérification ===== */

int pmd_check(char const *text, char *err, size_t size)
{
    int problems = 0;
    if(err && size) err[0] = 0;
    char const *p = text;
    int line = 1;

    while(*p) {
        char const *e = line_end(p);
        bool display = starts(p, "$$");
        /* $ fermés (hors formules centrées) */
        if(!display) {
            int dollars = 0;
            for(char const *q = p; q < e; q++) if(*q == '$') dollars++;
            if(dollars % 2) {
                if(!problems && err) snprintf(err, size, "ligne %d : $ non fermé", line);
                problems++;
            }
        }
        /* Commandes inconnues dans les formules */
        unknown_commands = 0;
        if(display) {
            char const *s = p + 2, *f = e;
            if(f - s >= 2 && f[-1] == '$' && f[-2] == '$') f -= 2;
            pmd_math(s, f, 0, 0, 0, false);
        }
        else {
            char const *q = p;
            while(q < e) {
                char const *ts = NULL, *te = NULL;
                int t = next_token(&q, e, &ts, &te);
                if(t == T_END) break;
                if(t == T_MATH) pmd_math(ts, te, 0, 0, 0, false);
            }
        }
        if(unknown_commands) {
            if(!problems && err) snprintf(err, size, "ligne %d : commande %s inconnue", line, unknown_name);
            problems += unknown_commands;
        }
        /* Caractères absents de la police (hors commandes) */
        for(char const *q = p; q < e;) {
            uint32_t c = plus_utf8_next(&q);
            if(c == '\r' || c == '\t') continue;
            if(!plus_font_has(c)) {
                if(!problems && err) snprintf(err, size, "ligne %d : caractère U+%04lX absent de la police",
                    line, (unsigned long)c);
                problems++;
            }
        }
        p = *e ? e + 1 : e;
        line++;
    }
    return problems;
}
