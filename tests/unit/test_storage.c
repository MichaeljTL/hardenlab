/* Pruebas del módulo storage (issue #5, contratos C2 y C3).
   Los archivos se crean en un directorio temporal propio que se borra al terminar. */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "auth.h"
#include "storage.h"
#include "sv_test.h"
#include "vault.h"

#define MASTER       "maestra-de-prueba"
#define HEADER_LEN   52
#define TAG_LEN      16
#define ENTRY_LEN    264
#define PLAIN_HEAD   8
#define CT_MAX       (PLAIN_HEAD + SV_PREMIUM_MAX * ENTRY_LEN + TAG_LEN)   /* 33 816 */
#define FILE_MAX     (HEADER_LEN + CT_MAX)
#define PATH_LEN     512

static char g_dir[] = "/tmp/sv_storage_XXXXXX";
static uint8_t g_salt[SV_SALT_LEN] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
static uint8_t *g_key;   /* clave de MASTER con g_salt, para fabricar archivos con AEAD válido */

/* ---------- utilidades ---------- */

static const char *path_in(char *buf, const char *name)
{
    snprintf(buf, PATH_LEN, "%s/%s", g_dir, name);
    return buf;
}

static size_t read_bytes(const char *path, uint8_t *buf, size_t cap)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return 0;
    }
    const size_t n = fread(buf, 1, cap, f);
    fclose(f);
    return n;
}

static void write_bytes(const char *path, const uint8_t *buf, size_t len)
{
    FILE *f = fopen(path, "wb");
    SV_CHECK(f != NULL);
    if (f != NULL) {
        SV_CHECK(fwrite(buf, 1, len, f) == len);
        fclose(f);
    }
}

static void put_u32le(uint8_t *p, uint32_t v)
{
    for (int i = 0; i < 4; i++) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}

static int is_zero(const void *p, size_t n)
{
    const unsigned char *b = p;
    for (size_t i = 0; i < n; i++) {
        if (b[i] != 0) {
            return 0;
        }
    }
    return 1;
}

/* Cantidad de archivos *.tmp en el directorio de prueba. */
static int count_tmp(void)
{
    int n = 0;
    DIR *d = opendir(g_dir);
    if (d == NULL) {
        return -1;
    }
    for (struct dirent *e = readdir(d); e != NULL; e = readdir(d)) {
        const size_t len = strlen(e->d_name);
        if (len > 4 && strcmp(e->d_name + len - 4, ".tmp") == 0) {
            n++;
        }
    }
    closedir(d);
    return n;
}

static mode_t file_mode(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 ? (st.st_mode & 0777) : 0;
}

/* Llena v con sitios "s0", "s1", ... */
static void fill(sv_vault *v, uint32_t n)
{
    char site[16];
    for (uint32_t i = 0; i < n; i++) {
        snprintf(site, sizeof site, "s%u", (unsigned)i);
        SV_CHECK(sv_vault_add(v, site, "usuario", "clave") == SV_OK);
    }
}

/* Escribe un archivo .svlt con un AEAD válido para MASTER y el texto plano dado, sin pasar por
   storage.c: sirve para probar las validaciones que se hacen después de descifrar. */
static void craft(const char *path, const uint8_t *pt, size_t pt_len)
{
    static uint8_t file[FILE_MAX + ENTRY_LEN];
    memset(file, 0, HEADER_LEN);
    memcpy(file, "SVLT", 4);
    file[4] = 1;
    file[5] = 1;
    memcpy(file + 8, g_salt, SV_SALT_LEN);
    randombytes_buf(file + 24, SV_NONCE_LEN);
    put_u32le(file + 48, (uint32_t)(pt_len + TAG_LEN));
    SV_CHECK(crypto_aead_xchacha20poly1305_ietf_encrypt(file + HEADER_LEN, NULL, pt, pt_len, file,
                                                        HEADER_LEN, NULL, file + 24, g_key) == 0);
    write_bytes(path, file, HEADER_LEN + pt_len + TAG_LEN);
}

