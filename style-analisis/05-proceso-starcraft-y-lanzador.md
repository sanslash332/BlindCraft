# Dominio 5: Comunicación con StarCraft, lanzador y bucle principal

Archivos principales: `src/main.cpp`, `src/platform/Launcher.h/.cpp`, `src/platform/Win.h/.cpp`, `src/platform/Wine.h/.cpp`, `src/platform/Mpq.h/.cpp`.

## 1. Diagnóstico general

Este dominio concentra la coordinación entre el proceso de BlindCraft, el proceso de `StarCraft.exe` y la memoria compartida de BWAPI. Aunque el código es funcional y defensivo frente a fallos de Windows/Wine, `main.cpp` y `Launcher.cpp` acumulan demasiadas tareas mezcladas en funciones muy largas.

## 2. Problemas y antipatrones detectados

### 2.1. Función `run()` sobrecargada en `main.cpp` (260+ líneas)
La función `run()` (`src/main.cpp:144-396`) orquesta todo el ciclo de vida del programa en una sola función secuencial con lambdas anidadas:
- Carga de configuración, idioma, voz y audio.
- Creación y minimización condicional de consola / `KeyWindow`.
- Escritura del log de arranque (diagnóstico de Wine, voz, páginas de código de Windows).
- Menú interactivo de emergencia si no se encuentra StarCraft.
- Invocación repetida de `Installer` (3 instancias distintas: `run()`, `checkVersion()`, `prepareLaunch()`).
- Restauración de volúmenes de StarCraft en el Registro de Windows antes de lanzar.
- Inyección de BWAPI y captura de cuadros de diálogo de error.
- Conexión y reconexión con `BWAPIClient`.
- Bucle principal de frames: eventos de BWAPI, foco de ventana, conmutación entre `GameSetup` (`F9`), `Session` y el hack `F7 -> typeKey(VK_RETURN)`, salida y reinicio de proceso.

Para un humano, seguir el estado de `ownProcess`, `wasInGame`, `restartRequested`, `setup.isOpen()` y `session` a lo largo de 260 líneas con varias lambdas que capturan por referencia (`[&]`) resulta frágil y propenso a errores de ciclo de vida.

### 2.2. `Launcher.h/.cpp` mezcla cuatro responsabilidades
`Launcher` (`src/platform/Launcher.cpp`, 345 líneas) junta bajo un mismo módulo:
1. Descubrimiento de instalación y versión del ejecutable (`findStarCraftDir`, `starCraftVersions`, `isBwapiVersion`).
2. Gestión de procesos e inyección DLL (`launchWithBwapi`, `closeOwnStarCraft`, `endProgramsInFolder`, `programsNamed`, `programsInFolder`).
3. Inspección de interfaz gráfica Win32 (`findStarCraftWindow`, `windowTextsOf`).
4. Lectura/escritura de opciones internas de StarCraft en el Registro (`setStarCraftOption`, `getStarCraftOption`).

Además, la lectura de volúmenes de StarCraft (`starcraft_music` y `starcraft_sfx` en rango 0..100) se duplica entre `main.cpp:240-246` y `GameMenu.cpp:25-33`.

### 2.3. Dependencia global directa a `BWAPI::Broodwar` en toda la capa de juego
Todos los archivos en `src/game/` llaman directamente al puntero global `BWAPI::Broodwar->...`. No existe una capa mínima de adaptación o fachada que encapsule el estado de partida o las órdenes.
Esto no obliga necesariamente a crear un mock completo de BWAPI, pero sí explica por qué ninguna clase en `src/game/` puede probarse unitariamente ni compilarse fuera de Windows de 32 bits.

### 2.4. Logging ad-hoc abriendo y cerrando archivo en cada línea
En `main.cpp:80-86`, `appendToLog` abre `BlindCraft.log` con `_wfopen_s(..., L"ab")`, escribe una línea y cierra el archivo cada vez. Como se ve también en el Dominio 6, este mismo mecanismo está copiado en `Installer.cpp` y `GameSetup.cpp`.

## 3. Cómo ordenarlo de forma pragmática

1. Introducir una clase `Application` (o dividir `main.cpp` en pasos pequeños y nombrados: `bootstrap()`, `ensureInstallation()`, `launchAndConnect()`, `runMatchLoop()`), eliminando lambdas largas con captura `[&]`.
2. Separar `Launcher` en dos módulos claros:
   - `StarCraftProcess` (lanzamiento con BWAPI, cierre, inspección de ventanas/procesos).
   - `StarCraftInstall` (búsqueda de carpeta, versión de ejecutable y lectura/escritura de opciones del Registro de StarCraft, con una sola función para sincronizar volúmenes).
3. Reemplazar los tres `appendToLog` dispersos por una clase simple `Logger` compartida en `Context`.
