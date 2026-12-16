# 8. Conclusiones

- **El hardening encarece el análisis de forma monótona.** La recuperación global cae de
  66/73 celdas en L0 a 25/67 en L5′. Ninguna capa hizo el binario "imposible", pero cada una
  subió el costo y obligó a técnicas más caras.

- **El `strip` es el salto más rentable.** Quitar símbolos y DWARF (L0→L1) es lo que más
  daño hace al atacante con el menor esfuerzo del defensor: Ghidra pasa de 79% a 38% y se
  pierden de golpe funciones (T5) y estructuras (T6).

- **El enlazado estático oculta la pista criptográfica** a las herramientas estáticas (ya no
  hay símbolos importados de libsodium), y el **cifrado de cadenas** (L3) ciega a `strings` y
  a los decompiladores.

- **Lo dinámico supera al cifrado de cadenas.** Lo que `strings` no ve en L3, `gdb` lo
  obtiene dejando correr el binario, que descifra las cadenas en memoria. La ejecución es la
  vía que más resiste el hardening estático.

- **Las protecciones activas son neutralizables por diseño.** El anti-debug por `TracerPid`
  se evade redirigiendo `/proc/self/status`; la integridad es una suma simple recomputable; y
  UPX es estándar (`upx -d`). Son barreras de **costo**, no de **imposibilidad**.

- **La debilidad intencional se confirmó:** al ser la licencia **local**, la descompilación
  del algoritmo permitió un **keygen** que el binario real aceptó, y el **bypass** con `gdb`
  fue reproducible. Una licencia sin servidor no puede evitar esto.

- **Recomendación defensiva:** para un producto real, combinar estas capas eleva el costo,
  pero la única defensa de fondo contra el keygen/bypass es **mover la verificación fuera del
  binario** (servidor/atestación); el resto es disuasión proporcional.
