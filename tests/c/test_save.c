// Tests du fichier de sauvegarde (format, corruption, écriture atomique).
#include <plus/plus.h>
#include <string.h>
#include "test.h"

static void clean_files(void)
{
    plus_fs_remove("PLUSOS.SAV");
    plus_fs_remove("PLUSOS.TMP");
    plus_save_reset_all();
}

static void test_crc32(void)
{
    /* Valeur de contrôle standard du CRC-32 (zlib, PNG). */
    CHECK_EQ(plus_crc32(0, "123456789", 9), 0xcbf43926u);
    CHECK_EQ(plus_crc32(0, "", 0), 0);
    /* Calcul en deux morceaux = calcul d'un coup. */
    uint32_t c = plus_crc32(0, "12345", 5);
    CHECK_EQ(plus_crc32(c, "6789", 4), 0xcbf43926u);
}

static void test_fs(void)
{
    clean_files();
    CHECK(!plus_fs_exists("TEST.BIN"));
    CHECK_EQ(plus_fs_size("TEST.BIN"), -1);
    CHECK(plus_fs_write("TEST.BIN", "abc", 3));
    CHECK_EQ(plus_fs_size("TEST.BIN"), 3);
    char buf[8] = {0};
    CHECK_EQ(plus_fs_read("TEST.BIN", buf, sizeof buf), 3);
    CHECK(!memcmp(buf, "abc", 3));
    CHECK_EQ(plus_fs_read("TEST.BIN", buf, 2), -2);    /* tampon trop petit */
    CHECK(plus_fs_write("OTHER.BIN", "x", 1));
    CHECK(!plus_fs_rename("TEST.BIN", "OTHER.BIN"));    /* destination existante */
    CHECK(plus_fs_remove("OTHER.BIN"));
    CHECK(plus_fs_rename("TEST.BIN", "OTHER.BIN"));
    CHECK(!plus_fs_exists("TEST.BIN"));
    CHECK(plus_fs_remove("OTHER.BIN"));
    CHECK(plus_fs_remove("OTHER.BIN"));                 /* déjà absent : vrai */
    CHECK(plus_fs_write("EMPTY.BIN", NULL, 0));
    CHECK_EQ(plus_fs_size("EMPTY.BIN"), 0);
    plus_fs_remove("EMPTY.BIN");
}

static void test_new_and_roundtrip(void)
{
    clean_files();
    CHECK_EQ(plus_save_load(), PLUS_SAVE_NEW);
    CHECK_EQ(plus_save_count(), 0);

    uint8_t snake[5] = { 1, 2, 3, 4, 5 };
    CHECK(plus_save_put("SNAKE", 3, snake, sizeof snake));
    CHECK(plus_save_put("LAUNCHER", 1, "fr", 2));
    CHECK(plus_save_put("EMPTY", 7, NULL, 0));
    CHECK_EQ(plus_save_commit(), PLUS_SAVE_OK);
    CHECK(plus_fs_exists("PLUSOS.SAV"));
    CHECK(!plus_fs_exists("PLUSOS.TMP"));
    /* 16 + 3 * 24 + 8 + 4 + 0 = 100 octets (données alignées sur 4). */
    CHECK_EQ(plus_fs_size("PLUSOS.SAV"), 100);
    CHECK_EQ(plus_save_file_size(), 100);

    plus_save_reset_all();
    CHECK_EQ(plus_save_load(), PLUS_SAVE_OK);
    CHECK_EQ(plus_save_count(), 3);
    uint8_t out[16];
    uint16_t version = 0;
    CHECK_EQ(plus_save_get("SNAKE", out, sizeof out, &version), 5);
    CHECK_EQ(version, 3);
    CHECK(!memcmp(out, snake, 5));
    CHECK_EQ(plus_save_get("EMPTY", out, sizeof out, &version), 0);
    CHECK_EQ(version, 7);
    CHECK_EQ(plus_save_get("NOPE", out, sizeof out, NULL), -1);
    CHECK_EQ(plus_save_get("SNAKE", out, 4, NULL), -2);
    CHECK(!strcmp(plus_save_id(0), "SNAKE"));
    CHECK(plus_save_id(3) == NULL);

    /* Remplacement d'une section. */
    CHECK(plus_save_put("SNAKE", 4, "zz", 2));
    CHECK_EQ(plus_save_count(), 3);
    CHECK_EQ(plus_save_get("SNAKE", out, sizeof out, &version), 2);
    CHECK_EQ(version, 4);
    plus_save_reset("LAUNCHER");
    CHECK_EQ(plus_save_count(), 2);
    clean_files();
}

