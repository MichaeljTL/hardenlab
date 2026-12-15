/* Protecciones de L4+ (contrato C2). Vacías en L0–L3; reales desde L4. */
#include "harden.h"

#include "sv_common.h"

#if SV_LEVEL >= 4

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Bloque de integridad. tools/patch_checksum.py lo localiza por 'magic' (tras strip, sin símbolos)
   y rellena los tres campos con los datos de la sección .text del binario ya enlazado. Vive en
   .data, fuera del rango sumado, así que escribirlo no altera el checksum. volatile evita que el
   compilador dé por constantes los ceros del placeholder y resuelva la comparación en compilación.
   La técnica concreta se describe solo en el ground truth de la etapa 4. */
static volatile struct {
    unsigned char magic[16];
    unsigned long text_addr;   /* dirección virtual de .text */
    unsigned long text_size;   /* tamaño de .text en bytes */
    unsigned long text_sum;    /* suma esperada de los bytes de .text */
} sv_integrity = {
    {'H', 'R', 'D', 'N', '-', 'I', 'N', 'T', 'E', 'G', 'R', 'I', 'T', 'Y', 0, 1},
    0, 0, 0,
};

/* 1 si un depurador (gdb) o tracer (strace) está adjunto, leyendo TracerPid de /proc/self/status. */
static int sv_being_traced(void)
{
    FILE *f = fopen("/proc/self/status", "r");
    if (f == NULL) {
        return 0;
    }
    char linea[256];
    int traced = 0;
    while (fgets(linea, sizeof linea, f) != NULL) {
        if (strncmp(linea, "TracerPid:", 10) == 0) {
            traced = atoi(linea + 10) != 0;
            break;
        }
    }
    fclose(f);
    return traced;
}

void sv_harden_init(void)
{
    if (sv_being_traced()) {
        _exit(SV_ERR_TAMPER);   /* sin mensaje explicativo (C2) */
    }
}

int sv_integrity_ok(void)
{
    const unsigned char *p = (const unsigned char *)sv_integrity.text_addr;
    unsigned long size = sv_integrity.text_size;
    unsigned long suma = 0;
    for (unsigned long i = 0; i < size; i++) {
        suma += p[i];
    }
    return suma == sv_integrity.text_sum;
}

#else /* L0–L3: sin protecciones. */

void sv_harden_init(void)
{
}

int sv_integrity_ok(void)
{
    return 1;
}

#endif
