como: desarrollador de BlindCraft
quiero: crear las carpetas tests/platform, tests/setup y tests/speech con pruebas por módulo para las utilidades verificables de cada dominio
para: completar la estructura espejo con src/ y cubrir lógica crítica de hooks de teclado, historial de voz y asistentes de instalación/configuración

## contexto

Los dominios `src/platform/` (`KeyboardHook`, `Win`, `Wine`, `Mpq`, `Launcher`, `Trust`, `Dialogs`), `src/setup/` (`GameSetup`, `Installer`, `MapRecovery`) y `src/speech/` (`Speech`) carecen actualmente de carpetas de pruebas y de cobertura automatizada.

## enlases de interés

- src/platform/KeyboardHook.h y src/platform/KeyboardHook.cpp
- src/platform/Wine.h, src/platform/Trust.h, src/platform/Mpq.h
- src/setup/GameSetup.h, src/setup/Installer.h, src/setup/MapRecovery.h
- src/speech/Speech.h y src/speech/Speech.cpp

## criterios de aceptación 

- Se crean las carpetas espejo `tests/platform/`, `tests/setup/` y `tests/speech/`, con un archivo por lógica probada y registro en `tests/CMakeLists.txt` bajo prefijos `platform.*`, `setup.*` y `speech.*`.
- Se implementan pruebas portables (habilitadas en `BLINDCRAFT_TESTS_ONLY=ON`) para la lógica pura o desacoplable de cada dominio, y pruebas condicionales `if(WIN32)` cuando una prueba requiera APIs nativas de Windows:
  - `tests/platform/`: pruebas de máscaras y reglas de captura de `Alt` / teclas reservadas en `KeyboardHook` (o lógica de filtrado extraída) y utilidades de rutas/validación.
  - `tests/setup/`: pruebas de validación de rutas/configuración o lógica pura de `GameSetup` / `MapRecovery`.
  - `tests/speech/`: pruebas de historial de voz (`repeatLast`, `previous`, límites de historial y deduplicación/truncado si se extrae como componente puro).
- Todas las pruebas portables compilan sin advertencias en `g++`/`clang++` y las condicionales Win32 se validan al menos con `i686-w64-mingw32-g++ -fsyntax-only`.

## potenciales riesgos

- `Speech.cpp` y la mayoría de `src/platform/` dependen de headers Win32 (`<windows.h>`, COM/SAPI, DLLs de lectores de pantalla). Conviene no forzar mocks complejos de Win32: solo probar de forma portable la lógica realmente independiente de SO y condicionar el resto a `WIN32`.

## extras 

Ninguno.

-----------

Pendiente de inicio.

-------

estado: backlog