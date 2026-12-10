/* CLI de SecVault (contrato C4, issue #8).
   Solo este archivo escribe en stdout (datos) y stderr (mensajes). El código de salida del proceso
   es siempre el sv_status del comando. */
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "auth.h"
#include "harden.h"
#include "license.h"
#include "pwgen.h"
#include "storage.h"
#include "sv_common.h"
#include "sv_strings.h"
#include "vault.h"

#define GEN_DEFAULT_LEN 20     /* longitud de `gen` sin <N> (C4) */
#define GEN_LEN_DIGITS  3      /* <N> válidos: 8..127, así que bastan 3 dígitos */

/* Argumentos de un comando: lo que sigue al nombre del comando. */
typedef struct {
    int    from_stdin;   /* --password-stdin */
    int    argc;
    char **argv;
} sv_cli;

/* Bóveda abierta: contraseña maestra y contenido descifrado, ambos en memoria de sodium. */
typedef struct {
    char     *master;
    sv_vault *vault;
} sv_session;

/* 1 si ya se mostró un mensaje para el error actual (uso o contraseñas distintas). */
static int g_message_shown;

static int is_arg(const char *s, sv_str_id id)
{
    return s != NULL && strcmp(s, SV_STR(id)) == 0;
}

static sv_status usage(void)
{
    fprintf(stderr, "%s\n", SV_STR(MSG_USAGE));
    g_message_shown = 1;
    return SV_ERR_ARG;
}

/* Búfer para un secreto, en cero. Se libera con sodium_free, que lo borra. */
static char *secret_new(void)
{
    char *s = sodium_malloc(SV_PASS_MAX);
    if (s != NULL) {
        memset(s, 0, SV_PASS_MAX);
    }
    return s;
}

/* <N> de --gen y de gen: solo dígitos. El rango [8, 127] lo valida sv_pwgen. */
static int parse_len(const char *s, size_t *out)
{
    const size_t n = strlen(s);
    if (n == 0 || n > GEN_LEN_DIGITS) {
        return 0;
    }
    size_t v = 0;
    for (size_t i = 0; i < n; i++) {
        if (s[i] < '0' || s[i] > '9') {
            return 0;
        }
        v = v * 10 + (size_t)(s[i] - '0');
    }
    *out = v;
    return 1;
}

static sv_status session_open(const sv_cli *c, const char *path, sv_session *s)
{
    s->master = secret_new();
    s->vault = sv_vault_new();
    if (s->master == NULL || s->vault == NULL) {
        return SV_ERR_CRYPTO;   /* sin memoria */
    }
    sv_status st = sv_read_secret(SV_STR(PROMPT_MASTER), c->from_stdin, s->master, SV_PASS_MAX);
    if (st == SV_OK) {
        st = sv_storage_load(path, s->master, s->vault);
    }
    return st;
}

static void session_close(sv_session *s)
{
    sodium_free(s->master);
    sv_vault_free(s->vault);
}

/* ---------- comandos ---------- */

static sv_status cmd_init(const sv_cli *c)
{
    if (c->argc != 1) {
        return usage();
    }
    char *master = secret_new();
    char *again = secret_new();
    sv_status st = (master == NULL || again == NULL) ? SV_ERR_CRYPTO : SV_OK;
    if (st == SV_OK) {
        st = sv_read_secret(SV_STR(PROMPT_MASTER), c->from_stdin, master, SV_PASS_MAX);
    }
    /* En el TTY la maestra se pide dos veces y deben coincidir (C4). */
    if (st == SV_OK && !c->from_stdin) {
        st = sv_read_secret(SV_STR(PROMPT_MASTER_AGAIN), 0, again, SV_PASS_MAX);
        if (st == SV_OK && sodium_memcmp(master, again, SV_PASS_MAX) != 0) {
            fprintf(stderr, "%s\n", SV_STR(MSG_MISMATCH));
            g_message_shown = 1;
            st = SV_ERR_ARG;
        }
    }
    if (st == SV_OK) {
        st = sv_storage_create(c->argv[0], master);
    }
    sodium_free(master);
    sodium_free(again);
    return st;
}

