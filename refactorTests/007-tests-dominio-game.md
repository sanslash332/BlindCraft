como: desarrollador de BlindCraft
quiero: crear la carpeta tests/game y añadir pruebas unitarias por módulo para la lógica de partida desacoplable de BWAPI
para: empezar a dar cobertura automatizada al dominio src/game sin depender de ejecutar StarCraft

## contexto

`src/game/` concentra la mayor parte de la lógica visible al jugador (menús accesibles en `Menu.cpp`, edición/swap de teclas en `KeyBindings.cpp`, despacho de acciones en `Session.cpp`/`RtsControls.cpp`, capas rápidas en `QuickCommands.cpp`, descripciones en `Describe.cpp`, etc.), pero hoy no existe ningún test en `tests/game/`.

## enlases de interés

- src/game/Menu.h y src/game/Menu.cpp
- src/game/KeyBindings.cpp
- src/game/QuickCommands.cpp
- src/game/Session.h y src/game/Session.cpp
- .tasks/style-analisis/

## criterios de aceptación 

- Se crea la carpeta `tests/game/` espejando `src/game/`, con un archivo por lógica probada y registrado bajo prefijo `game.*` en `tests/CMakeLists.txt`.
- Se identifican y cubren al menos las lógicas de `src/game/` que ya son testeables (o testeables extrayendo helpers puros sin tocar el comportamiento en partida), por ejemplo:
  - Navegación, paginación y cierre de menús (`tests/game/test_menu.cpp`, si `Menu` puede compilarse con un stub mínimo o lógica pura extraída).
  - Reglas de contextos de intercambio (swap) de atajos entre `[rts]`/`[quick.triggers]` y `[classic]`/`[classic.navigate]`/`[classic.select]` (`tests/game/test_key_bindings_rules.cpp`).
  - Formateo y resolución de etiquetas/órdenes rápidas (`tests/game/test_quick_commands_rules.cpp`).
- No se rompe la compilación portátil (`BLINDCRAFT_TESTS_ONLY=ON`) ni la compilación Win32 con BWAPI.
- Todos los tests nuevos en `tests/game/` compilan sin advertencias y pasan en CTest.

## potenciales riesgos

- Muchos archivos de `src/game/` incluyen `<BWAPI.h>` y `Win.h` directamente; hay que separar cuidadosamente qué lógica pura puede probarse de forma portable sin meter mocks frágiles de BWAPI.

## extras 

Esta tarea sirve también de base para que futuros refactors de `src/game/` (como desacoplar `Session` o `Describe`) agreguen sus propios `tests/game/test_<modulo>.cpp` desde el primer día.

-----------

Pendiente de inicio.

-------

estado: backlog