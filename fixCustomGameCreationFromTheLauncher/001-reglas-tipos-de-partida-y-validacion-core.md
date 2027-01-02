como: desarrollador de BlindCraft
quiero: crear un módulo portable GameSetupRules en src/core que defina los tipos de partida válidos por modo de lanzamiento, valide configuraciones guardadas y sanee game_type_extra
para: contar con una única fuente de verdad reutilizable y verificable mediante pruebas unitarias que impida generar configuraciones incompatibles con StarCraft 1.16.1 y BWAPI

## contexto

En `src/setup/GameSetup.cpp`, la lista de tipos de partida está definida en duro sin distinguir entre partida personalizada contra la computadora (`SINGLE_PLAYER`, pantalla `GLUE_CREATE`) y partida en red local (`LAN`, pantalla `GLUE_CREATE_MULTI`). En StarCraft 1.16.1 los modos `ONE_ON_ONE`, `TOP_VS_BOTTOM` y `TEAM_MELEE` solo existen en multijugador, lo que hace que `BWAPI::AutoMenuManager` entre en un bucle infinito en `GLUE_CREATE`. Además, `game_type_extra` para `TOP_VS_BOTTOM` se arma usando `enemies` incluso en modo `Host`, lo que puede producir cadenas inexistentes en mapas de 4 o más jugadores y repetir el mismo bloqueo.

## enlases de interés

- .tasks/fixCustomGameCreationFromTheLauncher/analisis.md
- .tasks/fixCustomGameCreationFromTheLauncher/decisiones-tecnicas.md
- src/setup/GameSetup.h y src/setup/GameSetup.cpp
- CMakeLists.txt
- tests/test_core.cpp

## criterios de aceptación 

- Existen `src/core/GameSetupRules.h` y `src/core/GameSetupRules.cpp` compilando en `blindcraft_core` sin dependencias de Windows ni BWAPI, registrados en `CMakeLists.txt`.
- Se define explícitamente qué modos `game_type` son compatibles con cada modalidad:
  - Un jugador personalizado (`Custom` / `SINGLE_PLAYER`): `MELEE`, `FREE_FOR_ALL`, `USE_MAP_SETTINGS`.
  - Red local (`Host` / `LAN`): `MELEE`, `FREE_FOR_ALL`, `ONE_ON_ONE`, `USE_MAP_SETTINGS`, `TOP_VS_BOTTOM`, `TEAM_MELEE`.
- Existe una función pura de validación y normalización (por ejemplo `normalizeGameType` / `sanitizeGameSetup`) que:
  - Devuelve si el `gameType` era válido para la modalidad solicitada.
  - Si no lo es (por ejemplo una configuración antigua guardada en `blindcraft.ini` con `custom` + `ONE_ON_ONE` o un valor desconocido), lo normaliza de forma segura a `MELEE` y limpia `gameTypeExtra`, indicando que hubo corrección para poder notificar al jugador y registrarlo en el log.
  - Para `game_type_extra` en `Host`, nunca produce valores inválidos derivados de `enemies` (por defecto lo deja vacío `""` para que BWAPI respete el valor válido por defecto de StarCraft según el mapa, salvo que se reciba un valor explícito válido).
  - En `Custom`, `game_type_extra` queda siempre vacío (`""`).
- Todas las clases y funciones públicas llevan comentarios claros explicando propósito y motivo técnico (incluyendo referencia al comportamiento de `BWAPI::AutoMenuManager` en `GLUE_CREATE`).
- Se agregan pruebas unitarias portables en `tests/test_core.cpp` cubriendo modos válidos, inválidos, migración de configuraciones antiguas y saneamiento de `game_type_extra`.

## potenciales riesgos

- Un cambio de nombres de identificadores de tipos de partida rompería `bwapi.ini` o las claves `GAMETYPE_*` en `lang/*.lang`; deben mantenerse exactamente los identificadores de BWAPI (`MELEE`, `FREE_FOR_ALL`, `ONE_ON_ONE`, `USE_MAP_SETTINGS`, `TOP_VS_BOTTOM`, `TEAM_MELEE`).

## extras 

Ninguno.

-----------

Fase 1: implementado `GameSetupRules` en `src/core/GameSetupRules.h` y `src/core/GameSetupRules.cpp`, registrado en `CMakeLists.txt`. Las opciones y la normalización usan la misma tabla. Un ajuste secundario de LAN solo se conserva si el llamador acredita la opción exacta para ese tipo y mapa; sin evidencia se usa el predeterminado de StarCraft.

`tests/test_core.cpp` cubre modos válidos, desconocidos y heredados, así como ajustes LAN válidos/no verificados. CTest portable pasa con GCC y Clang (4545 comprobaciones, 0 fallos) y con MSVC Win32. La integración con `GameSetup` queda en 002; en esta fase no cambia el lanzador.

-------

estado: done
