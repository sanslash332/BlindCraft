como: desarrollador de BlindCraft
quiero: separar las pruebas de KeyCombo, ActionRegistry, KeyMap y validación de keymaps/*.keys en archivos dedicados dentro de tests/core
para: validar rápidamente cambios en el sistema de teclado y mapas de teclas por idioma sin ejecutar toda la suite completa

## contexto

Las pruebas de teclado ocupan hoy casi la mitad de `tests/test_core.cpp` (`testKeyCombo`, `testKeyMap`, `testKeyAlternatives`, `testKeyOverrides`, `testKeyMapFiles`, `testKeyMapBalance`, además de las pruebas de `ActionRegistry`). Separarlas por lógica hace mucho más clara la cobertura del subsistema de entrada.

## enlases de interés

- tests/test_core.cpp
- src/core/KeyCombo.h, src/core/ActionRegistry.h, src/core/KeyMap.h
- keymaps/*.keys

## criterios de aceptación 

- Se crean archivos dedicados en `tests/core/`, uno por lógica a probar:
  - `tests/core/test_key_combo.cpp` (parseo, formateo y `altModifierBit`)
  - `tests/core/test_action_registry.cpp` (unicidad, índices O(1), `isReservedSystemKey` y coherencia de etiquetas `KB_*` con `lang/en.lang`)
  - `tests/core/test_key_map.cpp` (cascada, múltiples atajos alternativos, `replaceKey`, `overridesText`, `altKeyMasksInContext`, `ensureUserKeysFile`)
  - `tests/core/test_key_map_files.cpp` (paridad 1 a 1 defaults vs `en.keys`, cero colisiones en todos los idiomas, y auditoría informativa `testKeyMapBalance`)
- Se registran en `tests/CMakeLists.txt` como `core.key_combo`, `core.action_registry`, `core.key_map` y `core.key_map_files`.
- Se retiran esas pruebas de `tests/test_core.cpp` sin perder ni una sola aserción.
- Compilan con 0 advertencias y pasan en paralelo con `ctest -j`.

## potenciales riesgos

- Las pruebas que crean directorios temporales (`ensureUserKeysFile` / `loadCascade`) deben usar carpetas temporales únicas por ejecutable para evitar condiciones de carrera bajo `ctest -j`.

## extras 

Ninguno.

-----------

Pendiente de inicio.

-------

estado: backlog