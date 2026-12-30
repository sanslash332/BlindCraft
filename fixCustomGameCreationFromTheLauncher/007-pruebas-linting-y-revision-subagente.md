como: desarrollador y mantenedor de BlindCraft
quiero: ejecutar la suite completa de pruebas unitarias, compilación con advertencias estrictas en Linux y Windows, auditoría con un subagente revisor independiente y preparar la lista de pruebas manuales en StarCraft 1.16.1
para: garantizar que las correcciones del lanzador y de la navegación en menús de StarCraft estén libres de regresiones, advertencias y casos borde antes de cerrar la iniciativa

## contexto

Conforme a la sección 4 de `.tasks/WORKFLOW_TEMPLATE.md`, ninguna iniciativa puede cerrarse sin validar pruebas unitarias/integración, linting y compilación estricta, revisión independiente de código y actualización del estado de cada historia de usuario.

## enlases de interés

- .tasks/WORKFLOW_TEMPLATE.md
- .tasks/fixCustomGameCreationFromTheLauncher/analisis.md
- .tasks/fixCustomGameCreationFromTheLauncher/decisiones-tecnicas.md
- tests/test_core.cpp
- tests/test_keyboard_hook.cpp

## criterios de aceptación 

- Las pruebas unitarias portables compilan y pasan al 100 por ciento:
  `cmake -S . -B build-tests -DBLINDCRAFT_TESTS_ONLY=ON && cmake --build build-tests && ctest --test-dir build-tests --output-on-failure`.
- Compilación con advertencias estrictas (`-Wall -Wextra`) sin advertencias nuevas en `g++` y `clang++` para el núcleo portable, y verificación de sintaxis con `i686-w64-mingw32-g++` (cuando esté disponible en el entorno) para los módulos de plataforma Windows modificados (`Dialogs.cpp`, `KeyboardHook.cpp`, `MenuReader.cpp`, `GameSetup.cpp`) y `test_keyboard_hook.cpp`.
- Un subagente revisor independiente audita el diff completo, los tests, los casos borde (bloqueos de `auto_menu`, migración de `blindcraft.ini`, popups de `Combo` con y sin scroll, foco de `List`/`Edit`, `Escape` y `F11` en partida) y la coherencia con todos los criterios de aceptación de `001` a `006`.
- Si la revisión detecta hallazgos, se registran y resuelven en una historia de correcciones antes de cerrar.
- Se deja documentada una lista concreta de verificación manual en StarCraft 1.16.1 para sandl:
  1. Lanzador en modo personalizado contra IA con `MELEE`, `FREE_FOR_ALL` y `USE_MAP_SETTINGS` verificando mapa, raza propia, cantidad y raza de oponentes.
  2. Lanzador tras tener un `setup_game_type=ONE_ON_ONE` antiguo en `blindcraft.ini` verificando saneamiento limpio sin bloqueo.
  3. Lanzador en modo crear partida LAN (`Host`) con `ONE_ON_ONE`, `TOP_VS_BOTTOM` y `TEAM_MELEE` verificando que no se bloquea en `Create`.
  4. Navegación manual en pantalla `Create` de StarCraft: elegir mapa con flechas, pasar con `Tab` a tipo de partida, tu raza y razas/espacios de oponentes, cambiar cada desplegable desde el teclado sin mover la lista de mapas, volver con `Tab` a la lista de mapas y confirmar que las flechas vuelven a mover los mapas.

## potenciales riesgos

- El comportamiento exacto del popup nativo `cCOMBO` en StarCraft 1.16.1 (tiempo de aparición y estructura en `kDialogList`) solo puede confirmarse al 100 por ciento en ejecución real con StarCraft 1.16.1; las pruebas manuales de sandl validarán ese punto y permitirán ajustar cualquier detalle fino si aparece.

## extras 

Ninguno.

-----------

Pendiente de revisión por sandl antes de iniciar implementación.

-------

estado: backlog
