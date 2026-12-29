como: jugador en modo Sound RTS
quiero: que todas las teclas de [rts] y [quick.triggers] se resuelvan directamente de KeyMap a ActionId sin pasar por remap_ ni escanear códigos vk en duro en RtsControls.cpp
para: eliminar el antipatrón de remapeo tecla-a-tecla, unificar las acciones comunes con Clásico y eliminar listas manuales desincronizadas como movesView y ordersKey

## contexto

Incluso tras `69a9993`, `KeyBindings.cpp` sigue manteniendo `remap_` + `rebuildRemap()` + `applyRemap()` para traducir teclas a sus códigos built-in, `RtsControls.cpp::rtsKey()` (~340 líneas) sigue escaneando `vk == ...` en duro con su lista manual `movesView`, `Session.cpp:178` sigue chequeando `A`/`Enter`/`Backspace` en duro para replays, y `QuickCommands.cpp::tryTriggerQuickLayer()` sigue siendo una ruta paralela de búsqueda.

## enlases de interés

- src/game/RtsControls.cpp
- src/game/Session.h y src/game/Session.cpp
- src/game/QuickCommands.cpp
- src/game/KeyBindings.cpp
- src/core/ActionRegistry.h

## criterios de aceptación 

- Se eliminan por completo `remap_`, `rebuildRemap()` y `applyRemap()` de `Session` (`Session.h`, `KeyBindings.cpp`, `Session.cpp`).
- `Session::syncHookAltKeys()` sincroniza `KeyboardHook::setCapturedAltKeys()` desde `keys_` según el layout activo actual (en Sound RTS: `rts` + `quick.*`; en Clásico: `classic` + `classic.navigate` + `classic.select`), invocándose al iniciar sesión, al cambiar idioma (`cycleLanguage`), al guardar teclas (`saveKeys`) y al cambiar layout (`setRtsControls`).
- Existe `Session::executeCommonAction(ActionId)` para ejecutar en un único lugar las acciones compartidas entre Sound RTS y Clásico (pausa, velocidad +/-, volumen +/-, sonidos on/off, voz, idioma, repetir/anterior mensaje, traducciones faltantes).
- `Session::rtsKey(const KeyEvent&)` resuelve el `ActionId` desde `keys_` en cascada (`"quick.triggers"` -> `"rts"`), valida `allowedInReplay` declarativamente, apaga `follow_` usando `meta.breaksFollow` (eliminando `movesView`), y despacha a `enterQuickLayer(QuickLayer)`, `executeCommonAction(id)` o `executeRtsAction(id)`.
- Se reemplaza la búsqueda paralela `tryTriggerQuickLayer(k)` en `Session::onKey()` por el despacho unificado de los 4 `ActionId` de `[quick.triggers]` llamando directamente a `enterQuickLayer(QuickLayer)`.
- No queda ningún escaneo hardcodeado de teclas de juego (`vk == ...`) en `RtsControls.cpp` (salvo el manejo explícito de `VK_ESCAPE` contextual como tecla reservada del sistema).

## potenciales riesgos

- Asegurar que todas las combinaciones que antes existían en `RtsControls.cpp` pero faltaban en `rtsBindings()` (`F6`, `Shift+F2`, `Keypad Plus/Minus`, `Ctrl+Shift+F12`, `Ctrl+Alt+D`, `Ctrl+Alt+E`) queden mapeadas como `ActionId` en `[rts]` para cero regresiones.

## extras 

Ninguno.

-----------

Implementado y revisado satisfactoriamente (CTest 100% en verde; 0 coincidencias de `remap_`/`rebuildRemap`/`applyRemap`/`tryTriggerQuickLayer`/`movesView`; 151/151 acciones de `[rts]` + `[quick.triggers]` cubiertas):
- `src/game/Session.h` y `src/game/Session.cpp`: añadidos `resolveAction()`, `executeCommonAction(ActionId)` (compartido con Clásico) y `executeRtsAction(ActionId)`; eliminados `remap_`, `rebuildRemap()`, `applyRemap()` y el chequeo manual de `ordersKey` en replay; orden corregido en constructor para inicializar `rts_` antes de `reloadKeys()` y sincronizar `syncHookAltKeys()` al cambiar de layout.
- `src/game/KeyBindings.cpp`: `reloadKeys()` simplificado sin `extraDefaults` manual; añadido `syncHookAltKeys()` adaptado al layout activo (`rts_` vs Clásico).
- `src/game/QuickCommands.cpp`: reemplazado `tryTriggerQuickLayer(const KeyEvent&)` por `enterQuickLayer(QuickLayer)`.
- `src/game/RtsControls.cpp`: `Session::rtsKey()` migrado a resolución directa `KeyMap -> ActionId` (`[quick.triggers]` -> `[rts]`) con `allowedInReplay` y `breaksFollow` declarativos y `executeRtsAction(ActionId)` (único `vk` directo: `VK_ESCAPE` reservado).

-------

estado: done
