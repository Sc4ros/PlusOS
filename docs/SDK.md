# PlusSDK

PlusSDK est la bibliothèque commune de PlusOS. Un jeu n'inclut que `<plus/plus.h>` et n'appelle jamais gint ni SDL directement. Le même code compile :

- en `.g3a` pour la Graph Math+ et la Graph 90+E (HAL gint) ;
- en programme PC avec une fenêtre SDL2 (HAL SDL) ;
- en mode sans fenêtre pour les tests (HAL headless).

## Organisation

```
sdk/
├── include/plus/   plus.h (en-tête principal), gfx.h, input.h, time.h, fs.h, save.h, i18n.h, audio.h, sys.h, ui.h
├── src/            cœur portable : dessin, police, clavier, temps, fichiers, sauvegardes, traductions
├── hal/gint/       calculatrice
├── hal/sdl/        PC avec fenêtre
└── hal/headless/   tests et captures
```

Le cœur fait tout le travail. Un HAL fournit seulement un framebuffer, l'affichage, les appuis bruts et l'état des touches, l'horloge, le dossier des fichiers, et quelques infos système : heure, mémoire, version d'OS (interface interne `sdk/src/hal.h`). C'est ce qui garantit **le même rendu au pixel près** partout : PlusSDK ne passe pas par les fonctions de dessin de gint.

## Exemple minimal

```c
#include <plus/plus.h>

int main(void)
{
    if(!plus_init()) return 1;
    plus_frame_set_fps(30);
    while(!plus_input_quit_requested()) {
        plus_input_update();
        if(plus_key_pressed(PLUS_KEY_HOME)) break;
        plus_gfx_clear(PLUS_WHITE);
        plus_text(10, 10, PLUS_BLACK, PLUS_TR("Bonjour !", "Hello!"));
        plus_gfx_present();
        plus_frame_wait();
    }
    plus_quit();
    return 0;
}
```

La démo complète est dans [`apps/sdkdemo`](../apps/sdkdemo). Elle compile en `SDKDemo_cw.g3a` et en `plus_sdkdemo` sur PC.

## Modules

| En-tête | Contenu |
|---|---|
| `gfx.h` | Écran de 396 × 224 (`PLUS_W`, `PLUS_H`) et zone sûre centrée de 384 × 216. Couleurs RGB565 (`PLUS_RGB`). Pixels, lignes, rectangles, cercles et images avec couleur transparente. Découpage (`plus_gfx_clip`). Texte UTF-8 aux échelles 1 à 3, avec alignement. |
| `input.h` | Touches abstraites `PLUS_KEY_*` nommées d'après la Graph Math+. Lecture par état (`plus_key_down/pressed/released`) ou par événements (`plus_input_next`), avec répétition automatique réglable. |
| `time.h` | `plus_time_ms()`, pauses, cadence d'images (`plus_frame_wait`). |
| `fs.h` | Lecture et écriture de fichiers entiers à la racine du stockage utilisateur. |
| `save.h` | `PLUSOS.SAV` : une section par jeu, CRC32 et écriture atomique (voir [SAVE_FORMAT.md](SAVE_FORMAT.md)). |
| `i18n.h` | Français et anglais. Chaînes communes `plus_tr(PLUS_STR_*)`, chaînes d'un jeu avec `PLUS_TR("fr", "en")`. |
| `audio.h` | Fonctions qui ne font rien pour l'instant : aucun haut-parleur n'est accessible. |
| `sys.h` | Heure (`plus_sys_clock`), mémoire libre, version d'OS et si elle a été testée. Journal en mémoire (`plus_log`, 32 lignes). Sortie d'urgence (`plus_emergency_requested`). |
| `ui.h` | Thème de couleurs partagé (`plus_theme_t`), barre du haut, ligne d'aide, texte coupé aux espaces, boîte de dialogue, liste verticale avec défilement. |

Dans `input.h` s'ajoutent aussi :

- `plus_key_id()` et `plus_key_from_id()` : identifiants ASCII stables (`"UP"`, `"7"`…), utilisés par `PLUSOS.CFG` ;
- `plus_input_held()` : état physique d'une touche, même enfoncée avant le lancement (démarrage sûr).

## Sortie d'urgence

Maintenir **SHIFT** et **ALPHA**, puis appuyer sur **AC**. Le SDK surveille la combinaison à chaque lecture du clavier : un jeu n'a rien à faire pour en profiter, sauf lire le clavier régulièrement.

- Sur la calculatrice, le programme se termine aussitôt par `exit()`, sans rien écrire.
- Sur PC et dans les tests, `plus_input_quit_requested()` devient vrai, et la boucle du jeu doit s'arrêter.

