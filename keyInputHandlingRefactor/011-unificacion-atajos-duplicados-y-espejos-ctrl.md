como: jugador de BlindCraft (en Sound RTS y en Clásico)
quiero: que cada acción aparezca una única vez en el menú de atajos con todas sus combinaciones por defecto agrupadas por coma, y restaurar los atajos espejo de la segunda fila con Ctrl (como Ctrl+D para todos los trabajadores y Ctrl+F..; para soldados)
para: eliminar filas redundantes de «segunda tecla» aprovechando el soporte nativo multi-atajo de KeyMap y recuperar la paridad completa de selección grupal por fila

## contexto

Cuando se iniciaron las historias 001–002 (sobre el commit base `69a9993`), `KeyMap` solo admitía un atajo por acción, por lo que las acciones con dos teclas por defecto quedaron divididas en pares separados (`workers.idle` / `workers.idle2`, `workers.all_idle` / `workers.square_all_idle`, `info.repeat` / `info.repeat2`, `info.previous` / `info.previous2`, `settings.volume_up` / `settings.volume_up2`, `settings.volume_down` / `settings.volume_down2`, `classic.help` / `classic.help2`, `classic.pause` / `classic.pause2`, `classic.faster` / `classic.faster2`, `classic.slower` / `classic.slower2`).

Tras incorporar soporte nativo de múltiples atajos separados por coma en `KeyMap` (008a) y el submenú accesible para añadir/cambiar/borrar atajos (005), esas 10 acciones duplicadas generan filas redundantes en el editor. Además, al migrar `RtsControls.cpp`, el espejo `Ctrl+D` (de `Ctrl+E`, todos los trabajadores en el mapa) y `Ctrl+Apostrophe` (de `Ctrl+Alt+E`, todos los trabajadores inactivos en el mapa) quedaron fuera de `workers.all` y `workers.all_idle` (mientras que `kind1..7.map` ya tienen sus espejos `Ctrl+F`..`Ctrl+Semicolon`).

## enlases de interés

