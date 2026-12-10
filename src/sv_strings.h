/* Acceso a las cadenas de strings.def (contrato C4). */
#ifndef SV_STRINGS_H
#define SV_STRINGS_H

#define SV_S(id, s) id,
typedef enum {
#include "strings.def"
    SV_STR_COUNT
} sv_str_id;
#undef SV_S

/* L0–L2: literal plano; L3+: descifrado en tiempo de ejecución (issue #11).
   El puntero es válido hasta que termina el programa. Se usa siempre como argumento de un
   formato ("%s"), nunca como formato. Un id fuera de rango devuelve "". */
const char *SV_STR(sv_str_id id);

#endif /* SV_STRINGS_H */