/* Opciones de add después de <archivo> <sitio> <usuario>: [--gen <N>] [--no-symbols]. */
static sv_status parse_add_options(const sv_cli *c, int *gen, size_t *len, unsigned *flags)
{
    *gen = 0;
    *flags = SV_PW_ALL;
    int no_symbols = 0;
    for (int i = 3; i < c->argc; i++) {
        if (is_arg(c->argv[i], ARG_GEN) && !*gen && i + 1 < c->argc &&
            parse_len(c->argv[i + 1], len)) {
            *gen = 1;
            i++;
        } else if (is_arg(c->argv[i], ARG_NO_SYMBOLS) && !no_symbols) {
            no_symbols = 1;
        } else {
            return usage();
        }
    }
    if (no_symbols && !*gen) {
        return usage();   /* --no-symbols solo tiene sentido con --gen */
    }
    if (no_symbols) {
        *flags &= ~SV_PW_SYMBOL;
    }
    return SV_OK;
}

static sv_status cmd_add(const sv_cli *c)
{
    if (c->argc < 3) {
        return usage();
    }
    int gen = 0;
    size_t len = 0;
    unsigned flags = 0;
    sv_status st = parse_add_options(c, &gen, &len, &flags);
    if (st != SV_OK) {
        return st;
    }
    char *pass = secret_new();
    if (pass == NULL) {
        return SV_ERR_CRYPTO;
    }
    /* Con --gen la contraseña se genera antes de pedir la maestra: un <N> fuera de rango falla
       sin pedir nada. */
    if (gen) {
        st = sv_pwgen(pass, len, flags);
    }
    sv_session s = {NULL, NULL};
    if (st == SV_OK) {
        st = session_open(c, c->argv[0], &s);
    }
    if (st == SV_OK && !gen) {
        st = sv_read_secret(SV_STR(PROMPT_ENTRY), c->from_stdin, pass, SV_PASS_MAX);
    }
    if (st == SV_OK) {
        st = sv_vault_add(s.vault, c->argv[1], c->argv[2], pass);
    }
    if (st == SV_OK) {
        st = sv_storage_save(c->argv[0], s.master, s.vault);
    }
    session_close(&s);
    sodium_free(pass);
    return st;
}

static sv_status cmd_get(const sv_cli *c)
{
    if (c->argc != 2) {
        return usage();
    }
    sv_session s = {NULL, NULL};
    sv_status st = session_open(c, c->argv[0], &s);
    if (st == SV_OK) {
        const sv_entry *e = sv_vault_find(s.vault, c->argv[1]);
        if (e == NULL) {
            st = SV_ERR_NOTFOUND;
        } else {
            printf("%s\t%s\n", e->user, e->pass);
        }
    }
    session_close(&s);
    return st;
}

static sv_status cmd_list(const sv_cli *c)
{
    if (c->argc != 1) {
        return usage();
    }
    sv_session s = {NULL, NULL};
    sv_status st = session_open(c, c->argv[0], &s);
    if (st == SV_OK) {
        for (uint32_t i = 0; i < s.vault->count; i++) {
            const sv_entry *e = &s.vault->entries[i];
            printf("%s\t%s\t%" PRId64 "\n", e->site, e->user, e->created_at);
        }
    }
    session_close(&s);
    return st;
}

static sv_status cmd_rm(const sv_cli *c)
{
    if (c->argc != 2) {
        return usage();
    }
    sv_session s = {NULL, NULL};
    sv_status st = session_open(c, c->argv[0], &s);
    if (st == SV_OK) {
        st = sv_vault_remove(s.vault, c->argv[1]);
    }
    if (st == SV_OK) {
        st = sv_storage_save(c->argv[0], s.master, s.vault);
    }
    session_close(&s);
    return st;
}

static sv_status cmd_gen(const sv_cli *c)
{
    size_t len = GEN_DEFAULT_LEN;
    unsigned flags = SV_PW_ALL;
    int have_len = 0;
    for (int i = 0; i < c->argc; i++) {
        if (is_arg(c->argv[i], ARG_NO_SYMBOLS) && (flags & SV_PW_SYMBOL)) {
            flags &= ~SV_PW_SYMBOL;
        } else if (!have_len && parse_len(c->argv[i], &len)) {
            have_len = 1;
        } else {
            return usage();
        }
    }
    char *pass = secret_new();
    if (pass == NULL) {
        return SV_ERR_CRYPTO;
    }
    const sv_status st = sv_pwgen(pass, len, flags);
    if (st == SV_OK) {
        printf("%s\n", pass);
    }
    sodium_free(pass);
    return st;
}

