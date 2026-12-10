# TRABAJO FINAL

**Universidad Nacional de San Agustín de Arequipa**
Escuela Profesional de Ciencia de la Computación
Curso: Tópicos en Ciberseguridad

> Transcripción fiel de `Trabajo Final ALT.pdf` (2 páginas).

---

## 1. Descripción

Como parte del trabajo final del curso de Ciberseguridad, los estudiantes deberán desarrollar una aplicación sencilla en un lenguaje de programación y posteriormente someter el archivo ejecutable generado a un proceso de análisis mediante herramientas de ingeniería inversa disponibles en Kali Linux.

El objetivo del trabajo es evaluar las capacidades de las herramientas de ingeniería inversa para analizar ejecutables, identificar su estructura, reconocer funcionalidades implementadas y recuperar información relacionada con el funcionamiento interno de una aplicación. Para ello, deberán tener en consideración:

- El trabajo podrá realizarse en grupos de hasta 5 personas.
- Cada grupo deberá desarrollar una aplicación propia en un lenguaje de programación de su elección (C, C++, Java, Python, Go, Rust u otro). La aplicación deberá contar con funcionalidades suficientes para permitir un análisis interesante mediante técnicas de ingeniería inversa. (Pueden usar herramientas de IA para generar la aplicación).
- La aplicación deberá implementar, como mínimo, **tres funcionalidades identificables**. Por ejemplo: operaciones matemáticas, validación de usuarios, manejo de contraseñas ficticias, procesamiento de archivos, almacenamiento de información o comunicación entre módulos. Deberán generar el archivo ejecutable correspondiente.
- El análisis deberá realizarse **principalmente sobre el ejecutable**, sin recurrir inicialmente al código fuente. El código fuente original podrá utilizarse posteriormente como referencia para contrastar los resultados obtenidos.
- Se deberá evaluar qué información es posible recuperar del ejecutable: cadenas de texto, bibliotecas utilizadas, funciones, estructuras, flujo de ejecución, posibles algoritmos implementados, información de depuración y otros elementos que permitan comprender su funcionamiento.
- Deberán comparar los resultados obtenidos por las diferentes herramientas, identificando cuáles permiten recuperar mayor información, cuáles presentan limitaciones y qué aspectos del programa no pudieron ser identificados.
- Una vez finalizado el análisis, deberán contrastar los resultados obtenidos mediante ingeniería inversa con el código fuente original, identificando qué información pudo recuperarse, qué información se perdió y qué tan efectivo fue el proceso.
- Realice **capturas de pantalla** que demuestren los procedimientos realizados, las herramientas empleadas y los resultados obtenidos.

### Herramientas recomendadas (Kali Linux)

- **Ghidra**: análisis de ejecutables, desensamblado y descompilación.
- **GDB**: depuración y análisis del comportamiento de programas durante su ejecución.
- **Radare2**: análisis de archivos binarios, funciones, instrucciones y flujo de ejecución.
- **Strings**: identificación de cadenas de texto presentes en los ejecutables.
- **Binwalk**: identificación y análisis de estructuras y componentes presentes en archivos binarios.
- **Readelf / Objdump**: inspección de estructuras, secciones, símbolos e instrucciones de archivos ejecutables.

La selección de herramientas dependerá del lenguaje utilizado y del formato del ejecutable generado.

### Aspectos mínimos del análisis

- *Identificación del ejecutable*: formato, arquitectura, bibliotecas y dependencias utilizadas.
- *Análisis de cadenas de texto*: identificación de mensajes, rutas, nombres de funciones y posibles datos sensibles incorporados en el ejecutable.
- *Análisis de funciones*: identificación de funciones implementadas y su posible propósito.
- *Desensamblado y descompilación*: evaluación de la capacidad de las herramientas para reconstruir instrucciones y representar el funcionamiento del programa.
- *Análisis del flujo de ejecución*: identificación de las principales operaciones y decisiones que realiza la aplicación.
- *Análisis dinámico*: observación del comportamiento del programa durante su ejecución mediante herramientas de depuración (**opcional**).
- *Evaluación de limitaciones*: identificación de información que no pudo recuperarse o que fue interpretada incorrectamente por las herramientas.

Finalmente, indicar qué dificultades encontraron y cuáles fueron las principales limitaciones del proceso de ingeniería inversa.

---

## 2. Entregables

1. Elaborar un **documento PDF** que contenga las secciones:
   - Introducción breve del objetivo del trabajo.
   - Descripción de la aplicación desarrollada: lenguaje de programación utilizado, funcionalidades implementadas, características principales y descripción general de su funcionamiento.
   - Metodología y herramientas empleadas, con la descripción de los procedimientos realizados para analizar el ejecutable y las herramientas utilizadas, justificando su selección.
   - Resultados del análisis de ingeniería inversa, presentando los resultados obtenidos mediante cada herramienta, incluyendo capturas de pantalla y descripción de la información recuperada.
   - Fortalezas y debilidades de las herramientas utilizadas.
   - Comparación del código fuente original con los resultados obtenidos mediante ingeniería inversa. Se deberá identificar qué información pudo recuperarse y qué información no fue posible reconstruir.
   - Dificultades encontradas en caso de que los resultados no fueran los esperados. En caso de que algún procedimiento no haya producido resultados satisfactorios, deberá reportarse igualmente.
   - Conclusiones.
   - Referencias: documentación, manuales, tutoriales, vídeos y otras fuentes consultadas durante el desarrollo del trabajo.
2. Presentar el documento en la Tarea asignada dentro del plazo indicado; pasada la fecha de entrega no serán considerados los trabajos atrasados.
3. Tenga en cuenta que los resultados que espera obtener no siempre serán los deseados; reporte siempre hasta donde fue posible el uso de las herramientas.
4. Realizar una **breve presentación de unos 10 minutos como máximo** para la exposición final, en la cual deben estar presentes todos los miembros del equipo. Si algún integrante no asiste a la presentación se considerará como abandono del curso.

**TODO TRABAJO TIENE QUE SER REALIZADO EN GRUPO, NO SE ACEPTARÁN TRABAJOS INDIVIDUALES (ABANDONO).**
