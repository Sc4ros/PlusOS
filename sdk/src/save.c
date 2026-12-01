// PlusSDK : fichier de sauvegarde PLUSOS.SAV (format décrit dans docs/SAVE_FORMAT.md).
//
// Tous les entiers sont écrits en petit-boutiste octet par octet : la
// calculatrice (SuperH) est gros-boutiste, le PC petit-boutiste, et le
// fichier doit être le même sur les deux.
#include <plus/save.h>
#include <plus/fs.h>
#include <stdlib.h>
#include <string.h>

#define MAGIC "PLSV"
#define FORMAT_VERSION 1
#define HEADER_SIZE 16
#define ENTRY_SIZE 24
#define ID_FIELD 12

struct section {
    char id[ID_FIELD];       /* terminé par '\0' */
    uint16_t version;
    bool corrupt;
    uint32_t crc;            /* CRC lu dans le fichier (sections corrompues) */
    uint32_t len;
    uint8_t *data;
};

static struct section sections[PLUS_SAVE_MAX_SECTIONS];
static int count = 0;
static char file_name[16] = "PLUSOS.SAV";
static char tmp_name[16] = "PLUSOS.TMP";

/* --- CRC32 --- */

uint32_t plus_crc32(uint32_t crc, void const *data, size_t size)
{
    /* Version bit à bit : lente mais sans table de 1 Ko, et les sauvegardes
       sont petites. */
    uint8_t const *p = data;
    crc = ~crc;
    while(size--) {
        crc ^= *p++;
        for(int k = 0; k < 8; k++)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1)));
    }
    return ~crc;
}

/* --- Petit-boutiste --- */

