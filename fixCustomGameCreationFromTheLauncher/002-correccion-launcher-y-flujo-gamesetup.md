como: jugador de BlindCraft que lanza partidas desde el lanzador
quiero: que GameSetup muestre únicamente los tipos de partida realmente soportados por la modalidad elegida y corrija amigablemente configuraciones antiguas incompatibles
para: que al iniciar una partida personalizada contra la computadora o en red local se respeten siempre el mapa, mi raza, la cantidad de oponentes y sus razas sin quedarse bloqueado en la pantalla de creación

## contexto

Actualmente `GameSetup::chooseGameType()` muestra `ONE_ON_ONE`, `TOP_VS_BOTTOM` y `TEAM_MELEE` también en partida personalizada contra la computadora (`Mode::Custom`), provocando que BWAPI quede bloqueado en `GLUE_CREATE` sin configurar razas ni oponentes ni pulsar OK. Además, `lastChoice()` y `writeBwapiIni()` aceptan cualquier `setup_game_type` guardado en `blindcraft.ini` sin validar compatibilidad, y en `Mode::Host` escriben un `game_type_extra` calculado con un valor obsoleto de `enemies`.

## enlases de interés

- .tasks/fixCustomGameCreationFromTheLauncher/analisis.md
- .tasks/fixCustomGameCreationFromTheLauncher/decisiones-tecnicas.md
- .tasks/fixCustomGameCreationFromTheLauncher/001-reglas-tipos-de-partida-y-validacion-core.md
- src/setup/GameSetup.h y src/setup/GameSetup.cpp
- data/bwapi.ini

## criterios de aceptación 

- `GameSetup::chooseGameType()` consulta `GameSetupRules` y presenta únicamente los tipos válidos para `c->mode`:
  - En `Mode::Custom`: solo `MELEE`, `FREE_FOR_ALL` y `USE_MAP_SETTINGS`.
  - En `Mode::Host`: los 6 tipos multijugador (`MELEE`, `FREE_FOR_ALL`, `ONE_ON_ONE`, `USE_MAP_SETTINGS`, `TOP_VS_BOTTOM`, `TEAM_MELEE`).
- En `Mode::Host`, `gameTypeExtra` se sanea mediante `GameSetupRules` (dejándolo vacío cuando corresponde para que BWAPI no se bloquee intentando elegir `"1 vs 1"` en mapas de 4+ jugadores o cadenas incompatibles).
- `GameSetup::lastChoice()` y `GameSetup::finish()` / `GameSetup::writeBwapiIni()` validan y sanean `GameChoice` mediante `GameSetupRules`:
  - Si un jugador tenía una configuración antigua guardada con `setup_mode=custom` y un modo exclusivo de multijugador (ej. `ONE_ON_ONE`), al cargar o elegir "Jugar de nuevo" se corrige de forma segura a `MELEE`, se registra un mensaje claro en `BlindCraft.log` y se avisa amigablemente por voz cuando corresponda.
  - `writeBwapiIni()` nunca escribe una combinación `auto_menu = SINGLE_PLAYER` con un `game_type` incompatible con StarCraft 1.16.1.
- En `GameSetup::chooseGameType()` para `Mode::Custom`, si `c->gameType` no está en la lista filtrada, el foco inicial cae de forma segura en la primera opción válida (`MELEE`) sin desbordamientos.
- Se mantiene intacto el flujo de campañas, unirse a LAN, modo manual y recuperación de mapas.

## potenciales riesgos

- En modo `USE_MAP_SETTINGS` en un jugador, ciertos mapas con configuración fija pueden ignorar la raza o la cantidad de oponentes configurados; conviene reflejarlo en la documentación o aviso sin bloquear el lanzamiento de mapas UMS válidos.
- Verificar que `SETUP_AGAIN` muestre la descripción coherente con el `GameChoice` ya saneado para que el usuario escuche exactamente qué modo se va a iniciar.

## extras 

Ninguno.

## dependencias

- 001, reglas portables de tipos y subtipos de partida.

-----------

## reporte de avance

- Fase 2: `GameSetup` utiliza las reglas compartidas al mostrar el selector, leer «Jugar de nuevo», finalizar y escribir el INI. Custom ofrece tres tipos y Host seis. Un subtipo de Host sin respaldo del mapa se deja vacío; no se deduce de los oponentes. La migración se anuncia y registra una vez al abrir el asistente, sin volver a emitirla al relanzar la elección saneada. En UMS se avisa de los posibles ajustes impuestos por el mapa.
- Archivos: `src/setup/GameSetup.cpp`, `src/setup/GameSetup.h` y claves de referencia en `lang/en.lang`. No se modificó BWAPI ni el INI de la instalación local.
- Evidencia: 4579 comprobaciones portables sin fallos con GCC y Clang; compilación Win32 Release y CTest 2/2. Revisión independiente sin defectos concretos de normalización. MinGW verificó el lanzador exceptuando avisos de inicialización de agregados ya presentes en HEAD.
- La matriz manual original queda en 007. El cierre del 1 de enero de 2027 es por aceptación global del usuario; no se registraron resultados separados para cada combinación del lanzador.

-------

estado: done
