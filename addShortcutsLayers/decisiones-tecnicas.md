# Decisiones técnicas: Subcapas de shortcuts y KeyMap por contextos

## 1. Arquitectura general compatible con refactorizaciones futuras

En lugar de construir una tabla desechable solo para shortcuts, se introduce el componente base `KeyMap` en `src/core/KeyMap.h/.cpp` (portable, sin dependencias de Windows ni BWAPI). Este componente servirá tanto para las 4 subcapas de shortcuts hoy como para migrar el resto de los atajos de Sound RTS y Clásico en el futuro.

## 2. Estructura de `KeyMap` (`src/core/KeyMap.h/.cpp`)

- Secciones INI soportadas directamente (reutilizando convenciones de `IniFile` / `KeyCombo`):
  - `[quick.triggers]`: `layer.actions`, `layer.produce`, `layer.build`, `layer.build_advanced`.
  - `[quick.actions]`: `act.*` y `tech.*`.
  - `[quick.produce]`: `train.*`, `addon.*`, `morph.*`, `research.*`, `upgrade.*`.
  - `[quick.build]`: `build.*` (edificios básicos de Terran, Zerg y Protoss).
  - `[quick.build_advanced]`: `build.*` (edificios avanzados de Terran, Zerg y Protoss).
- Multiplicidad controlada: dentro de un contexto, una misma `KeyCombo` puede corresponder a múltiples `actionId` (por ejemplo, `B` en `[quick.build]` mapea a `build.Terran_Barracks`, `build.Protoss_Gateway` y `build.Zerg_Spawning_Pool`). Al consultar `actionsFor(context, combo)`, se devuelven todos los `actionId` asociados y la lógica de partida selecciona el que realmente está presente en las órdenes disponibles para la selección actual.
- Reasignación limpia: cuando un nivel superior en la cascada asigna `actionId = nuevaTecla`, el mapa elimina la tecla anterior de ese mismo `actionId` dentro de ese contexto antes de registrar la nueva, evitando teclas fantasma heredadas del nivel anterior.
- Soporte para desvincular: `actionId = none` (o vacío) elimina el atajo de esa acción en el nivel correspondiente.
- Cascada de carga de 4 niveles (de menor a mayor prioridad):
  1. `loadDefaults()` en C++ (garantiza funcionamiento aunque falte la carpeta `keymaps/`).
  2. `keymaps/en.keys` (respaldo oficial en inglés).
  3. `keymaps/<langCode>.keys` (si `langCode != "en"` y el archivo existe).
  4. `keys.ini` del usuario junto a `blindcraft.ini` (máxima prioridad).
- Generación de `keys.ini`: `ensureUserKeysFile(path)` crea el archivo si no existe todavía, escribiendo un encabezado claro con explicación, ejemplo comentado y advertencia de sobrescritura/colisiones.

## 3. Desacoplamiento dinámico de teclas `Alt` en `KeyboardHook`

- Se añade a `KeyboardHook` (`src/platform/KeyboardHook.h/.cpp`) una tabla atómica lock-free directa de 256 entradas (`std::atomic<bool> extraAltKeys_[256]`, inicializada a `false` en el constructor) y el método `setExtraAltKeys(const std::array<bool, 256>& vks)`.
- En `KeyboardHook::handle()`, cuando `alt` está presionado y `rts_` está activo, se permite pasar si el `vk` está en la lista existente O en `extraAltKeys_[vk]` (excluyendo siempre `Alt+Tab` y `Alt+F4`).
- `Session::reloadQuickKeyMap()` recalcula el mapa de `KeyMap` (al iniciar sesión y cada vez que cambia el idioma en `cycleLanguage()`) y sincroniza inmediatamente `extraAltKeys_` con todos los `vk` que tengan `alt == true` en `[quick.triggers]` y en las cuatro subcapas.
- Beneficio: si el usuario cambia en `keys.ini` `layer.actions = Alt+Q`, el hook lo interceptará automáticamente sin modificar código C++.

## 4. Etiquetado de órdenes sin duplicar reglas de BWAPI

- En `src/game/Menu.h`, `MenuItem` incorpora:
  - `std::string orderId;` (identificador estable independiente del idioma).
  - `QuickLayer layer = QuickLayer::None;` (capa a la que pertenece la orden).
  - `bool immediate = false;` (true si se ejecuta sin necesidad de elegir casilla/objetivo).
- En `src/game/Commands.cpp`:
  - `actionMenu()` asigna `orderId`, `QuickLayer::Actions` o `QuickLayer::Produce`, e `immediate` a cada ítem.
  - Para habilidades (`ut.abilities()`), las habilidades sin objetivo (`Stim_Packs`, `Archon_Warp`, `Dark_Archon_Meld`, `Restoration` no - Restoration tiene objetivo, `Healing` tiene objetivo; solo las que realmente se usan sin objetivo como `Stim_Packs`, `Archon_Warp`, `Dark_Archon_Meld`) se marcan `immediate = true` y el resto `immediate = false`.
  - `buildPage()` asigna `orderId = "build." + t.getName()`, `immediate = false` y clasifica cada edificio en `QuickLayer::Build` o `QuickLayer::BuildAdvanced` mediante una función auxiliar `isAdvancedBuilding(UnitType)` fiel a la división oficial de StarCraft: Brood War.

