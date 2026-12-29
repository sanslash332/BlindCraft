como: desarrollador de BlindCraft
quiero: crear un harness de pruebas mínimo compartido en tests/common y un helper de registro en tests/CMakeLists.txt junto con las carpetas espejo de cada dominio
para: habilitar la migración incremental de tests por dominio con ejecución individual en CTest y cero dependencias externas

## contexto

Actualmente `CMakeLists.txt` define un único ejecutable `test_core` a partir de `tests/test_core.cpp`, donde viven también las macros `CHECK` y `CHECK_EQ` y los contadores globales `g_checks` y `g_failures`. Antes de dividir los tests por dominio es necesario centralizar ese harness y estandarizar cómo CMake compila y registra cada archivo de prueba.

## enlases de interés

- CMakeLists.txt
- tests/test_core.cpp
- .tasks/refactorTests/analisis.md
- .tasks/refactorTests/decisiones-tecnicas.md

## criterios de aceptación 

- Existe `tests/common/TestHarness.h` documentado, portable en C++17 (MSVC `/W4 /permissive-`, `g++`, `clang++`), con macros `CHECK`, `CHECK_EQ` y reporte estándar de checks/fallos y código de retorno.
- Existe `tests/CMakeLists.txt` con una función reutilizable `bc_add_unit_test(...)` que aplica advertencias estrictas (`/W4 /utf-8` en MSVC, `-Wall -Wextra` en GCC/Clang), inyecta `BLINDCRAFT_TEST_DATA`, `BLINDCRAFT_LANG_DIR` y `BLINDCRAFT_KEYMAPS_DIR`, enlaza `blindcraft_core` y registra el test en CTest con prefijo de dominio.
- `CMakeLists.txt` raíz incluye `tests/CMakeLists.txt` manteniendo intacta la ejecución de `test_core` durante la transición.
- Se compila y pasa `cmake -S . -B build-tests -DBLINDCRAFT_TESTS_ONLY=ON && cmake --build build-tests && ctest --test-dir build-tests --output-on-failure`.

## potenciales riesgos

- En Windows con MSVC, los nombres de ejecutables muy largos o rutas con caracteres especiales podrían generar avisos; usar nombres cortos y claros como `test_core_key_map` con etiquetas CTest `core.key_map` evita problemas.

## extras 

Ninguno.

-----------

Pendiente de inicio.

-------

estado: backlog