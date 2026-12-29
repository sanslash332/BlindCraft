como: desarrollador de BlindCraft
quiero: migrar las pruebas de direcciones, análisis de mapas, CRC32, claves CD-Key, imágenes ISO y archivos CHK a archivos dedicados dentro de tests/core
para: separar las pruebas de geometría y formatos binarios de StarCraft y corregir advertencias antiguas de compilación en testIso

## contexto

En `tests/test_core.cpp` están mezcladas las pruebas de geometría de mapa (`testDirection`, `testMapOverview`, `testMainExits`) y de formatos/validación de archivos de StarCraft (`testCrc32`, `testStarKey`, `testIso`, `testChk`). Además, `testIso()` produce actualmente 2 advertencias de `-Wsign-conversion` en `g++` y `clang++`.

## enlases de interés

- tests/test_core.cpp
- src/core/Direction.h, src/core/MapOverview.h, src/core/Crc32.h, src/core/StarKey.h, src/core/IsoImage.h, src/core/ChkInfo.h
- tests/data/

## criterios de aceptación 

- Se crean archivos dedicados en `tests/core/`, uno por lógica a probar:
  - `tests/core/test_direction.cpp` (`Direction`)
  - `tests/core/test_map_overview.cpp` (`MapOverview`: `analyseMap` y `analyseMain` / `testMainExits`)
  - `tests/core/test_crc32.cpp` (`Crc32`)
  - `tests/core/test_star_key.cpp` (`StarKey`)
  - `tests/core/test_iso_image.cpp` (`IsoImage`, corrigiendo las 2 conversiones de signo en los desplazamientos de iteradores)
  - `tests/core/test_chk_info.cpp` (`ChkInfo`)
- Se registran en `tests/CMakeLists.txt` (`core.direction`, `core.map_overview`, `core.crc32`, `core.star_key`, `core.iso_image`, `core.chk_info`).
- Se retiran esas 7 funciones de `tests/test_core.cpp`.
- Todos compilan con 0 advertencias bajo `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion` y pasan en CTest.

## potenciales riesgos

- Las pruebas que leen fixtures de `tests/data/` deben seguir usando `BLINDCRAFT_TEST_DATA` para no depender del directorio de trabajo.

## extras 

Ninguno.

-----------

Pendiente de inicio.

-------

estado: backlog