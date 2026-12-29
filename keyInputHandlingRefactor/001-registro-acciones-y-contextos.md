como: desarrollador de BlindCraft
quiero: definir ActionRegistry en src/core con todos los ActionId y metadatos de rts, quick.triggers y classic, y eliminar las 8 teclas Alt hardcodeadas en KeyboardHook
para: tener una única fuente de verdad portable de todas las acciones del juego y lograr que el hook de Windows sea 100 por ciento agnóstico a los layouts

## contexto

Aunque el commit `69a9993` ya llevó `[rts]` a `KeyMap`, el catálogo sigue viviendo dentro de `Session::rtsBindings()` sin metadatos (`allowedInReplay`, `breaksFollow`), el modo Clásico no tiene acciones registradas, y `KeyboardHook.cpp:181` todavía mantiene 8 letras `Alt` en duro condicionadas a `rts_.load()`.

## enlases de interés

- .tasks/keyInputHandlingRefactor/analisis.md
- .tasks/keyInputHandlingRefactor/decisiones-tecnicas.md
- src/core/KeyMap.h y src/core/KeyMap.cpp
- src/platform/KeyboardHook.h y src/platform/KeyboardHook.cpp
- src/game/KeyBindings.cpp

## criterios de aceptación 

- Existen `src/core/ActionRegistry.h` y `src/core/ActionRegistry.cpp` compilando en `blindcraft_core` sin dependencias de Windows ni BWAPI.
- `ActionId` cubre el 100 por ciento de:
  - `[rts]`: respetando los 131 `configKey` ya publicados por upstream en `keymaps/en.keys`, más los alias activos en `RtsControls.cpp` (`info.repeat2`, `info.previous2`, `settings.volume_up2`, `settings.volume_down2`, `settings.missing_translations`, `workers.all_idle`, `workers.square_all_idle`).
  - `[quick.triggers]`: los 4 disparadores (`layer.actions`, `layer.produce`, `layer.build`, `layer.build_advanced`) con `allowedInReplay = false`.
  - `[classic]`, `[classic.navigate]` y `[classic.select]`: el 100 por ciento de las acciones actuales de `globalKey()`, `navigateKey()` y `selectKey()`.
- Las ~218 órdenes internas de `[quick.actions/produce/build/build_advanced]` permanecen enlazadas por `MenuItem::orderId` + `KeyMap` (sin duplicar BWAPI en `ActionId`).
- Cada entrada declara `id`, `configKey`, `context`, `uiGroup`, `labelLangKey`, `labelArg`, `allowedInReplay`, `breaksFollow` y `showInMenu`.
- Se centraliza `isReservedSystemKey(KeyCombo)` (incluyendo `Ctrl+Shift+F2`, `F10`, `F11`, `F7`, `Escape`, `PrintScreen`, `Alt+Tab`, `Alt+F4`, `Ctrl+Shift+F1`).
- `KeyboardHook` elimina las 8 teclas `Alt` hardcodeadas en `KeyboardHook.cpp:181`, renombra `setExtraAltKeys` / `extraAltKeys_` a `setCapturedAltKeys` / `capturedAltKeys_` y deja de condicionar `Alt` a `rts_.load()`.
- `CMakeLists.txt` agrega `src/core/ActionRegistry.cpp` a `blindcraft_core`.

## potenciales riesgos

- Respetar exactamente los 131 `configKey` existentes de `[rts]` en `keymaps/en.keys` para no romper `keys/<lang>.ini` de usuarios que ya los hayan personalizado.

## extras 

Ninguno.

-----------

Implementado y revisado satisfactoriamente (0 advertencias en g++, clang++ y i686-w64-mingw32-g++; CTest 100% en verde):
- Creados `src/core/ActionRegistry.h` y `src/core/ActionRegistry.cpp`: 256 acciones fijas registradas sin duplicados (`[rts]`: 147 = 140 upstream verbatim + 7 alias activos de `RtsControls.cpp`; `[quick.triggers]`: 4; `[classic]`: 81; `[classic.navigate]`: 18; `[classic.select]`: 6), con metadatos `allowedInReplay`, `breaksFollow`, `showInMenu`, índices O(1) y `isReservedSystemKey()` portable.
- Actualizados `src/platform/KeyboardHook.h` y `src/platform/KeyboardHook.cpp`: eliminadas las 8 teclas `Alt` hardcodeadas, renombrado `setExtraAltKeys`/`extraAltKeys_` a `setCapturedAltKeys`/`capturedAltKeys_` (con inicialización explícita en constructor y protección `VK_TAB`/`VK_F4`) y quitada la restricción `rts_.load()` en la rama `Alt`.
- Actualizado `src/game/KeyBindings.cpp` (llamada a `setCapturedAltKeys`) y `CMakeLists.txt` (`src/core/ActionRegistry.cpp` añadido a `blindcraft_core`).

-------

estado: done
