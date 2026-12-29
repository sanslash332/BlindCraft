como: equipo de desarrollo de BlindCraft
quiero: ejecutar pruebas unitarias, pruebas de integración de archivos reales de keymaps, verificación de compilación/linting y una revisión independiente con un subagente
para: garantizar que la implementación es sólida, legible, libre de regresiones y cumple todos los criterios de aceptación

## contexto

Antes de dar por terminada la iniciativa debemos validar el núcleo portable con CTest, comprobar los archivos reales en keymaps/ y lang/, verificar advertencias estrictas con g++, clang++ y el compilador cruzado MinGW 32-bit (para KeyboardHook), y someter todos los cambios a revisión de un subagente independiente.

## enlases de interés

- tests/test_core.cpp
- CMakeLists.txt

## criterios de aceptación 

- tests/test_core.cpp incluye pruebas unitarias de KeyMap (parseo, múltiples acciones por tecla, reasignación en cascada, desvinculación con "none", extracción de teclas Alt, ensureUserKeysFile sin sobrescribir) y pruebas de integración cargando los archivos reales de keymaps/.
- ctest --test-dir build-tests --output-on-failure pasa al 100 por ciento.
- Compilación limpia sin advertencias nuevas con g++ (-Wall -Wextra), clang++ (-Wall -Wextra) y chequeo de sintaxis de KeyboardHook.cpp con i686-w64-mingw32-g++.
- Un subagente independiente revisa todo el diff y reporta hallazgos; si surge alguna corrección necesaria, se registra como historia nueva (007-...) y se resuelve.

## potenciales riesgos

- Los archivos de src/game/ dependen de headers de BWAPI que no están presentes en el entorno Linux offline, por lo que su revisión de tipos, firmas y lógica debe auditarse minuciosamente tanto manualmente como por el subagente revisor.

## extras 

Al finalizar, todas las historias de .tasks/addShortcutsLayers/ deben quedar con sus notas de avance y estado actualizado a done.

-----------

Ejecutadas todas las validaciones y la revisión independiente con subagente:
- Pruebas unitarias e integración en `tests/test_core.cpp` (`testKeyMap` y `testKeyMapFiles`): 373 checks, 0 fallos (CTest 100% en verde), cubriendo cascada de 4 niveles, `ensureUserKeysFile`, existencia de `.keys` para los 13 idiomas y ausencia total de colisiones en todas las razas, edificios productores y unidades.
- Linting estricto con `g++` y `clang++` (`-std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion`) sobre `src/core/KeyMap.cpp`: 0 advertencias.
- Verificación cruzada Windows 32-bit con `i686-w64-mingw32-g++` (`-std=c++17 -Wall -Wextra -Wpedantic`) sobre `src/platform/KeyboardHook.cpp`: 0 advertencias.
- Subagente revisor independiente auditó todo el diff y detectó 1 hallazgo crítico, 5 medios y 4 menores, registrados y resueltos íntegramente en la historia `007-correcciones-revision-subagente.md`.

-------

estado: done
