como: jugador de BlindCraft en Windows o Wine
quiero: que el lanzador verifique al iniciar si hay una nueva versión en GitHub (shuteye4220/blindcraft), me pregunte de forma accesible si deseo actualizar y descargue y aplique el paquete sin perder mis configuraciones
para: mantener BlindCraft siempre al día de forma sencilla, segura y sin pasos manuales tediosos

## contexto

BlindCraft ya dispone de `src/platform/Download.{h,cpp}` (WinHTTP HTTPS) y `src/platform/Trust.{h,cpp}` (`sha256File`). Apoyándose en `src/core/Version.{h,cpp}` (tarea `005`) y en las excepciones de `show_interface` (tarea `004`), el auto-updater debe comprobar rápidamente los releases de GitHub, mostrar el menú solo si hay una versión nueva, descargar y verificar el zip, aplicar los archivos de forma segura en Windows (donde el `.exe` en ejecución está bloqueado contra sobrescritura pero puede renombrarse) y reiniciar BlindCraft en la nueva versión.

## enlases de interés

- .tasks/nativeMenusCliLauncherAndUpdater/analisis.md
- .tasks/nativeMenusCliLauncherAndUpdater/decisiones-tecnicas.md
- .tasks/nativeMenusCliLauncherAndUpdater/004-lanzador-minimalista-show-interface-y-excepciones.md
- .tasks/nativeMenusCliLauncherAndUpdater/005-versionado-de-build-y-comparacion-semver-core.md
- src/platform/Download.h y src/platform/Download.cpp
- src/platform/Trust.h y src/platform/Trust.cpp
- src/main.cpp

## criterios de aceptación 

- Se extiende `src/platform/Download.{h,cpp}` (o se crea un helper HTTPS ligero) para descargar respuestas JSON en memoria con cabecera `User-Agent: BlindCraft/<version>`, `Accept: application/vnd.github+json`, límite estricto de tamaño y timeout corto (3-5 s) para no demorar el arranque sin conexión.
- Se crea `src/setup/Updater.h` y `src/setup/Updater.cpp` encargado de:
  - Consultar `https://api.github.com/repos/shuteye4220/blindcraft/releases?per_page=10` (configurable en `blindcraft.ini` mediante `update_check = 1|0`, `update_channel = auto|stable|prerelease` y `update_repo` opcional para pruebas/forks).
  - Omitir la comprobación cuando se pasa `--no-update` o `update_check = 0`, y forzarla cuando se pasa `--check-update` (anunciando también si ya está en la última versión).
  - Si hay actualización disponible (y no coincide con `skip_update_version`), mostrar el lanzador aunque `show_interface = false`, anunciando versión actual y nueva versión con tres opciones claras: `Actualizar ahora`, `Omitir esta vez` y `Omitir esta versión`.
  - Si el usuario elige actualizar:
    1. Verificar permisos de escritura en la carpeta de BlindCraft antes de descargar.
    2. Descargar `BlindCraft-<tag>-windows-x86.zip` en `.update_tmp` informando progreso al lector de pantalla y verificar su SHA-256 contra el `digest` del asset cuando GitHub lo incluya.
    3. Extraer en `.update_tmp/extracted/` y verificar que existan `BlindCraft.exe`, `lang/en.lang` y `keymaps/en.keys`.
    4. Preservar siempre los archivos del usuario (`blindcraft.ini`, `keys/*.ini`, `BlindCraft.log`, `bwapi-data/bwapi.ini` existente).
    5. Renombrar `BlindCraft.exe` a `BlindCraft.exe.old`, copiar el nuevo ejecutable y archivos actualizados (`lang/`, `keymaps/`, `docs/`, `nvdaControllerClient.dll`, `bwapi-data/BWAPI.dll`), revertir si falla el reemplazo crítico, relanzar el nuevo `BlindCraft.exe` pasando `--no-update` y salir del proceso antiguo.
  - Al iniciar cualquier ejecución posterior, limpiar silenciosamente `BlindCraft.exe.old` y `.update_tmp` residuales.
- Cualquier fallo de red, rate-limit, SHA-256 inválido o error de extracción se registra en `BlindCraft.log`, se informa de manera amigable si el usuario había iniciado la actualización y nunca impide iniciar StarCraft.

## potenciales riesgos

- Antivirus o Wine pueden bloquear temporalmente el renombrado o relanzamiento inmediato de `BlindCraft.exe`; conviene reintentar brevemente y hacer rollback limpio a `BlindCraft.exe.old` si falla la copia del nuevo binario.
- Verificar que la extracción de zip funcione tanto en Windows 10/11 como bajo Wine (por ejemplo usando una utilidad/librería disponible o validando fallo limpio si no se puede descomprimir).

## extras 

Ninguno.

-----------

Pendiente de revisión por sandl.

-------

estado: backlog
