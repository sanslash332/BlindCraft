como: usuario de teclado en los menús nativos de StarCraft
quiero: que KeyboardHook distinga los menús desplegables (Combo) de las listas y cuadros de texto, y entregue las teclas de navegación correspondientes a MenuReader sin filtrarlas a StarCraft
para: que al enfocar un desplegable en la pantalla de creación de partida las flechas y Enter nunca se escapen hacia la lista de mapas ni activen el botón OK por accidente

## contexto

En `src/platform/KeyboardHook.h` y `src/platform/KeyboardHook.cpp`, `StarCraftKeys` solo tiene tres estados (`None`, `Buttons`, `Typing`), y `screenKey()` no contempla `Left`, `Right` ni `Escape`. Cuando `MenuReader` enfoca un `Combo`, `wantedKeys()` devolvía `Typing`, haciendo que `KeyboardHook` enviara `Up`, `Down`, `Home`, `End`, `Return` y `Space` directamente a StarCraft (donde movían la lista de mapas o iniciaban la partida).

## enlases de interés

- .tasks/fixCustomGameCreationFromTheLauncher/analisis.md
- .tasks/fixCustomGameCreationFromTheLauncher/decisiones-tecnicas.md
- src/platform/KeyboardHook.h y src/platform/KeyboardHook.cpp
- tests/test_keyboard_hook.cpp

## criterios de aceptación 

- Se extiende `StarCraftKeys` en `src/platform/KeyboardHook.h` para soportar explícitamente la navegación de desplegables (`Combo` y, si aplica según el esquema elegido, `ComboOpen` para cancelar con `Escape` sin cerrar el diálogo padre).
- En `src/platform/KeyboardHook.cpp` (`screenKey()`):
  - En modo `Combo`, se interceptan y despachan a `MenuReader`: `Up`, `Down`, `Left`, `Right`, `Home`, `End`, `Return`, `Space`, `Tab` (con o sin `Shift`), `F1` y `F2` (sin `Ctrl` ni `Alt`).
  - Si el desplegable está abierto (`ComboOpen`), también se intercepta `Escape` (sin modificadores) para cerrar/cancelar solo el desplegable sin abandonar la pantalla `Create`.
  - En modo `Typing`, se mantiene estrictamente `Tab`, `F1` y `F2` (reservado únicamente para `Type::Edit` y `Type::List` enfocados).
  - No se rompe ninguna tecla global o de seguridad: `Alt+Tab`, `Alt+F4`, `F9` en menús, `F11` (passthrough en partida), `Ctrl+Shift+F2` (reporte de errores en partida), y expiración automática tras `kScreenGoneMs` (700 ms) para que nunca quede el teclado atrapado.
- Se agregan pruebas unitarias en `tests/test_keyboard_hook.cpp` verificando el enrutamiento exacto en `Buttons`, `Combo`, `ComboOpen` (si aplica) y `Typing`, tanto fuera como dentro de una partida, incluyendo interacción con `F11` y combinaciones con modificadores.

## potenciales riesgos

- Dejar `Escape` interceptado cuando no hay desplegable abierto impediría volver atrás en los menús de StarCraft; `Escape` solo puede interceptarse en estado explícito de desplegable abierto y jamás en `Buttons` ni `Typing`.

## extras 

Ninguno.

-----------

Pendiente de revisión por sandl antes de iniciar implementación.

-------

estado: backlog
