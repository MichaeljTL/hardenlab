/* Protecciones de L4+ (contrato C2). */
#ifndef SV_HARDEN_H
#define SV_HARDEN_H

void sv_harden_init(void);   /* anti-debug; con SV_LEVEL < 4 es una función vacía */
int  sv_integrity_ok(void);  /* 1 si el checksum de .text coincide; con SV_LEVEL < 4 siempre 1 */

#endif /* SV_HARDEN_H */
