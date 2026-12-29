# Dominio 6: Instalador y asistente de configuración inicial

Archivos principales: `src/setup/Installer.h/.cpp`, `src/setup/GameSetup.h/.cpp`, `src/setup/MapRecovery.h/.cpp`, `src/platform/Download.h/.cpp`, `src/platform/Trust.h/.cpp`, `src/core/IsoImage.h/.cpp`, `src/core/StarKey.h/.cpp`, `src/core/ChkInfo.h/.cpp`.

## 1. Diagnóstico general

Este dominio contiene el archivo más grande y denso de todo el repositorio: `src/setup/Installer.cpp` con 1.715 líneas. Mientras que las piezas de bajo nivel (`IsoImage`, `StarKey`, `ChkInfo`, `Download`, `Trust`, `MapRecovery`) están bastante bien separadas, `Installer` y `GameSetup` concentran demasiada lógica de flujo, UI bloqueante, manipulación de archivos y procesos externos.

## 2. Problemas y antipatrones detectados

### 2.1. Monolito en `Installer` (1.715 líneas)
`Installer` (`src/setup/Installer.h/.cpp`) combina al menos 7 responsabilidades distintas en una sola clase:
1. Interfaz de usuario bloqueante propia (`ask()`, `askLine()` con un `MenuStack` y bucles `while` sobre `KeyWindow`).
2. Detección e identificación de discos físicos e imágenes ISO/BIN (`findDisc`, `identify`, `identifyImage`, `findImages`).
3. Extracción de archivos MPQ y copiado de mapas desde discos o imágenes (`installFrom`, `extractFrom`, `copyArchive`, `copyDiscMaps`, `copyImageMaps`).
4. Descarga y ejecución del parche 1.16.1 de Blizzard, con preparación de revert, registro HKLM/HKCU y monitoreo de diálogos (`patch`, `findPatch`, `downloadPatch`, `runPatcher`, `preparePatchTargets`, `addRevertSources`, `restoreRevertArchive`, `speakDialogs`).
5. Diagnóstico y reparación de instalación corrupta (`logArchiveInventory`, `repairMissingFonts`, `repairStartupData`, `ensureKeyFiles`).
6. Verificación de versión de `StarCraft.exe` (`checkVersion`).
7. Preparación previa al arranque: copia de `BWAPI.dll` y descarga/instalación del runtime Visual C++ 32-bit (`prepareLaunch`, `installBwapi`, `installVcRuntime`).

Un síntoma muy claro de esta falta de división aparece en `main.cpp` (líneas 200, 211 y 230): el programa crea tres objetos `Installer` distintos solo para llamar a `run()`, `checkVersion()` y `prepareLaunch()`. Esos tres flujos tienen ciclos de vida y propósitos diferentes.

### 2.2. `GameSetup` mezcla lógica de `bwapi.ini`, catálogo de mapas y flujo de menús
En `src/setup/GameSetup.h/.cpp` (462 líneas):
- Las funciones puras de mapas (`findMaps`, `playersFromFileName`) conviven en el mismo archivo con la escritura de `bwapi.ini` (`writeBwapiIni`), la persistencia de la última configuración (`lastChoice`, `remember`), el formateo de resúmenes (`describe`, `raceLabel`) y una cadena de 7 pantallas de menús construidas con `std::shared_ptr<GameChoice>` capturado en lambdas (`chooseMap` -> `chooseRace` -> `chooseEnemies` -> `chooseEnemyRace` -> `chooseGameType` -> `choosePlayers` -> `confirm`).
- `GameSetup` mantiene su propio `appendLog` privado (línea 80 de `GameSetup.h`) en paralelo al de `main.cpp` y al de `Installer.cpp`.

### 2.3. Duplicidad en logging y en manejo de rutas/archivos
- `main.cpp`, `Installer.cpp` y `GameSetup.cpp` tienen tres implementaciones distintas para escribir líneas en `BlindCraft.log`.
- `Installer.cpp` mezcla manipulación directa de APIs Win32 (Registro, procesos, diálogos, carpetas) con mensajes hablados (`ctx_.say(...)`) y decisiones de flujo interactivo, lo que impide probar pasos de validación o reparación sin interacción del usuario.

## 3. Cómo ordenarlo de forma pragmática

1. Dividir `Installer` en cuatro módulos con responsabilidades nítidas:
   - `LaunchPreflight`: verificación de versión 1.16.1, presencia de `BWAPI.dll` y runtime VC++ (`checkVersion` y `prepareLaunch` salen de `Installer`).
   - `DiscSource` / `MediaExtractor`: detección de CDs/ISOs y extracción de archivos/mapas.
   - `PatchAndRepair`: descarga/aplicación del parche 1.16.1, reparación de fuentes, `mapdata` y generación de `font.gid/clh/ccd`.
   - `InstallWizard`: únicamente el flujo de preguntas interactivas (`ask`/`askLine`) que coordina a los anteriores.
2. En `GameSetup`, separar `BwapiConfigWriter` (lectura/escritura de `[auto_menu]` en `bwapi.ini` y carga/guardado de `GameChoice`) de `MapCatalog` (`findMaps`) y del flujo de menús `GameSetupWizard`.
3. Usar un único `Logger` inyectado desde `Context` en lugar de tres funciones de escritura a `BlindCraft.log`.