- src/core/ActionRegistry.h y src/core/ActionRegistry.cpp
- src/core/KeyMap.cpp y keymaps/en.keys
- src/game/Session.cpp y src/game/RtsControls.cpp
- lang/*.lang (los 13 archivos de idioma)
- tests/test_core.cpp

## criterios de aceptación 

- Se unifican sin excepción las 10 acciones duplicadas de «segunda tecla» dentro de su acción padre en `ActionRegistry`, `KeyMap::loadDefaults()`, `keymaps/en.keys`, `Session.cpp` y `RtsControls.cpp`:
  - `[rts]`:
    - `workers.idle = Alt+E, Apostrophe` (elimina `workers.idle2` / `RtsWorkersIdle2`)
    - `workers.all_idle = Ctrl+Alt+E, Ctrl+Alt+D, Ctrl+Apostrophe` (elimina `workers.square_all_idle` / `RtsWorkersSquareAllIdle`)
    - `info.repeat = F2, F6` (elimina `info.repeat2` / `RtsInfoRepeat2`)
    - `info.previous = F5, Shift+F2` (elimina `info.previous2` / `RtsInfoPrevious2`)
    - `settings.volume_up = Home, Keypad Plus` (elimina `settings.volume_up2` / `RtsSettingsVolumeUp2`)
    - `settings.volume_down = End, Keypad Minus` (elimina `settings.volume_down2` / `RtsSettingsVolumeDown2`)
  - `[classic]`:
    - `classic.help = F1, H` (elimina `classic.help2` / `ClassicHelp2`)
    - `classic.pause = Pause, Ctrl+Enter` (elimina `classic.pause2` / `ClassicPause2`)
    - `classic.faster = Ctrl+Equals, Ctrl+Keypad Plus` (elimina `classic.faster2` / `ClassicFaster2`)
    - `classic.slower = Ctrl+Minus, Ctrl+Keypad Minus` (elimina `classic.slower2` / `ClassicSlower2`)
- Se restaura el espejo de la segunda fila con `Ctrl` en `workers.all = Ctrl+E, Ctrl+D` (junto con `workers.all_idle = Ctrl+Alt+E, Ctrl+Alt+D, Ctrl+Apostrophe` y verificando `kind1..7.map = Ctrl+R, Ctrl+F` .. `Ctrl+P, Ctrl+Semicolon`).
- Se retiran las 10 claves de idioma huérfanas (`KB_E_IDLE2`, `KB_D_ALL_IDLE`, `KB_REPEAT2`, `KB_PREVIOUS2`, `KB_VOLUME_UP2`, `KB_VOLUME_DOWN2`, `KB_CLASSIC_HELP2`, `KB_CLASSIC_PAUSE2`, `KB_CLASSIC_FASTER2`, `KB_CLASSIC_SLOWER2`) de los 13 archivos `lang/*.lang`.
- `ActionRegistry` pasa a 248 acciones fijas (`[rts]`: 143, `[quick.triggers]`: 4, `[classic]`: 77, `[classic.navigate]`: 18, `[classic.select]`: 6) y `en.keys` / `KeyMap::loadDefaults()` mantienen paridad exacta 1 a 1 (466 entradas) con cero colisiones en los 13 idiomas.
- Se actualizan las pruebas en `tests/test_core.cpp`, pasan CTest Linux y linting estricto (`g++`, `clang++`, `i686-w64-mingw32-g++`) con 0 advertencias y 0 fallos.

## potenciales riesgos

- En `tests/test_core.cpp`, actualizar conteos esperados (248 acciones, 143 en `[rts]`, 77 en `[classic]`) y verificar explícitamente los nuevos atajos múltiples (`workers.all`, `workers.idle`, `workers.all_idle`, `info.repeat`, `info.previous`, `settings.volume_up`, `settings.volume_down`, `classic.help`, `classic.pause`, `classic.faster`, `classic.slower`).

## extras 

En fase alpha se prioriza un catálogo limpio y consistente por sobre preservar claves legacy `*.2` en archivos `keys/<lang>.ini` previos.

-----------

Implementado y verificado (`4356 checks, 0 failures`, `ZERO_OBSOLETE_REFS`, 0 advertencias en `g++` y `clang++`):
- `src/core/ActionRegistry.h` y `src/core/ActionRegistry.cpp`: eliminadas las 10 acciones duplicadas (`RtsWorkersIdle2`, `RtsWorkersSquareAllIdle`, `RtsInfoRepeat2`, `RtsInfoPrevious2`, `RtsSettingsVolumeUp2`, `RtsSettingsVolumeDown2`, `ClassicHelp2`, `ClassicPause2`, `ClassicFaster2`, `ClassicSlower2`). Total: 248 acciones fijas (`[rts]`: 143, `[quick.triggers]`: 4, `[classic]`: 77, `[classic.navigate]`: 18, `[classic.select]`: 6).
- `src/core/KeyMap.cpp` y `keymaps/en.keys`: unificados los 10 pares en sus acciones padre separadas por coma y agregados los espejos de segunda fila con `Ctrl`:
  - `workers.idle = Alt+E, Apostrophe`
  - `workers.all = Ctrl+E, Ctrl+D`
  - `workers.all_idle = Ctrl+Alt+E, Ctrl+Alt+D, Ctrl+Apostrophe`
  - `info.repeat = F2, F6`
  - `info.previous = F5, Shift+F2`
  - `settings.volume_up = Home, Keypad Plus`
  - `settings.volume_down = End, Keypad Minus`
  - `kind1..7.map = Ctrl+R, Ctrl+F` .. `Ctrl+P, Ctrl+Semicolon` (verificados)
  - `classic.help = F1, H`
  - `classic.pause = Pause, Ctrl+Enter`
  - `classic.faster = Ctrl+Equals, Ctrl+Keypad Plus`
  - `classic.slower = Ctrl+Minus, Ctrl+Keypad Minus`
  Paridad exacta 1 a 1 de 466 entradas entre `KeyMap::loadDefaults()` y `keymaps/en.keys`, con 0 colisiones en los 13 idiomas.
- `src/game/RtsControls.cpp` y `src/game/Session.cpp`: retirados los `case` de los 10 `ActionId` eliminados.
- `lang/*.lang` (13 archivos): eliminadas las 10 claves huérfanas (`KB_E_IDLE2`, `KB_D_ALL_IDLE`, `KB_REPEAT2`, `KB_PREVIOUS2`, `KB_VOLUME_UP2`, `KB_VOLUME_DOWN2`, `KB_CLASSIC_HELP2`, `KB_CLASSIC_PAUSE2`, `KB_CLASSIC_FASTER2`, `KB_CLASSIC_SLOWER2`), -10 líneas exactas por archivo.
- `docs/KEYS.md`: aclarado `(Ctrl: anywhere)` en la fila de `D / Alt+D` a juego con `F..;`.
- `tests/test_core.cpp`: actualizados conteos (248 acciones / 143 `[rts]` / 77 `[classic]`) y añadidas verificaciones explícitas para las 10 acciones unificadas y los espejos `Ctrl+D`, `Ctrl+Apostrophe` y `Ctrl+F..;`.

-------

estado: done