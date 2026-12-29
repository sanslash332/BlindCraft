como: equipo de desarrollo de BlindCraft
quiero: validar ActionRegistry, KeyMap, ausencia de colisiones en todos los contextos, linting estricto y revisión independiente con subagente
para: garantizar cero regresiones en Sound RTS, Clásico, Quick Layers y campañas, con portabilidad estricta MSVC C++17

## contexto

Con `ActionRegistry` en `src/core/`, toda la coherencia de los contextos `[rts]`, `[quick.triggers]`, `[quick.*]`, `[classic]`, `[classic.navigate]` y `[classic.select]` puede verificarse automáticamente en Linux con `test_core`, complementado con validación cruzada MinGW 32-bit para `KeyboardHook.cpp` y auditoría de un subagente revisor independiente sobre `src/game/`.

## enlases de interés

- tests/test_core.cpp
- src/core/ActionRegistry.h/.cpp
- src/core/KeyMap.h/.cpp
- src/platform/KeyboardHook.h/.cpp
- .tasks/WORKFLOW_TEMPLATE.md

## criterios de aceptación 

- `tests/test_core.cpp` añade pruebas unitarias para `ActionRegistry` (unicidad de `ActionId` y `(context, configKey)`, `actionById`/`actionByConfigKey`, `isReservedSystemKey`, que toda acción de `ActionRegistry` tenga default válido en `KeyMap::loadDefaults()` y `keymaps/en.keys`, y que no use ninguna tecla reservada).
- `testKeyMapFiles()` valida cero colisiones internas en todos los 13 `keymaps/*.keys` para:
  - `[rts]` + `[quick.triggers]` combinados.
  - `[classic]` + `[classic.navigate]` combinados.
  - `[classic]` + `[classic.select]` combinados.
  - Todas las razas/productores/unidades de `[quick.actions/produce/build/build_advanced]`.
- `testKeyMapBalance()` confirma paridad 100 por ciento entre `KeyMap::loadDefaults()` y `keymaps/en.keys` (0 faltantes, 0 sobrantes) y reporta limpiamente herencia por sección en el resto de `.keys`.
- `ctest --test-dir build-tests --output-on-failure` pasa al 100 por ciento y `testLangBalance()` confirma `missing 0` en los 12 idiomas.
- Linting estricto sin advertencias con `g++` y `clang++` (`-std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion`) sobre `src/core/ActionRegistry.cpp` y `src/core/KeyMap.cpp`, y con `i686-w64-mingw32-g++` sobre `src/platform/KeyboardHook.cpp`.
- Subagente revisor independiente audita todo el diff; si detecta cualquier fallo, se documenta como historia `008-...md`, se corrige y se vuelve a verificar.

## potenciales riesgos

- Los archivos de `src/game/` (`Session.cpp`, `RtsControls.cpp`, `KeyBindings.cpp`, `QuickCommands.cpp`, `GameMenu.cpp`) dependen de BWAPI/Windows y no compilan en Linux; por eso requieren revisión exhaustiva de firmas, includes y casos borde por el subagente revisor.

## extras 

Al finalizar la épica, todas las historias en `.tasks/keyInputHandlingRefactor/` deben quedar con sus notas de archivos modificados y estado `done`.

-----------

Completado y verificado (tras iteración de correcciones registrada en Historia 008):
- `tests/test_core.cpp`: añadida la prueba integral `testActionRegistry()` verificando las 258 acciones registradas (149 `[rts]`, 4 `[quick.triggers]`, 81 `[classic]`, 18 `[classic.navigate]`, 6 `[classic.select]`), unicidad de `ActionId` y `(context, configKey)`, búsqueda insensible a mayúsculas/minúsculas, contrato completo de `isReservedSystemKey()`, metadatos `allowedInReplay` y `breaksFollow`, integridad de todas las claves de idioma y placeholders contra `lang/en.lang` y los 13 `lang/*.lang`, más pruebas defensivas de `KeyMap::setKeys`/`unbind` y alternativas `kind1..7.map`.
- `ctest --test-dir build-tests --output-on-failure` y `./build-tests/test_core`: `4308 checks, 0 failures`, paridad exacta 1 a 1 de `en.keys` con los 476 defaults internos, cero colisiones en los 13 idiomas para `[rts]+[quick.triggers]`, `[classic]+[classic.navigate]`, `[classic]+[classic.select]` y todas las subcapas rápidas, y 0 claves `KB_*` faltantes en los 13 archivos `.lang` (solo permanecen las 38 claves previas de `campaign-menus` ajenas a esta épica).
- Linting estricto (`-std=c++17 -Isrc -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -fsyntax-only`): 0 advertencias en `g++` y `clang++` para `ActionRegistry.cpp`, `KeyMap.cpp` y `KeyCombo.cpp`, y 0 advertencias en `i686-w64-mingw32-g++` para `KeyboardHook.cpp`.
- Revisión independiente con subagente (`research`): auditó el diff completo incluyendo `src/game/` (Win32/BWAPI) confirmando portabilidad MSVC C++17 `/W4 /permissive-` y exhaustividad de los 258 `ActionId`. Sus hallazgos (2 críticos, 7 advertencias, 2 menores) se registraron en la [historia 008b](008b-correcciones-revision-subagente.md).

-------

estado: done
