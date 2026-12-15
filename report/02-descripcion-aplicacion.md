# 2. Descripción de la aplicación

**SecVault** es un gestor de contraseñas de consola escrito en **C (C11)**, enlazado contra
**libsodium** para toda la criptografía. Guarda las credenciales en un único archivo de
bóveda cifrado (`.svlt`) protegido por una contraseña maestra.

## Funcionalidades (interfaz de línea de comandos)

Se invoca como `secvault [--password-stdin] <comando> [argumentos]`, con **ocho comandos**:

| Comando | Función |
| --- | --- |
| `init` | Crea una bóveda nueva protegida por la contraseña maestra |
| `add` | Agrega una entrada (sitio, usuario, contraseña; opción `--gen` para generarla) |
| `get` | Recupera la contraseña de un sitio |
| `list` | Lista las entradas (sitio, usuario, fecha) |
| `rm` | Elimina una entrada |
| `gen` | Genera una contraseña aleatoria |
| `activate` | Activa la licencia Premium con una clave |
| `--version` | Muestra la versión |

La opción global `--password-stdin` lee los secretos desde la entrada estándar (una línea
por secreto), en lugar del TTY.

## Características principales

- **Derivación de clave (KDF):** `crypto_pwhash` de libsodium, algoritmo **Argon2id**, a
  partir de la contraseña maestra y una sal.
- **Cifrado de la bóveda:** AEAD **XChaCha20-Poly1305**
  (`crypto_aead_xchacha20poly1305_ietf`), que cifra y autentica el contenido.
- **Formato de archivo:** magic `SVLT` seguido de los metadatos y el cuerpo cifrado.
- **Estructuras en memoria:** `sv_vault` (contador, bandera `premium` y arreglo de
  `sv_entry`) y `sv_entry` (sitio, usuario, contraseña, fecha de creación).
- **Licencia Premium:** sin servidor. En modo gratuito la bóveda admite hasta 10 entradas;
  con Premium, hasta 128. La licencia se valida **localmente**.

## Funcionamiento general y debilidad intencional

El usuario crea la bóveda con `init`, agrega credenciales con `add` y las consulta con
`get`/`list`. La contraseña maestra nunca se guarda: se usa para derivar la clave con
Argon2id en cada ejecución. Como la validación de licencia es **enteramente local** (no hay
servidor que la verifique), **un keygen es inevitable** una vez recuperado el algoritmo:
ésta es la debilidad intencional central del laboratorio, y su recuperación es uno de los
objetivos del análisis (§6).
