Como: jugador que usa el chat de una sala multijugador

quiero: recorrer el historial con flechas desde la lista o con RePág y AvPág desde el campo de escritura

para: releer mensajes sin salir del chat ni perder el borrador

## contexto

StarCraft añade filas al historial, pero sus flechas no cambian la selección que usa el lector. El recurso `rez\gluChat.bin` confirma los índices `10` (campo de texto) y `11` (lista) del diálogo `Chat` de la sala ya creada.

## links de interés

- [014 — Foco de edición](014-foco-de-campos-editables.md)

## criterios de aceptación

- Arriba/Abajo recorren las filas disponibles desde la lista. RePág/AvPág las recorren desde el campo de escritura sin modificar el borrador ni quitarle el foco.
- Se pueden leer los extremos del historial, incluso cuando llegan filas nuevas; una lista vacía se anuncia sin error.
- No se alteran las demás listas, el chat en partida ni las teclas de escritura. No se guardan mensajes en archivos.
- Cubrir el cursor y el enrutamiento con pruebas y dejar una comprobación manual en la sala real.

## dependencias

- 012 y 014.

-----------

## reporte de avance

- La sala usa un cursor de lectura separado de la selección nativa. El historial abarca únicamente las filas que conserva StarCraft; un mensaje largo puede ocupar varias filas.
- El ejecutable confirma el orden: `AddItemToListing` añade al final del conteo actual y la rutina de chat recorta desde el índice cero. La lectura no hace clic sobre la lista ni cambia el foco nativo. Cuando el cursor está en la última fila, sigue la más reciente; mientras se consultan filas anteriores, conserva la posición si siguen presentes.
- GCC y Clang pasaron CTest, MinGW x86 pasó sintaxis estricta y MSVC Win32 Release pasó CTest 2/2. Revisión independiente y ajustes de su ronda en 017.
- Pasada final del 1 de enero de 2027: el usuario probó el chat en StarCraft y confirmó que funciona bien. Los casos de lista vacía, límites y transición fuera de la sala tienen cobertura automatizada; no se informaron como pruebas manuales separadas.

-------

estado: done