static void put16(uint8_t *p, uint16_t v) { p[0] = v & 0xff; p[1] = v >> 8; }
static void put32(uint8_t *p, uint32_t v)
{
    p[0] = v & 0xff; p[1] = (v >> 8) & 0xff; p[2] = (v >> 16) & 0xff; p[3] = v >> 24;
}
static uint16_t get16(uint8_t const *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t get32(uint8_t const *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static uint32_t pad4(uint32_t n) { return (n + 3) & ~3u; }

/* --- Sections en mémoire --- */

static bool valid_id(char const *id)
{
    if(!id) return false;
    size_t n = strlen(id);
    if(n == 0 || n > PLUS_SAVE_ID_MAX) return false;
    for(size_t i = 0; i < n; i++) {
        char c = id[i];
        bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                  (c >= '0' && c <= '9') || c == '_' || c == '-';
        if(!ok) return false;
    }
    return true;
}

static int find(char const *id)
{
    for(int i = 0; i < count; i++)
        if(!strcmp(sections[i].id, id)) return i;
    return -1;
}

static void remove_at(int i)
{
    free(sections[i].data);
    memmove(&sections[i], &sections[i + 1], (count - i - 1) * sizeof *sections);
    count--;
}

void plus_save_reset_all(void)
{
    while(count > 0) remove_at(count - 1);
}

void plus_save_reset(char const *id)
{
    int i = valid_id(id) ? find(id) : -1;
    if(i >= 0) remove_at(i);
}

void plus_save_set_file(char const *name)
{
    size_t n = name ? strlen(name) : 0;
    if(n == 0 || n >= sizeof file_name) return;
    memcpy(file_name, name, n + 1);
    /* Même nom avec l'extension .TMP (ou ajoutée s'il n'y en a pas). */
    char const *dot = strrchr(name, '.');
    size_t base = dot ? (size_t)(dot - name) : n;
    if(base + 5 >= sizeof tmp_name) base = sizeof tmp_name - 5;
    memcpy(tmp_name, name, base);
    memcpy(tmp_name + base, ".TMP", 5);
}

size_t plus_save_file_size(void)
{
    size_t size = HEADER_SIZE + (size_t)count * ENTRY_SIZE;
    for(int i = 0; i < count; i++) size += pad4(sections[i].len);
    return size;
}

int plus_save_count(void) { return count; }

char const *plus_save_id(int index)
{
    return (index >= 0 && index < count) ? sections[index].id : NULL;
}

bool plus_save_is_corrupt(char const *id)
{
    int i = valid_id(id) ? find(id) : -1;
    return i >= 0 && sections[i].corrupt;
}

long plus_save_get(char const *id, void *buf, size_t size, uint16_t *version)
{
    int i = valid_id(id) ? find(id) : -1;
    if(i < 0) return -1;
    if(sections[i].corrupt) return -3;
    if(sections[i].len > size) return -2;
    if(sections[i].len) memcpy(buf, sections[i].data, sections[i].len);
    if(version) *version = sections[i].version;
    return (long)sections[i].len;
}

bool plus_save_put(char const *id, uint16_t version, void const *data, size_t size)
{
    if(!valid_id(id) || (size && !data)) return false;
    int i = find(id);
    size_t old = (i >= 0) ? pad4(sections[i].len) + ENTRY_SIZE : 0;
    size_t total = plus_save_file_size() - old + ENTRY_SIZE + pad4((uint32_t)size);
    if(total > PLUS_SAVE_MAX_BYTES) return false;
    if(i < 0 && count == PLUS_SAVE_MAX_SECTIONS) return false;

    uint8_t *copy = NULL;
    if(size) {
        copy = malloc(size);
        if(!copy) return false;
        memcpy(copy, data, size);
    }
    if(i < 0) {
        i = count++;
        memset(&sections[i], 0, sizeof sections[i]);
        strcpy(sections[i].id, id);
    }
    else {
        free(sections[i].data);
    }
    sections[i].version = version;
    sections[i].corrupt = false;
    sections[i].len = (uint32_t)size;
    sections[i].data = copy;
    return true;
}

/* --- Lecture --- */

/* Décode buf dans les sections. Retourne OK, PARTIAL ou BROKEN ; en cas de
   BROKEN, rien n'est chargé. */
static plus_save_status_t parse(uint8_t const *buf, size_t size)
{
    plus_save_reset_all();
    if(size < HEADER_SIZE || memcmp(buf, MAGIC, 4)) return PLUS_SAVE_BROKEN;
    if(get16(buf + 4) != FORMAT_VERSION) return PLUS_SAVE_BROKEN;

    uint32_t n = get16(buf + 6);
    uint32_t total = get32(buf + 8);
    if(n > PLUS_SAVE_MAX_SECTIONS || total != size) return PLUS_SAVE_BROKEN;
    size_t table_end = HEADER_SIZE + (size_t)n * ENTRY_SIZE;
    if(table_end > size) return PLUS_SAVE_BROKEN;

    uint32_t crc = plus_crc32(0, buf, 12);
    crc = plus_crc32(crc, buf + HEADER_SIZE, table_end - HEADER_SIZE);
    if(crc != get32(buf + 12)) return PLUS_SAVE_BROKEN;

    /* Vérifie toute la table avant de charger quoi que ce soit. */
    size_t off = table_end;
    for(uint32_t i = 0; i < n; i++) {
        uint8_t const *e = buf + HEADER_SIZE + i * ENTRY_SIZE;
        char id[ID_FIELD];
        memcpy(id, e, ID_FIELD);
        if(id[ID_FIELD - 1] != '\0' || !valid_id(id)) return PLUS_SAVE_BROKEN;
        uint32_t len = get32(e + 16);
        if(len > size || off + pad4(len) > size) return PLUS_SAVE_BROKEN;
        off += pad4(len);
    }
    if(off != size) return PLUS_SAVE_BROKEN;

    plus_save_status_t st = PLUS_SAVE_OK;
    off = table_end;
    for(uint32_t i = 0; i < n; i++) {
        uint8_t const *e = buf + HEADER_SIZE + i * ENTRY_SIZE;
        struct section *s = &sections[count];
        memset(s, 0, sizeof *s);
        memcpy(s->id, e, ID_FIELD);
        if(find(s->id) >= 0) { plus_save_reset_all(); return PLUS_SAVE_BROKEN; }
        s->version = get16(e + 12);
        s->len = get32(e + 16);
        s->crc = get32(e + 20);
        if(s->len) {
            s->data = malloc(s->len);
            if(!s->data) { plus_save_reset_all(); return PLUS_SAVE_IO_ERROR; }
            memcpy(s->data, buf + off, s->len);
        }
        s->corrupt = plus_crc32(0, buf + off, s->len) != s->crc;
        if(s->corrupt) st = PLUS_SAVE_PARTIAL;
        off += pad4(s->len);
        count++;
    }
    return st;
}

/* Lit et décode un fichier. *missing passe à true s'il n'existe pas. */
static plus_save_status_t load_file(char const *name, bool *missing)
{
    *missing = false;
    long size = plus_fs_size(name);
    if(size < 0) { *missing = true; return PLUS_SAVE_NEW; }
    if(size > PLUS_SAVE_MAX_BYTES) return PLUS_SAVE_BROKEN;
    if(size == 0) return PLUS_SAVE_BROKEN;

    uint8_t *buf = malloc((size_t)size);
    if(!buf) return PLUS_SAVE_IO_ERROR;
    long got = plus_fs_read(name, buf, (size_t)size);
    plus_save_status_t st = (got == size) ? parse(buf, (size_t)size) : PLUS_SAVE_IO_ERROR;
    free(buf);
    return st;
}

static bool usable(plus_save_status_t st)
{
    return st == PLUS_SAVE_OK || st == PLUS_SAVE_PARTIAL;
}

/* Tout le chargement se fait dans un seul groupe d'opérations (une seule
   bascule vers l'OS sur la calculatrice). */
static int load_batch(void *p)
{
    plus_save_status_t *out = p;
    bool tmp_missing, main_missing;

    /* Un .TMP valide est forcément plus récent que le .SAV : il vient d'une
       écriture interrompue avant le renommage. On le préfère. */
    plus_save_status_t st = load_file(tmp_name, &tmp_missing);
    if(!tmp_missing && usable(st)) {
        plus_fs_remove(file_name);
        plus_fs_rename(tmp_name, file_name);
        *out = PLUS_SAVE_RECOVERED;
        return 0;
    }
    /* .TMP abîmé (coupure pendant son écriture) : il ne sert à rien. */
    if(!tmp_missing) plus_fs_remove(tmp_name);

    st = load_file(file_name, &main_missing);
    if(main_missing) { plus_save_reset_all(); *out = PLUS_SAVE_NEW; return 0; }
    if(!usable(st)) plus_save_reset_all();
    *out = st;
    return 0;
}

plus_save_status_t plus_save_load(void)
{
    plus_save_status_t st = PLUS_SAVE_IO_ERROR;
    plus_fs_batch(load_batch, &st);
    return st;
}

/* --- Écriture --- */

static uint8_t *serialize(size_t *out_size)
{
    size_t size = plus_save_file_size();
    uint8_t *buf = calloc(1, size);
    if(!buf) return NULL;

    memcpy(buf, MAGIC, 4);
    put16(buf + 4, FORMAT_VERSION);
    put16(buf + 6, (uint16_t)count);
    put32(buf + 8, (uint32_t)size);

    size_t off = HEADER_SIZE + (size_t)count * ENTRY_SIZE;
    for(int i = 0; i < count; i++) {
        struct section const *s = &sections[i];
        uint8_t *e = buf + HEADER_SIZE + i * ENTRY_SIZE;
        memcpy(e, s->id, ID_FIELD);
        put16(e + 12, s->version);
        put16(e + 14, 0);
        put32(e + 16, s->len);
        /* Une section corrompue garde son CRC d'origine : elle reste
           signalée comme abîmée tant qu'on ne l'a pas réinitialisée. */
        put32(e + 20, s->corrupt ? s->crc : plus_crc32(0, s->data, s->len));
        if(s->len) memcpy(buf + off, s->data, s->len);
        off += pad4(s->len);
    }

    uint32_t crc = plus_crc32(0, buf, 12);
    crc = plus_crc32(crc, buf + HEADER_SIZE, (size_t)count * ENTRY_SIZE);
    put32(buf + 12, crc);
    *out_size = size;
    return buf;
}

struct commit_ctx {
    uint8_t const *buf;
    uint8_t *check;
    size_t size;
    plus_save_status_t status;
};

static int commit_batch(void *p)
{
    struct commit_ctx *c = p;
    /* 1. Écrire le .TMP, 2. le relire pour vérifier, 3. remplacer le .SAV. */
    if(plus_fs_write(tmp_name, c->buf, c->size) &&
       plus_fs_read(tmp_name, c->check, c->size) == (long)c->size &&
       !memcmp(c->buf, c->check, c->size)) {
        plus_fs_remove(file_name);
        if(plus_fs_rename(tmp_name, file_name)) c->status = PLUS_SAVE_OK;
        /* Sinon le .TMP valide reste là et sera récupéré au prochain chargement. */
    }
    else {
        plus_fs_remove(tmp_name);
    }
    return 0;
}

plus_save_status_t plus_save_commit(void)
{
    size_t size;
    uint8_t *buf = serialize(&size);
    if(!buf) return PLUS_SAVE_IO_ERROR;

    plus_save_status_t st = PLUS_SAVE_IO_ERROR;
    uint8_t *check = malloc(size);

    /* Les trois étapes dans un seul groupe (une seule bascule vers l'OS). */
    struct commit_ctx ctx = { buf, check, size, PLUS_SAVE_IO_ERROR };
    if(check) plus_fs_batch(commit_batch, &ctx);
    st = ctx.status;
    free(check);
    free(buf);
    return st;
}
