Como: jugador que alterna lectura y escritura en la sala

quiero: que los atajos de historial no consuman teclas de edición ni pierdan la posición por una superposición temporal

para: poder retomar la conversación sin sobrescribir el borrador

## contexto

Explore encontró que capturar Enter/Espacio en la lista interfería con el foco nativo, que un modificador podía descartar un gesto anterior y que una lectura fallida u otro diálogo al frente podía borrar la posición.

## links de interés

- [016 — Historial](016-historial-del-chat-del-lobby.md)

## criterios de aceptación

- Mantener Enter/Espacio nativos al cambiar rápidamente desde la lista.
- Conservar los gestos frescos anteriores a Shift+Tab, invalidar repeticiones obsoletas y descartar historial encolado que pertenezca a otra pantalla.
- Conservar el cursor al fallar la lectura de la tabla de filas o aparecer temporalmente otro diálogo en la misma sala.

## dependencias

- 016.

-----------

## reporte de avance

- La lista captura solo Arriba/Abajo, además de la navegación y ayuda habituales. La generación de foco del historial es independiente de la invalidación de repeticiones por modificadores. Se conserva el cursor durante una superposición de la sala o un fallo de lectura de punteros.
- La prueba de Win32 cubre Tab seguido de Enter/Espacio, RePág seguido de Shift+Tab, repetición y descarte al entrar en partida. GCC, Clang, MinGW y Win32 pasaron la revalidación.
- Explore repitió la revisión con los ajustes aplicados y no encontró defectos que bloqueen el uso normal de la sala.
- El usuario aceptó el historial tras probar el chat real el 1 de enero de 2027. No se informó una prueba manual separada de superposición temporal.

-------

estado: done