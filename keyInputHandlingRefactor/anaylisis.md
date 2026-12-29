# Análisis arquitectónico del manejo de teclado e interfaces de jugabilidad en BlindCraft

## 1. Resumen ejecutivo

La sospecha inicial es correcta: en el estado actual del proyecto, el esquema de teclado y el modelo de presentación e interacción con el mapa y las unidades están fuertemente acoplados bajo un único indicador booleano (`Session::rts_`, replicado como `KeyboardHook::rts_` y persistido como `controls = soundrts | classic`).

Este acoplamiento genera varios antipatrones que dificultan el mantenimiento, la evolución de nuevas interfaces y la personalización de atajos:

1. Una clase monolítica (`Session`) que concentra dos interfaces completas de usuario junto con el estado de la partida.
2. Escaneo en duro de códigos de tecla (`vk`) y modificadores mezclado directamente con lógica de negocio.
3. Duplicación de funciones globales y estructuras de estado entre el modo Sound RTS y el modo Clásico.
4. Fuga de reglas de alto nivel hacia el hook de teclado de bajo nivel de Windows (`KeyboardHook`).
5. Una capa de personalización de teclas parcial que solo cubre Sound RTS y opera como un traductor tecla-a-tecla (`tecla física -> tecla por defecto`) en lugar de vincular teclas a acciones lógicas identificables.

---

## 2. Diagnóstico del acoplamiento entre teclado y presentación

En el código actual, el booleano `rts_` (`src/game/Session.h:361`) no representa únicamente un perfil de atajos, sino que controla simultáneamente cuatro responsabilidades distintas:

### 2.1. Modelo espacial y presentación del mapa
- Cuando `rts_` está activo (modo Sound RTS, `src/game/RtsControls.cpp`): el mapa se divide en una cuadrícula de casillas (`squareSize` por `squareSize` cuadros, por defecto 8x8, nombradas como `a1`, `b4`, etc.), con un estado opcional `zoom_` para bajar a cuadros individuales (`TilePosition`).
- Cuando `rts_` está desactivado (modo Clásico, `src/game/Session.cpp` y `src/game/Navigation.cpp`): el mapa se recorre cuadro por cuadro (`cursor_`) usando filtros (`Filter::Map`, `OwnBuildings`, `OwnUnits`, `Enemies`, `Resources`, `IdleWorkers`) y dos submodos explícitos (`Mode::Navigate` y `Mode::Select`).

### 2.2. Modelo de selección, objetivos y seguimiento
- En Sound RTS: selección rápida por roles y franjas de soldados (`Q`, `W`, `E`, `D`, `S`, `R..P`, `F..;`), objetivo individual dentro de la casilla (`target_`), seguimiento automático de unidades (`follow_`) y 4 marcadores en `markers_` (`2..5`).
- En Clásico: selección mediante modo `Select` con categorías dinámicas (`categories_`), foco dentro de una pila en el cuadro actual (`stackIndex_`), grupos `0..9` y 3 marcadores separados en `bookmarks_` (`T`, `Y`, `U`).

### 2.3. Modelo de ejecución de órdenes
- En Sound RTS: lista lineal ciclable de órdenes sobre la marcha (`A` / `Shift+A` selecciona `orderKey_`, `Enter` ejecuta, `Backspace` ejecuta la orden por defecto, `Alt+G` repite la última orden).
- En Clásico: menús modales (`Enter` abre menú de acciones, `B` abre menú de construcción, `F` abre menú de producción) combinados con teclas directas de comando (`A`, `M`, `S`, `P`, `G`, `D`).

### 2.4. Reglas de captura en el hook de Windows
- `src/platform/KeyboardHook.cpp` recibe el estado `rts_` mediante `setRtsControls(bool)`.
- En las líneas 169-195, el hook decide en duro qué combinaciones `Alt` pertenecen a BlindCraft (`R`, `G`, `E`, `D`, `S`, `W`, `PageUp`, `PageDown` solo si `rts_` es verdadero) y qué tecla abre el chat (`F7` en Sound RTS frente a `Shift+Enter` en Clásico).