/* Carga path esperando `expected`, y comprueba que out queda en cero si falla. */
static void expect_load(const char *path, sv_status expected, const char *caso)
{
    sv_vault *out = sv_vault_new();
    SV_CHECK(sv_vault_add(out, "basura", "u", "p") == SV_OK);   /* out no llega en cero */
    const sv_status st = sv_storage_load(path, MASTER, out);
    SV_CHECK(st == expected);
    if (expected != SV_OK) {
        SV_CHECK(is_zero(out, sizeof *out));
    }
    if (st != expected) {
        fprintf(stderr, "  caso: %s (devolvió %d, se esperaba %d)\n", caso, st, expected);
    }
    sv_vault_free(out);
}

/* ---------- ida y vuelta ---------- */

static void test_ida_y_vuelta(void)
{
    char p[PATH_LEN];
    path_in(p, "ida.svlt");
    sv_vault *v = sv_vault_new();
    sv_vault *w = sv_vault_new();

    SV_CHECK(sv_storage_create(p, MASTER) == SV_OK);
    SV_CHECK(sv_storage_load(p, MASTER, w) == SV_OK);
    SV_CHECK(w->count == 0 && w->premium == 0);

    SV_CHECK(sv_vault_add(v, "github.com", "ana", "s3creta") == SV_OK);
    SV_CHECK(sv_vault_add(v, "correo", "ana@uni.pe", "otra clave") == SV_OK);
    SV_CHECK(sv_vault_add(v, "año", "josé", "contraseña") == SV_OK);
    SV_CHECK(sv_storage_save(p, MASTER, v) == SV_OK);
    SV_CHECK(sv_storage_load(p, MASTER, w) == SV_OK);
    SV_CHECK(w->count == 3 && w->premium == 0);
    SV_CHECK(memcmp(w->entries, v->entries, 3 * sizeof v->entries[0]) == 0);

    /* 128 entradas con premium: ct_len llega al máximo de C3 (33 816). */
    sv_vault_free(v);
    v = sv_vault_new();
    v->premium = 1;
    fill(v, SV_PREMIUM_MAX);
    SV_CHECK(sv_storage_save(p, MASTER, v) == SV_OK);
    SV_CHECK(sv_storage_load(p, MASTER, w) == SV_OK);
    SV_CHECK(w->count == SV_PREMIUM_MAX && w->premium == 1);
    SV_CHECK(memcmp(w->entries, v->entries, sizeof v->entries) == 0);

    sv_vault_free(v);
    sv_vault_free(w);
}

/* El archivo que escribe save sigue el formato de C3 byte a byte (se descifra aquí, sin load). */
static void test_formato_c3(void)
{
    char p[PATH_LEN];
    static uint8_t file[FILE_MAX];
    path_in(p, "formato.svlt");
    sv_vault *v = sv_vault_new();
    SV_CHECK(sv_vault_add(v, "sitio", "usuario", "clave") == SV_OK);
    v->entries[0].created_at = 0x0102030405060708;
    SV_CHECK(sv_storage_save(p, MASTER, v) == SV_OK);

    const size_t len = read_bytes(p, file, sizeof file);
    const size_t ct_len = PLAIN_HEAD + ENTRY_LEN + TAG_LEN;
    SV_CHECK(len == HEADER_LEN + ct_len);
    SV_CHECK(memcmp(file, "SVLT", 4) == 0 && file[4] == 1 && file[5] == 1);
    SV_CHECK(file[6] == 0 && file[7] == 0);
    const uint8_t ct_len_le[4] = {0x20, 0x01, 0, 0};   /* 288 = 0x120, u32 little-endian */
    SV_CHECK(ct_len == 288 && memcmp(file + 48, ct_len_le, 4) == 0);

    uint8_t *key = sodium_malloc(SV_KEY_LEN);
    uint8_t pt[PLAIN_HEAD + ENTRY_LEN];
    SV_CHECK(sv_derive_key(MASTER, file + 8, key) == SV_OK);
    SV_CHECK(crypto_aead_xchacha20poly1305_ietf_decrypt(pt, NULL, NULL, file + HEADER_LEN, ct_len,
                                                        file, HEADER_LEN, file + 24, key) == 0);
    const uint8_t head[PLAIN_HEAD] = {1, 0, 0, 0, 0, 0, 0, 0};   /* count = 1, premium = 0 */
    const uint8_t created[8] = {8, 7, 6, 5, 4, 3, 2, 1};       /* i64 little-endian */
    SV_CHECK(memcmp(pt, head, PLAIN_HEAD) == 0);
    const uint8_t *e = pt + PLAIN_HEAD;
    SV_CHECK(strcmp((const char *)e, "sitio") == 0 && is_zero(e + 5, 64 - 5));
    SV_CHECK(strcmp((const char *)e + 64, "usuario") == 0 && is_zero(e + 64 + 7, 64 - 7));
    SV_CHECK(strcmp((const char *)e + 128, "clave") == 0 && is_zero(e + 128 + 5, 128 - 5));
    SV_CHECK(memcmp(e + 256, created, 8) == 0);

    sodium_free(key);
    sv_vault_free(v);
}

