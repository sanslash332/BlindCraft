# Decisiones técnicas (actualizadas al estado de `main` / commit `69a9993`)

## 1. Compatibilidad total con las convenciones de upstream (`69a9993`)

Para evitar rupturas con `main` ni con archivos `keys/<lang>.ini` existentes de jugadores:
1. Se conserva el nombre de sección **`[rts]`** (y los 131 `configKey` ya publicados en `keymaps/en.keys`: `map.north`, `workers.idle`, `order.next`, `settings.pause`, etc.).
2. Se conserva el modelo de persistencia por idioma **`keys/<langCode>.ini`** (`ctx_.keysDir`) usando `KeyMap::overridesText(keysBase_)` y `KeyMap::writeFile()`.
3. Se conserva `migrateOldKeys()` para migrar `rts_keys` antiguo de `blindcraft.ini` hacia `keys/<langCode>.ini`, pero basándolo en `ActionRegistry` en vez de `rtsBindings()`.

## 2. Contextos en `KeyMap` y jerarquía de resolución

Contextos oficiales en `KeyMap` y `keymaps/*.keys`:
- `[rts]`: todas las acciones del layout Sound RTS (los 131 IDs existentes + alias faltantes como `info.repeat2`, `info.previous2`, `settings.volume_up2`, `settings.volume_down2`, `settings.missing_translations`, `workers.all_idle`, `workers.square_all_idle`).
- `[quick.triggers]`: los 4 disparadores de capas rápidas (`layer.actions`, `layer.produce`, `layer.build`, `layer.build_advanced`).
- `[quick.actions]`, `[quick.produce]`, `[quick.build]`, `[quick.build_advanced]`: las ~218 órdenes dinámicas enlazadas por `MenuItem::orderId`.
- `[classic]`: acciones globales del layout Clásico (BlindCraft).
- `[classic.navigate]`: acciones específicas del submodo Navegación en Clásico (flechas, flechas rápidas, saltar en dirección, seleccionar unidad/mismo tipo, ciclar pila `N`/`Shift+N`, lista filtrada `PgUp`/`PgDn`).
- `[classic.select]`: acciones específicas del submodo Selección por categorías en Clásico (izquierda/derecha categoría, arriba/abajo unidad, seleccionar `Space`, agregar categoría `Ctrl+A`).

Nota sobre acciones compartidas (`executeCommonAction`):
- En lugar de mover `settings.*` fuera de `[rts]` (lo cual rompería las claves `settings.pause`, `settings.volume_up`, etc. ya publicadas en `keymaps/en.keys` y `keys/<lang>.ini` por `69a9993`), las acciones comunes se implementan en un **único handler compartido `Session::executeCommonAction(ActionId)`** invocado tanto desde `[rts]` (`settings.pause`, `settings.volume_up`, `settings.faster`, etc.) como desde `[classic]` (`classic.pause`, `classic.volume_up`, `classic.faster`, etc.)!
- De ese modo eliminamos el 100% de la duplicación de código en C++ entre Sound RTS y Clásico **sin romper ni una sola clave de `[rts]` publicada en upstream**, y manteniendo sus teclas por defecto distintas (`Home`/`End`/`Ctrl+F12` en `[rts]` frente a `Ctrl+Page Up`/`Ctrl+Page Down`/`Ctrl+L` en `[classic]`) de forma totalmente transparente.

Jerarquía de resolución en `Session::onKey()`:
1. Teclas fijas del sistema antes de layouts: `Ctrl+Shift+F2` (reporte de errores), `F10` (menú de partida), `captureKey(k)`, `Ctrl+Shift+F1` (cambiar entre Sound RTS y Clásico), `MenuStack` si hay menú abierto.
2. En modo Sound RTS (`rts_ == true`):
   - Si `quickLayer_ != None`: `handleQuickKey(k)` (estricto "aciertas o nada", `KeyMap -> orderId -> currentOrders()`).
   - Si no: busca `ActionId` en `[quick.triggers]` y luego en `[rts]`. Valida `allowedInReplay` declarativamente, apaga `follow_` si `breaksFollow`, y despacha a `enterQuickLayer()`, `executeCommonAction()` o `executeRtsAction()`.
3. En modo Clásico (`rts_ == false`):
   - Busca `ActionId` en `[classic.select]` (si `mode_ == Mode::Select`) o `[classic.navigate]` (si `mode_ == Mode::Navigate`), y luego en `[classic]`.
   - Valida `allowedInReplay` declarativamente y despacha a `executeCommonAction()` o `executeClassicAction()`.

## 3. Catálogo declarativo `ActionRegistry` (`src/core/ActionRegistry.h/.cpp`)