### 2.5. Dispersión del flag `rts_` por todo el código
El acoplamiento se filtra en múltiples módulos ajenos a la entrada de teclado:
- `src/game/Commands.cpp` (líneas 86, 132, 235, 285, 544, 609, 632): repite 7 veces la condición `rts_ && !zoom_` para decidir si operar sobre una casilla o sobre un cuadro individual.
- `src/game/BuildLayer.cpp` (línea 202): consulta `if (zoom_ || !rts_)` para variar cómo anuncia la construibilidad.
- `src/game/MapInfo.cpp` (línea 170): consulta `if (rts_)` para decidir si saltar a una casilla o a un cuadro.
- `src/game/GameMenu.cpp` (líneas 116-117): oculta el submenú de atajos de teclado cuando `rts_` es falso.
- `src/game/Session.cpp` (líneas 21, 81, 97, 134, 145): bifurca el arranque, el bucle `onFrame` (`followGroup`), la ayuda inicial y todo el despacho de teclado.

---

## 3. Antipatrones identificados

### 3.1. Clase Dios (God Class) en `Session`
`Session` (`src/game/Session.h`, 373 líneas en la declaración) está fragmentada en más de diez archivos `.cpp` pero mantiene toda la complejidad en un único espacio de estado privado. Mezcla estado del motor de partida, tracking de unidades y niebla de guerra, helpers automáticos, dos interfaces completas de navegación/selección, gestión de menús y remapeo de teclas. Cualquier cambio en una interfaz obliga a tocar miembros privados compartidos con el resto de la sesión.

### 3.2. Escaneo en duro de teclas mezclado con lógica de negocio
- `Session::rtsKey` (`src/game/RtsControls.cpp:581-923`) supera las 340 líneas de condicionales `if (vk == ...)` y `switch (vk)`.
- `Session::globalKey`, `navigateKey` y `selectKey` (`src/game/Session.cpp:165-363`) repiten el mismo patrón en otras 200 líneas.
- Dentro de los mismos bloques que detectan códigos `vk` se ejecuta directamente lógica de dominio (por ejemplo, el cálculo multi-raza de suministros dentro de `case 'C'`, el ajuste de volumen en `VK_HOME`/`VK_END`, o la gestión de rally en `'M'`).
- Además existen listas secundarias de teclas escritas a mano que se deben mantener sincronizadas manualmente:
  - En `Session.cpp:148`: `key.vk == 'A' || key.vk == VK_RETURN || key.vk == VK_BACK` para bloquear órdenes en replays en Sound RTS.
  - En `Session.cpp:157-161`: lista separada de `vk` permitidos en replays para modo Clásico.
  - En `RtsControls.cpp:588-591`: lista `movesView` con 14 combinaciones de teclas escritas a mano para desactivar `follow_`.

### 3.3. Duplicación de acciones globales y estado entre esquemas
Acciones que deberían ser independientes del esquema de interfaz están duplicadas en `Session.cpp` y `RtsControls.cpp`: subir/bajar volumen, velocidad del juego, pausa, cambio de salida de voz, cambio de idioma, activar/desactivar sonidos, ir a la base, ir a la última alerta, repetir/retroceder historial de mensajes y exportar traducciones faltantes. Incluso los marcadores de mapa existen por duplicado (`bookmarks_[3]` para Clásico y `markers_[4]` para Sound RTS).

### 3.4. Fuga de abstracción hacia el hook del sistema operativo
`KeyboardHook` no debería saber qué significa "modo Sound RTS" ni contener una lista fija de teclas con `Alt`. Esto provoca además un fallo real con el remapeo actual: si el usuario intenta reasignar una acción a una combinación como `Alt+Q` o `Alt+F`, el hook de Windows no la interceptará y la dejará pasar a StarCraft o al sistema operativo porque no está en la lista fija de la línea 170 de `KeyboardHook.cpp`.

---

## 4. Análisis de la capa actual de personalización de teclas

