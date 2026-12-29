como: desarrollador y traductor de BlindCraft
quiero: migrar todas las pruebas de localización, plurales, nombres y auditoría de archivos lang/*.lang a archivos dedicados dentro de tests/core
para: poder ejecutar de forma aislada y rápida las validaciones de idioma cada vez que se editen traducciones

## contexto

Actualmente las pruebas de localización (`testLang`, `testPlural`, `testNames`, `testLangFiles` y la auditoría informativa `testLangBalance`) están dispersas en distintas zonas de `tests/test_core.cpp`.

## enlases de interés

- tests/test_core.cpp
- src/core/Lang.h, src/core/Plural.h, src/core/Names.h
- lang/*.lang

## criterios de aceptación 

- Se crean archivos dedicados en `tests/core/`, uno por lógica a probar:
  - `tests/core/test_lang.cpp` (parser y tabla `LangTable`)
  - `tests/core/test_plural.cpp` (reglas de pluralización por idioma)
  - `tests/core/test_names.cpp` (limpieza y normalización de nombres)
  - `tests/core/test_lang_files.cpp` (integridad de placeholders y auditoría informativa `testLangBalance` sobre todos los `lang/*.lang`)
- Se registran en `tests/CMakeLists.txt` como `core.lang`, `core.plural`, `core.names` y `core.lang_files`.
- Se retiran esas 5 funciones de `tests/test_core.cpp` manteniendo exactamente todas las comprobaciones y el comportamiento informativo (no bloqueante) de `testLangBalance`.
- Compilan con 0 advertencias y pasan con `ctest -R "^core\\.(lang|plural|names)"`.

## potenciales riesgos

- Mantener intacta la macro `BLINDCRAFT_LANG_DIR` para que `test_lang_files` funcione independientemente del directorio de trabajo desde donde se lance CTest.

## extras 

Ninguno.

-----------

Pendiente de inicio.

-------

estado: backlog