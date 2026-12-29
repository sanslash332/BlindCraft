como: desarrollador de BlindCraft
quiero: retirar el archivo monolítico tests/test_core.cpp una vez migrado el 100 por ciento de sus pruebas y ejecutar la verificación integral de toda la nueva suite
para: dejar la carpeta tests completamente limpia, modular, sin duplicaciones ni pérdida de cobertura

## contexto

Una vez completadas las historias 001 a 008, todas las pruebas originalmente contenidas en `tests/test_core.cpp` estarán viviendo en sus archivos dedicados por dominio y registradas individualmente en CTest. Resta retirar el archivo monolítico legacy, confirmar paridad total de checks y realizar una auditoría independiente.

## enlases de interés

- tests/test_core.cpp (a eliminar)
- tests/CMakeLists.txt
- CMakeLists.txt
- .tasks/WORKFLOW_TEMPLATE.md

## criterios de aceptación 

- Se elimina `tests/test_core.cpp` y el target antiguo `test_core` en `CMakeLists.txt` tras confirmar que el 100 por ciento de las 28 funciones originales (más `testActionRegistry`) existe en los nuevos archivos modulares.
- La suma total de `checks` ejecutados por toda la suite es mayor o igual al total previo a la refactorización, con 0 fallos.
- `ctest --test-dir build-tests --output-on-failure` y `ctest --test-dir build-tests -j4 --output-on-failure` pasan al 100 por ciento, y el filtrado por dominio (`ctest -R "^core\\."`, `ctest -R "^core\\.key_"`, `ctest -R "^game\\."`, etc.) funciona correctamente.
- Linting estricto con `g++` y `clang++` (`-std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion`) arroja 0 advertencias en todos los archivos `tests/**/*.cpp` y `tests/common/TestHarness.h`.
- Un subagente revisor independiente audita el conjunto completo de archivos de prueba y `CMakeLists.txt` confirmando portabilidad MSVC C++17, ausencia de condiciones de carrera en archivos temporales bajo ejecución paralela y cero regresiones de cobertura.

## potenciales riesgos

- Cualquier script externo o documentación (`CMakeLists.txt`, `README.md`, `.tasks/WORKFLOW_TEMPLATE.md`) que invoque directamente `./build-tests/test_core` en lugar de `ctest --test-dir build-tests` deberá actualizarse para reflejar los nuevos targets modulares.

## extras 

Si el subagente revisor detecta cualquier hallazgo, se registrará como historia `010-correcciones-revision-subagente.md` antes de cerrar la épica.

-----------

Pendiente de inicio.

-------

estado: backlog