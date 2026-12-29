# Análisis actualizado de cambios: Refactorización del manejo de teclado (keyInputHandlingRefactor)

Estado base analizado: commit `69a9993` ("One key system for the menu and the key files, per language"), que ya incluye nuestro PR #3 (`addShortcutsLayers`) y el merge de `campaign-menus` (`MenuReader`, `Dialogs`, lectura de pantallas de StarCraft).

## 1. Qué adelantó upstream en el commit `69a9993`

Upstream construyó directamente sobre nuestro `KeyMap` y adelantó casi la mitad de la infraestructura planificada originalmente:

1. **Un solo `KeyMap` unificado en `Session` (`keys_` y `keysBase_`)** y archivo de usuario **por idioma**: `keys/<langCode>.ini` (`ctx_.keysDir`) en vez de un único `keys.ini`.
2. **Persistencia de overrides mínimos en `src/core/KeyMap.h/.cpp`**:
   - `overridesText(base)` escribe únicamente las diferencias respecto a `keysBase_` (usando `= none` para desvinculaciones).
   - `writeFile(path, text)` con escritura atómica `.tmp` + `rename` y creación de la carpeta `keys/`.
   - `merge()`, `actions(context)`, `userKeysFile()` y `userFileHeader()`.
3. **Sección `[rts]` creada en `keymaps/en.keys`** (131 acciones con identificadores estables como `map.north`, `squares.own_next`, `units.here`, `workers.idle`, `kind1.one`, `order.next`, `build.find`, `rally.set`, `info.minerals`, `settings.pause`).
4. **Menú `F10 -> Configuración -> Atajos de teclado` (`src/game/KeyBindings.cpp`) ya actualizado para `[rts]` y `[quick.*]`**:
   - Muestra las 6 páginas de Sound RTS, la página de disparadores (`KB_PAGE_QUICK`) y las 4 páginas de las subcapas rápidas (`quick.actions/produce/build/build_advanced`) con nombres localizados desde `Describer::name(...)`.
   - Aplica swap automático entre `[rts]` y `[quick.triggers]`, y asignación sin swap destructivo dentro de las 4 subcapas multi-raza.
   - Guarda automáticamente en `keys/<langCode>.ini` y migra una sola vez el viejo `rts_keys` de `blindcraft.ini` (`migrateOldKeys()`).
5. **Empaquetado y pruebas**: `keymaps/` añadido al zip de release en `.github/workflows/build.yml`, `keys/` añadido a `.gitignore`, 5 nuevas claves `KB_*` añadidas a los 13 `.lang`, y `testKeyOverrides()` añadido a `tests/test_core.cpp`.

## 2. Qué problemas siguen abiertos (lo que realmente falta refactorizar)

A pesar del gran avance en persistencia y menú, el núcleo del antipatrón sigue intacto:

### 2.1. `RtsControls.cpp` sigue escaneando teclas fijas mediante parche `remap_`
- `KeyBindings.cpp` aún traduce la tecla presionada a la "tecla built-in" mediante `remap_` + `rebuildRemap()` + `applyRemap()`.
- `Session::rtsKey()` (`src/game/RtsControls.cpp`, ~340 líneas) sigue haciendo `if (vk == 'Q')`, `switch (vk)` sobre códigos virtuales en duro.
- Siguen existiendo listas manuales desincronizadas:
  - `movesView` en `RtsControls.cpp` (14 combinaciones hardcodeadas para apagar `follow_`).
  - `ordersKey` en `Session.cpp:178` (`A`, `Enter`, `Backspace` hardcodeados para bloquear órdenes en replays).
  - Teclas reales de `RtsControls.cpp` ausentes en `rtsBindings()` / `[rts]`: `F6` (repetir), `Shift+F2` (anterior), `Keypad Plus`/`Keypad Minus` (volumen), `Ctrl+Shift+F12` (traducciones faltantes), `Ctrl+Alt+D` y `Ctrl+Alt+E` (todos los trabajadores inactivos).
- `[quick.triggers]` sigue entrando por una ruta paralela (`tryTriggerQuickLayer()` en `QuickCommands.cpp`) en lugar de compartir el mismo despachador `KeyMap -> ActionId`.

### 2.2. No existe `ActionRegistry` ni `ActionId`
- El catálogo de acciones de `[rts]` sigue viviendo dentro de `Session::rtsBindings()` (acoplado a `Session` y `ctx_.t(...)`, no portable en `src/core/`, sin metadatos declarativos `allowedInReplay` ni `breaksFollow`).

