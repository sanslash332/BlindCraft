como: jugador de BlindCraft (en Sound RTS o en Clásico)
quiero: abrir F10 -> Configuración -> Atajos de teclado también en modo Clásico y que el editor se construya directamente desde ActionRegistry guardando en keys/<idioma>.ini
para: personalizar cualquier atajo de ambos layouts desde la interfaz accesible y eliminar la lista manual duplicada rtsBindings() de KeyBindings.cpp

## contexto

El commit `69a9993` ya resolvió gran parte del trabajo de `KeyBindings.cpp` para Sound RTS y las 4 subcapas rápidas (páginas, captura, swap en `[rts]`/`[quick.triggers]`, sin swap en subcapas multi-raza, guardado de overrides en `keys/<lang>.ini` y `migrateOldKeys()`). Sin embargo:
1. `GameMenu.cpp:122` sigue ocultando el menú en modo Clásico (`if (rts_)`).
2. `KeyBindings.cpp` sigue manteniendo una lista manual `rtsBindings()` de 131 líneas en lugar de leer desde `ActionRegistry`.
3. Falta soportar las páginas y swaps del layout Clásico (`[classic]`, `[classic.navigate]`, `[classic.select]`) en `openKeyBindings()` y `captureKey()`.

## enlases de interés

- src/game/KeyBindings.cpp
- src/game/GameMenu.cpp
- src/core/ActionRegistry.h
- src/core/KeyMap.h

## criterios de aceptación 

- `GameMenu.cpp` muestra siempre `KEY_BINDINGS` (tanto en Sound RTS como en Clásico).
- Se elimina `Session::rtsBindings()` de `KeyBindings.cpp` y `Session.h`; tanto `openKeyBindings()`, `keyLabel()` como `migrateOldKeys()` consultan directamente `ActionRegistry`.
- Cuando `rts_` está activo, `openKeyBindings()` muestra las páginas de `[rts]`, `[quick.triggers]`, las 4 subcapas `[quick.*]` y Restablecer (igual que hoy, pero alimentado por `ActionRegistry`).
- Cuando `rts_` es falso (Clásico), `openKeyBindings()` muestra las páginas de `[classic]`, `[classic.navigate]`, `[classic.select]` y Restablecer, aplicando swap automático dentro de los contextos que conviven en el mismo submodo (ej. `[classic]` + `[classic.navigate]`, o `[classic]` + `[classic.select]`, sin interferir entre `navigate` y `select`).
- `captureKey()` usa la función centralizada `isReservedSystemKey()` de `ActionRegistry` y llama a `saveKeys()` (que guarda en `keys/<lang>.ini` y sincroniza `KeyboardHook::setCapturedAltKeys()`).
- Desde el editor accesible de ambos modos se puede **añadir un atajo** a una acción sin reemplazar los que ya tiene, respetando las teclas reservadas y las reglas de conflicto del contexto.
- Desde el mismo editor se pueden **borrar todos los atajos** de una acción sin cambiar las demás ni restaurar los valores predeterminados. El editor anuncia que la acción quedó sin atajos, permite volver a añadirle uno y persiste la desvinculación como `none` en `keys/<lang>.ini`, de modo que se conserva al recargar.

## potenciales riesgos

- Al hacer swap en modo Clásico, una tecla en `[classic]` convive tanto con `[classic.navigate]` como con `[classic.select]`, mientras que `[classic.navigate]` y `[classic.select]` son mutuamente excluyentes (pueden compartir `Up/Down/Left/Right/Space`). La regla de detección de conflictos en `captureKey()` debe reflejar exactamente esa relación de contextos compatibles.

## extras 

Ninguno.

-----------

Implementado y verificado por revisión del coordinador (CTest 100% en verde; 0 coincidencias de `rtsBindings`, `struct Binding` ni `reserved(` en `src/`; portabilidad MSVC C++17 auditada):
- `src/game/GameMenu.cpp`: eliminada la condición `if (rts_)` sobre `KEY_BINDINGS` para que F10 -> Configuración -> Atajos de teclado esté disponible tanto en Sound RTS como en Clásico.
- `src/game/Session.h`: eliminado `struct Binding` y `rtsBindings()`; añadido `#include <optional>` explícito, `bool quiet = false` en `openKeyBindings()`, declaración de `openActionKeyMenu()` y `captureAdding_`.
- `src/game/KeyBindings.cpp`:
  - Eliminados `rtsBindings()`, `combo()`, `reserved()` local y constantes locales `kRts`/`kTriggers`/`global()`.
  - `keyLabel()`, `migrateOldKeys()` y `openKeyBindings()` alimentados directamente desde `ActionRegistry` (`actionsInContext`, `actionByConfigKey`, `ActionInfo::showInMenu`, `ActionUiGroup`).
  - Modo Sound RTS muestra las 6 páginas de `[rts]`, `KB_PAGE_QUICK` (`[quick.triggers]`), las 4 subcapas `[quick.*]` y `KB_PAGE_RESET`.
  - Modo Clásico muestra las 5 páginas de `[classic]`, `KB_PAGE_NAVIGATE` (`[classic.navigate]`), `KB_PAGE_SELECT` (`[classic.select]`) y `KB_PAGE_RESET`.
  - Editor accesible por acción: una sola fila por acción listando todos sus atajos; Enter sobre una acción sin atajos captura directamente; Enter sobre una acción con atajos abre `openActionKeyMenu()` (con Escape regresando a la misma fila) para cambiar un atajo concreto, añadir un atajo adicional sin reemplazar los existentes, o borrar todos los atajos (`keys_.unbind()` + `saveKeys()` persistiendo `none` en `keys/<lang>.ini` y anunciando `KB_CLEARED`).
  - `captureKey()` usa `isReservedSystemKey()` y `swapContextsFor()` (`[rts]`+`[quick.triggers]`; `[classic]` con `[classic.navigate]` y `[classic.select]`; cada submodo Clásico solo contra `[classic]` y sí mismo; subcapas `[quick.*]` sin swap), manteniendo `replaceKey()` y `saveKeys()` (con `syncHookAltKeys()`).
  - Corregido el parámetro `quiet = true` al refrescar el menú tras editar/cancelar/borrar/restablecer para no cortar la locución incluso en el elemento 0 de la página 0, y encolado de mensajes si `saveKeys()` falla.
- `docs/KEYS.md`: actualizada la sección "Changing keys" para Sound RTS, Clásico, submenú cambiar/añadir/borrar (`none`) y reglas de conflicto.
- Claves nuevas de idioma referenciadas en `KeyBindings.cpp` para traducir en Historia 006: `KB_PAGE_NAVIGATE`, `KB_PAGE_SELECT`, `KB_CHANGE_KEY` (`{0}`), `KB_ADD_KEY`, `KB_CLEAR_KEYS`, `KB_PRESS_ADD` (`{0}`), `KB_CLEARED` (`{0}`), `KB_ADDED` (`{0}`, `{1}`), `KB_SET_DISPLACED` (`{0}`, `{1}`, `{2}`).

-------

estado: done
