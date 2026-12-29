como: jugador de BlindCraft en modo Sound RTS
quiero: poder recorrer en orden inverso (con Shift) todos los ciclos de selección de edificios, unidades en el mapa, trabajadores inactivos y objetivos útiles
para: restaurar al 100 por ciento las combinaciones inversas que existían antes del refactor en RtsControls.cpp

## contexto

En `69a9993:src/game/RtsControls.cpp`, el modificador `Shift` invertía el sentido (`dir = -1`) de todos los ciclos `controlOne()` y `cycleTarget()`, pero la tabla previa `rtsBindings()` de upstream solo declaraba las variantes inversas de `Q` en casilla, `E`, `Tab` y `R..P`, omitiendo:
- `Shift+W` (edificios de producción, hacia atrás)
- `Alt+Shift+W` (edificios de producción inactivos, hacia atrás)
- `Ctrl+Shift+W` (todos los edificios, hacia atrás)
- `Ctrl+Shift+Q` (tus unidades en el mapa, hacia atrás)
- `Alt+Shift+E` y `Shift+Apostrophe` (trabajadores inactivos, hacia atrás)
- `Ctrl+Shift+Tab` (enemigo o recurso anterior en la casilla)

## enlases de interés

- src/core/ActionRegistry.h y src/core/ActionRegistry.cpp
- src/core/KeyMap.cpp y keymaps/en.keys
- src/game/RtsControls.cpp
- lang/*.lang (13 idiomas)
- tests/test_core.cpp

## criterios de aceptación 

- Se registran las 6 acciones inversas faltantes en `ActionRegistry`, `KeyMap::loadDefaults()`, `keymaps/en.keys` y `RtsControls.cpp`:
  - `target.useful_prev = Ctrl+Shift+Tab` (`RtsTargetUsefulPrev`, `breaksFollow = true`, `allowedInReplay = true`)
  - `units.map_back = Ctrl+Shift+Q` (`RtsUnitsMapBack`, `allowedInReplay = true`)
  - `buildings.production_back = Shift+W` (`RtsBuildingsProductionBack`, `allowedInReplay = true`)
  - `buildings.idle_back = Alt+Shift+W` (`RtsBuildingsIdleBack`, `allowedInReplay = true`)
  - `buildings.all_back = Ctrl+Shift+W` (`RtsBuildingsAllBack`, `allowedInReplay = true`)
  - `workers.idle_back = Alt+Shift+E, Shift+Apostrophe` (`RtsWorkersIdleBack`, `allowedInReplay = true`)
- Se añaden las 6 claves `KB_*` nuevas (`KB_TARGET_USEFUL_PREV`, `KB_Q_MAP_BACK`, `KB_W_BACK`, `KB_W_IDLE_BACK`, `KB_W_ALL_BACK`, `KB_E_IDLE_BACK`) en los 13 archivos `lang/*.lang`.
- `ActionRegistry` pasa a 254 acciones (`[rts]`: 149) y `en.keys` / `loadDefaults()` mantienen paridad exacta 1 a 1 (472 entradas) con 0 colisiones en los 13 idiomas y sin teclas reservadas.
- Pasan `ctest --test-dir build-tests`, `test_core` y linting estricto (`g++`, `clang++`) con 0 advertencias y 0 fallos.

## potenciales riesgos

- Verificar que `Alt+Shift+W`, `Alt+Shift+E`, `Ctrl+Shift+W`, `Ctrl+Shift+Q`, `Ctrl+Shift+Tab`, `Shift+W` y `Shift+Apostrophe` no colisionen con ninguna acción de `[rts]` ni `[quick.triggers]`.

## extras 

Ninguno.

-----------

Implementado y verificado (`4462 checks, 0 failures`, 0 advertencias en `g++` y `clang++`, 0 colisiones en los 13 idiomas):
- `src/core/ActionRegistry.h` y `src/core/ActionRegistry.cpp`: añadidas las 6 acciones inversas (`RtsTargetUsefulPrev`, `RtsUnitsMapBack`, `RtsBuildingsProductionBack`, `RtsBuildingsIdleBack`, `RtsBuildingsAllBack`, `RtsWorkersIdleBack`). Total: 254 acciones fijas (`[rts]`: 149).
- `src/core/KeyMap.cpp` y `keymaps/en.keys`: añadidas `target.useful_prev = Ctrl+Shift+Tab`, `units.map_back = Ctrl+Shift+Q`, `buildings.production_back = Shift+W`, `buildings.idle_back = Alt+Shift+W`, `buildings.all_back = Ctrl+Shift+W` y `workers.idle_back = Alt+Shift+E, Shift+Apostrophe` (472 entradas en paridad exacta 1 a 1).
- `src/game/RtsControls.cpp`: despachados los 6 nuevos `ActionId` llamando a `cycleTarget(-1, true)` y `controlOne(-1, ...)`.
- `lang/*.lang` (13 archivos): añadidas las 6 claves `KB_TARGET_USEFUL_PREV`, `KB_Q_MAP_BACK`, `KB_W_BACK`, `KB_W_IDLE_BACK`, `KB_W_ALL_BACK` y `KB_E_IDLE_BACK` (+6 líneas por archivo).
- `tests/test_core.cpp`: actualizados conteos (254 / 149) y verificadas las 6 acciones y sus 6 claves `KB_*` en los 13 idiomas.

-------

estado: done