### 2.3. El modo Clásico (BlindCraft) quedó 100% sin migrar
- `GameMenu.cpp:122` sigue ocultando el editor de atajos en Clásico (`if (rts_)`).
- `Session.cpp` (`globalKey()`, `navigateKey()`, `selectKey()`, ~215 líneas) sigue 100% hardcodeado con `vk`, duplicando volumen, velocidad, pausa, voz, idioma, sonidos y traducciones faltantes respecto a `RtsControls.cpp`, y manteniendo su propio `switch (k.vk)` hardcodeado para replays (`Session.cpp:187-194`).
- No existen las secciones `[classic]`, `[classic.navigate]` ni `[classic.select]` en `KeyMap` ni en `keymaps/en.keys`.

### 2.4. `KeyboardHook` conserva hardcodeo y restricción `rts_` para `Alt`
- En `src/platform/KeyboardHook.cpp:181`:
  `const bool ours = rts_.load() && (extraAlt || vk == 'R' || vk == 'G' || vk == 'E' || vk == 'D' || vk == 'S' || vk == 'W' || vk == VK_PRIOR || vk == VK_NEXT);`
- Todavía tiene las 8 teclas `Alt` en duro y bloquea toda combinación `Alt` cuando `rts_` es falso (impidiendo atajos con `Alt` en modo Clásico).

### 2.5. Desbalance introducido en `KeyMap::loadDefaults()` vs `keymaps/en.keys`
- El commit `69a9993` agregó los 131 ítems de `[rts]` a `keymaps/en.keys` y a `Session::rtsBindings()`, pero NO los puso en `KeyMap::loadDefaults()` (`src/core/KeyMap.cpp`).
- Esto provoca que `testKeyMapBalance()` avise un desajuste (`en.keys` tiene 353 entradas frente a 222 en `loadDefaults()`), y que `es_LA.keys` y `es_ES.keys` reporten 131 entradas faltantes frente a `en.keys` (aunque en ejecución heredan `[rts]` de `en.keys` sin fallar).

## 3. Auditoría de campañas y pantallas de StarCraft (`MenuReader` / `Dialogs`)

El merge de `campaign-menus` añadió lectura accesible de los menús nativos de StarCraft (menú principal, campañas, briefings, pantalla de puntuación y cuadros emergentes en partida):
- En `src/platform/KeyboardHook.cpp:25-36` y `src/game/MenuReader.cpp:369-388`, `MenuReader` intercepta mediante `StarCraftKeys`:
  - `StarCraftKeys::Buttons`: `Up`, `Down`, `Home`, `End`, `Tab`/`Shift+Tab`, `Enter`, `Space`, `F1`, `F2`.
  - `StarCraftKeys::Typing`: solo `Tab`, `F1`, `F2` (el resto llega al cuadro de texto o lista de StarCraft).
- Conclusión sobre añadir estas teclas al `KeyMap`:
  - **No conviene hacer configurables `Up/Down/Home/End/Tab/Enter/Space` en `MenuReader`**: funcionan igual que `MenuStack` (navegación universal de diálogos) y además `MenuReader` corre fuera de `Session` y debe dejar intactas las letras nativas de los menús de StarCraft (`S`, `M`, `Esc`, etc.).
  - **Sí conviene documentarlas explícitamente** como teclas fijas de navegación de diálogos (junto a `MenuStack`), y tener presente la nueva opción de campaña `screen_text` (`GameMenu.cpp:115`, leer texto de pantalla de StarCraft) por si en el futuro se desea añadir un `ActionId` opcional para alternarla con atajo en partida.
  - También conviene respetar `Ctrl+Shift+F2` (reporte de errores, ya marcado como tecla reservada en `KeyBindings.cpp:40` y ejecutado en `Session.cpp:150`).

## 4. Conclusión sobre el impacto en el trabajo

El commit `69a9993` no rompió nuestras capas rápidas (`QuickCommands` sigue limpio y funcionando sobre `keys_`), nos ahorró aproximadamente un 40-50% del trabajo de persistencia y menú de `F10`, y estableció convenciones públicas que debemos respetar para mantener compatibilidad total con upstream:
- Sección Sound RTS nombrada **`[rts]`** (con los 131 IDs ya definidos en `keymaps/en.keys`, NO renombrar a `[soundrts]`).
- Overrides del usuario en **`keys/<langCode>.ini`** (`ctx_.keysDir`), usando `overridesText(keysBase_)`.

Nuestro trabajo ahora queda más limpio y enfocado: crear `ActionRegistry` (`ActionId`), migrar los despachadores de `RtsControls.cpp` y `Session.cpp` (Sound RTS + Clásico + acciones compartidas) eliminando `remap_`/`applyRemap()`, limpiar las 8 teclas `Alt` de `KeyboardHook`, incorporar Clásico a `keymaps/` y a `F10 -> Atajos de teclado`, y equilibrar `loadDefaults()` / `.lang` / tests.
