como: jugador en una sala de espera multijugador de StarCraft
quiero: poder alternar con una tecla dedicada entre el modo navegación de sala y el modo chat, pudiendo escribir y enviar varios mensajes seguidos con Enter y leer el historial de la sala con PageUp y PageDown
para: conversar cómodamente con otros jugadores en el lobby sin que escribir interfiera con la configuración de razas, equipos ni el inicio de partida

## contexto

En la pantalla `Chat` (`Screen::Lobby`), StarCraft mantiene el cuadro de escritura de chat listo para recibir letras y `Enter` para enviar mensajes. Eso entra en conflicto con la navegación por teclado de BlindCraft para configurar espacios de jugadores, razas, computadoras y botones. Se necesita un modo chat explícito, natural y reversible que además permita consultar el historial de mensajes recibidos.

## enlases de interés

- .tasks/nativeMenusCliLauncherAndUpdater/analisis.md
- .tasks/nativeMenusCliLauncherAndUpdater/decisiones-tecnicas.md
- .tasks/nativeMenusCliLauncherAndUpdater/001-pulido-pantallas-multijugador-y-menus-nativos.md
- src/game/MenuReader.h y src/game/MenuReader.cpp
- src/platform/KeyboardHook.h y src/platform/KeyboardHook.cpp
- tests/test_keyboard_hook.cpp

## criterios de aceptación 

- En la sala multijugador (`Screen::Lobby` / diálogo `Chat`), `MenuReader` inicia en modo navegación de sala y permite alternar al modo chat con `F7` (anunciando por voz al entrar y salir del modo chat).
- En modo navegación de sala:
  - Flechas, `Tab`/`Shift+Tab`, `Enter` y `Space` operan los controles de la sala (espacios, razas, equipos, Iniciar partida, Cancelar) sin escribir letras accidentales en el cuadro de chat.
- En modo chat de sala (`StarCraftKeys::LobbyChat` en `KeyboardHook`):
  - `MenuReader` enfoca automáticamente el cuadro `Edit` del chat en StarCraft.
  - Todas las teclas de escritura, `Backspace` y `Enter` pasan directamente a StarCraft, manteniendo el modo chat abierto tras enviar un mensaje para poder seguir chateando sin reactivarlo cada vez.
  - `PageUp` y `PageDown` son interceptados por `KeyboardHook` y enviados a `MenuReader` para recorrer el historial de mensajes de la sala línea por línea en voz alta (con sonidos de tope/movimiento) sin sacar el foco del cuadro de texto ni borrar lo escrito.
  - Pulsar `F7` nuevamente o `Escape` sale del modo chat y devuelve al usuario al último control que tenía enfocado en la sala (sin cerrar la sala al pulsar `Escape` dentro del modo chat).
- En ambos modos, cualquier mensaje nuevo que llegue al historial de la sala se detecta en `MenuReader::update()` y se anuncia automáticamente en cola (`interrupt = false`) sin cortar la interacción activa.
- Al salir de la pantalla `Chat` o iniciar la partida, el modo chat de sala se desactiva automáticamente para que el teclado nunca quede atrapado.
- Se agregan pruebas unitarias en `tests/test_keyboard_hook.cpp` para `StarCraftKeys::LobbyChat` (`F7`, `Escape`, `PageUp`, `PageDown`, letras, `Enter`, `Alt+Tab`, `Alt+F4`).

## potenciales riesgos

- Si StarCraft vacía o desplaza circularmente la lista de historial del chat al llegar al límite de líneas, el detector de líneas nuevas en `MenuReader` debe comparar por sufijo/desplazamiento (similar al historial de pantalla en partida) para no releer todo el chat viejo ni perder mensajes repetidos.

## extras 

Ninguno.

-----------

Pendiente de revisión por sandl.

-------

estado: backlog
