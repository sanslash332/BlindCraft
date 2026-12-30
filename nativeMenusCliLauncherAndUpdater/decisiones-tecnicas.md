# Decisiones técnicas: menús nativos multijugador, lanzador CLI minimalista y auto-updater

## 1. Cobertura completa de pantallas multijugador en `MenuReader` y `MenuLayout`

- **Pantallas objetivo**:
  - `ConnSel` (`Screen::Connect`): lista de protocolos (`Local Area Network (UDP)`, etc.), OK, Cancelar.
  - `GameSel` (`Screen::GameList`): lista de partidas disponibles, refresco dinámico cuando aparecen/desaparecen salas sin interrumpir al usuario, botones Unirse (`index 13`), Crear partida (`index 15`) y Cancelar.
  - `CreateMulti` (`Screen::CreateMulti`): sincronización de foco real entre cuadros de texto (`Edit` para nombre de partida y contraseña), lista de mapas (`List`), desplegables de tipo/subtipo de partida (`Combo` `index 17` y `18`) y botones.
  - `Chat` (`Screen::Lobby`): lectura de espacios de jugador (nombre, abierto/cerrado/computadora), desplegables de raza y equipo, estado de descarga/listo, mapa seleccionado, botón Iniciar partida (`index 7`) y Cancelar.
  - `Load` / `Save` y diálogos modales auxiliares (`gluPOk`, `gluPEdit`, confirmación de contraseña): anuncios claros y restauración de foco segura.
- **Mantenimiento de arquitectura**:
  - Toda lógica de clasificación de controles, asociación de etiquetas y cálculo de geometría sigue viviendo en `src/core/MenuLayout.{h,cpp}` para mantenerse unit-testeable sin Windows ni BWAPI.

## 2. Modo chat e historial en la sala multijugador (`Screen::Lobby` / `Chat`)

- **Convivencia limpia sin colisiones de teclado**:
  - En la pantalla `Chat`, `MenuReader` maneja dos submodos explícitos:
    1. **Navegación de sala (por defecto al entrar)**: las flechas, `Tab`/`Shift+Tab`, `Enter`/`Space` operan los controles de la sala (espacios de jugador, computadoras, razas, equipos, Iniciar partida, Salir). `MenuReader` NO entrega las letras al cuadro `Edit` de chat en este submodo para evitar escribir basura mientras se configura la sala.
    2. **Modo chat de sala (activable/desactivable con `F7`)**: se elige `F7` por coherencia total con la tecla de chat en partida del esquema Sound RTS. Al activarlo:
       - `MenuReader` enfoca el `Type::Edit` del chat en StarCraft (haciendo clic en él si `activeControl` apunta a otro control) y pasa `KeyboardHook` a un estado dedicado (`StarCraftKeys::LobbyChat`).
       - Todas las letras, `Backspace` y `Enter` pasan directamente a StarCraft para escribir y enviar tantos mensajes como el jugador quiera sin cerrarse el modo chat tras enviar uno.
       - **`PageUp` y `PageDown`** (interceptados por `KeyboardHook` y enviados a `MenuReader` incluso dentro del modo chat) recorren el historial de mensajes de la sala (`Type::List` del chat) y leen cada línea en voz alta sin perder foco en el cuadro de texto ni borrar lo que el usuario está escribiendo.
       - Pulsar **`F7`** de nuevo o **`Escape`** sale limpiamente del modo chat y vuelve a Navegación de sala (anunciándolo por voz).
  - **Anuncio automático de mensajes entrantes**:
    - En ambos submodos, `MenuReader` vigila las líneas nuevas que aparezcan en la lista de historial del chat de la sala y las anuncia automáticamente en cola (`interrupt = false`), evitando que el usuario pierda mensajes mientras ajusta razas o equipos.

## 3. CLI portable y lanzador minimalista (`src/core/CliOptions.{h,cpp}`)

