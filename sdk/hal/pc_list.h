// PlusSDK : liste d'un dossier sur PC (interne aux HAL PC).
#ifndef PLUS_PC_LIST_H
#define PLUS_PC_LIST_H

#include <stdbool.h>

bool pc_list_dir(char const *dir, void (*cb)(char const *, long, bool, void *), void *ctx);

#endif
