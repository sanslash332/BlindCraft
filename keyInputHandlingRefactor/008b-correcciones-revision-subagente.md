como: equipo de desarrollo de BlindCraft
quiero: corregir los 2 hallazgos críticos, 7 advertencias y mejoras menores detectados por el subagente revisor independiente en la historia 007
para: garantizar que la captura de combinaciones Alt en el editor funcione en ambos modos, evitar fugas de estado en capturing_, eliminar colisiones cruzadas en Clásico y restaurar 100 por ciento de paridad con docs/KEYS.md

## contexto

Esta revisión es 008b. Su decisión sobre Pausa sustituye a la de 008a: la Pausa de Sound RTS sí cancela una capa rápida activa. La historia 009 hace que se ejecute una sola vez por pulsación.

La revisión independiente con subagente (`research`) sobre el diff completo de la épica `keyInputHandlingRefactor` confirmó portabilidad MSVC C++17 `/W4 /permissive-` y cobertura total de `ActionId`, pero detectó 2 hallazgos críticos, 7 advertencias y 2 detalles menores que deben corregirse antes de cerrar la épica.

## enlases de interés

- src/platform/KeyboardHook.h y src/platform/KeyboardHook.cpp
- src/core/ActionRegistry.h y src/core/ActionRegistry.cpp
- src/core/KeyMap.cpp
- src/game/Session.h, src/game/Session.cpp, src/game/KeyBindings.cpp, src/game/RtsControls.cpp, src/game/QuickCommands.cpp
- keymaps/en.keys, lang/*.lang, docs/KEYS.md, tests/test_core.cpp

## criterios de aceptación 

- **Crítico 1 (`KeyboardHook` durante captura)**: añadir `std::atomic<bool> capturingKey_{false}` y `setCapturingKey(bool)` en `KeyboardHook`, sincronizado mediante un helper `Session::setCapturing(bool)`. Mientras `capturingKey_` sea `true`, `KeyboardHook::handle()` captura cualquier combinación `Alt` excepto `VK_TAB` y `VK_F4`, y omite los disparadores de chat (`VK_F7` en RTS y `Shift+Enter` en Clásico) para que lleguen a `captureKey()`.
- **Crítico 2 (fuga de `capturing_` en `Session::onKey()`)**: mover `if (captureKey(k)) return;` antes del chequeo de `VK_F10` (para que `F10` anuncie `KB_RESERVED` durante captura en vez de abrir el menú de juego dejando `capturing_` activo) y llamar a `setCapturing(false)` en `PassthroughOn`, `ChatStarted`, `setRtsControls()` y `onEnd()`.
- **Advertencia 1 (colisión cruzada al mover acción `[classic]` sobre tecla compartida de submodo)**: al recolocar una acción desplazada `d` hacia `old`, verificar que `old` no esté ya ocupada en ningún contexto de `swapContextsFor(d.first)` (excluyendo el origen y los propios desplazados); si está ocupada en el submodo hermano, pasar `std::nullopt` en lugar de `old` para evitar sombreado silencioso y anunciar `KB_SET_DISPLACED`.
- **Advertencia 2 (locución de múltiples acciones desplazadas)**: cuando un reemplazo/agregado desplaza más de una acción (ej. asignar `Up` en `[classic]` desplazando `[classic.navigate]` y `[classic.select]`), construir una lista combinada y legible de todas las acciones desplazadas para el argumento `{2}` de `KB_SWAPPED` / `KB_SET_DISPLACED`.
- **Advertencia 3 (`Shift+Enter` en modo Clásico)**: rechazar `Shift+Enter` como reservada en `captureKey()` cuando `!rts_`, coherente con el disparador de chat en `KeyboardHook`.
- **Advertencia 4 (`KB_D_ALL_IDLE`)**: corregir la descripción de `KB_D_ALL_IDLE` en los 13 `lang/*.lang` para reflejar fielmente su alcance global en el mapa (`Ctrl+Alt+D` selecciona todos los trabajadores inactivos del mapa, segunda tecla).
- **Advertencia 5 (Pausa durante capa rápida)**: permitir que la tecla de pausa activa cancele la capa rápida y pause inmediatamente en `Session::onKey()` antes de `handleQuickKey(k)`, evitando `QUICK_NO_MATCH` y manteniendo vivo el cierre de `quickLayer_` en `executeCommonAction()`.
- **Advertencia 6 (paridad total con `docs/KEYS.md` en Sound RTS)**: restaurar `order.repeat_queue = Shift+Alt+G` (`RtsOrderRepeatQueue`), `units.all_both = Ctrl+Shift+S, Ctrl+Alt+S` (`RtsUnitsAllBoth`) y las alternativas `Ctrl+F..;` en `kind1..7.map` en `ActionRegistry`, `KeyMap::loadDefaults()`, `keymaps/en.keys`, `RtsControls.cpp` y los 13 `lang/*.lang`.
- **Advertencia 7 (`KeyMap::unbind` defensivo)**: verificar `codeIt != cb.codeToActions.end()` en `KeyMap::unbind()` y deduplicar/filtrar `vk == 0` en `KeyMap::setKeys()`.
- **Menores**: actualizar la nota desactualizada de teclas `Alt` en `docs/KEYS.md:12-13` y `KB_NOTE` en los 13 `lang/*.lang`; quitar `#include <array>` sin uso en `QuickCommands.cpp` y añadir `#include <map>` explícito en `KeyBindings.cpp`.
- `ctest --test-dir build-tests --output-on-failure` y linting estricto (`g++`, `clang++`, `i686-w64-mingw32-g++`) pasan al 100 por ciento con 0 advertencias en los archivos modificados.

## potenciales riesgos

- Al agregar `order.repeat_queue` y `units.all_both` y los alias `Ctrl+F..;`, verificar con `testKeyMapFiles()` que existan cero colisiones en los 13 idiomas y paridad exacta 1 a 1 entre `loadDefaults()` y `keymaps/en.keys`.

## extras 

Ninguno.

-----------

Implementado y verificado por revisión del coordinador (`4308 checks, 0 failures`, 0 advertencias en `g++`, `clang++` y `i686-w64-mingw32-g++`):
- `src/platform/KeyboardHook.h` y `src/platform/KeyboardHook.cpp`: añadido `capturingKey_` (`std::atomic<bool>`) y `setCapturingKey(bool)`. Durante la captura, el hook intercepta cualquier combinación `Alt` salvo `VK_TAB`/`VK_F4` y suspende los disparadores de chat (`VK_F7` en RTS y `Shift+Enter` en Clásico) para que lleguen limpiamente a `captureKey()`.
- `src/game/Session.h`, `src/game/Session.cpp` y `src/game/KeyBindings.cpp`: añadido helper `setCapturing(bool, bool)` llamado en todos los inicios/cierres de captura (`~Session()`, `setRtsControls()`, `onEnd()`, `PassthroughOn`, `ChatStarted`); movido `if (captureKey(k)) return;` antes de `VK_F10`; añadido chequeo de `ActionId::RtsSettingsPause` antes de `handleQuickKey(k)`; rechazado `Shift+Enter` como reservada en modo Clásico durante captura; validación pre-mutación `canMoveToOld` en `captureKey()` para evitar sombreados silenciosos entre submodos Clásico; locución deduplicada de todas las acciones desplazadas en `KB_SWAPPED`/`KB_SET_DISPLACED`; añadido `#include <map>` explícito.
- `src/core/ActionRegistry.h`, `src/core/ActionRegistry.cpp`, `src/core/KeyMap.cpp`, `keymaps/en.keys`, `src/game/RtsControls.cpp`: restaurados `units.all_both` (`Ctrl+Shift+S, Ctrl+Alt+S`), `order.repeat_queue` (`Shift+Alt+G`) y alternativas `Ctrl+F..;` en `kind1..7.map` (total 258 acciones registradas y 476 entradas en `en.keys` / defaults); añadida deduplicación en `KeyMap::setKeys()` y guardia `codeIt != end()` en `KeyMap::unbind()`.
- `src/game/QuickCommands.cpp`: eliminado `#include <array>` sin uso.
- `docs/KEYS.md` y los 13 archivos `lang/*.lang`: corregida la descripción de `KB_D_ALL_IDLE`, añadidas `KB_S_ALL_BOTH` y `KB_REPEAT_ORDER_QUEUE`, y actualizadas `KB_NOTE` y `docs/KEYS.md:12-13` para reflejar la captura dinámica de combinaciones `Alt`.
- `tests/test_core.cpp`: actualizados conteos (258 acciones / 149 en `[rts]`) y añadidas comprobaciones para los atajos restaurados y las guardias defensivas de `KeyMap`.
- Centralización de teclas virtuales en `KeyCombo` (observación de sandl): todas las constantes VK portables (`bc::vkey::*`) y las funciones de clasificación de teclas (`isModifierKey`, `isOsAltReserved`, `isReservedSystemKey`, `isClassicChatKey`) pasaron a vivir exclusivamente en `src/core/KeyCombo.h` y `src/core/KeyCombo.cpp`. `ActionRegistry.h/.cpp` quedó 100 por ciento libre de claves VK y de `KeyCombo.h`. Migrados `KeyboardHook.cpp`, `ConsoleInput.cpp`, `KeyWindow.cpp`, `Session.cpp`, `RtsControls.cpp`, `QuickCommands.cpp`, `KeyBindings.cpp`, `GameMenu.cpp`, `Menu.cpp`, `MenuReader.cpp`, `main.cpp` y `tests/test_core.cpp` (0 ocurrencias de `VK_*`/`kVk*` en todo `src/`; `4325 checks, 0 failures`, 0 advertencias nuevas en `g++`, `clang++` y `i686-w64-mingw32-g++`).

-------

estado: done