Un jeu qui écrit ses sauvegardes avec `plus_save_commit()` ne perd rien : l'écriture est atomique.

## Police

La police bitmap est un dessin original fait pour PlusOS (`sdk/src/font.c`). Chaque caractère occupe une case de 6 × 9 pixels : un glyphe de 5 × 7, plus une ligne pour les jambages. Elle couvre :

- l'ASCII ;
- les accents du français : `àâçéèêëîïôùû ÀÇÉÈ` ;
- les symboles `« » ° ² ± · × ÷ √ ← ↑ → ↓ ⇒ ⇔` ;
- pour les maths : `π θ α β λ μ σ Δ Ω ≤ ≥ ≠ ≈ ∞ ∑ ∫ ∈ ∪ ∩ ℝ ℕ`.

Un caractère absent s'affiche `?`. Un test vérifie que toutes les chaînes traduites n'utilisent que des caractères de la police.

## Différences entre plateformes

| | Calculatrice (gint) | PC (SDL2) | Tests (headless) |
|---|---|---|---|
| Framebuffer | VRAM de gint, **simple tampon** : `dupdate()` attend la fin du transfert, et la VRAM garde l'image après l'affichage. C'est plus lent que le triple tampon, mais le comportement est le même partout. | Tableau en mémoire, fenêtre agrandie ×2 (`PLUSOS_SCALE` = 1 à 4) | Tableau en mémoire |
| Horloge | RTC à 128 Hz : environ 8 ms de résolution, passage de minuit géré | `SDL_GetTicks` | Simulée : elle n'avance que par les pauses et l'attente |
| Fichiers | `\\fls0\` (stockage utilisateur) | `./plusos-data/` ou `PLUSOS_DATA` | Dossier choisi par le test |
| Fermeture | Le programme décide (HOME), ou sortie d'urgence | Fermeture de la fenêtre, ou sortie d'urgence | Après un délai sans touche, ou sortie d'urgence |
| Heure | RTC | Heure du PC | Aucune (captures identiques chaque jour) |
| Mémoire libre | Arènes `_uram` et `_ld1` de gint | Inconnue (-1) | Inconnue (-1) |

Sur Graph 90+E, il n'y a pas de touche OK ni TAB : F1 = OK, F5 = TAB ◀, F6 = TAB ▶.

## Clavier du PC

| Graph Math+ | PC |
|---|---|
| Flèches | Flèches |
| OK | Espace |
| BACK | Échap |
| HOME | Origine (Home) |
| TAB ◀ / TAB ▶ | F1 / F2 |
| PAGE ▲ / PAGE ▼ | Page préc. / Page suiv. |
| SETTINGS, CATALOG, TOOLS, VARIABLE | F3, F4, F5, F6 |
| SHIFT / ALPHA | Maj / Ctrl |
| DEL / AC | Retour arrière / Suppr |
| EXE | Entrée |
| 0 à 9, `.` | Chiffres et `.` (pavé numérique aussi) |
| + − × ÷ | `=` ou pavé +, `-`, pavé ×, `/` |
| ( ) , | `[` `]` `,` |
| X,θ,T / FRAC / √ / ^ / x² / eˣ | X / F / R / P / Q / E |
| sin / cos / tan | S / C / T |
| ×10ˣ / (−) | K / N |

F12 enregistre une capture BMP dans le dossier de données.

## Compiler et tester sur PC

Sous Windows, il faut les Build Tools de Visual Studio 2022 et CMake (déjà présents sur le PC de développement) :

```
cmake -S . -B build-pc
cmake --build build-pc --config Debug
ctest --test-dir build-pc -C Debug --output-on-failure
```

Sans SDL2, seuls le SDK sans fenêtre et les tests sont compilés. Avec SDL2 installé, `find_package(SDL2)` doit le trouver (par exemple avec `-DSDL2_DIR=...`), et la démo `plus_sdkdemo` est compilée en plus.

Sous Linux : `sudo apt install cmake libsdl2-dev`, puis les mêmes commandes.

### Tests de rendu

`tests/c/test_render.c` dessine la démo avec des touches scriptées et compare le CRC32 de chaque image à [`tests/c/golden.txt`](../tests/c/golden.txt). Les captures sont écrites dans `build-pc/tests/c/data/*.ppm`. Après une modification voulue du rendu, regarde les captures, puis régénère les références :

```
PLUS_UPDATE_GOLDEN=1 build-pc/tests/c/plus_tests render
```

La CI vérifie les mêmes références sous Linux (GCC) et sous Windows (MSVC) : le rendu ne dépend ni du compilateur ni de l'ordre des octets.