/* ---------- autenticación ---------- */

static void test_contrasena_incorrecta_o_bytes_alterados(void)
{
    char p[PATH_LEN];
    char q[PATH_LEN];
    static uint8_t file[FILE_MAX];
    path_in(p, "auth.svlt");
    path_in(q, "auth-alterado.svlt");
    SV_CHECK(sv_storage_create(p, MASTER) == SV_OK);
    const size_t len = read_bytes(p, file, sizeof file);

    sv_vault *out = sv_vault_new();
    SV_CHECK(sv_storage_load(p, "otra-maestra", out) == SV_ERR_AUTH);
    SV_CHECK(is_zero(out, sizeof *out));
    sv_vault_free(out);

    /* 1 byte alterado en salt, nonce, cuerpo cifrado y tag. */
    const size_t offsets[] = {8, 24 + 5, HEADER_LEN, len - 1};
    const char *const casos[] = {"salt", "nonce", "cuerpo", "tag"};
    for (size_t i = 0; i < sizeof offsets / sizeof offsets[0]; i++) {
        file[offsets[i]] ^= 0x01;
        write_bytes(q, file, len);
        expect_load(q, SV_ERR_AUTH, casos[i]);
        file[offsets[i]] ^= 0x01;
    }
}

/* ---------- validaciones de C3 antes de descifrar ---------- */

