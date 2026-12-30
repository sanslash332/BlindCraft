como: jugador de BlindCraft que prefiere entrar directo a StarCraft o usar un lanzador minimalista bajo demanda
quiero: tener la opción show_interface en blindcraft.ini (en falso por defecto) y los flags CLI correspondientes, mostrando el lanzador solo cuando esté activado o ante excepciones obligatorias (primera ejecución/CD key o actualización)
para: abrir StarCraft al instante con los menús nativos accesibles, conservando el lanzador pulido para depuración, juego rápido y pasos obligatorios de configuración

## contexto

Hasta ahora, cada vez que BlindCraft arranca sin StarCraft en ejecución, abre el menú del lanzador obligatoriamente. Una vez que los menús nativos de StarCraft sean completamente accesibles, el comportamiento más natural por defecto es iniciar StarCraft directamente en modo manual (`auto_menu = OFF`), dejando el lanzador disponible bajo demanda (`show_interface = 1` en `blindcraft.ini`, `--show-interface`, `--setup` o `F9` desde los menús de StarCraft) y apareciendo automáticamente cuando hace falta instalar StarCraft, pedir la CD key de Brood War o consultar una actualización.

## enlases de interés

- .tasks/nativeMenusCliLauncherAndUpdater/analisis.md
- .tasks/nativeMenusCliLauncherAndUpdater/decisiones-tecnicas.md
- .tasks/nativeMenusCliLauncherAndUpdater/003-parser-cli-y-opciones-de-lanzamiento-core.md
- src/main.cpp
- src/setup/GameSetup.h y src/setup/GameSetup.cpp
- src/setup/Installer.h y src/setup/Installer.cpp

## criterios de aceptación 

- Se añade la clave `show_interface` en `blindcraft.ini` con valor por defecto `0` (`false`).
- Se simplifica y pule el menú interactivo de `GameSetup` para ofrecer opciones claras y sensatas (incluyendo un conmutador directo en el propio lanzador para activar/desactivar "Mostrar el lanzador al iniciar", repetir última partida, partida rápida personalizada, campaña, red local y entrar a menús de StarCraft).
- Cuando `show_interface` es `false` y no se pasan flags de partida ni `--show-interface` / `--setup`:
  - BlindCraft escribe `auto_menu = OFF` en `bwapi-data\bwapi.ini` (respetando `shared_memory = ON`) y lanza StarCraft directamente sin mostrar el menú interactivo del lanzador.
- Excepciones obligatorias donde la interfaz SÍ se muestra aunque `show_interface` sea `false`:
  1. No se encuentra StarCraft 1.16.1 o su versión no coincide (asistente de instalación / parcheo).
  2. `Installer::prepareLaunch` requiere interacción del usuario (especialmente la primera vez para ingresar la CD key de Brood War cuando `brood_war_works != scDir`, falta `BWAPI.dll`, falta runtime VC++ o aviso de página de códigos UTF-8).
  3. Hay una actualización disponible detectada por el auto-updater (integración con la tarea `006`).
  4. El usuario pasa `--show-interface`, `--setup`, `--install` o presiona `F9` en los menús de StarCraft.
- Cuando se pasan parámetros de lanzamiento por CLI (`--again`, `--custom`, `--campaign`, `--manual`, etc.):
  - Se aplican las opciones sobre `GameChoice`, se valida con `GameSetupRules`, se escribe `bwapi.ini` (o se prepara `screens.startCampaign(...)`) y se lanza StarCraft directamente sin abrir el lanzador interactivo (salvo si además se pidió `--show-interface` o `--setup`).
- Con `--help` o `--version`, BlindCraft imprime la información clara en consola y termina limpiamente con código 0 sin abrir StarCraft ni instalar hooks.

## potenciales riesgos

- Si el usuario tiene `show_interface = 0`, asegurarse de que `KeyWindow` solo tome foco cuando realmente vaya a mostrarse un diálogo interactivo (instalador, CD key, actualización o lanzador), para no robarle el foco innecesariamente a StarCraft al iniciar directo.

## extras 

Ninguno.

-----------

Pendiente de revisión por sandl.

-------

estado: backlog
