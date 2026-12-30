como: usuario avanzado o jugador que automatiza lanzamientos de BlindCraft
quiero: contar con una interfaz CLI completa y portable (CliOptions en src/core) que permita repetir la última partida, lanzar partidas personalizadas o campañas, controlar la visibilidad del lanzador y consultar ayuda o versión
para: poder lanzar BlindCraft con cualquier configuración desde terminal, accesos directos o scripts sin necesidad de recorrer menús interactivos

## contexto

Actualmente `src/main.cpp` tiene un `parseArgs` mínimo que solo acepta `--no-launch`, `--setup` y `--install`. Al convertir el lanzador en una herramienta minimalista y opcional, la línea de comandos debe cubrir de forma coherente y validada todas las opciones sensatas del lanzador, reutilizando `GameSetupRules` para evitar combinaciones incompatibles con StarCraft 1.16.1 y BWAPI.

## enlases de interés

- .tasks/nativeMenusCliLauncherAndUpdater/analisis.md
- .tasks/nativeMenusCliLauncherAndUpdater/decisiones-tecnicas.md
- src/core/GameSetupRules.h y src/core/GameSetupRules.cpp
- src/main.cpp
- CMakeLists.txt
- tests/test_core.cpp

## criterios de aceptación 

- Se crea `src/core/CliOptions.h` y `src/core/CliOptions.cpp` en `blindcraft_core` (sin dependencias de Windows ni BWAPI), registrado en `CMakeLists.txt`.
- Se mantienen intactos los flags existentes: `--no-launch`, `--setup`, `--install`.
- Se soportan y documentan en `--help` (`-h`) y `--version` (`-v`) los nuevos flags:
  - Interfaz y actualizaciones: `--show-interface`, `--no-interface`, `--check-update`, `--no-update`.
  - Modo de lanzamiento: `--again`, `--manual`, `--custom`, `--host`, `--join`, `--campaign <1-6>`.
  - Parámetros de partida: `--map <ruta>`, `--race <Terran|Protoss|Zerg|Random>`, `--enemies <1-7>`, `--enemy-race <raza>`, `--game-type <tipo>`, `--game-type-extra <valor>`, `--min-players <2-8>`, `--auto-restart`, `--no-auto-restart`.
- El parser admite tanto `--flag valor` como `--flag=valor`, insensible a mayúsculas en nombres de raza y tipo de partida.
- Valida errores de sintaxis, flags desconocidos, combinaciones contradictorias (por ejemplo `--custom` junto a `--campaign`, o `--game-type ONE_ON_ONE` junto a `--custom` usando `GameSetupRules`) devolviendo mensajes claros y estructurados para salida en consola y voz.
- Se agregan pruebas unitarias exhaustivas en `tests/test_core.cpp` cubriendo todos los flags, valores borde y errores de validación.

## potenciales riesgos

- En Windows, rutas con espacios en `--map` deben recibirse intactas; verificar compatibilidad con UTF-8/Unicode al pasar de `main` (`wmain` o `GetCommandLineW`) a `CliOptions`.

## extras 

Ninguno.

-----------

Pendiente de revisión por sandl.

-------

estado: backlog