static void test_validaciones_de_cabecera(void)
{
    char p[PATH_LEN];
    char q[PATH_LEN];
    static uint8_t base[FILE_MAX];
    static uint8_t file[FILE_MAX + 1];
    path_in(p, "cabecera.svlt");
    path_in(q, "cabecera-mal.svlt");
    SV_CHECK(sv_storage_create(p, MASTER) == SV_OK);
    const size_t len = read_bytes(p, base, sizeof base);
    SV_CHECK(len == HEADER_LEN + PLAIN_HEAD + TAG_LEN);   /* ct_len = 24, el mínimo, se acepta */
    expect_load(p, SV_OK, "ct_len mínimo (24)");

    /* Tamaño del archivo. */
    write_bytes(q, base, 0);
    expect_load(q, SV_ERR_FORMAT, "archivo vacío");
    write_bytes(q, base, HEADER_LEN - 1);
    expect_load(q, SV_ERR_FORMAT, "51 bytes");
    write_bytes(q, base, len - 1);
    expect_load(q, SV_ERR_FORMAT, "truncado");
    memcpy(file, base, len);
    file[len] = 0;
    write_bytes(q, file, len + 1);
    expect_load(q, SV_ERR_FORMAT, "bytes de más");

    /* magic, version, kdf_id y reserved. */
    const struct { size_t off; uint8_t val; const char *caso; } campos[] = {
        {0, 'X', "magic"}, {4, 0, "version 0"}, {4, 2, "version 2"},
        {5, 0, "kdf_id 0"}, {5, 2, "kdf_id 2"}, {6, 1, "reserved[0]"}, {7, 1, "reserved[1]"},
    };
    for (size_t i = 0; i < sizeof campos / sizeof campos[0]; i++) {
        memcpy(file, base, len);
        file[campos[i].off] = campos[i].val;
        write_bytes(q, file, len);
        expect_load(q, SV_ERR_FORMAT, campos[i].caso);
    }

    /* ct_len fuera de rango o que no coincide con el tamaño. */
    const struct { uint32_t ct_len; const char *caso; } cts[] = {
        {0, "ct_len 0"}, {23, "ct_len 23"}, {CT_MAX + 1, "ct_len 33817"},
        {0xFFFFFFFFu, "ct_len 0xFFFFFFFF"}, {PLAIN_HEAD + TAG_LEN + 1, "ct_len != tamaño"},
    };
    for (size_t i = 0; i < sizeof cts / sizeof cts[0]; i++) {
        memcpy(file, base, len);
        put_u32le(file + 48, cts[i].ct_len);
        write_bytes(q, file, len);
        expect_load(q, SV_ERR_FORMAT, cts[i].caso);
    }

    /* Cotas de ct_len con un tamaño de archivo coherente: solo la cota puede rechazarlas. */
    const struct { uint32_t ct_len; const char *caso; } cotas[] = {
        {0, "ct_len 0 con 52 bytes"},
        {PLAIN_HEAD + TAG_LEN - 1, "ct_len 23 con 75 bytes"},
        {CT_MAX + 1, "ct_len 33817 con 52 + 33817 bytes"},
    };
    for (size_t i = 0; i < sizeof cotas / sizeof cotas[0]; i++) {
        memset(file, 0, sizeof file);
        memcpy(file, base, HEADER_LEN);
        put_u32le(file + 48, cotas[i].ct_len);
        write_bytes(q, file, HEADER_LEN + cotas[i].ct_len);
        expect_load(q, SV_ERR_FORMAT, cotas[i].caso);
    }
}

/* Un archivo mucho mayor que el máximo de C3 se rechaza sin leerlo entero. */
static void test_archivo_enorme(void)
{
    char q[PATH_LEN];
    static uint8_t file[100 * 1024];
    path_in(q, "enorme.svlt");
    memset(file, 0, sizeof file);
    memcpy(file, "SVLT", 4);
    file[4] = 1;
    file[5] = 1;
    put_u32le(file + 48, PLAIN_HEAD + TAG_LEN);
    write_bytes(q, file, sizeof file);
    expect_load(q, SV_ERR_FORMAT, "archivo de 100 KB");
}

/* ---------- validaciones de C3 después de descifrar ---------- */