### 4.1. Cómo funciona hoy
Sí existe una capa básica de personalización en `src/game/KeyBindings.cpp` apoyada por `src/core/KeyCombo.h` y `src/core/KeyCombo.cpp`:
- Se accede desde el menú de partida (`F10` -> Configuración -> Atajos de teclado) solo cuando `rts_` está activo.
- Permite capturar una tecla nueva en vivo (`captureKey`), intercambiando automáticamente la tecla desplazada para no dejar acciones sin tecla.
- Se guarda en `blindcraft.ini` en una sola línea bajo la clave `rts_keys`, con formato `TeclaPresionada=TeclaPorDefecto`, por ejemplo:
  `rts_keys = Ctrl+Q=Q;Q=Ctrl+Q`
- Antes de llamar a `rtsKey`, `Session::onKey` ejecuta `applyRemap(key)`, que reemplaza el `vk` y modificadores del evento recibido por la combinación por defecto correspondiente.

### 4.2. Limitaciones y problemas de este diseño
1. Solo cubre Sound RTS: el modo Clásico no tiene acceso al menú de atajos ni carga ningún mapa de teclas configurable.
2. Remapeo tecla-a-tecla en lugar de tecla-a-acción: `remap_` es `std::map<uint32_t, uint32_t>`. El código interno sigue haciendo escaneo en duro de las teclas por defecto. Esto trae tres consecuencias negativas:
   - Si en el futuro cambia una tecla por defecto en el código, se corrompen las configuraciones guardadas por los usuarios.
   - Editar `blindcraft.ini` a mano es incómodo y propenso a errores: el archivo no nombra la acción, sino otra tecla, y el usuario tiene que recordar intercambiar ambos lados si no quiere provocar colisiones o perder acciones.
   - No permite asignar la misma tecla física a acciones distintas en contextos distintos ni desvincular limpiamente una acción.
3. Desincronización entre catálogo del menú y código real: `rtsBindings()` (`KeyBindings.cpp:31-141`) lista manualmente las combinaciones visibles en el menú, separadas de `rtsKey()`. Hay teclas activas en `rtsKey()` que no figuran en `rtsBindings()` (por ejemplo `F6`, `Shift+F2`, `Ctrl+Shift+F12`, `+`/`-` del teclado numérico, `Ctrl+Alt+D`, `Ctrl+Alt+E`).
4. Incompatibilidad con combinaciones `Alt` personalizadas por culpa de la lista fija en `KeyboardHook.cpp`.
5. Teclas reservadas repetidas en tres sitios distintos (`KeyboardHook.cpp`, `Session.cpp` y `KeyBindings.cpp`).

---

## 5. Propuesta de arquitectura para ordenar el sistema

El objetivo es desacoplar completamente cuatro conceptos:
1. Qué acciones existen en el juego (Acciones Lógicas).
2. Cómo se presenta e interactúa con el mapa y las unidades (Interfaces de Jugabilidad).
3. Qué tecla dispara cada acción en cada contexto (Configuración de Teclas).
4. Cómo se captura y enruta una pulsación según el estado actual (Enrutador de Entrada y Hook desacoplado).

### 5.1. Capa 1: Catálogo de acciones lógicas (`ActionId` y `ActionRegistry`)
Definir un catálogo único de acciones con identificador estable en texto (para configuración) y enum interno (para rendimiento):

- Identificadores estables de ejemplo:
  - Globales de partida: `sys.pause`, `sys.speed_up`, `sys.speed_down`, `sys.volume_up`, `sys.volume_down`, `sys.toggle_sounds`, `sys.cycle_speech`, `sys.cycle_language`, `sys.repeat_message`, `sys.previous_message`, `sys.help`, `sys.game_time`, `sys.production_summary`, `sys.enemies_summary`, `sys.map_info`.
  - Navegación común o adaptable: `nav.move_north`, `nav.move_south`, `nav.move_west`, `nav.move_east`, `nav.move_fast_north`, `nav.go_base`, `nav.go_last_alert`, `nav.marker_set_1..4`, `nav.marker_go_1..4`.
  - Específicas de vista de casillas (Sound RTS): `square.next_own`, `square.next_enemy`, `square.next_resource`, `square.next_unexplored`, `square.toggle_zoom`, `square.target_next`, `square.target_prev`, `square.examine`, `order.cycle_next`, `order.cycle_prev`, `order.execute`, `order.queue`, `order.default`, `order.repeat`, `unit.select_worker_next`, `unit.select_slot_0_one`, etc.
  - Específicas de vista clásica (cuadro a cuadro + selección): `tile.cycle_unit`, `tile.cycle_filter`, `tile.filter_next`, `tile.filter_prev`, `classic.toggle_mode`, `classic.open_action_menu`, `classic.open_build_menu`, `classic.open_production_menu`, `classic.cmd_attack`, `classic.cmd_move`, etc.