- **Módulo portable `CliOptions`**:
  - Se extrae `parseArgs` desde `src/main.cpp` a `src/core/CliOptions.{h,cpp}` en `blindcraft_core` (100 por ciento testeable con `BLINDCRAFT_TESTS_ONLY=ON`).
  - Se conservan 100 por ciento los flags existentes (`--no-launch`, `--setup`, `--install`).
  - Flags nuevos propuestos:
    - Información y control de interfaz: `--help` (`-h`), `--version` (`-v`), `--show-interface`, `--no-interface`.
    - Modos rápidos de lanzamiento: `--again` (repite la última partida guardada), `--manual` (abre directo a menús de StarCraft con `auto_menu = OFF`), `--custom`, `--host`, `--join`, `--campaign <1-6>`.
    - Parámetros de partida desde CLI: `--map <ruta>`, `--race <Terran|Protoss|Zerg|Random>`, `--enemies <1-7>`, `--enemy-race <raza>`, `--game-type <tipo>`, `--game-type-extra <valor>`, `--min-players <2-8>`, `--auto-restart` / `--no-auto-restart`.
    - Actualizaciones: `--check-update`, `--no-update`.
  - Validación estricta: reutiliza `GameSetupRules` para rechazar combinaciones inválidas desde CLI con un mensaje claro (en consola y voz) y código de salida distinto de 0 en vez de colgar BWAPI.

## 4. Opción `show_interface` (por defecto `false`) y dónde guardarla

- **Ubicación de la clave (`blindcraft.ini` vs `bwapi.ini`)**:
  - La clave `show_interface` (booleano, por defecto `0` / `false`) debe guardarse en **`blindcraft.ini`** (archivo propio de BlindCraft), NO como clave inventada dentro de `bwapi.ini` (que pertenece a BWAPI).
  - Cuando `show_interface = 0` y no se pasan parámetros de partida automática por CLI, BlindCraft sincroniza automáticamente `auto_menu = OFF` en `bwapi-data\bwapi.ini` antes de lanzar StarCraft para que el juego entre limpio a su menú principal y `MenuReader` tome el mando de inmediato.
  - Si el usuario pasa `--show-interface` (o `--setup`), la interfaz del lanzador se muestra para esa ejecución sin sobrescribir la preferencia del ini. Si pasa parámetros de partida rápida por CLI (por ejemplo `--again` o `--custom --map ...`), BlindCraft escribe `[auto_menu]` en `bwapi.ini` y lanza directo sin necesidad de mostrar menús interactivos.
- **Excepciones obligatorias en las que la interfaz SÍ aparece aunque `show_interface = false`**:
  1. No se encuentra instalación válida de StarCraft 1.16.1 (asistente de instalación / verificación de versión).
  2. Es la primera ejecución en una carpeta que aún no tiene CD key válida (`brood_war_works != scDir` y `ensureKeyFiles` necesita pedir la CD key al usuario), o falta `BWAPI.dll` / VC++ runtime / aviso de página de códigos UTF-8.
  3. El auto-updater detectó una versión más nueva disponible y debe preguntar al usuario si desea actualizar.
  4. El usuario solicitó explícitamente `--show-interface`, `--setup` o `--install` (o presionó `F9` desde los menús de StarCraft).

## 5. Auto-updater contra GitHub Releases (`shuteye4220/blindcraft`)

### 5.1 Identificación de versión sin JSON extra (criterio técnico recomendado)

