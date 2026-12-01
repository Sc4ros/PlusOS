// PlusSDK : fichiers du stockage utilisateur, avec la bibliothèque C standard.
// Sur la calculatrice, gint traduit fopen/rename/unlink en appels BFile sur
// \\fls0 (stockage utilisateur) ; sur PC, le HAL choisit un dossier de données.
#include <plus/fs.h>
#include <stdio.h>
#include "hal.h"

#if defined(PLUS_HAL_GINT)
#include <unistd.h>
#define fs_unlink(path) unlink(path)
#else
#define fs_unlink(path) remove(path)
#endif

#define PATH_MAX_LEN 512

long plus_fs_size(char const *name)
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

bool plus_fs_exists(char const *name)
{
    return plus_fs_size(name) >= 0;
}

long plus_fs_read(char const *name, void *buf, size_t size)
{
    long total = plus_fs_size(name);
    if(total < 0) return -1;
    if((size_t)total > size) return -2;

    char path[PATH_MAX_LEN];
    if(!hal_fs_path(name, path, sizeof path)) return -1;
    FILE *fp = fopen(path, "rb");
    if(!fp) return -1;
    size_t got = total ? fread(buf, 1, (size_t)total, fp) : 0;
    fclose(fp);
    return got == (size_t)total ? total : -1;
}

bool plus_fs_write(char const *name, void const *data, size_t size)
{
    char path[PATH_MAX_LEN];
    if(!hal_fs_path(name, path, sizeof path)) return false;
    FILE *fp = fopen(path, "wb");
    if(!fp) return false;
    size_t put = size ? fwrite(data, 1, size, fp) : 0;
    int rc = fclose(fp);
    return put == size && rc == 0;
}

bool plus_fs_remove(char const *name)
{
    char path[PATH_MAX_LEN];
    if(!hal_fs_path(name, path, sizeof path)) return false;
    if(!plus_fs_exists(name)) return true;
    fs_unlink(path);
    return !plus_fs_exists(name);
}

bool plus_fs_rename(char const *from, char const *to)
{
    char p1[PATH_MAX_LEN], p2[PATH_MAX_LEN];
    if(!hal_fs_path(from, p1, sizeof p1) || !hal_fs_path(to, p2, sizeof p2))
        return false;
    if(plus_fs_exists(to)) return false;
    return rename(p1, p2) == 0;
}
