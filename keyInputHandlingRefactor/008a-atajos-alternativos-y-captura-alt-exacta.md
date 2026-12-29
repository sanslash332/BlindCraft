como: jugador de BlindCraft
quiero: que `Shift+S` y `Alt+S` ejecuten la misma acción y que el hook distinga las combinaciones con Alt por todos sus modificadores
para: recuperar la selección mixta de Sound RTS sin bloquear atajos que no haya asignado a BlindCraft

## contexto

Esta revisión es 008a. La decisión histórica de no cambiar Pausa fue sustituida por 008b; véase también la comprobación final en 009.

La migración al registro conservó `Shift+S` pero omitió `Alt+S` para seleccionar los trabajadores y soldados de la casilla. Además, el hook solo comprobaba la tecla virtual, así que asignar `Ctrl+Alt+Q` bastaba para que también consumiera `Alt+Q`. No se cambia la prioridad de `Pause` mientras una capa rápida esté abierta, por decisión del usuario.

## enlases de interés

- [Decisiones técnicas](decisiones-tecnicas.md)
- [Atajos y edición](../../docs/KEYS.md)

## criterios de aceptación

- `Shift+S` y `Alt+S` resuelven por defecto el mismo `ActionId`, sin duplicar el manejador.
- Una acción puede tener varias combinaciones en una lista separada por comas. Guardar, cargar y reasignar no elimina los otros atajos inadvertidamente; una línea de usuario reemplaza explícitamente la lista completa.
- El hook comprueba Ctrl y Shift además de Alt, tanto para Sound RTS como para Clásico, y deja pasar las combinaciones Alt no asignadas.
- Pasan las pruebas de núcleo portables y de Windows y el análisis estricto del núcleo y del hook.

-----------

- `src/core/KeyCombo.h`, `src/core/KeyMap.h`, `src/core/KeyMap.cpp` y `keymaps/en.keys`: listas ordenadas de teclas, persistencia compatible con una sola tecla y máscaras de Alt exactas. `units.square_both` tiene los dos atajos en la misma entrada.
- `src/platform/KeyboardHook.h` y `src/platform/KeyboardHook.cpp`: captura exacta por modificadores en ambos esquemas; se mantienen las exclusiones de `Alt+Tab` y `Alt+F4`.
- `src/game/Session.cpp`, `src/game/Session.h`, `src/game/KeyBindings.cpp` y `src/game/QuickCommands.cpp`: desempate en favor de asignaciones posteriores del mismo contexto fijo; el editor muestra y reasigna cada atajo como una fila, y la ayuda de capas enumera todas las combinaciones.
- `docs/KEYS.md` y `tests/test_core.cpp`: documentado el formato y comprobadas resolución, paridad, colisiones, reasignación, persistencia y máscaras de los dos layouts. Pasaron 1766 comprobaciones en Linux, CTest en Windows Release x86 y el análisis estricto con GCC, Clang y MinGW. Revisión independiente sin bloqueantes. No se hizo prueba manual dentro de Brood War.
- La activación del editor en Clásico y la captura en él de combinaciones Alt nuevas siguen fuera de esta corrección.

-------

estado: done