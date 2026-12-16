# 1. Introducción

Este trabajo documenta un ejercicio de **ingeniería inversa de caja gris** sobre
**SecVault**, un gestor de contraseñas de línea de comandos escrito en C para este
laboratorio. El objetivo no es sólo "romper" un binario, sino **medir, de forma
reproducible, cuánta información del programa original puede reconstruirse** a partir de
sus ejecutables, y cómo esa capacidad cambia al aplicar distintas técnicas de *hardening*.

Para ello, el mismo programa se compiló en **seis niveles de protección** (L0 a L5′) y cada
binario resultante se publicó con una **etiqueta aleatoria A–F**, de modo que el analista no
sabe de antemano qué nivel le toca. Sobre cada binario se aplicaron **diez herramientas**
de análisis y se puntuó, objetivo por objetivo, qué se logró recuperar. El contraste final
se hace contra el código fuente real (el *ground truth*).

El análisis es **de caja gris**: se conoce la naturaleza del programa (un gestor de
contraseñas con licencia Premium) y existe el código fuente para el contraste posterior,
pero el trabajo con cada binario etiquetado se hizo **a ciegas de su nivel**, como lo haría
un atacante que sólo dispone del ejecutable. Las debilidades del programa —en particular la
**validación de licencia sin servidor**— son **intencionales** y están pensadas para ser
encontradas (ver §2 y §6).
