# Análisis: refactorización de la suite de tests unitarios (refactorTests)

## Problemática actual

Actualmente la totalidad de las pruebas unitarias de BlindCraft vive dentro de un único archivo monolítico: `tests/test_core.cpp`, que supera las 1438 líneas (63 KB) y acumula 28 funciones de prueba mezcladas de dominios completamente distintos:

- Procesamiento de texto y configuración (`testText`, `testConfig`, `testIni`, `testCmdLine`).
- Eventos y bitácora (`testBatcher`, `testJournal`).
- Localización, plurales y auditoría de archivos `.lang` (`testLang`, `testPlural`, `testNames`, `testLangFiles`, `testLangBalance`).
- Teclado, atajos alternativos, keymaps y registro de acciones (`testKeyCombo`, `testKeyMap`, `testKeyAlternatives`, `testKeyOverrides`, `testKeyMapFiles`, `testKeyMapBalance`, y próximamente `testActionRegistry`).
- Geometría y análisis de mapas (`testDirection`, `testMapOverview`, `testMainExits`).
- Formatos binarios y validación de archivos de StarCraft (`testCrc32`, `testStarKey`, `testIso`, `testChk`).
- Síntesis de audio y matemáticas sonoras (`testWav`, `testSonify`, `testMoveSound`, `testUnitSounds`).

## Por qué esto es un antipatrón serio

1. **Navegación y mantenibilidad deficientes**: localizar, leer o modificar una prueba concreta en un archivo de más de 1400 líneas resulta lento y propenso a errores, especialmente al navegar código con lector de pantalla.
2. **Acoplamiento de compilación y ejecución**: cualquier cambio mínimo en una prueba de `KeyMap` obliga a recompilar todo el archivo monolítico (incluyendo pruebas de ISO, WAV, CHK y mapas) y CTest solo ve un único test llamado `core`, impidiendo filtrar rápidamente por dominio (`ctest -R keymap` o `ctest -R lang`).
3. **Asimetría total con `src/`**: mientras el código fuente ya está separado por dominios (`src/core/`, `src/audio/`, `src/game/`, `src/platform/`, `src/setup/`, `src/speech/`), la carpeta `tests/` no refleja esta estructura y dificulta saber qué módulos tienen cobertura y cuáles carecen por completo de pruebas.
4. **Barrera para probar nuevos dominios**: al no existir un harness reutilizable ni carpetas espejo para `audio`, `game`, `platform`, `setup` y `speech`, las pruebas nuevas terminan empujándose siempre al mismo `test_core.cpp` o directamente no se escriben.
5. **Ruido y advertencias arrastradas**: funciones antiguas como `testIso()` arrastran advertencias de conversión con signo (`-Wsign-conversion`) que ensucian la salida del compilador cada vez que se valida cualquier prueba nueva.

## Objetivo de la iniciativa

Dividir la suite de pruebas en una estructura limpia, modular y escalable dentro de `tests/` que espeje exactamente los dominios de `src/`:

- `tests/common/`: infraestructura mínima compartida (macros `CHECK`/`CHECK_EQ` y utilidades de pruebas, sin dependencias externas).
- `tests/core/`: un archivo por lógica/módulo de `src/core/`, conteniendo todas las pruebas asociadas a ese módulo.
- `tests/audio/`: pruebas del dominio de reproducción y mezcla de audio (`src/audio/`).
- `tests/game/`: pruebas del dominio de partida, menús y lógica de juego desacoplable de BWAPI (`src/game/`).
- `tests/platform/`: pruebas del dominio de plataforma, hooks y utilidades del sistema (`src/platform/`).
- `tests/setup/`: pruebas del dominio de instalación, configuración de partida y recuperación de mapas (`src/setup/`).
- `tests/speech/`: pruebas del dominio de historial, cola y despacho de voz (`src/speech/`).

Cada archivo de prueba cubrirá una lógica específica (pudiendo contener múltiples funciones `test...()` internas relacionadas) y se registrará en CTest de forma independiente para permitir ejecuciones selectivas o completas.
