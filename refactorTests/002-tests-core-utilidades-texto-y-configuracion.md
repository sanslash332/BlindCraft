como: desarrollador de BlindCraft
quiero: migrar las pruebas de texto, configuración, archivos INI, línea de comandos, agrupador de eventos y bitácora a archivos dedicados dentro de tests/core
para: aislar cada módulo utilitario del núcleo en su propio archivo de pruebas fácil de leer y ejecutar

## contexto

En `tests/test_core.cpp` conviven juntas las pruebas de 6 utilidades generales de `src/core/`: `testText`, `testConfig`, `testIni`, `testCmdLine`, `testBatcher` y `testJournal`.

## enlases de interés

- tests/test_core.cpp
- src/core/Text.h, src/core/Config.h, src/core/IniFile.h, src/core/CmdLine.h, src/core/EventBatcher.h, src/core/Journal.h
- tests/common/TestHarness.h

## criterios de aceptación 

- Se crean archivos dedicados en `tests/core/`, uno por lógica a probar:
  - `tests/core/test_text.cpp`
  - `tests/core/test_config.cpp`
  - `tests/core/test_ini_file.cpp`
  - `tests/core/test_cmd_line.cpp`
  - `tests/core/test_event_batcher.cpp`
  - `tests/core/test_journal.cpp`
- Cada archivo usa `tests/common/TestHarness.h`, conserva el 100 por ciento de las aserciones previas y se registra en `tests/CMakeLists.txt` (`core.text`, `core.config`, `core.ini_file`, `core.cmd_line`, `core.event_batcher`, `core.journal`).
- Se retiran esas 6 funciones de `tests/test_core.cpp` sin pérdida de cobertura.
- Todos los tests nuevos compilan sin advertencias en `g++` y `clang++` (`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion`) y pasan en CTest.

## potenciales riesgos

- Asegurar que los archivos temporales usados por pruebas de `Config` o `IniFile` usen nombres únicos por test para que puedan ejecutarse en paralelo con `ctest -j`.

## extras 

Ninguno.

-----------

Pendiente de inicio.

-------

estado: backlog