static sv_status cmd_activate(const sv_cli *c)
{
    if (c->argc != 2) {
        return usage();
    }
    sv_session s = {NULL, NULL};
    sv_status st = session_open(c, c->argv[0], &s);
    if (st == SV_OK) {
        st = sv_license_activate(s.vault, c->argv[1]);
    }
    if (st == SV_OK) {
        st = sv_storage_save(c->argv[0], s.master, s.vault);
    }
    if (st == SV_OK) {
        fprintf(stderr, "%s\n", SV_STR(MSG_PREMIUM_OK));
    }
    session_close(&s);
    return st;
}

static sv_status cmd_version(const sv_cli *c)
{
    if (c->argc != 0) {
        return usage();
    }
    printf("%s\n", SV_STR(MSG_VERSION));
    return SV_OK;
}

/* ---------- despacho y errores ---------- */

static const struct {
    sv_str_id name;
    sv_status (*run)(const sv_cli *c);
} COMMANDS[] = {
    {CMD_INIT, cmd_init},         {CMD_ADD, cmd_add},   {CMD_GET, cmd_get},
    {CMD_LIST, cmd_list},         {CMD_RM, cmd_rm},     {CMD_GEN, cmd_gen},
    {CMD_ACTIVATE, cmd_activate}, {ARG_VERSION, cmd_version},
};

/* Mensaje de stderr para cada error. SV_ERR_TAMPER no tiene mensaje (C2). */
static void report(sv_status st)
{
    static const struct {
        sv_status status;
        sv_str_id msg;
    } MESSAGES[] = {
        {SV_ERR_ARG, MSG_ERR_ARG},           {SV_ERR_IO, MSG_ERR_IO},
        {SV_ERR_FORMAT, MSG_ERR_FORMAT},     {SV_ERR_AUTH, MSG_AUTH_FAIL},
        {SV_ERR_CRYPTO, MSG_ERR_CRYPTO},     {SV_ERR_FULL, MSG_ERR_FULL},
        {SV_ERR_NOTFOUND, MSG_ERR_NOTFOUND}, {SV_ERR_EXISTS, MSG_ERR_EXISTS},
        {SV_ERR_LICENSE, MSG_ERR_LICENSE},
    };
    if (st == SV_OK || g_message_shown) {
        return;
    }
    for (size_t i = 0; i < sizeof MESSAGES / sizeof MESSAGES[0]; i++) {
        if (MESSAGES[i].status == st) {
            fprintf(stderr, "%s\n", SV_STR(MESSAGES[i].msg));
        }
    }
}

int main(int argc, char **argv)
{
    /* Orden de arranque fijo (C4). */
    if (sodium_init() < 0) {
        return SV_ERR_CRYPTO;
    }
    sv_harden_init();
    if (sv_integrity_ok() == 0) {
        return SV_ERR_TAMPER;   /* sin mensaje explicativo (C2) */
    }

    int i = 1;
    sv_cli c = {0, 0, NULL};
    if (i < argc && is_arg(argv[i], ARG_PASSWORD_STDIN)) {
        c.from_stdin = 1;
        i++;
    }
    sv_status st = SV_ERR_ARG;
    int found = 0;
    for (size_t k = 0; i < argc && k < sizeof COMMANDS / sizeof COMMANDS[0] && !found; k++) {
        if (is_arg(argv[i], COMMANDS[k].name)) {
            found = 1;
            c.argc = argc - i - 1;
            c.argv = argv + i + 1;
            st = COMMANDS[k].run(&c);
        }
    }
    if (!found) {
        st = usage();
    }
    /* Si stdout falla (disco lleno, tubería cerrada), el comando no terminó bien. */
    if (fflush(stdout) != 0 && st == SV_OK) {
        st = SV_ERR_IO;
    }
    report(st);
    return st;
}
