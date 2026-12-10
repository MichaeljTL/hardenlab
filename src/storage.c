/* Persistencia cifrada en archivos .svlt (contratos C2 y C3, issue #5). */
#include "storage.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "auth.h"

/* Cabecera de C3: offsets y valores fijos. */
#define SV_MAGIC        "SVLT"   /* no es texto de usuario: no pasa por SV_STR (C4) */
#define SV_MAGIC_LEN    4
#define SV_FILE_VERSION 1
#define SV_KDF_ID       1        /* Argon2id con SV_KDF_OPSLIMIT / SV_KDF_MEMLIMIT */
#define OFF_VERSION     4
#define OFF_KDF         5
#define OFF_RESERVED    6
#define OFF_SALT        8
#define OFF_NONCE       24
#define OFF_CT_LEN      48
#define SV_HEADER_LEN   52       /* también es el AAD */

/* Texto plano: count:u32 | premium:u8 | reserved:3 | entries[count] × 264. */
#define SV_PLAIN_HEAD   8
#define SV_ENTRY_LEN    264
#define OFF_USER        64
#define OFF_PASS        128
#define OFF_CREATED     256
#define SV_TAG_LEN      crypto_aead_xchacha20poly1305_ietf_ABYTES
#define SV_CT_MIN       (SV_PLAIN_HEAD + SV_TAG_LEN)
#define SV_CT_MAX       (SV_PLAIN_HEAD + SV_PREMIUM_MAX * SV_ENTRY_LEN + SV_TAG_LEN)
#define SV_FILE_MAX     (SV_HEADER_LEN + SV_CT_MAX)
#define SV_FILE_MODE    0600

_Static_assert(OFF_NONCE == OFF_SALT + SV_SALT_LEN, "salt y nonce contiguos (C3)");
_Static_assert(OFF_CT_LEN == OFF_NONCE + SV_NONCE_LEN, "nonce y ct_len contiguos (C3)");
_Static_assert(SV_TAG_LEN == 16, "tag de 16 bytes (C3)");
_Static_assert(SV_CT_MAX == 33816, "cota de ct_len de C3");
_Static_assert(OFF_CREATED + 8 == SV_ENTRY_LEN, "entrada de 264 bytes (C3)");

/* Bytes aleatorios del nombre del temporal: <path>.<16 hex>.tmp */
#define TMP_RANDOM_BYTES 8

/* ---------- enteros little-endian ---------- */

static void put_u32le(uint8_t *p, uint32_t v)
{
    for (int i = 0; i < 4; i++) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}

static uint32_t get_u32le(const uint8_t *p)
{
    uint32_t v = 0;
    for (int i = 3; i >= 0; i--) {
        v = (v << 8) | p[i];
    }
    return v;
}

static void put_u64le(uint8_t *p, uint64_t v)
{
    for (int i = 0; i < 8; i++) {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}

static uint64_t get_u64le(const uint8_t *p)
{
    uint64_t v = 0;
    for (int i = 7; i >= 0; i--) {
        v = (v << 8) | p[i];
    }
    return v;
}

/* ---------- serialización ---------- */

/* Copia el texto de src sin pasarse de max - 1 bytes. dst ya está en cero, así que los bytes
   que siguen al '\0' quedan en cero (C3). */
static void copy_text(uint8_t *dst, const char *src, size_t max)
{
    memcpy(dst, src, strnlen(src, max - 1));
}

static void serialize(const sv_vault *v, uint8_t *pt, size_t pt_len)
{
    memset(pt, 0, pt_len);
    put_u32le(pt, v->count);
    pt[4] = v->premium;
    for (uint32_t i = 0; i < v->count; i++) {
        const sv_entry *e = &v->entries[i];
        uint8_t *dst = pt + SV_PLAIN_HEAD + (size_t)i * SV_ENTRY_LEN;
        copy_text(dst, e->site, SV_SITE_MAX);
        copy_text(dst + OFF_USER, e->user, SV_USER_MAX);
        copy_text(dst + OFF_PASS, e->pass, SV_PASS_MAX);
        put_u64le(dst + OFF_CREATED, (uint64_t)e->created_at);
    }
}

static int has_nul(const uint8_t *p, size_t n)
{
    return memchr(p, '\0', n) != NULL;
}

/* Validaciones de C3 "después de descifrar" y copia a out (que llega en cero). */
static sv_status parse(const uint8_t *pt, size_t pt_len, sv_vault *out)
{
    const uint32_t count = get_u32le(pt);
    const uint8_t premium = pt[4];
    if (premium > 1) {
        return SV_ERR_FORMAT;
    }
    out->premium = premium;
    if (count > sv_vault_capacity(out) || pt_len != SV_PLAIN_HEAD + (size_t)count * SV_ENTRY_LEN) {
        return SV_ERR_FORMAT;
    }
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t *src = pt + SV_PLAIN_HEAD + (size_t)i * SV_ENTRY_LEN;
        if (!has_nul(src, SV_SITE_MAX) || !has_nul(src + OFF_USER, SV_USER_MAX) ||
            !has_nul(src + OFF_PASS, SV_PASS_MAX)) {
            return SV_ERR_FORMAT;
        }
        sv_entry *e = &out->entries[i];
        memcpy(e->site, src, SV_SITE_MAX);
        memcpy(e->user, src + OFF_USER, SV_USER_MAX);
        memcpy(e->pass, src + OFF_PASS, SV_PASS_MAX);
        e->created_at = (int64_t)get_u64le(src + OFF_CREATED);
    }
    out->count = count;
    return SV_OK;
}