- **Recomendación: embeber el tag exacto del release en `BlindCraft.exe` + consultar la API estándar de GitHub Releases (sin JSON propio en el release)**.
  - **Cómo funciona**:
    1. En `.github/workflows/build.yml`, mover el paso `Work out the release tag` **antes** de `Configure (32-bit)` y pasar `-DBLINDCRAFT_RELEASE_TAG="${{ steps.rel.outputs.tag }}"` a CMake.
    2. En `CMakeLists.txt`, definir `BLINDCRAFT_VERSION` con el valor de `BLINDCRAFT_RELEASE_TAG` si viene informado (por ejemplo `v0.1.0-alpha.45`), o si no, intentar `git describe --tags --exact-match` y como respaldo `v${PROJECT_VERSION}-dev` para compilaciones locales de desarrollo.
    3. De este modo, **no hace falta mantener ni subir ningún archivo JSON extra** en el release: GitHub Releases ya expone un endpoint JSON estándar (`https://api.github.com/repos/shuteye4220/blindcraft/releases?per_page=10`) con `tag_name`, `prerelease`, `draft`, `body` (notas del CHANGELOG) y `assets[]` (incluyendo `name`, `browser_download_url`, `size` y `digest` SHA-256).
  - **Por qué consultar `/releases` en vez de `/releases/latest`**:
    - En `build.yml` línea 117, todos los releases con guion (`v0.1.0-alpha.45`) se publican con `--prerelease`. El endpoint `/releases/latest` de GitHub **omite los prereleases**, por lo que devolvería 404 o una versión vieja.
    - Consultando `/releases?per_page=10`, podemos filtrar `draft == false`, respetar un canal configurable (`update_channel = auto | stable | prerelease` en `blindcraft.ini`, donde `auto` sigue prereleases si la build instalada es prerelease y `stable` si la build instalada es estable) y elegir la versión SemVer más alta.
  - **Comparación SemVer portable (`src/core/Version.{h,cpp}`)**:
    - Parseo y comparación estricta de `vMAJOR.MINOR.PATCH[-PRERELEASE]` (por ejemplo `v0.1.0-alpha.45 > v0.1.0-alpha.9`, y `v0.1.0 > v0.1.0-alpha.45`), con pruebas unitarias en `tests/test_core.cpp`.
    - Compilaciones `-dev` locales: por defecto avisan o respetan `update_check` sin sobreescribir silenciosamente una build de desarrollo a menos que el usuario lo confirme.
  - **Verificación de integridad (alternativa evaluada)**:
    - GitHub ya incluye `digest` (`sha256:...`) en los assets del API; adicionalmente el workflow puede publicar un `SHA256SUMS.txt` opcional como respaldo si se desea doble verificación con `bc::sha256File()` (`src/platform/Trust.h`).

### 5.2 Descarga, aplicación segura en Windows y protección de datos del usuario

- **Consulta rápida y tolerante a fallos**:
  - Usa WinHTTP (reutilizando/extendiendo `src/platform/Download.{h,cpp}` con cabecera `User-Agent: BlindCraft/<version>` y `Accept: application/vnd.github+json`), timeout corto (3 a 5 segundos) para no retrasar el arranque si no hay internet o GitHub está caído. Si falla la red, solo se registra en `BlindCraft.log` y el programa arranca normalmente.
- **Interacción accesible**:
  - Si hay actualización disponible, muestra el menú del lanzador (incluso con `show_interface = false`) anunciando la versión actual y la nueva versión, con opciones claras: `Actualizar ahora`, `Omitir esta vez`, `Omitir esta versión` (guarda `skip_update_version` en `blindcraft.ini`).
- **Aplicación atómica en Windows sin perder datos**:
  1. Descarga `BlindCraft-<tag>-windows-x86.zip` en una carpeta temporal junto a `BlindCraft.exe` (`.update_tmp`), verificando tamaño máximo y SHA-256 si está disponible.
  2. Extrae el zip (usando `tar.exe` integrado en Windows 10/11 o descompresión nativa / PowerShell controlado sin ventana) dentro de `.update_tmp/extracted/` y valida que existan `BlindCraft.exe`, `lang/en.lang` y `keymaps/en.keys`.
  3. **Archivos protegidos que nunca se sobrescriben**: `blindcraft.ini`, `keys/*.ini`, `BlindCraft.log` y configuraciones personales existentes en `bwapi-data\bwapi.ini` (solo se añade si falta).
  4. Reemplazo seguro en Windows: renombra el `BlindCraft.exe` en ejecución a `BlindCraft.exe.old` (Windows permite renombrar un ejecutable abierto), copia el nuevo `BlindCraft.exe` y carpetas `lang/`, `keymaps/`, `docs/`, `nvdaControllerClient.dll`, `bwapi-data/BWAPI.dll`, revierte si falla alguna copia crítica, relanza el nuevo `BlindCraft.exe` conservando los argumentos originales (`--no-update` para evitar bucle) y borra `BlindCraft.exe.old` y `.update_tmp` al arrancar la nueva versión.
  5. Si la carpeta donde vive BlindCraft no tiene permisos de escritura, avisa claramente al lector de pantalla y continúa sin romper la instalación actual.
