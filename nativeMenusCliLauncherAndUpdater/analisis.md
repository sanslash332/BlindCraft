# Análisis: menús nativos multijugador, lanzador CLI minimalista y auto-updater

## Problemática y visión general

BlindCraft nació usando un lanzador interactivo basado en `[auto_menu]` de BWAPI como rodeo temporal porque los menús propios de StarCraft 1.16.1 no eran accesibles. Con la llegada de `MenuReader` y el soporte completo de desplegables y foco de la épica anterior (`fixCustomGameCreationFromTheLauncher`), los menús nativos de StarCraft pueden ofrecer una experiencia mucho más rica, natural y fiel al juego que la automatización de BWAPI.

En particular, hoy se observan cuatro grandes carencias que esta épica busca resolver de forma integral:

1. **Cobertura incompleta de las pantallas multijugador en `MenuReader`**:
   - Las pantallas de conexión (`ConnSel`), listado de partidas (`GameSel`), creación multijugador (`CreateMulti`), sala de espera (`Chat`) y diálogos auxiliares (`Load`, `Save`, popups de contraseña/estado) aún no están completamente pulidas para lector de pantalla ni tienen etiquetas claras para todos sus controles (espacios de jugadores, computadoras, equipos, botón de inicio/listo, contraseña, mapas).
2. **Conflicto entre navegación y chat en la sala multijugador (`Chat`)**:
   - En la sala multijugador de StarCraft (`GLUE_CHAT`, diálogo `Chat`), las teclas de letras escriben directamente en el cuadro de chat y `Enter` envía el mensaje. Eso choca con navegar por los espacios de jugadores, cambiar razas/computadoras/equipos y pulsar "Iniciar partida".
   - Se necesita una convivencia natural: un modo chat activable/desactivable con una tecla dedicada (permitiendo escribir libremente, enviar mensajes con `Enter` y leer el historial de la sala con `PageUp`/`PageDown`), volviendo al modo navegación de sala al pulsar nuevamente la tecla (o `Escape`).
3. **Lanzador obligatorio y CLI muy limitada**:
   - Hoy `src/main.cpp` (`parseArgs`) solo reconoce tres flags: `--no-launch`, `--setup` y `--install`. No existe una interfaz de línea de comandos para configurar o lanzar partidas rápidamente (`--again`, `--custom`, `--campaign`, `--manual`, `--map`, `--race`, etc.) ni `--help` / `--version`.
   - Además, cada vez que BlindCraft se inicia sin StarCraft abierto, muestra obligatoriamente el lanzador antes de abrir el juego. Muchos jugadores prefieren entrar directo a StarCraft y usar sus menús nativos, dejando el lanzador como una interfaz minimalista opcional (activable mediante configuración o flag CLI, o con `F9` desde los menús).
   - Sin embargo, el lanzador/asistente debe aparecer automáticamente en las excepciones imprescindibles: primera ejecución sin StarCraft instalado o cuando hace falta pedir la CD key de Brood War, o cuando se detecta una actualización disponible.
4. **Ausencia de auto-updater**:
   - Hoy los usuarios deben entrar manualmente a GitHub (`shuteye4220/blindcraft`) para comprobar si existe una versión nueva, descargar el zip y reemplazar archivos a mano.
   - El proyecto ya cuenta con `src/platform/Download.{h,cpp}` (WinHTTP HTTPS) y `src/platform/Trust.{h,cpp}` (`sha256File`), y con un workflow oficial de releases en `.github/workflows/build.yml` que publica `BlindCraft-<tag>-windows-x86.zip` con etiquetas SemVer (`v0.1.0-alpha.N`).
   - Sin embargo, hoy `CMakeLists.txt` define `BLINDCRAFT_VERSION` fijo en `"0.1.0"` en lugar de embeber el tag real del release (`v0.1.0-alpha.45`), por lo que el ejecutable no puede compararse con el último release publicado.

## Hallazgos técnicos del estado actual

- **Flags CLI actuales (`src/main.cpp:41-56`)**:
  Solo `--no-launch`, `--setup` y `--install`. `src/core/CmdLine.{h,cpp}` únicamente hace quoting de argumentos para `CreateProcessW` y no parsea argumentos de entrada.
- **Configuración actual (`docs/SETTINGS.md`, `blindcraft.ini`, `data/bwapi.ini`)**:
  Las opciones propias de BlindCraft viven en `blindcraft.ini` (leído con `Config`), mientras que `bwapi-data\bwapi.ini` pertenece a BWAPI (`[auto_menu]`, `[config]`, `[window]`, `[starcraft]`). Cuando BlindCraft arranca en modo directo sin lanzador, debe asegurarse de dejar `auto_menu = OFF` en `bwapi.ini` (salvo que la CLI pida explícitamente lanzar una partida automática) y leer `show_interface` desde `blindcraft.ini` (sobrescribible por flag CLI).
- **Excepción de CD key (`src/setup/Installer.cpp:1509-1609`, `src/main.cpp:405-413`)**:
  `Installer::prepareLaunch(scDir)` ya ejecuta `ensureKeyFiles(scDir)` justo antes de lanzar StarCraft, y `main.cpp` guarda `brood_war_works = scDir` en `blindcraft.ini` una vez que StarCraft arrancó como Brood War. Si hace falta instalar, parchear, reparar o pedir la CD key, la interfaz interactiva debe mostrarse aunque `show_interface = false`.
- **Releases y versionado (`.github/workflows/build.yml`, `CMakeLists.txt`)**:
  - El repositorio upstream es `shuteye4220/blindcraft`.
  - Los releases usan tags `^v\d+\.\d+\.\d+(-[0-9A-Za-z.]+)?$` y, cuando contienen guion (ej. `v0.1.0-alpha.45`), el workflow los publica con `--prerelease`.
  - Detalle técnico crítico: el endpoint de GitHub `/releases/latest` ignora los prereleases; por ello el auto-updater debe consultar `/repos/shuteye4220/blindcraft/releases?per_page=10` y comparar versiones SemVer (incluyendo sufijos numéricos de prerelease donde `alpha.45 > alpha.9`).
  - No hace falta ningún JSON externo en el release si embebemos el tag exacto del release en `BlindCraft.exe` en tiempo de compilación (`BLINDCRAFT_RELEASE_TAG`) desde `build.yml` y `CMakeLists.txt`.

## Comportamiento esperado

1. Todas las pantallas multijugador nativas de StarCraft (`ConnSel`, `GameSel`, `CreateMulti`, `Chat` y diálogos de carga/guardado/contraseña) se navegan y operan de forma fluida y clara con teclado y lector de pantalla.
2. En la sala multijugador (`Chat`), existe un modo chat dedicado (toggle con tecla dedicada + `Escape` para salir) que permite chatear con naturalidad y revisar el historial con `PageUp`/`PageDown`, anunciando mensajes entrantes en segundo plano sin estorbar la configuración de la sala.
3. El lanzador queda depurado, minimalista y completamente controlable por CLI (repetir última partida, configurar/lanzar personalizada, campaña, manual, flags de ayuda/versión).
4. Existe la opción `show_interface` en `blindcraft.ini` (por defecto `false`) y flags CLI (`--show-interface` / `--no-interface`) para arrancar directo a StarCraft salvo cuando haya primera configuración/CD key o una actualización disponible.
5. Al iniciar, BlindCraft verifica de forma rápida y no bloqueante (o con timeout breve) si hay un release más reciente en `shuteye4220/blindcraft`, muestra el lanzador preguntando al usuario si desea actualizar, descarga y verifica el paquete, aplica la actualización preservando la configuración del usuario y reinicia en la nueva versión.
