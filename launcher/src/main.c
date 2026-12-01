// PlusOS : point d'entrée, le même pour la calculatrice et le PC.
//
// Démarrage sûr : maintenir DEL au lancement (sur PC : option --safe).
#include "lc.h"
#include <string.h>

#ifdef PLUSOS_CALC
int main(void)
{
    if(!plus_init()) return 1;
    launcher_run(plus_input_held(PLUS_KEY_DEL));
    plus_quit();
    return 0;
}
#else
int main(int argc, char **argv)
{
    if(!plus_init()) return 1;
    bool safe = plus_input_held(PLUS_KEY_DEL);
    for(int i = 1; i < argc; i++)
        if(!strcmp(argv[i], "--safe")) safe = true;
    launcher_run(safe);
    plus_quit();
    return 0;
}
#endif