/* Arma el archivo completo (cabecera + cifrado) en *file, con salt y nonce nuevos.
   El texto plano y la clave viven en memoria de sodium_malloc y se borran al salir. */
static sv_status build_file(const char *master, const sv_vault *v, uint8_t **file, size_t *len)
{
    const size_t pt_len = SV_PLAIN_HEAD + (size_t)v->count * SV_ENTRY_LEN;
    const size_t ct_len = pt_len + SV_TAG_LEN;
    uint8_t *buf = malloc(SV_HEADER_LEN + ct_len);
    uint8_t *pt = sodium_malloc(pt_len);
    uint8_t *key = sodium_malloc(SV_KEY_LEN);
    sv_status st = SV_OK;

    if (buf == NULL || pt == NULL || key == NULL) {
        st = SV_ERR_CRYPTO;   /* sin memoria */
        goto out;
    }
    memset(buf, 0, SV_HEADER_LEN);
    memcpy(buf, SV_MAGIC, SV_MAGIC_LEN);
    buf[OFF_VERSION] = SV_FILE_VERSION;
    buf[OFF_KDF] = SV_KDF_ID;
    randombytes_buf(buf + OFF_SALT, SV_SALT_LEN);
    randombytes_buf(buf + OFF_NONCE, SV_NONCE_LEN);
    put_u32le(buf + OFF_CT_LEN, (uint32_t)ct_len);

    st = sv_derive_key(master, buf + OFF_SALT, key);
    if (st != SV_OK) {
        goto out;
    }
    serialize(v, pt, pt_len);
    if (crypto_aead_xchacha20poly1305_ietf_encrypt(buf + SV_HEADER_LEN, NULL, pt, pt_len,
                                                   buf, SV_HEADER_LEN, NULL,
                                                   buf + OFF_NONCE, key) != 0) {
        st = SV_ERR_CRYPTO;
    }

out:
    sodium_free(pt);
    sodium_free(key);
    if (st != SV_OK) {
        free(buf);
        return st;
    }
    *file = buf;
    *len = SV_HEADER_LEN + ct_len;
    return SV_OK;
}

/* ---------- E/S ---------- */

static int write_all(int fd, const uint8_t *p, size_t n)
{
    while (n > 0) {
        const ssize_t w = write(fd, p, n);
        if (w < 0 && errno == EINTR) {
            continue;
        }
        if (w <= 0) {
            return 0;
        }
        p += w;
        n -= (size_t)w;
    }
    return 1;
}

/* Fija 0600 sin importar la umask, escribe todo, sincroniza y cierra. */
static sv_status write_and_close(int fd, const uint8_t *data, size_t len)
{
    sv_status st = SV_OK;
    if (fchmod(fd, SV_FILE_MODE) != 0 || !write_all(fd, data, len) || fsync(fd) != 0) {
        st = SV_ERR_IO;
    }
    if (close(fd) != 0) {
        st = SV_ERR_IO;
    }
    return st;
}

/* Lee el archivo entero. Un archivo mayor que el máximo de C3 se corta en SV_FILE_MAX + 1 bytes:
   basta para que la validación de tamaño lo rechace sin leerlo completo. */
static sv_status read_file(const char *path, uint8_t **file, size_t *len)
{
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return SV_ERR_IO;
    }
    uint8_t *buf = malloc(SV_FILE_MAX + 1);
    if (buf == NULL) {
        close(fd);
        return SV_ERR_CRYPTO;   /* sin memoria */
    }
    size_t total = 0;
    while (total < SV_FILE_MAX + 1) {
        const ssize_t r = read(fd, buf + total, SV_FILE_MAX + 1 - total);
        if (r < 0 && errno == EINTR) {
            continue;
        }
        if (r < 0) {
            close(fd);
            free(buf);
            return SV_ERR_IO;
        }
        if (r == 0) {
            break;
        }
        total += (size_t)r;
    }
    close(fd);
    *file = buf;
    *len = total;
    return SV_OK;
}

/* Validaciones de C3 "antes de descifrar". */
static sv_status check_header(const uint8_t *file, size_t len)
{
    if (len < SV_HEADER_LEN) {
        return SV_ERR_FORMAT;
    }
    if (memcmp(file, SV_MAGIC, SV_MAGIC_LEN) != 0 || file[OFF_VERSION] != SV_FILE_VERSION ||
        file[OFF_KDF] != SV_KDF_ID || file[OFF_RESERVED] != 0 || file[OFF_RESERVED + 1] != 0) {
        return SV_ERR_FORMAT;
    }
    const uint32_t ct_len = get_u32le(file + OFF_CT_LEN);
    if (ct_len < SV_CT_MIN || ct_len > SV_CT_MAX || len != SV_HEADER_LEN + (size_t)ct_len) {
        return SV_ERR_FORMAT;
    }
    return SV_OK;
}

