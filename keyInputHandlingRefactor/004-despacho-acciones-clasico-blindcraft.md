como: jugador en modo Clásico (BlindCraft)
quiero: que todas las teclas de los modos Navegación, Selección y acciones globales del layout Clásico se resuelvan directamente desde KeyMap a ActionId
para: eliminar el escaneo en duro en Session.cpp, eliminar la duplicación con Sound RTS mediante executeCommonAction() y habilitar la personalización completa del modo Clásico

## contexto

El commit `69a9993` dejó el modo Clásico 100 por ciento intacto en el esquema antiguo: `Session::globalKey()`, `navigateKey()` y `selectKey()` (~215 líneas en `src/game/Session.cpp`) escanean códigos `vk` en duro, duplican la lógica de volumen, velocidad, pausa, voz, idioma, sonidos y traducciones faltantes respecto a `RtsControls.cpp`, y usan un `switch (k.vk)` hardcodeado para replays (`Session.cpp:187-194`).

## enlases de interés

- src/game/Session.h y src/game/Session.cpp
- src/core/ActionRegistry.h
- .tasks/keyInputHandlingRefactor/decisiones-tecnicas.md

## criterios de aceptación 

- Se reemplazan `globalKey()`, `navigateKey()` y `selectKey()` por resolución en `keys_` (`"classic.select"` o `"classic.navigate"` según `mode_`, y luego `"classic"`) y despacho mediante `executeClassicAction(ActionId)` y `executeCommonAction(ActionId)`.
- En replays/observador, el filtrado usa `meta.allowedInReplay` de `ActionRegistry`, eliminando el `switch (k.vk)` hardcodeado de `Session.cpp:187-194`.
- Se elimina toda la duplicación de volumen, velocidad, pausa, voz, idioma, sonidos y traducciones faltantes entre Clásico y Sound RTS.
- Se conservan intactos todos los comportamientos por defecto de Clásico: `Escape` contextual (salir de `Mode::Select` o callar voz), `Enter` (menú acciones) vs `Ctrl+Enter` (pausa), comandos `A/M/S/P/G/D` normales y con `Shift` para encolar, grupos `0..9`, bookmarks `T/Y/U`, filtros, flechas normales/rápidas/salto y selección por categorías.

## potenciales riesgos

- En modo Clásico, las teclas de dirección `Up/Down/Left/Right` tienen significados distintos en `Mode::Navigate` y `Mode::Select`; tener dos contextos separados (`[classic.navigate]` y `[classic.select]`) evita cualquier colisión y permite personalizarlos de forma independiente.

## extras 

Ninguno.

-----------

Avance completado y verificado por revisión del coordinador:
- `src/game/Session.h` y `src/game/Session.cpp`: se eliminaron por completo `globalKey()`, `navigateKey()`, `selectKey()`, el atajo temporal `VK_PAUSE` en `onKey()` y el `switch (k.vk)` hardcodeado de modo replay/observador.
- Se agregó `Session::classicKey(const KeyEvent&)` que atiende `VK_ESCAPE` contextualmente, resuelve el evento en cascada contra `{[classic.select]|[classic.navigate], [classic]}` mediante `resolveAction()`, valida permisos de replay/observador de forma declarativa con `ActionInfo::allowedInReplay`, y delega primero en `executeCommonAction(ActionId)` (14 acciones compartidas) y luego en `executeClassicAction(ActionId)` (91 acciones propias de Clásico; 105/105 cubiertas).
- Se eliminó toda la duplicación de volumen, velocidad, pausa, voz, idioma, sonidos, historial de voz y traducciones faltantes respecto a Sound RTS.
- Se verificó preservación exacta del comportamiento por defecto de Clásico (flechas con filtro vs paso de 1 casilla, paso rápido de 8 casillas, salto con Ctrl, selección por categorías y mensaje `NO_UNITS_AVAILABLE`, grupos 0..9, marcadores 1..3, comandos directos y encolados con Shift).
- Pruebas nativas (`ctest --test-dir build-tests`) aprobadas al 100 por ciento.

-------

estado: done
