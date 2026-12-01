// PlusSDK : fichiers du stockage utilisateur, avec la bibliothèque C standard.
//
// Sur la calculatrice, gint traduit fopen/rename/unlink en appels BFile sur
// \\fls0 (stockage utilisateur). Mais BFile ne marche que dans le « monde de
// l'OS » : gint ne bascule pas tout seul, il faut appeler ces fonctions dans
// gint_world_switch() (voir <gint/bfile.h> et docs/RESEARCH.md). Chaque
// bascule a un coût et un risque (l'OS peut toucher à la MMU) : on regroupe
// donc les opérations avec plus_fs_batch(), une seule bascule par groupe.
//
// Sur PC, le HAL choisit un dossier de données et il n'y a rien à basculer.
#include <plus/fs.h>
#include <stdio.h>
#include <string.h>
#include "hal.h"

#if defined(PLUS_HAL_GINT)
#include <unistd.h>
#include <gint/gint.h>
#define fs_unlink(path) unlink(path)
#else
#define fs_unlink(path) remove(path)
#endif

#define PATH_MAX_LEN 512

/* --- Groupes d'opérations --- */

static bool in_batch = false;
static unsigned switches = 0;

#if defined(PLUS_HAL_GINT)
static int run_in_os(void *fn, void *ctx)
{
    int (*f)(void *) = (int (*)(void *))fn;
    return f(ctx);
}
#endif

int plus_fs_batch(int (*fn)(void *ctx), void *ctx)
{
    if(in_batch) return fn(ctx);   /* déjà dans un groupe : pas de 2e bascule */
    in_batch = true;
    switches++;
#if defined(PLUS_HAL_GINT)
    int rc = gint_world_switch(GINT_CALL(run_in_os, (void *)fn, ctx));
#else
    int rc = fn(ctx);
#endif
    in_batch = false;
    return rc;
}

unsigned plus_fs_switch_count(void)
{
    return switches;
}

/* --- Opérations (toujours exécutées dans un groupe) --- */

struct op {
    char const *name, *name2;
    void *buf;
    void const *data;
    size_t size;
    long result;
};

static long size_now(char const *name)
{
    char path[PATH_MAX_LEN];
    if(!hal_fs_path(name, path, sizeof path)) return -1;
    FILE *fp = fopen(path, "rb");
    if(!fp) return -1;
    long size = -1;
    if(fseek(fp, 0, SEEK_END) == 0) size = ftell(fp);
    fclose(fp);
    return size;
}

static int op_size(void *p)
{
    struct op *o = p;
    o->result = size_now(o->name);
    return 0;
}

static int op_read(void *p)
{
    struct op *o = p;
    long total = size_now(o->name);
    if(total < 0) { o->result = -1; return 0; }
    if((size_t)total > o->size) { o->result = -2; return 0; }

    char path[PATH_MAX_LEN];
    o->result = -1;
    if(!hal_fs_path(o->name, path, sizeof path)) return 0;
    FILE *fp = fopen(path, "rb");
    if(!fp) return 0;
    size_t got = total ? fread(o->buf, 1, (size_t)total, fp) : 0;
    fclose(fp);
    o->result = got == (size_t)total ? total : -1;
    return 0;
}

static int op_write(void *p)
{
    struct op *o = p;
    char path[PATH_MAX_LEN];
    o->result = 0;
    if(!hal_fs_path(o->name, path, sizeof path)) return 0;
    FILE *fp = fopen(path, "wb");
    if(!fp) return 0;
    size_t put = o->size ? fwrite(o->data, 1, o->size, fp) : 0;
    int rc = fclose(fp);
    o->result = (put == o->size && rc == 0);
    return 0;
}

static int op_remove(void *p)
{
    struct op *o = p;
    char path[PATH_MAX_LEN];
    o->result = 0;
    if(!hal_fs_path(o->name, path, sizeof path)) return 0;
    if(size_now(o->name) < 0) { o->result = 1; return 0; }
    fs_unlink(path);
    o->result = size_now(o->name) < 0;
    return 0;
}

static int op_rename(void *p)
{
    struct op *o = p;
    char p1[PATH_MAX_LEN], p2[PATH_MAX_LEN];
    o->result = 0;
    if(!hal_fs_path(o->name, p1, sizeof p1) || !hal_fs_path(o->name2, p2, sizeof p2))
        return 0;
    if(size_now(o->name2) >= 0) return 0;
    o->result = rename(p1, p2) == 0;
    return 0;
}

/* --- API publique --- */

long plus_fs_size(char const *name)
{
    struct op o = { name, NULL, NULL, NULL, 0, -1 };
    plus_fs_batch(op_size, &o);
    return o.result;
}

bool plus_fs_exists(char const *name)
{
    return plus_fs_size(name) >= 0;
}

long plus_fs_read(char const *name, void *buf, size_t size)
{
    struct op o = { name, NULL, buf, NULL, size, -1 };
    plus_fs_batch(op_read, &o);
    return o.result;
}

bool plus_fs_write(char const *name, void const *data, size_t size)
{
    struct op o = { name, NULL, NULL, data, size, 0 };
    plus_fs_batch(op_write, &o);
    return o.result != 0;
}

bool plus_fs_remove(char const *name)
{
    struct op o = { name, NULL, NULL, NULL, 0, 0 };
    plus_fs_batch(op_remove, &o);
    return o.result != 0;
}

bool plus_fs_rename(char const *from, char const *to)
{
    struct op o = { from, to, NULL, NULL, 0, 0 };
    plus_fs_batch(op_rename, &o);
    return o.result != 0;
}

/* --- Liste de la racine --- */

struct list_ctx {
    plus_fs_entry_t *out;
    int max, count;
    bool ok;
};

static void list_add(char const *name, long size, bool dir, void *p)
{
    struct list_ctx *c = p;
    if(c->count >= c->max || !strcmp(name, ".") || !strcmp(name, "..")) return;
    plus_fs_entry_t *e = &c->out[c->count++];
    snprintf(e->name, sizeof e->name, "%s", name);
    e->size = size;
    e->dir = dir;
}

static int op_list(void *p)
{
    struct list_ctx *c = p;
    c->ok = hal_fs_list(list_add, c);
    return 0;
}

int plus_fs_list(plus_fs_entry_t *out, int max)
{
    struct list_ctx c = { out, max, 0, false };
    if(max <= 0) return 0;
    plus_fs_batch(op_list, &c);
    if(!c.ok) return -1;
    /* Tri par nom (insertion : quelques dizaines de fichiers au plus). */
    for(int i = 1; i < c.count; i++) {
        plus_fs_entry_t e = out[i];
        int j = i - 1;
        while(j >= 0 && strcmp(out[j].name, e.name) > 0) {
            out[j + 1] = out[j];
            j--;
        }
        out[j + 1] = e;
    }
    return c.count;
}