static void test_validaciones_despues_de_descifrar(void)
{
    char q[PATH_LEN];
    static uint8_t pt[PLAIN_HEAD + (SV_PREMIUM_MAX + 1) * ENTRY_LEN];
    path_in(q, "fabricado.svlt");

    /* Control: un archivo fabricado correcto se carga (evita un falso verde). */
    memset(pt, 0, sizeof pt);
    put_u32le(pt, 1);
    memcpy(pt + PLAIN_HEAD, "sitio", 5);
    craft(q, pt, PLAIN_HEAD + ENTRY_LEN);
    expect_load(q, SV_OK, "fabricado válido");

    pt[4] = 2;
    craft(q, pt, PLAIN_HEAD + ENTRY_LEN);
    expect_load(q, SV_ERR_FORMAT, "premium 2");
    pt[4] = 0;

    memset(pt, 0, sizeof pt);
    put_u32le(pt, SV_FREE_MAX + 1);
    craft(q, pt, PLAIN_HEAD + (SV_FREE_MAX + 1) * ENTRY_LEN);
    expect_load(q, SV_ERR_FORMAT, "count 11 sin premium");

    /* 129 entradas no caben en ct_len (se rechazan antes de descifrar), así que aquí count no
       coincide con el tamaño. La cota de capacidad queda aislada en el caso anterior. */
    put_u32le(pt, SV_PREMIUM_MAX + 1);
    pt[4] = 1;
    craft(q, pt, PLAIN_HEAD + SV_PREMIUM_MAX * ENTRY_LEN);
    expect_load(q, SV_ERR_FORMAT, "count 129 con premium");

    memset(pt, 0, sizeof pt);
    put_u32le(pt, 1);
    craft(q, pt, PLAIN_HEAD + 2 * ENTRY_LEN);
    expect_load(q, SV_ERR_FORMAT, "count 1 con 2 entradas");
    put_u32le(pt, 2);
    craft(q, pt, PLAIN_HEAD + ENTRY_LEN);
    expect_load(q, SV_ERR_FORMAT, "count 2 con 1 entrada");

    /* Cada texto debe tener su '\0' dentro de su tamaño. */
    const struct { size_t off; size_t size; const char *caso; } textos[] = {
        {0, SV_SITE_MAX, "site sin '\\0'"},
        {64, SV_USER_MAX, "user sin '\\0'"},
        {128, SV_PASS_MAX, "pass sin '\\0'"},
    };
    for (size_t i = 0; i < sizeof textos / sizeof textos[0]; i++) {
        memset(pt, 0, sizeof pt);
        put_u32le(pt, 1);
        memset(pt + PLAIN_HEAD + textos[i].off, 'a', textos[i].size);
        craft(q, pt, PLAIN_HEAD + ENTRY_LEN);
        expect_load(q, SV_ERR_FORMAT, textos[i].caso);
    }
}

/* ---------- create, nonces, permisos y temporales ---------- */

static void test_create_sobre_existente(void)
{
    char p[PATH_LEN];
    static uint8_t before[FILE_MAX];
    static uint8_t after[FILE_MAX];
    path_in(p, "existe.svlt");
    SV_CHECK(sv_storage_create(p, MASTER) == SV_OK);
    const size_t n1 = read_bytes(p, before, sizeof before);
    SV_CHECK(sv_storage_create(p, MASTER) == SV_ERR_EXISTS);
    const size_t n2 = read_bytes(p, after, sizeof after);
    SV_CHECK(n1 == n2 && memcmp(before, after, n1) == 0);   /* no se tocó */
}

static void test_dos_guardados_dan_nonces_distintos(void)
{
    char p[PATH_LEN];
    static uint8_t f1[FILE_MAX];
    static uint8_t f2[FILE_MAX];
    path_in(p, "nonces.svlt");
    sv_vault *v = sv_vault_new();
    SV_CHECK(sv_storage_save(p, MASTER, v) == SV_OK);
    read_bytes(p, f1, sizeof f1);
    SV_CHECK(sv_storage_save(p, MASTER, v) == SV_OK);
    read_bytes(p, f2, sizeof f2);
    SV_CHECK(memcmp(f1 + 24, f2 + 24, SV_NONCE_LEN) != 0);
    SV_CHECK(memcmp(f1 + 8, f2 + 8, SV_SALT_LEN) != 0);
    sv_vault_free(v);
}

static void test_permisos_0600_con_cualquier_umask(void)
{
    char p[PATH_LEN];
    sv_vault *v = sv_vault_new();
    const mode_t old = umask(0277);   /* hasta le quita al dueño el permiso de escritura */
    SV_CHECK(sv_storage_create(path_in(p, "umask277.svlt"), MASTER) == SV_OK);
    SV_CHECK(file_mode(p) == 0600);
    SV_CHECK(sv_storage_save(p, MASTER, v) == SV_OK);
    SV_CHECK(file_mode(p) == 0600);

    umask(0);
    SV_CHECK(sv_storage_create(path_in(p, "umask0.svlt"), MASTER) == SV_OK);
    SV_CHECK(file_mode(p) == 0600);
    SV_CHECK(chmod(p, 0644) == 0);
    SV_CHECK(sv_storage_save(p, MASTER, v) == SV_OK);   /* save reemplaza con un archivo 0600 */
    SV_CHECK(file_mode(p) == 0600);
    umask(old);

    SV_CHECK(count_tmp() == 0);   /* ningún temporal tras guardados exitosos */
    sv_vault_free(v);
}

