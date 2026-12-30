como: usuario de BlindCraft en cualquiera de los idiomas soportados
quiero: tener traducidos y sincronizados todos los mensajes nuevos (pantallas multijugador, modo chat de sala, lanzador minimalista, CLI y auto-updater) y actualizada la documentación de configuración y uso
para: recibir instrucciones claras en mi idioma y disponer de documentación fiel sobre todos los flags CLI y claves de blindcraft.ini

## contexto

Esta épica añade nuevas claves en los 13 archivos `lang/*.lang` (títulos y etiquetas de `ConnSel`, `GameSel`, `CreateMulti`, `Chat`, mensajes de modo chat de sala e historial, opciones del lanzador minimalista, mensajes de error CLI y textos del auto-updater) así como nuevas opciones documentables en `docs/SETTINGS.md`, `docs/KEYS.md` y `docs/SETUP.md`.

## enlases de interés

- .tasks/nativeMenusCliLauncherAndUpdater/analisis.md
- .tasks/nativeMenusCliLauncherAndUpdater/decisiones-tecnicas.md
- lang/en.lang y resto de lang/*.lang
- docs/SETTINGS.md, docs/KEYS.md y docs/SETUP.md
- tests/test_core.cpp (`testLangFiles`, `testLangBalance`)

## criterios de aceptación 

- Todas las nuevas claves introducidas por las historias `001` a `006` están presentes y traducidas en `lang/en.lang` y en los otros 12 archivos `lang/*.lang` con coincidencia exacta de placeholders (`{0}`, `{1}`, etc.).
- `docs/SETTINGS.md` documenta `show_interface`, `update_check`, `update_channel`, `skip_update_version` y `update_repo` (si se expone).
- `docs/SETUP.md` (y/o `README.md`) documenta todos los flags CLI disponibles y ejemplos claros de uso (`--show-interface`, `--again`, `--custom`, `--campaign`, `--check-update`, etc.).
- `docs/KEYS.md` documenta la navegación de pantallas multijugador y el modo chat de sala (`F7`, `PageUp`/`PageDown`, `Escape`).
- `tests/test_core.cpp` valida las nuevas claves en los 13 archivos de idioma y pasa al 100 por ciento.

## potenciales riesgos

- Olvidar algún archivo de idioma o alterar un placeholder rompe `testLangFiles()` o deja frases cortadas para el lector de pantalla.

## extras 

Ninguno.

-----------

Pendiente de revisión por sandl.

-------

estado: backlog
