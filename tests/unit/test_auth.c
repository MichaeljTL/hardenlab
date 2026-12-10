/* Pruebas del módulo auth (issue #3, contrato C2). */
#define _DEFAULT_SOURCE   /* forkpty */

#include <pty.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

#include "auth.h"
#include "sv_test.h"

/* Tiempo máximo de la prueba de TTY: si algo se bloquea, la prueba muere en vez de colgar el CI. */
#define TTY_TIMEOUT_S 30

/* ---------- sv_derive_key ---------- */

/* 15 caracteres + '\0' = SV_SALT_LEN bytes. */
static const uint8_t SALT_A[SV_SALT_LEN] = "salt-prueba-AAA";
static const uint8_t SALT_B[SV_SALT_LEN] = "salt-prueba-BBB";

static void test_derive_es_determinista_y_depende_del_salt(void)
{
    uint8_t *k1 = sodium_malloc(SV_KEY_LEN);
    uint8_t *k2 = sodium_malloc(SV_KEY_LEN);
    uint8_t *k3 = sodium_malloc(SV_KEY_LEN);
    uint8_t *k4 = sodium_malloc(SV_KEY_LEN);
    SV_CHECK(k1 && k2 && k3 && k4);
    if (!(k1 && k2 && k3 && k4)) {
        return;
    }

    SV_CHECK(sv_derive_key("maestra", SALT_A, k1) == SV_OK);
    SV_CHECK(sv_derive_key("maestra", SALT_A, k2) == SV_OK);
    SV_CHECK(sv_derive_key("maestra", SALT_B, k3) == SV_OK);
    SV_CHECK(sv_derive_key("maestrA", SALT_A, k4) == SV_OK);
    SV_CHECK(sodium_memcmp(k1, k2, SV_KEY_LEN) == 0);
    SV_CHECK(sodium_memcmp(k1, k3, SV_KEY_LEN) != 0);
    SV_CHECK(sodium_memcmp(k1, k4, SV_KEY_LEN) != 0);

    sodium_free(k1);
    sodium_free(k2);
    sodium_free(k3);
    sodium_free(k4);
}

/* La clave debe ser la de Argon2id13 con los parámetros fijos de C1, no otros. */
static void test_derive_usa_argon2id_con_los_parametros_de_c1(void)
{
    uint8_t *k = sodium_malloc(SV_KEY_LEN);
    uint8_t *ref = sodium_malloc(SV_KEY_LEN);
    SV_CHECK(k && ref);
    if (!(k && ref)) {
        return;
    }

    SV_CHECK(sv_derive_key("maestra", SALT_A, k) == SV_OK);
    SV_CHECK(crypto_pwhash(ref, SV_KEY_LEN, "maestra", strlen("maestra"), SALT_A,
                           SV_KDF_OPSLIMIT, SV_KDF_MEMLIMIT, crypto_pwhash_ALG_ARGON2ID13) == 0);
    SV_CHECK(sodium_memcmp(k, ref, SV_KEY_LEN) == 0);

    sodium_free(k);
    sodium_free(ref);
}

static void test_derive_rechaza_argumentos_invalidos(void)
{
    uint8_t *k = sodium_malloc(SV_KEY_LEN);
    SV_CHECK(k != NULL);
    if (k == NULL) {
        return;
    }

    SV_CHECK(sv_derive_key(NULL, SALT_A, k) == SV_ERR_ARG);
    SV_CHECK(sv_derive_key("", SALT_A, k) == SV_ERR_ARG);
    SV_CHECK(sv_derive_key("maestra", NULL, k) == SV_ERR_ARG);
    SV_CHECK(sv_derive_key("maestra", SALT_A, NULL) == SV_ERR_ARG);

    /* Límite de la maestra: SV_PASS_MAX - 1 bytes se aceptan, SV_PASS_MAX no. */
    char larga[SV_PASS_MAX + 1];
    memset(larga, 'x', SV_PASS_MAX);
    larga[SV_PASS_MAX] = '\0';
    SV_CHECK(sv_derive_key(larga, SALT_A, k) == SV_ERR_ARG);
    larga[SV_PASS_MAX - 1] = '\0';
    SV_CHECK(sv_derive_key(larga, SALT_A, k) == SV_OK);

    sodium_free(k);
}

/* ---------- sv_read_secret desde stdin ---------- */

/* Reemplaza stdin por un archivo temporal con data. stdin no tiene búfer (ver main). */
static void set_stdin(const char *data, size_t n)
{
    FILE *f = tmpfile();
    SV_CHECK(f != NULL);
    if (f == NULL) {
        return;
    }
    SV_CHECK(fwrite(data, 1, n, f) == n);
    fflush(f);
    rewind(f);
    SV_CHECK(dup2(fileno(f), STDIN_FILENO) == STDIN_FILENO);
    fclose(f);
    clearerr(stdin);
}

#define SET_STDIN(lit) set_stdin((lit), sizeof(lit) - 1)

static int is_zero(const char *buf, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        if (buf[i] != 0) {
            return 0;
        }
    }
    return 1;
}