static void test_byte_layout(void)
{
    /* Le format est fixé octet par octet (petit-boutiste), indépendamment de
       la machine : on vérifie l'en-tête et l'entrée de table. */
    clean_files();
    CHECK(plus_save_put("AB", 0x0102, "\x11\x22\x33", 3));
    CHECK_EQ(plus_save_commit(), PLUS_SAVE_OK);
    uint8_t f[64];
    CHECK_EQ(plus_fs_read("PLUSOS.SAV", f, sizeof f), 44);
    CHECK(!memcmp(f, "PLSV", 4));
    CHECK_EQ(f[4], 1); CHECK_EQ(f[5], 0);           /* version du format */
    CHECK_EQ(f[6], 1); CHECK_EQ(f[7], 0);           /* une section */
    CHECK_EQ(f[8], 44); CHECK_EQ(f[9], 0);          /* taille totale */
    CHECK(!memcmp(f + 16, "AB\0\0\0\0\0\0\0\0\0\0", 12));
    CHECK_EQ(f[28], 0x02); CHECK_EQ(f[29], 0x01);   /* version des données */
    CHECK_EQ(f[32], 3); CHECK_EQ(f[33], 0);         /* longueur */
    uint32_t crc = plus_crc32(0, "\x11\x22\x33", 3);
    CHECK_EQ(f[36], crc & 0xff);
    CHECK_EQ(f[39], crc >> 24);
    CHECK(!memcmp(f + 40, "\x11\x22\x33\0", 4));    /* données + bourrage */
    clean_files();
}

static void test_invalid_ids_and_limits(void)
{
    clean_files();
    CHECK(!plus_save_put("", 1, "x", 1));
    CHECK(!plus_save_put("TWELVECHARSX", 1, "x", 1));   /* 12 > 11 */
    CHECK(plus_save_put("ELEVENCHARS", 1, "x", 1));
    CHECK(!plus_save_put("BAD ID", 1, "x", 1));
    CHECK(!plus_save_put("BAD/ID", 1, "x", 1));
    CHECK(!plus_save_put(NULL, 1, "x", 1));
    CHECK(!plus_save_put("NODATA", 1, NULL, 3));
    CHECK(plus_save_put("ok_id-2", 1, "x", 1));

    /* Trop gros pour le fichier. */
    static uint8_t big[PLUS_SAVE_MAX_BYTES];
    CHECK(!plus_save_put("BIG", 1, big, sizeof big));
    CHECK(plus_save_put("BIG", 1, big, 1000));

    /* Trop de sections. */
    plus_save_reset_all();
    char id[8];
    for(int i = 0; i < PLUS_SAVE_MAX_SECTIONS; i++) {
        snprintf(id, sizeof id, "S%d", i);
        CHECK(plus_save_put(id, 0, "x", 1));
    }
    CHECK(!plus_save_put("ONEMORE", 0, "x", 1));
    CHECK(plus_save_put("S0", 0, "y", 1));   /* remplacer reste possible */
    clean_files();
}

/* Modifie un octet du fichier sur disque. */
static void poke(long offset, uint8_t xor_mask)
{
    uint8_t f[1024];
    long n = plus_fs_read("PLUSOS.SAV", f, sizeof f);
    CHECK(n > offset);
    f[offset] ^= xor_mask;
    CHECK(plus_fs_write("PLUSOS.SAV", f, (size_t)n));
}

