// Mini cadre de tests unitaires pour le SDK (sans dépendance).
#ifndef PLUS_TEST_H
#define PLUS_TEST_H

#include <stdio.h>

extern int test_failures;
extern int test_checks;

#define CHECK(cond) do { \
    test_checks++; \
    if(!(cond)) { \
        test_failures++; \
        printf("  ÉCHEC %s:%d : %s\n", __FILE__, __LINE__, #cond); \
    } \
} while(0)

#define CHECK_EQ(a, b) do { \
    long long va_ = (long long)(a), vb_ = (long long)(b); \
    test_checks++; \
    if(va_ != vb_) { \
        test_failures++; \
        printf("  ÉCHEC %s:%d : %s == %s (%lld != %lld)\n", \
            __FILE__, __LINE__, #a, #b, va_, vb_); \
    } \
} while(0)

/* Remet le SDK à zéro entre deux tests (HAL sans fenêtre). */
void test_reset(void);

typedef void (*test_fn)(void);
struct test_case { char const *name; test_fn fn; };

/* Chaque fichier de tests expose sa liste, terminée par { NULL, NULL }. */
extern struct test_case const gfx_tests[];
extern struct test_case const input_tests[];
extern struct test_case const save_tests[];
extern struct test_case const i18n_tests[];
extern struct test_case const render_tests[];
extern struct test_case const ui_tests[];
extern struct test_case const launcher_tests[];
extern struct test_case const games_tests[];
extern struct test_case const courses_tests[];
extern struct test_case const tools_tests[];
extern struct test_case const threed_tests[];
extern struct test_case const more_tests[];

/* Tests de rendu : capture le framebuffer sous ce nom, puis golden_check()
   compare toutes les captures à tests/c/golden.txt. */
void golden_take(char const *name);
void golden_check(void);

#endif /* PLUS_TEST_H */