static void test_stdin_quita_fin_de_linea(void)
{
    char buf[32];

    SET_STDIN("abc\n");
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_OK && strcmp(buf, "abc") == 0);

    SET_STDIN("abc\r\n");
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_OK && strcmp(buf, "abc") == 0);

    SET_STDIN("abc");   /* última línea sin '\n' */
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_OK && strcmp(buf, "abc") == 0);

    SET_STDIN("a\rb\n");   /* un '\r' interno no se quita */
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_OK && strcmp(buf, "a\rb") == 0);
}

static void test_stdin_lee_lineas_en_orden(void)
{
    char buf[32];

    SET_STDIN("uno\ndos\n");
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_OK && strcmp(buf, "uno") == 0);
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_OK && strcmp(buf, "dos") == 0);
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_ERR_IO);
}

static void test_stdin_linea_vacia_o_invalida(void)
{
    char buf[32];

    SET_STDIN("\n");
    memset(buf, 'z', sizeof buf);
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_ERR_ARG);
    SV_CHECK(is_zero(buf, sizeof buf));

    SET_STDIN("\r\n");
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_ERR_ARG);

    SET_STDIN("ab\0cd\n");
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_ERR_ARG);
    SV_CHECK(is_zero(buf, sizeof buf));
}

static void test_stdin_limite_de_longitud(void)
{
    char buf[8];   /* cabe un secreto de hasta 7 bytes */

    SET_STDIN("1234567\n");
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_OK && strcmp(buf, "1234567") == 0);

    SET_STDIN("1234567\r\n");   /* el '\r' final no cuenta para el límite */
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_OK && strcmp(buf, "1234567") == 0);

    /* Una línea demasiado larga se rechaza entera y la siguiente se lee bien. */
    SET_STDIN("12345678\nok\n");
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_ERR_ARG);
    SV_CHECK(is_zero(buf, sizeof buf));
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_OK && strcmp(buf, "ok") == 0);
}

static void test_stdin_eof_y_argumentos(void)
{
    char buf[8];

    SET_STDIN("");
    SV_CHECK(sv_read_secret(NULL, 1, buf, sizeof buf) == SV_ERR_IO);

    SV_CHECK(sv_read_secret(NULL, 1, NULL, sizeof buf) == SV_ERR_ARG);
    SV_CHECK(sv_read_secret(NULL, 1, buf, 1) == SV_ERR_ARG);
    SV_CHECK(sv_read_secret(NULL, 1, buf, 0) == SV_ERR_ARG);
}

/* ---------- sv_read_secret desde un TTY ---------- */

/* Proceso hijo: su terminal es el esclavo de un pty. Sale con 0 si leyó el secreto y el eco
   quedó restaurado. */
static void tty_child(void)
{
    char buf[32];
    struct termios t;
    const sv_status st = sv_read_secret("Clave: ", 0, buf, sizeof buf);
    const int ok = st == SV_OK && strcmp(buf, "secreto") == 0 &&
                   tcgetattr(STDIN_FILENO, &t) == 0 && (t.c_lflag & ECHO) != 0;
    exit(ok ? 0 : 1);
}

/* Lee del maestro del pty hasta ver `until` (o hasta EOF/EIO si until es NULL). */
static size_t read_master(int fd, char *out, size_t cap, size_t len, const char *until)
{
    while (len + 1 < cap) {
        const ssize_t n = read(fd, out + len, cap - 1 - len);
        if (n <= 0) {
            break;   /* EIO: el hijo cerró el terminal */
        }
        len += (size_t)n;
        out[len] = '\0';
        if (until != NULL && strstr(out, until) != NULL) {
            break;
        }
    }
    out[len] = '\0';
    return len;
}

static void test_tty_sin_eco_y_restaura_el_eco(void)
{
    int master = -1;
    const pid_t pid = forkpty(&master, NULL, NULL, NULL);
    SV_CHECK(pid >= 0);
    if (pid < 0) {
        return;
    }
    if (pid == 0) {
        tty_child();
    }

    alarm(TTY_TIMEOUT_S);
    char seen[512];
    size_t len = read_master(master, seen, sizeof seen, 0, "Clave: ");
    SV_CHECK(strstr(seen, "Clave: ") != NULL);   /* el prompt sale por el terminal */

    /* El hijo apaga el eco antes del prompt, así que ya se puede escribir. */
    SV_CHECK(write(master, "secreto\n", 8) == 8);
    read_master(master, seen, sizeof seen, len, NULL);

    int status = 0;
    SV_CHECK(waitpid(pid, &status, 0) == pid);
    alarm(0);
    SV_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    SV_CHECK(strstr(seen, "secreto") == NULL);   /* lo tecleado no tuvo eco */
    close(master);
}

int main(void)
{
    if (sodium_init() < 0) {
        return 1;
    }
    /* Sin búfer, cada set_stdin reemplaza stdin sin restos de la lectura anterior. */
    setvbuf(stdin, NULL, _IONBF, 0);

    test_derive_es_determinista_y_depende_del_salt();
    test_derive_usa_argon2id_con_los_parametros_de_c1();
    test_derive_rechaza_argumentos_invalidos();
    test_stdin_quita_fin_de_linea();
    test_stdin_lee_lineas_en_orden();
    test_stdin_linea_vacia_o_invalida();
    test_stdin_limite_de_longitud();
    test_stdin_eof_y_argumentos();
    test_tty_sin_eco_y_restaura_el_eco();
    return sv_test_result("auth");
}