Cada entrada en `ActionRegistry` declara metadatos en un solo lugar:
- `ActionId id`
- `const char* configKey` (nombre legible y estable para archivos de configuración)
- `const char* labelLangKey` (clave de idioma para el menú de atajos y ayuda)
- `ActionGroup group` (Mapa, Objetivos, Unidades, Órdenes, Información, Ajustes)
- `InputContext context` (Global, SquareView, TileView, SelectMode, Menu)
- `bool allowedInReplay` (reemplaza las listas hardcodeadas de `vk` en `Session.cpp`)
- `bool breaksFollow` (reemplaza la lista manual `movesView` en `RtsControls.cpp`)

### 5.2. Capa 2: Interfaces de jugabilidad y presentación (`IGameplayInterface`)
Extraer la presentación del mapa, foco y flujo de órdenes fuera de `Session` detrás de una interfaz común:

```cpp
class IGameplayInterface {
 public:
  virtual ~IGameplayInterface() = default;
  virtual const char* id() const = 0;               // "soundrts", "classic", etc.
  virtual InputContext activeContext() const = 0;   // contexto activo actual (ej. TileView vs SelectMode)
  virtual void onMatchStart() = 0;
  virtual void onFrame() = 0;
  virtual bool execute(ActionId action) = 0;

  // Consultas espaciales que Commands / BuildLayer / MapInfo necesitan sin conocer `rts_`:
  virtual SpatialFocus currentFocus() const = 0;    // cuadro actual, área/casilla si aplica, unidad objetivo
  virtual void focusTile(BWAPI::TilePosition p, bool speak) = 0;
  virtual std::string focusLabel() const = 0;
  virtual std::vector<BWAPI::Unit> focusUnits() const = 0;
};
```

Beneficio inmediato:
- `Commands.cpp`, `BuildLayer.cpp` y `MapInfo.cpp` dejan de preguntar `if (rts_ && !zoom_)`. En su lugar consultan `interface_->currentFocus()`, `interface_->focusUnits()`, `interface_->focusLabel()` o `interface_->focusTile(...)`.
- Si mañana se crea una tercera interfaz de jugabilidad (por ejemplo, una vista híbrida o basada en regiones/bases), basta con implementar `IGameplayInterface` y registrar sus acciones, sin añadir un solo `if` nuevo en `Commands.cpp` ni en `KeyboardHook.cpp`.
- Los componentes compartidos (grupos de control, marcadores unificados, tracking de unidades, helpers, acciones globales) viven en servicios independientes inyectados o coordinados por `Session`, eliminando el antipatrón de God Class.

### 5.3. Capa 3: Configuración de teclas por perfil y contexto (`KeyMap`)
Reemplazar el mapa `tecla -> tecla` por un gestor `KeyMap` portable en `src/core/`:

- Estructura interna:
  - Por cada perfil/contexto (`global`, `soundrts`, `classic`, `classic_select`, `menu`), mantiene un mapa `KeyCombo -> ActionId` y su tabla inversa `ActionId -> KeyCombo`.
- Formato legible y sencillo de editar a mano en archivo (por ejemplo en secciones dedicadas de `blindcraft.ini` o en un `keys.ini` aparte):
  ```ini
  [keys.global]
  sys.pause = Pause
  sys.volume_up = Home
  sys.volume_down = End
  sys.cycle_language = Ctrl+F12

  [keys.soundrts]
  nav.move_north = Up
  unit.select_worker_next = E
  order.cycle_next = A
  order.execute = Enter

  [keys.classic]
  nav.move_north = Up
  classic.toggle_mode = Tab
  classic.open_build_menu = B
  ```