static void test_guardado_fallido_no_deja_temporales(void)
{
    char p[PATH_LEN];
    sv_vault *v = sv_vault_new();

    /* rename() sobre un directorio falla después de escribir el temporal. */
    SV_CHECK(mkdir(path_in(p, "un-directorio"), 0700) == 0);
    SV_CHECK(sv_storage_save(p, MASTER, v) == SV_ERR_IO);
    SV_CHECK(count_tmp() == 0);
    rmdir(p);

    /* Directorio inexistente: no se llega a crear el temporal. */
    SV_CHECK(sv_storage_save(path_in(p, "no-existe/b.svlt"), MASTER, v) == SV_ERR_IO);
    SV_CHECK(count_tmp() == 0);
    sv_vault_free(v);
}

/* ---------- argumentos ---------- */

static void test_argumentos_invalidos(void)
{
    char p[PATH_LEN];
    path_in(p, "args.svlt");
    sv_vault *v = sv_vault_new();

    SV_CHECK(sv_storage_create(NULL, MASTER) == SV_ERR_ARG);
    SV_CHECK(sv_storage_create(p, NULL) == SV_ERR_ARG);
    SV_CHECK(sv_storage_create(p, "") == SV_ERR_ARG);
    SV_CHECK(access(p, F_OK) != 0);   /* un create rechazado no deja archivo */

    SV_CHECK(sv_storage_save(NULL, MASTER, v) == SV_ERR_ARG);
    SV_CHECK(sv_storage_save(p, NULL, v) == SV_ERR_ARG);
    SV_CHECK(sv_storage_save(p, MASTER, NULL) == SV_ERR_ARG);
    v->premium = 2;
    SV_CHECK(sv_storage_save(p, MASTER, v) == SV_ERR_ARG);
    v->premium = 0;
    v->count = SV_FREE_MAX + 1;
    SV_CHECK(sv_storage_save(p, MASTER, v) == SV_ERR_ARG);
    v->count = 0;

    SV_CHECK(sv_storage_load(p, MASTER, NULL) == SV_ERR_ARG);
    expect_load(p, SV_ERR_IO, "archivo inexistente");
    sv_vault *out = sv_vault_new();
    SV_CHECK(sv_vault_add(out, "x", "u", "p") == SV_OK);
    SV_CHECK(sv_storage_load(NULL, MASTER, out) == SV_ERR_ARG);
    SV_CHECK(is_zero(out, sizeof *out));
    sv_vault_free(out);
    sv_vault_free(v);
}

/* Borra el directorio de prueba y lo que haya quedado dentro. */
static void cleanup(void)
{
    char p[PATH_LEN];
    DIR *d = opendir(g_dir);
    if (d == NULL) {
        return;
    }
    for (struct dirent *e = readdir(d); e != NULL; e = readdir(d)) {
        if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0) {
            unlink(path_in(p, e->d_name));
        }
    }
    closedir(d);
    rmdir(g_dir);
}

int main(void)
{
    if (sodium_init() < 0 || mkdtemp(g_dir) == NULL) {
        return 1;
    }
    g_key = sodium_malloc(SV_KEY_LEN);
    if (g_key == NULL || sv_derive_key(MASTER, g_salt, g_key) != SV_OK) {
        return 1;
    }

    test_ida_y_vuelta();
    test_formato_c3();
    test_contrasena_incorrecta_o_bytes_alterados();
    test_validaciones_de_cabecera();
    test_archivo_enorme();
    test_validaciones_despues_de_descifrar();
    test_create_sobre_existente();
    test_dos_guardados_dan_nonces_distintos();
    test_permisos_0600_con_cualquier_umask();
    test_guardado_fallido_no_deja_temporales();
    test_argumentos_invalidos();

    sodium_free(g_key);
    cleanup();
    return sv_test_result("storage");
}
