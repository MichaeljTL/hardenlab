/* Contraseña maestra y derivación de clave (contrato C2, issue #3). */
#include "auth.h"

#include <stdio.h>
#include <string.h>
#include <termios.h>

sv_status sv_derive_key(const char *master, const uint8_t salt[SV_SALT_LEN],
                        uint8_t key_out[SV_KEY_LEN])
{
    if (master == NULL || salt == NULL || key_out == NULL) {
        return SV_ERR_ARG;
    }
    /* SV_PASS_MAX (con el '\0') también es el límite de la contraseña maestra (C1). */
    const size_t len = strnlen(master, SV_PASS_MAX);
    if (len == 0 || len >= SV_PASS_MAX) {
        return SV_ERR_ARG;
    }
    if (crypto_pwhash(key_out, SV_KEY_LEN, master, len, salt, SV_KDF_OPSLIMIT,
                      SV_KDF_MEMLIMIT, crypto_pwhash_ALG_ARGON2ID13) != 0) {
        sodium_memzero(key_out, SV_KEY_LEN);
        return SV_ERR_CRYPTO;   /* en la práctica: sin memoria para los 64 MiB */
    }
    return SV_OK;
}

/* Agrega c a out si queda lugar para él y para el '\0'. Devuelve 0 si no cabe. */
static int append_char(char *out, size_t cap, size_t *len, char c)
{
    if (*len + 1 >= cap) {
        return 0;
    }
    out[(*len)++] = c;
    return 1;
}

/* Lee una línea de in. Quita el '\n' final y un '\r' que lo preceda (o que preceda al EOF).
   Siempre consume la línea completa, aunque sea demasiado larga, para que la siguiente lectura
   empiece en la línea siguiente. Si falla, out queda en cero. */
static sv_status read_line(FILE *in, char *out, size_t cap)
{
    size_t len = 0;
    int got_any = 0;
    int invalid = 0;
    int pending_cr = 0;
    int c;

    while ((c = getc(in)) != EOF) {
        got_any = 1;
        if (c == '\n') {
            break;
        }
        if (pending_cr) {   /* un '\r' que no era final forma parte del secreto */
            invalid |= !append_char(out, cap, &len, '\r');
            pending_cr = 0;
        }
        if (c == '\r') {
            pending_cr = 1;
        } else if (c == '\0') {
            invalid = 1;    /* un '\0' cortaría el secreto en silencio */
        } else {
            invalid |= !append_char(out, cap, &len, (char)c);
        }
    }
    out[len] = '\0';

    sv_status st = SV_OK;
    if (ferror(in) || !got_any) {
        st = SV_ERR_IO;
    } else if (invalid || len == 0) {
        st = SV_ERR_ARG;
    }
    if (st != SV_OK) {
        sodium_memzero(out, cap);
    }
    return st;
}

/* Lee del terminal sin eco. El eco se apaga antes de mostrar el prompt, así lo que se escriba
   después del prompt nunca se ve, y se restaura siempre, también si la lectura falla.
   Límite conocido: un Ctrl-C durante el prompt mata el proceso con el eco apagado; si hace falta,
   lo maneja main.c (#8) con un manejador de SIGINT. */
static sv_status read_tty(const char *prompt, char *out, size_t cap)
{
    FILE *tty = fopen("/dev/tty", "r");
    if (tty == NULL) {
        return SV_ERR_IO;
    }
    setvbuf(tty, NULL, _IONBF, 0);   /* el secreto no queda copiado en un búfer de stdio */

    const int fd = fileno(tty);
    struct termios saved;
    if (tcgetattr(fd, &saved) != 0) {
        fclose(tty);
        return SV_ERR_IO;
    }
    struct termios quiet = saved;
    quiet.c_lflag &= ~(tcflag_t)ECHO;
    quiet.c_lflag |= ECHONL;         /* el Enter sí se ve, para que la salida no quede pegada */
    if (tcsetattr(fd, TCSAFLUSH, &quiet) != 0) {
        fclose(tty);
        return SV_ERR_IO;
    }

    if (prompt != NULL) {
        fprintf(stderr, "%s", prompt);
        fflush(stderr);
    }
    sv_status st = read_line(tty, out, cap);

    if (tcsetattr(fd, TCSAFLUSH, &saved) != 0 && st == SV_OK) {
        sodium_memzero(out, cap);
        st = SV_ERR_IO;
    }
    fclose(tty);
    return st;
}

sv_status sv_read_secret(const char *prompt, int from_stdin, char *out, size_t cap)
{
    if (out == NULL || cap < 2) {
        return SV_ERR_ARG;
    }
    return from_stdin ? read_line(stdin, out, cap) : read_tty(prompt, out, cap);
}
