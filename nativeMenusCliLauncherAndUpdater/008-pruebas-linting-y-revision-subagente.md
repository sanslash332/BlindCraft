como: desarrollador y mantenedor de BlindCraft
quiero: ejecutar todas las pruebas unitarias, compilación estricta con advertencias, validación del workflow de release, revisión con subagente independiente y verificación manual en StarCraft 1.16.1
para: cerrar la épica con garantías de calidad, seguridad en el auto-updater y cero regresiones en menús, CLI ni partida

## contexto

De acuerdo con la sección 4 de `.tasks/WORKFLOW_TEMPLATE.md`, antes de cerrar la iniciativa deben pasar las pruebas automatizadas, la compilación estricta en Linux y Windows, la auditoría de un subagente revisor independiente y una lista clara de validación manual en entorno real.

## enlases de interés

- .tasks/WORKFLOW_TEMPLATE.md
- .tasks/nativeMenusCliLauncherAndUpdater/analisis.md
- .tasks/nativeMenusCliLauncherAndUpdater/decisiones-tecnicas.md
- .github/workflows/build.yml
- tests/test_core.cpp
- tests/test_keyboard_hook.cpp

## criterios de aceptación 

- Pruebas portables en verde:
  `cmake -S . -B build-tests -DBLINDCRAFT_TESTS_ONLY=ON && cmake --build build-tests && ctest --test-dir build-tests --output-on-failure`.
- Compilación sin advertencias con `-Wall -Wextra` en `g++` y `clang++`, más verificación de sintaxis con `i686-w64-mingw32-g++` para todos los módulos Windows modificados/nuevos (`Dialogs.cpp`, `KeyboardHook.cpp`, `MenuReader.cpp`, `Download.cpp`, `GameSetup.cpp`, `Updater.cpp`, `main.cpp`, `test_keyboard_hook.cpp`).
- Subagente revisor independiente audita el diff completo, incluyendo:
  - Seguridad y rollback del auto-updater (preservación de `blindcraft.ini`, `keys/*.ini`, límites de descarga, validación SHA-256, ausencia de bucles de reinicio).
  - Casos borde de modo chat de sala (`F7`, `Escape`, `PageUp`/`PageDown`, desconexión o inicio de partida con chat abierto).
  - Precedencia entre `blindcraft.ini`, flags CLI y excepciones obligatorias (CD key, instalación, actualización).
- Lista de verificación manual en StarCraft 1.16.1 documentada y validada:
  1. Arranque por defecto (`show_interface = 0`) abriendo StarCraft directo sin lanzador, y arranque con `--show-interface` / `F9` abriendo el lanzador.
  2. Excepción de CD key / instalación mostrando la interfaz aunque `show_interface = 0`.
  3. Flujo multijugador completo (`ConnSel` -> `GameSel` -> `CreateMulti` -> `Chat`): crear sala, agregar computadoras, cambiar razas/equipos, chatear con `F7`, leer historial con `PageUp`/`PageDown`, volver a navegación y comenzar partida.
  4. Lanzamiento por CLI (`--help`, `--version`, `--again`, `--custom --map ... --race ...`).
  5. Prueba del auto-updater contra un release de prueba verificando aviso accesible, descarga, conservación de `blindcraft.ini` y `keys/*.ini`, y limpieza de `.old`.

## potenciales riesgos

- El auto-updater toca archivos ejecutables en disco; probar siempre primero sobre una carpeta de copia de BlindCraft antes de probar sobre la instalación principal.

## extras 

Ninguno.

-----------

Pendiente de revisión por sandl.

-------

estado: backlog