static void test_corrupt_section(void)
{
    clean_files();
    CHECK(plus_save_put("GOOD", 1, "hello", 5));
    CHECK(plus_save_put("BAD", 1, "world", 5));
    CHECK_EQ(plus_save_commit(), PLUS_SAVE_OK);
    /* Données de BAD : après en-tête (16) + table (48) + GOOD (8). */
    poke(16 + 48 + 8 + 1, 0x40);

    CHECK_EQ(plus_save_load(), PLUS_SAVE_PARTIAL);
    char out[8];
    CHECK_EQ(plus_save_get("GOOD", out, sizeof out, NULL), 5);
    CHECK_EQ(plus_save_get("BAD", out, sizeof out, NULL), -3);
    CHECK(plus_save_is_corrupt("BAD"));
    CHECK(!plus_save_is_corrupt("GOOD"));

    /* Sauvegarder un autre jeu ne « répare » pas BAD en silence. */
    CHECK(plus_save_put("GOOD", 2, "hi", 2));
    CHECK_EQ(plus_save_commit(), PLUS_SAVE_OK);
    CHECK_EQ(plus_save_load(), PLUS_SAVE_PARTIAL);
    CHECK(plus_save_is_corrupt("BAD"));

    /* Réinitialiser seulement ce jeu. */
    plus_save_reset("BAD");
    CHECK_EQ(plus_save_commit(), PLUS_SAVE_OK);
    CHECK_EQ(plus_save_load(), PLUS_SAVE_OK);
    CHECK_EQ(plus_save_count(), 1);
    CHECK_EQ(plus_save_get("GOOD", out, sizeof out, NULL), 2);

    /* Écrire une section corrompue la remplace par des données valides. */
    CHECK(plus_save_put("BAD", 1, "new", 3));
    CHECK(!plus_save_is_corrupt("BAD"));
    clean_files();
}

static void test_broken_header(void)
{
    clean_files();
    CHECK(plus_save_put("GAME", 1, "data", 4));
    CHECK_EQ(plus_save_commit(), PLUS_SAVE_OK);

    poke(0, 0xff);                         /* signature */
    CHECK_EQ(plus_save_load(), PLUS_SAVE_BROKEN);
    CHECK_EQ(plus_save_count(), 0);
    CHECK(plus_fs_exists("PLUSOS.SAV"));   /* fichier gardé */
    poke(0, 0xff);                         /* on le répare */
    CHECK_EQ(plus_save_load(), PLUS_SAVE_OK);

    poke(16, 0x01);                        /* table : CRC d'en-tête faux */
    CHECK_EQ(plus_save_load(), PLUS_SAVE_BROKEN);
    poke(16, 0x01);

    /* Fichier tronqué. */
    uint8_t f[256];
    long n = plus_fs_read("PLUSOS.SAV", f, sizeof f);
    CHECK(plus_fs_write("PLUSOS.SAV", f, (size_t)n - 4));
    CHECK_EQ(plus_save_load(), PLUS_SAVE_BROKEN);

    /* Fichier vide ou minuscule. */
    CHECK(plus_fs_write("PLUSOS.SAV", "PLSV", 4));
    CHECK_EQ(plus_save_load(), PLUS_SAVE_BROKEN);
    CHECK(plus_fs_write("PLUSOS.SAV", NULL, 0));
    CHECK_EQ(plus_save_load(), PLUS_SAVE_BROKEN);
    clean_files();
}

