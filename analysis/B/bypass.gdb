# Demostración reproducible de T10 (bypass de licencia) sobre secvault-B.
# Fuerza que sv_license_check devuelva SV_OK(0): una clave inválida es aceptada.
#
# Preparación:
#   printf 'master123\n' > pw.txt
#   printf 'master123\n' | ./secvault-B --password-stdin init /tmp/v.svlt
# Ejecución:
#   gdb -q -batch -x bypass.gdb ./secvault-B
# Resultado esperado en stdout:
#   Licencia Premium activada
#
# Alternativa sin gdb (binario parcheado): en el offset de archivo 0x2a41 de secvault-B,
# reemplazar el prólogo de sv_license_check (55 48 89 e5) por `xor eax,eax; ret` (31 c0 c3),
# y ejecutar `./secvault-B activate /tmp/v.svlt <clave-mala>` -> "Licencia Premium activada".

set confirm off
set pagination off
break sv_license_check
commands
  silent
  return (int)0
  continue
end
run --password-stdin activate /tmp/v.svlt AAAA-BBBB-CCCC-DDDD < pw.txt
quit
