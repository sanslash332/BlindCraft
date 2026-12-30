como: desarrollador y mantenedor de BlindCraft
quiero: embeber el tag real de release en el binario de BlindCraft en tiempo de compilación y crear un módulo portable Version en src/core que parsee y compare versiones SemVer (incluyendo prereleases alpha) y respuestas de GitHub Releases
para: que BlindCraft sepa con exactitud qué versión está ejecutando y pueda detectar de forma fiable si existe un release más nuevo en shuteye4220/blindcraft sin necesidad de archivos JSON adicionales

## contexto

Hoy `CMakeLists.txt` fija `BLINDCRAFT_VERSION` en `"0.1.0"` y `.github/workflows/build.yml` calcula el tag del release (`v0.1.0-alpha.45`) recién después de compilar. Como consecuencia, el ejecutable no conoce su versión exacta. Además, todos los releases alpha de BlindCraft llevan el flag `--prerelease` en GitHub, por lo que `/releases/latest` los ignora y se requiere comparar listas de releases con SemVer real (donde `alpha.45 > alpha.9` y `0.1.0 > 0.1.0-alpha.45`).

## enlases de interés

- .tasks/nativeMenusCliLauncherAndUpdater/analisis.md
- .tasks/nativeMenusCliLauncherAndUpdater/decisiones-tecnicas.md
- CMakeLists.txt
- .github/workflows/build.yml
- tests/test_core.cpp

## criterios de aceptación 

- En `CMakeLists.txt`:
  - Se añade opción/variable cache `BLINDCRAFT_RELEASE_TAG` (por defecto vacía).
  - Si `BLINDCRAFT_RELEASE_TAG` tiene valor, `BLINDCRAFT_VERSION` toma ese valor exacto (sin prefijo duplicado o normalizado de forma consistente, ej. `v0.1.0-alpha.45`). Si está vacía, intenta `git describe --tags --exact-match` y como respaldo usa `v${PROJECT_VERSION}-dev`.
- En `.github/workflows/build.yml`:
  - El paso `Work out the release tag` se mueve antes de `Configure (32-bit)` y pasa `-DBLINDCRAFT_RELEASE_TAG="${{ steps.rel.outputs.tag }}"` a CMake para que el `BlindCraft.exe` empaquetado lleve embebido exactamente el mismo tag del release que publica el workflow.
- Se crea `src/core/Version.h` y `src/core/Version.cpp` en `blindcraft_core` (sin dependencias externas ni de Windows), registrado en `CMakeLists.txt`, con:
  - Parseo y comparación estricta de SemVer con prereleases (`v0.1.0-alpha.9 < v0.1.0-alpha.45 < v0.1.0 < v0.2.0-beta.1`, detección de builds `-dev`).
  - Parser mínimo, seguro y portable de la respuesta JSON de `/repos/<owner>/<repo>/releases` para extraer `tag_name`, `prerelease`, `draft`, `body` y el asset zip de Windows (`BlindCraft-*-windows-x86.zip`) con su URL de descarga, tamaño y `digest` SHA-256 (si está presente).
  - Selección de la mejor actualización candidata respetando `update_channel` (`auto`, `stable`, `prerelease`) y `skip_update_version`.
- Se agregan pruebas unitarias exhaustivas en `tests/test_core.cpp` cubriendo orden SemVer, prereleases numéricos vs alfanuméricos, `draft`, selección de canal, omisión de versiones y parseo JSON malformado/truncado.

## potenciales riesgos

- Un parser JSON manual debe manejar escapes básicos (`\"`, `\\`, `\n`, `\uXXXX`), objetos anidados (`assets[]`, `author{}`) y respuestas truncadas o inesperadas de GitHub (por ejemplo rate-limit HTTP 403) sin lanzar excepciones ni leer fuera de límites.

## extras 

Ninguno.

-----------

Pendiente de revisión por sandl.

-------

estado: backlog