static void test_tmp_recovery(void)
{
    clean_files();
    /* Ancienne sauvegarde valide. */
    CHECK(plus_save_put("GAME", 1, "old", 3));
    CHECK_EQ(plus_save_commit(), PLUS_SAVE_OK);
    uint8_t old_file[128];
    long old_n = plus_fs_read("PLUSOS.SAV", old_file, sizeof old_file);

    /* Nouvelle sauvegarde, puis on simule une coupure juste avant le
       renommage : .TMP neuf et valide, .SAV ancien. */
    CHECK(plus_save_put("GAME", 1, "new", 3));
    CHECK_EQ(plus_save_commit(), PLUS_SAVE_OK);
    CHECK(plus_fs_rename("PLUSOS.SAV", "PLUSOS.TMP"));
    CHECK(plus_fs_write("PLUSOS.SAV", old_file, (size_t)old_n));

    char out[8];
    CHECK_EQ(plus_save_load(), PLUS_SAVE_RECOVERED);
    CHECK_EQ(plus_save_get("GAME", out, sizeof out, NULL), 3);
    CHECK(!memcmp(out, "new", 3));
    CHECK(!plus_fs_exists("PLUSOS.TMP"));
    CHECK_EQ(plus_save_load(), PLUS_SAVE_OK);   /* le .SAV est le nouveau */

    /* Coupure après la suppression du .SAV : seul le .TMP existe. */
    CHECK(plus_fs_rename("PLUSOS.SAV", "PLUSOS.TMP"));
    CHECK_EQ(plus_save_load(), PLUS_SAVE_RECOVERED);
    CHECK(plus_fs_exists("PLUSOS.SAV"));

    /* Coupure pendant l'écriture du .TMP : .TMP abîmé, ignoré et supprimé. */
    CHECK(plus_fs_write("PLUSOS.TMP", "PLSV\x01", 5));
    CHECK_EQ(plus_save_load(), PLUS_SAVE_OK);
    CHECK_EQ(plus_save_get("GAME", out, sizeof out, NULL), 3);
    CHECK(!plus_fs_exists("PLUSOS.TMP"));
    clean_files();
}

static void test_custom_file(void)
{
    clean_files();
    plus_save_set_file("TEST.SAV");
    CHECK(plus_save_put("X", 1, "1", 1));
    CHECK_EQ(plus_save_commit(), PLUS_SAVE_OK);
    CHECK(plus_fs_exists("TEST.SAV"));
    CHECK(!plus_fs_exists("PLUSOS.SAV"));
    plus_fs_remove("TEST.SAV");
    plus_save_set_file("PLUSOS.SAV");
    clean_files();
}

/* Sur la calculatrice, chaque groupe d'opérations est une bascule vers l'OS :
   un chargement et une écriture de sauvegarde n'en font qu'une chacun. */
static int nested(void *ctx)
{
    int *calls = ctx;
    (*calls)++;
    plus_fs_write("NESTED.BIN", "x", 1);
    plus_fs_remove("NESTED.BIN");
    return 42;
}

static void test_one_switch_per_operation(void)
{
    unsigned before = plus_fs_switch_count();
    plus_save_put("GAME", 1, "abc", 3);
    CHECK_EQ(plus_save_commit(), PLUS_SAVE_OK);
    CHECK_EQ(plus_fs_switch_count() - before, 1);

    before = plus_fs_switch_count();
    CHECK_EQ(plus_save_load(), PLUS_SAVE_OK);
    CHECK_EQ(plus_fs_switch_count() - before, 1);

    /* Les opérations faites dans un groupe ne rebasculent pas. */
    int calls = 0;
    before = plus_fs_switch_count();
    CHECK_EQ(plus_fs_batch(nested, &calls), 42);
    CHECK_EQ(calls, 1);
    CHECK_EQ(plus_fs_switch_count() - before, 1);
    CHECK(!plus_fs_exists("NESTED.BIN"));
}

struct test_case const save_tests[] = {
    { "one_switch_per_operation", test_one_switch_per_operation },
    { "crc32", test_crc32 },
    { "fs", test_fs },
    { "new_and_roundtrip", test_new_and_roundtrip },
    { "byte_layout", test_byte_layout },
    { "invalid_ids_and_limits", test_invalid_ids_and_limits },
    { "corrupt_section", test_corrupt_section },
    { "broken_header", test_broken_header },
    { "tmp_recovery", test_tmp_recovery },
    { "custom_file", test_custom_file },
    { NULL, NULL },
};
