como: jugador y desarrollador de BlindCraft
quiero: consolidar los defaults de [rts], [classic], [classic.navigate] y [classic.select] en KeyMap::loadDefaults() y keymaps/en.keys
para: eliminar el desbalance entre loadDefaults() y en.keys introducido por el commit 69a9993, dar soporte nativo completo al modo Clásico en los keymaps por idioma y evitar cargar extraDefaults manuales en Session

## contexto

El commit `69a9993` ya resolvió la persistencia por idioma (`keys/<lang>.ini`, `overridesText`, `writeFile`, `userKeysFile`) y añadió `[rts]` a `keymaps/en.keys`, pero dejó `[rts]` fuera de `KeyMap::loadDefaults()` (construyéndolo en `Session::reloadKeys()` con `extraDefaults`) y dejó fuera todo el modo Clásico.

## enlases de interés

- src/core/KeyMap.h y src/core/KeyMap.cpp
- keymaps/en.keys, keymaps/es_LA.keys, keymaps/es_ES.keys
- .tasks/keyInputHandlingRefactor/decisiones-tecnicas.md

## criterios de aceptación 

- `KeyMap::loadDefaults()` incluye el 100 por ciento de los defaults de `[rts]`, `[classic]`, `[classic.navigate]`, `[classic.select]`, `[quick.triggers]` y `[quick.actions/produce/build/build_advanced]`.
- `keymaps/en.keys` coincide exactamente 1 a 1 con `KeyMap::loadDefaults()` (0 faltantes y 0 sobrantes en `testKeyMapBalance()`).
- Todas las acciones registradas en `ActionRegistry` tienen su tecla por defecto en `KeyMap::loadDefaults()` y `keymaps/en.keys`, con cero colisiones dentro de cada contexto ni entre `[rts]`/`[quick.triggers]` ni entre `[classic.navigate]`/`[classic]` ni `[classic.select]`/`[classic]`.
- `KeyMap::userFileHeader()` menciona también `[classic]` junto a `[rts]` y las capas rápidas.
- `testKeyMapBalance()` reporta con claridad por sección qué secciones hereda cada idioma de `en.keys` sin falsas alarmas por heredar `[rts]` o `[classic*]` cuando un idioma solo personaliza `[quick.*]`.

## potenciales riesgos

- Verificar que `keymaps/es_LA.keys` y `keymaps/es_ES.keys` hereden limpiamente `[rts]` y `[classic*]` de `en.keys` sin colisionar con `[quick.triggers]`.

## extras 

Como `69a9993` ya implementó `overridesText()`, `writeFile()` y `migrateOldKeys()`, esta historia ya no necesita reimplementar esa persistencia desde cero.

-----------

Implementado y revisado satisfactoriamente (`1949 checks, 0 failures`, 0 advertencias en `g++` y `clang++`):
- `src/core/KeyMap.cpp` y `keymaps/en.keys`: consolidados los 474 defaults exactos en paridad 1 a 1 across 9 secciones (`[rts]`: 147, `[classic]`: 81, `[classic.navigate]`: 18, `[classic.select]`: 6, `[quick.triggers]`: 4, `[quick.actions]`: 54, `[quick.produce]`: 125, `[quick.build]`: 22, `[quick.build_advanced]`: 17), cubriendo el 100 por ciento de las 256 acciones de `ActionRegistry` + las 218 de subcapas rápidas sin colisiones ni teclas reservadas.
- `src/core/KeyMap.h` y `KeyMap::userFileHeader()`: documentación y encabezado de archivo de usuario actualizados para incluir `[classic]`, `[classic.navigate]` y `[classic.select]`.
- `tests/test_core.cpp`: ampliados `testKeyMapFiles()` (paridad 1 a 1 defaults vs `en.keys`, cobertura total de `ActionRegistry`, cero colisiones en los 13 idiomas para `[rts]+[quick.triggers]`, `[classic]+[classic.navigate]` y `[classic]+[classic.select]`) y `testKeyMapBalance()` (reporte limpio por sección).

-------

estado: done
