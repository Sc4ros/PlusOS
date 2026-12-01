// PlusSDK : liste d'un dossier sur PC (Windows ou POSIX), partagée par les
// HAL SDL et sans fenêtre.
#include "pc_list.h"
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>

bool pc_list_dir(char const *dir, void (*cb)(char const *, long, bool, void *), void *ctx)
{
    char pattern[600];
    snprintf(pattern, sizeof pattern, "%s\\*", dir);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if(h == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND;
    do {
        bool is_dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        cb(fd.cFileName, is_dir ? -1 : (long)fd.nFileSizeLow, is_dir, ctx);
    } while(FindNextFileA(h, &fd));
    FindClose(h);
    return true;
}
#else
#include <dirent.h>
#include <sys/stat.h>

bool pc_list_dir(char const *dir, void (*cb)(char const *, long, bool, void *), void *ctx)
{
    DIR *d = opendir(dir);
    if(!d) return false;
    struct dirent *e;
    while((e = readdir(d))) {
        char path[800];
        snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        struct stat st;
        if(stat(path, &st) != 0) continue;
        bool is_dir = S_ISDIR(st.st_mode);
        cb(e->d_name, is_dir ? -1 : (long)st.st_size, is_dir, ctx);
    }
    closedir(d);
    return true;
}
#endif