## 5. Clasificación oficial de Build vs Advanced Build

Siguiendo la tarjeta de comandos oficial de StarCraft: Brood War:
- Terran Build (`[quick.build]`): Command Center, Supply Depot, Refinery, Barracks, Engineering Bay, Missile Turret, Academy, Bunker.
- Terran Advanced Build (`[quick.build_advanced]`): Factory, Starport, Science Facility, Armory.
- Zerg Build (`[quick.build]`): Hatchery, Creep Colony, Extractor, Spawning Pool, Evolution Chamber, Hydralisk Den.
- Zerg Advanced Build (`[quick.build_advanced]`): Spire, Queens Nest, Nydus Canal, Ultralisk Cavern, Defiler Mound.
- Protoss Build (`[quick.build]`): Nexus, Pylon, Assimilator, Gateway, Forge, Photon Cannon, Cybernetics Core, Shield Battery.
- Protoss Advanced Build (`[quick.build_advanced]`): Robotics Facility, Stargate, Citadel of Adun, Robotics Support Bay, Fleet Beacon, Templar Archives, Observatory, Arbiter Tribunal.

## 6. Máquina de estados de escucha en `src/game/QuickCommands.cpp`

- Estado en `Session`: `QuickLayer quickLayer_ = QuickLayer::None;` y `KeyMap quickKeys_;`.
- Activación (`tryTriggerQuickLayer`):
  - Se evalúa en `Session::onKey()` (en modo Sound RTS, antes de `rtsKey`, y solo si no es replay/observador).
  - Consulta `quickKeys_.actionsFor("quick.triggers", combo)`.
  - Si coincide con `layer.actions`, `layer.produce`, `layer.build` o `layer.build_advanced`:
    - Si `selection_` está vacía: sonido de error y `NO_UNITS_SELECTED`.
    - Busca órdenes disponibles en `currentOrders()` filtradas por esa `QuickLayer`.
    - Si no hay ninguna orden en esa capa para la selección actual: sonido de error y mensaje específico (sin entrar en modo escucha).
    - Si hay órdenes: fija `quickLayer_`, reproduce `modeChange` y anuncia el nombre corto de la capa.
- Resolución al pulsar la siguiente tecla (`handleQuickKey`):
  - Siempre pone `quickLayer_ = QuickLayer::None` antes de salir (política estricta "aciertas o nada", jamás atrapa el teclado).
  - Si es `Escape`: sonido `deselect` y anuncia cancelación.
  - Si es `F1`: anuncia un resumen breve de las teclas rápidas disponibles para la selección actual en esa capa (y también cierra la capa para respetar la regla de no atrapar).
  - Para cualquier otra tecla:
    - Construye el `KeyCombo` (ignorando `shift` al buscar en el contexto de la capa si el usuario usó `Shift+<letra>` para encolar, o buscando primero exacto y luego sin `shift`, permitiendo además encolar con `Shift` si aplica).
    - Cruza `quickKeys_.actionsFor(contextName, combo)` contra las órdenes de `currentOrders()` en esa `QuickLayer`.
    - Si no hay coincidencia: sonido de error y aviso corto (`QUICK_NO_MATCH`).
    - Si hay coincidencia:
      - Siempre enfoca `orderKey_ = orderName(item.label)` y `lastRunOrder_ = orderKey_` (para que `Enter` inmediato repita o encole otro igual!).
      - Si `item.immediate`: ejecuta `item.run()` de inmediato (con `queueNext_ = k.shift`).
      - Si `!item.immediate`: reproduce `menuMove` y anuncia la orden usando el mismo helper de anuncio que `cycleOrder()` (incluyendo si un edificio cabe en la casilla actual).
- Cancelación de seguridad: `F10`, `Pause`, cambio de esquema (`setRtsControls`) y `onEnd` reinician `quickLayer_ = QuickLayer::None`.

## 7. Gestión de archivos `keymaps/` y compilación

- `Context` añade `std::string keymapsDir;` y `std::string userKeysPath;`, inicializados en `main.cpp` junto a `langDir` y `configPath`.
- `CMakeLists.txt` copia `keymaps/` junto a `lang/` en el `POST_BUILD` de `BlindCraft`, y agrega `src/core/KeyMap.cpp` a `blindcraft_core` y `src/game/QuickCommands.cpp` a `BlindCraft`.
- Se proveen `keymaps/en.keys`, `keymaps/es_LA.keys`, `keymaps/es_ES.keys` completos y archivos `.keys` coherentes para los demás idiomas presentes en `lang/`.