static sv_status decrypt_and_parse(const char *master, const uint8_t *file, size_t len,
                                   sv_vault *out)
{
    const size_t ct_len = len - SV_HEADER_LEN;
    const size_t pt_len = ct_len - SV_TAG_LEN;
    uint8_t *pt = sodium_malloc(pt_len);
    uint8_t *key = sodium_malloc(SV_KEY_LEN);
    sv_status st = SV_OK;

    if (pt == NULL || key == NULL) {
        st = SV_ERR_CRYPTO;   /* sin memoria */
    }
    if (st == SV_OK) {
        st = sv_derive_key(master, file + OFF_SALT, key);
    }
    if (st == SV_OK &&
        crypto_aead_xchacha20poly1305_ietf_decrypt(pt, NULL, NULL, file + SV_HEADER_LEN, ct_len,
                                                   file, SV_HEADER_LEN, file + OFF_NONCE,
                                                   key) != 0) {
        st = SV_ERR_AUTH;   /* contraseña incorrecta o archivo alterado: el AEAD no los distingue */
    }
    if (st == SV_OK) {
        st = parse(pt, pt_len, out);
    }
    sodium_free(pt);
    sodium_free(key);
    return st;
}

/* ---------- API de C2 ---------- */

sv_status sv_storage_create(const char *path, const char *master)
{
    if (path == NULL || master == NULL) {
        return SV_ERR_ARG;
    }
    sv_vault *empty = sv_vault_new();
    if (empty == NULL) {
        return SV_ERR_CRYPTO;
    }
    uint8_t *file = NULL;
    size_t len = 0;
    sv_status st = build_file(master, empty, &file, &len);
    sv_vault_free(empty);
    if (st != SV_OK) {
        return st;
    }

    /* O_EXCL decide si el archivo existe: no se comprueba antes (C2). */
    const int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, SV_FILE_MODE);
    if (fd < 0) {
        st = errno == EEXIST ? SV_ERR_EXISTS : SV_ERR_IO;
    } else {
        st = write_and_close(fd, file, len);
        if (st != SV_OK) {
            unlink(path);   /* lo creamos nosotros: no queda un archivo a medias */
        }
    }
    free(file);
    return st;
}

/* Nombre del temporal en el mismo directorio que path: <path>.<16 hex>.tmp */
static char *temp_name(const char *path)
{
    unsigned char rnd[TMP_RANDOM_BYTES];
    char hex[2 * TMP_RANDOM_BYTES + 1];
    randombytes_buf(rnd, sizeof rnd);
    sodium_bin2hex(hex, sizeof hex, rnd, sizeof rnd);

    const size_t n = strlen(path) + 1 + strlen(hex) + strlen(".tmp") + 1;
    char *name = malloc(n);
    if (name != NULL) {
        snprintf(name, n, "%s.%s.tmp", path, hex);
    }
    return name;
}

sv_status sv_storage_save(const char *path, const char *master, const sv_vault *v)
{
    if (path == NULL || master == NULL || v == NULL || v->premium > 1 ||
        v->count > sv_vault_capacity(v)) {
        return SV_ERR_ARG;
    }
    uint8_t *file = NULL;
    size_t len = 0;
    sv_status st = build_file(master, v, &file, &len);
    if (st != SV_OK) {
        return st;
    }
    char *tmp = temp_name(path);
    if (tmp == NULL) {
        free(file);
        return SV_ERR_CRYPTO;   /* sin memoria */
    }

    const int fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, SV_FILE_MODE);
    if (fd < 0) {
        st = SV_ERR_IO;   /* no se creó ningún temporal */
    } else {
        st = write_and_close(fd, file, len);
        if (st == SV_OK && rename(tmp, path) != 0) {
            st = SV_ERR_IO;
        }
        if (st != SV_OK) {
            unlink(tmp);
        }
    }
    free(tmp);
    free(file);
    return st;
}

sv_status sv_storage_load(const char *path, const char *master, sv_vault *out)
{
    if (out == NULL) {
        return SV_ERR_ARG;
    }
    sodium_memzero(out, sizeof *out);
    if (path == NULL || master == NULL) {
        return SV_ERR_ARG;
    }

    uint8_t *file = NULL;
    size_t len = 0;
    sv_status st = read_file(path, &file, &len);
    if (st == SV_OK) {
        st = check_header(file, len);
    }
    if (st == SV_OK) {
        st = decrypt_and_parse(master, file, len, out);
    }
    free(file);
    if (st != SV_OK) {
        sodium_memzero(out, sizeof *out);   /* si falla, out queda en cero (C2) */
    }
    return st;
}