Cada acción fija de UI se declara una sola vez en `src/core/ActionRegistry.cpp` con:
- `ActionId id`
- `const char* configKey` (ej. `"map.north"`, `"layer.actions"`, `"classic.build_menu"`)
- `const char* context` (`"rts"`, `"quick.triggers"`, `"classic"`, `"classic.navigate"`, `"classic.select"`)
- `ActionUiGroup group` (`Map`, `Targets`, `Units`, `Orders`, `Info`, `Settings`, `QuickTriggers`, `Navigate`, `Select`)
- `const char* labelLangKey` + `const char* labelArg` (para construir el menú `F10` sin listas duplicadas; `labelArg` soporta claves traducibles como `DIR_N` / `SLOT_0` o literales como `"2"`..`"9"`)
- `bool allowedInReplay` (reemplaza el chequeo manual `ordersKey` en Sound RTS y el `switch (k.vk)` de replay en Clásico)
- `bool breaksFollow` (reemplaza la lista manual `movesView` en `RtsControls.cpp`)
- `bool showInMenu` (true para aparecer en `F10 -> Atajos de teclado`)

### Qué entra en `ActionRegistry` vs qué permanece en `MenuItem::orderId`
- Los **4 disparadores** (`layer.actions`, `layer.produce`, `layer.build`, `layer.build_advanced`) SÍ son `ActionId` en `ActionRegistry` (`context = "quick.triggers"`, `allowedInReplay = false`), eliminando `tryTriggerQuickLayer()` como ruta paralela.
- Las **~218 órdenes internas** de las 4 subcapas rápidas permanecen enlazadas por `MenuItem::orderId` + `KeyMap` (son entidades dinámicas de BWAPI, obtienen sus nombres gratis desde `Describer::name()`, y permiten compartir teclas entre razas sin swap destructivo).

### Teclas fijas excluidas deliberadamente de `KeyMap`
- Teclas reservadas del sistema (`isReservedSystemKey` centralizada en `src/core/ActionRegistry.h`): `F10`, `F11`, `F7`, `Escape`, `PrintScreen`, `Alt+Tab`, `Alt+F4`, `Ctrl+Shift+F1`, `Ctrl+Shift+F2`.
- Navegación universal de diálogos: `MenuStack` y `MenuReader` (pantallas y campañas de StarCraft: `Up/Down/Home/End/Tab/Enter/Space/F1/F2`), que operan incluso fuera de `Session` y no deben colisionar con las hotkeys nativas de los menús de StarCraft.

## 4. Eliminación total de `remap_` y limpieza de `KeyboardHook`

1. En `Session` (`Session.h` y `KeyBindings.cpp`):
   - Se eliminan por completo `remap_`, `rebuildRemap()`, `applyRemap()` y `rtsBindings()`.
   - `Session::reloadKeys()` carga la cascada desde `KeyMap::loadDefaults()` -> `keymaps/en.keys` -> `keymaps/<lang>.keys` -> `keys/<lang>.ini` (ya sin necesitar `extraDefaults` manual en `Session`), ejecuta `migrateOldKeys()` si hubiera `rts_keys` antiguo, y sincroniza las teclas `Alt` con `KeyboardHook`.
2. En `KeyboardHook` (`src/platform/KeyboardHook.h/.cpp`):
   - Se eliminan las 8 letras `Alt` hardcodeadas en `KeyboardHook.cpp:181`.
   - Se renombra `setExtraAltKeys` / `extraAltKeys_` a `setCapturedAltKeys` / `capturedAltKeys_` (manteniendo el arreglo simple y lock-free `std::atomic<bool>[256]`).
   - En `KeyboardHook::handle()`, `if (alt)` consulta únicamente `capturedAltKeys_[vk].load(std::memory_order_relaxed)` sin depender de `rts_.load()`, porque `Session::syncHookAltKeys()` calcula la tabla exacta para el layout activo actual (en Sound RTS: `rts` + `quick.*`; en Clásico: `classic` + `classic.navigate` + `classic.select`) y se llama al iniciar sesión, al cambiar idioma (`cycleLanguage`), al guardar atajos (`saveKeys`) y al cambiar de layout (`setRtsControls`).

## 5. Balance limpio en `KeyMap::loadDefaults()` y `keymaps/*.keys`

- `KeyMap::loadDefaults()` incluirá TODOS los defaults: `[rts]`, `[classic]`, `[classic.navigate]`, `[classic.select]`, `[quick.triggers]` y `[quick.actions/produce/build/build_advanced]`.
- `keymaps/en.keys` incluirá exactamente el mismo conjunto completo (corrigiendo el desajuste `en.keys: 353 vs defaults: 222`).
- En `testKeyMapBalance()`, para los archivos de idioma que solo sobrescriben ciertas secciones (como `es_LA.keys` y `es_ES.keys`, que sobrescriben `[quick.*]` y heredan `[rts]` y `[classic*]` de `en.keys`), el reporte distinguirá por sección qué secciones tienen overrides explícitos y cuáles se heredan limpiamente de `en.keys`, haciendo el reporte aún más claro y útil.
