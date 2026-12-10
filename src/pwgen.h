/* Generador de contraseñas (contrato C2). */
#ifndef SV_PWGEN_H
#define SV_PWGEN_H

#include <stddef.h>

#include "sv_common.h"

#define SV_PW_LOWER   0x1u
#define SV_PW_UPPER   0x2u
#define SV_PW_DIGIT   0x4u
#define SV_PW_SYMBOL  0x8u
#define SV_PW_ALL     0xFu
#define SV_PW_SYMBOLS "!#$%&()*+,-./:;<=>?@[]^_{}~"   /* alfabeto exacto de símbolos */

/* len en [8, SV_PASS_MAX-1]; out con capacidad >= len+1. flags == 0 o con bits fuera de
   SV_PW_ALL → SV_ERR_ARG. Algoritmo: un carácter de cada clase pedida, el resto del alfabeto
   unión, y mezcla Fisher-Yates; todo con randombytes_uniform (sin sesgo). */
sv_status sv_pwgen(char *out, size_t len, unsigned flags);

#endif /* SV_PWGEN_H */