- Ventajas para el usuario y el desarrollador:
  - El usuario puede editar tanto desde el menú in-game como directamente en texto plano con nombres claros de acciones.
  - Funciona para Sound RTS, para Clásico y para cualquier interfaz futura sin código duplicado.
  - Cambiar una tecla por defecto en futuras versiones de BlindCraft no rompe las personalizaciones guardadas.
  - Solo se guardan en disco las diferencias respecto a los valores por defecto (overrides), manteniendo el archivo limpio y fácil de mantener.
  - Permite conflictos inteligentes: dos acciones en contextos excluyentes (por ejemplo `soundrts` y `classic`, o `classic_navigate` y `classic_select`) pueden usar la misma tecla sin estorbarse.

### 5.4. Capa 4: Enrutador de entrada (`InputRouter`) y `KeyboardHook` desacoplado
El flujo de una pulsación pasa a ser limpio y determinista:

1. `KeyboardHook` (capa de plataforma Windows):
   - Deja de almacenar `rts_` y listas en duro de `Alt+*`.
   - Expone una configuración de captura agnóstica del juego:
     - `setCapturedAltKeys(std::array<bool, 256>)` (o bitset atómico): actualizado automáticamente por `InputRouter` cada vez que cambia el perfil activo o se guarda un atajo nuevo con `Alt`. Así cualquier combinación `Alt+<tecla>` configurada por el usuario funcionará siempre.
     - `setChatTrigger(KeyCombo combo, bool passThroughToGame)`: configurado por el perfil activo (`F7` consumido en Sound RTS, `Shift+Enter` reenviado en Clásico, o configurable).
2. `InputRouter` (capa de aplicación):
   - Recibe `KeyEvent` y resuelve en orden estricto de prioridad:
     1. Eventos de estado del hook (`PassthroughOn/Off`, `ChatStarted/Ended`).
     2. Captura de nueva tecla si está abierto el modo de asignación de atajos.
     3. Teclas reservadas de sistema (`F10` menú de partida, cambio de interfaz).
     4. Menú modal activo (`MenuStack`).
     5. Resolución en `KeyMap`: busca `(activeContext, KeyCombo)` y, si no hay coincidencia, `(Global, KeyCombo)`.
     6. Validación de contexto de partida: si es replay u observador y `!meta.allowedInReplay`, anuncia `NOT_IN_REPLAY`.
     7. Efectos declarativos: si `meta.breaksFollow`, notifica a la interfaz que detenga seguimiento.
     8. Despacho final: si es acción de interfaz llama `interface_->execute(action)`; si es acción global llama `globalActions_.execute(action)`.

---

## 6. Hoja de ruta recomendada (migración incremental)

Para evitar una reescritura riesgosa de golpe, la refactorización conviene dividirla en cinco pasos verificables:

1. Fase 1: Crear `ActionId`, `ActionRegistry` y `KeyMap` en `src/core/` (código portable sin dependencia de Windows ni BWAPI) y cubrir carga, guardado, detección de conflictos y resolución por contexto con pruebas unitarias en `tests/test_core.cpp`.
2. Fase 2: Desacoplar `KeyboardHook` de `rts_`, pasando la tabla de teclas `Alt` activas y el disparador de chat desde la configuración del esquema activo. Esto corrige de inmediato el bug latente de combinaciones `Alt` personalizadas.
3. Fase 3: Mover las acciones globales duplicadas (volumen, velocidad, pausa, voz, idioma, sonidos, alertas, historial, información) a un manejador único basado en `ActionId`, eliminando duplicación entre `Session.cpp` y `RtsControls.cpp`.
4. Fase 4: Introducir `IGameplayInterface` y `SpatialFocus`, mover la lógica de Sound RTS y de Clásico a implementaciones separadas (`SoundRtsInterface` y `ClassicInterface`), y reemplazar los `if (rts_ && !zoom_)` de `Commands.cpp`, `BuildLayer.cpp` y `MapInfo.cpp` por consultas a `SpatialFocus`.
5. Fase 5: Conectar el menú de configuración de teclas (`KeyBindings.cpp`) al `ActionRegistry` y `KeyMap` para que funcione tanto en Sound RTS como en Clásico, incluyendo un migrador automático de una sola vez para usuarios que ya tengan `rts_keys` en `blindcraft.ini`.
