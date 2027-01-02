# Decisiones técnicas: corrección del lanzador y navegación de pantallas personalizadas

Este documento resume el diseño propuesto para resolver ambos problemas detectados en `analisis.md`, manteniendo la arquitectura modular de BlindCraft (lógica pura y portable en `src/core/`, lectura de memoria sin escritura en `src/platform/Dialogs`, hook limpio en `src/platform/KeyboardHook` y cobertura de pruebas unitarias).

## 1. Problema del lanzador (`GameSetup` + `BWAPI::AutoMenuManager`)

### 1.1 Reglas de tipos de partida en `src/core/GameSetupRules.{h,cpp}`

En lugar de mantener arreglos literales sueltos dentro de `GameSetup.cpp` (dependiente de Windows y no testeable en `BLINDCRAFT_TESTS_ONLY=ON`), se extrae la lógica de validación y compatibilidad a `src/core/GameSetupRules.{h,cpp}`:

- **Modos permitidos por tipo de lanzamiento**:
  - `Custom` (un jugador contra la computadora, `auto_menu = SINGLE_PLAYER`): `MELEE`, `FREE_FOR_ALL`, `USE_MAP_SETTINGS`.
  - `Host` (partida en red local, `auto_menu = LAN`): `MELEE`, `FREE_FOR_ALL`, `ONE_ON_ONE`, `USE_MAP_SETTINGS`, `TOP_VS_BOTTOM`, `TEAM_MELEE`.
- **Por qué se excluyen `ONE_ON_ONE`, `TOP_VS_BOTTOM` y `TEAM_MELEE` de `Custom`**:
  - StarCraft 1.16.1 no incluye esos modos en el desplegable de `GLUE_CREATE` (un jugador). Dejarlos disponibles hace que `BWAPI::AutoMenuManager` entre en un bucle infinito de `setSelectedByValue(gt); break;` antes de configurar razas, cantidad de oponentes y pulsar OK.
  - Para jugar 1 contra 1 contra la computadora en modo un jugador, el modo real de StarCraft 1.16.1 es `MELEE` (o `FREE_FOR_ALL`) con 1 oponente.
- **Compatibilidad hacia atrás con `blindcraft.ini`**:
  - Si un jugador ya tenía guardado `setup_mode=custom` con un `setup_game_type` exclusivo de multijugador (por ejemplo `ONE_ON_ONE` o `TOP_VS_BOTTOM`), la función de normalización en `GameSetupRules` lo corrige automáticamente a `MELEE` (limpiando `gameTypeExtra`), registra el ajuste en `BlindCraft.log` y permite notificar amigablemente al usuario si intenta relanzar esa configuración guardada.
- **Corrección de `game_type_extra` en `Mode::Host` (LAN)**:
  - Se elimina el cálculo defectuoso `"1 vs " + enemies` (que usaba el campo `enemies` de partidas contra IA, generando valores inexistentes en mapas de 4+ jugadores y provocando el mismo bloqueo en `extraDropdown->setSelectedByString()`).
  - En `Mode::Host`, `game_type_extra` se deja vacío (`""`) para que BWAPI respete el valor válido por defecto de StarCraft según el mapa elegido (como documenta el propio `bwapi.ini` de BWAPI 4.4.0), o bien solo se acepta un valor explícitamente validado.

### 1.2 Alternativas descartadas para el lanzador

- **Mostrar los modos multijugador en `Custom` y solo avisar error al final**: añade fricción innecesaria al usuario de lector de pantalla que ya atravesó 5 pasos del asistente. Es mejor no ofrecer modos imposibles en `Custom` y reservar los avisos amigables para configuraciones antiguas guardadas en `blindcraft.ini` o bloqueos inesperados de `auto_menu`.
- **Simular `Custom` pasando por `LAN` automáticamente para habilitar `TOP_VS_BOTTOM`**: cambiaría por completo el flujo (el usuario entraría en sala multijugador sin IA añadida automáticamente porque BWAPI solo rellena `enemy_count` y `enemy_race` cuando `auto_menu == SINGLE_PLAYER`). Queda fuera de alcance de este fix.

## 2. Problema de navegación en menús de StarCraft (`Dialogs` + `KeyboardHook` + `MenuReader`)

### 2.1 Mantener lectura pura de memoria + mensajes de ratón/teclado

Se mantiene el principio original de BlindCraft (`Dialogs.h`): nunca escribir en la memoria de `StarCraft.exe` ni invocar punteros internos (`pfcnInteract`) de forma remota. Todas las interacciones sobre controles de StarCraft siguen realizándose con mensajes estándar (`PostMessageW` de ratón) y lectura de memoria (`ReadProcessMemory`).

### 2.2 Separación explícita entre `List` y `Combo`, y lectura de `pActiveElement`

- En `Dialogs.h`: separar `isListBox()` (`Type::List`) e `isCombo()` (`Type::Combo`), conservando `hasEntries()` para compartir la lectura de `entries` y `selected`.
- En `Dialogs.cpp`:
  - Leer `GameDialog::activeControl` (`pActiveElement` en offset `0x3E` de `RawDialog::dialog`).
  - Leer `DialogControl::current` (`bCurrStr` en `0x48`) y `DialogControl::direction` (`bDirection` en `0x4C`).
- En `src/core/MenuLayout.{h,cpp}` (portable y unit-testeable):
  - Cálculo de coordenadas `(x, y)` de una fila dentro de una `List` o popup de `Combo` usando `rect`, `firstShown`, `rowHeight` y `rowsShown`, con validación de límites en 640x480.
  - Resolución de etiquetas semánticas para controles sin texto propio en pantallas conocidas (`Create` y `CreateMulti`: `index 17` tipo de partida, `18` subtipo/equipos, `21..27` espacio de jugador 2..8, `28` tu raza / jugador 1, `29..35` raza jugador 2..8) más asociación espacial genérica con etiquetas estáticas cercanas para otros diálogos.

### 2.3 Enrutamiento de teclas y experiencia de usuario para `Type::Combo`

- `MenuReader::wantedKeys()` deja de devolver `StarCraftKeys::Typing` para `Type::Combo`. Las listas normales usan `Typing` directamente; para campos de texto se espera confirmación de foco (ver 2.5).
- Se agrega `StarCraftKeys::Combo` (y/o estado de desplegable abierto) en `KeyboardHook`:
  - Cuando el cursor de `MenuReader` está sobre un `Type::Combo`, `KeyboardHook` intercepta `Up`, `Down`, `Left`, `Right`, `Home`, `End`, `Return`, `Space`, `Tab`, `F1` y `F2` (y `Escape` mientras el desplegable esté abierto), impidiendo por completo que las flechas se escapen a la lista de mapas o que `Enter` pulse el botón `OK`.


Se adopta el **Esquema A** por continuidad con cómo ya funciona `Type::List` en BlindCraft:
- Al enfocar un `Type::Combo` (por ejemplo con `Tab` / `Shift+Tab`):
  - **`Up` / `Down`** y **`Left` / `Right`** cambian directamente a la opción anterior o siguiente del desplegable.
#### Alcance frente a la épica siguiente

Esta épica se enfoca exclusivamente en:
1. Reparar los bloqueos del lanzador (`GameSetup`) sin añadirle modos adicionales de multijugador ni sobredimensionarlo.
2. Construir los cimientos sólidos de `Dialogs`, `MenuLayout`, `KeyboardHook` y `MenuReader` para desplegables, sincronización de foco y etiquetas en `Create` / `CreateMulti`.

El pulido completo del resto de pantallas multijugador (sala `Chat` con modo chat/historial, `GameSel`, `ConnSel`), la CLI completa, el lanzamiento directo sin lanzador (`show_interface`) y el auto-updater quedan organizados en la épica siguiente `.tasks/nativeMenusCliLauncherAndUpdater/`.


Cuando el jugador elige un `targetIndex` en un `Type::Combo` (ya sea mediante flechas directas o desde el desplegable abierto):

1. `MenuReader` guarda la identidad del diálogo padre (`address`) y del `Combo` enfocado (`address`) para no perder el cursor ni releer toda la pantalla al cerrarse el popup.
2. Envía un clic izquierdo sobre el centro de `c.rect` para abrir el menú desplegable nativo de StarCraft.
3. En los fotogramas siguientes (`menuFrame` / `gameFrame`, que corren dentro de `DrawDialogHook` incluso con popups abiertos), `MenuReader` espera (con timeout acotado, p. ej. 1500 ms, para nunca quedar colgado) a que aparezca la lista emergente del desplegable en `kDialogList`.
4. Calcula el punto `(x, y)` de la fila `targetIndex` con `MenuLayout` (usando `rect`, `firstShown`, `rowHeight`, `rowsShown`) y envía el clic izquierdo sobre esa fila (si `targetIndex` estuviera fuera de la ventana visible, desplaza antes con pasos acotados o rueda del ratón).
5. Al cerrarse el popup y volver a quedar al frente el diálogo `Create`, `MenuReader` restaura `item_` al `Combo` guardado y anuncia únicamente la nueva opción seleccionada y su posición (`X de Y`).

### 2.5 Navegación de listas y foco de campos editables

- `Type::Edit`: clic en el centro para mover `pActiveElement` al campo de texto. Mientras se comprueba el foco, Tab sigue disponible y no se entregan teclas de edición.
- `Type::List`: la prueba real de 007 detectó que esperar `pActiveElement` después de un clic sobre la fila seleccionada impedía navegar. 012 retira ese mecanismo y devuelve las teclas normales a StarCraft. Entrar con Tab no pulsa ninguna fila y no requiere selección existente.

### 2.6 Respaldo ante bloqueos inesperados de `auto_menu`

Si por un motivo externo (por ejemplo, un `bwapi.ini` editado a mano o un mapa UMS sin espacio humano) `auto_menu` quedara detenido en la pantalla `Create`, `MenuReader` ya toma el control tras el tiempo de espera (`1500 ms`) y, con el soporte completo de `Combo`, el usuario nunca queda atrapado y puede ajustar o iniciar/cancelar la partida manualmente con el teclado.

## 3. Estrategia de verificación

- Pruebas unitarias portables en `tests/test_core.cpp` para `GameSetupRules`, `MenuLayout` y sincronización de claves de idioma en los 13 archivos `lang/*.lang`.
- Pruebas unitarias de enrutamiento de teclas en `tests/test_keyboard_hook.cpp` para los nuevos estados de `StarCraftKeys` (`Buttons`, `Combo`, `Typing`).
- Compilación estricta (`-Wall -Wextra`) con `g++`, `clang++` y verificación de sintaxis con `i686-w64-mingw32-g++` para módulos Windows (`Dialogs.cpp`, `KeyboardHook.cpp`, `MenuReader.cpp`, `GameSetup.cpp`).
- Auditoría con subagente revisor independiente y lista de verificación manual en StarCraft 1.16.1.

## 4. Refactorización arquitectónica antes de cerrar la épica (Tarea 018)

Tras finalizar las correcciones funcionales (001 a 017), se decidió realizar una refactorización estructural para corregir el acoplamiento y el crecimiento desmedido detectados en la auditoría antes de cerrar la rama:

1. **Fuente única de verdad de pantallas, índices y layouts (`src/core/MenuLayout.{h,cpp}`)**:
   - Concentra todos los nombres de diálogos, índices de controles de StarCraft 1.16.1 (`MainMenu`, `Delete`, `Login`, `Chat`, `RaceSelection`, `End`, `Create`, `CreateMulti`) y la geometría lógica 640x480 en un solo módulo portable.
   - Saca la navegación genérica `moveCursor()` fuera de la geometría de píxeles.
2. **Hook de teclado puramente agnóstico (`src/core/NativeKeyPolicy.h` + `src/platform/KeyboardHook.{h,cpp}`)**:
   - Reemplaza los 9 estados específicos de pantalla en `StarCraftKeys`, `KeyEvent::Kind::LobbyHistory`, `lobbyHistoryEpoch_`, `lobbyHistoryKey()` y `commitComboRelease()` por una política genérica de teclas (`NativeKeyPolicy`), un contador genérico de generación de pantalla (`screenEpoch_`, independiente de `repeatEpoch_`) y una primitiva atómica genérica `commitNativeAction()`.
   - Elimina la duplicación de reglas de teclas entre `KeyboardHook.cpp` y `MenuReader.cpp`, y quita de `main.cpp` la manipulación directa de `StarCraftKeys` y las ramas específicas de `LobbyHistory`.
3. **Entrada Win32 unificada (`src/platform/NativeInput.{h,cpp}`)**:
   - Centraliza toda publicación de mensajes Win32 hacia la ventana de StarCraft (conversión 640x480, clics paso a paso, arrastre/liberación en desplegables y `openNativeGameMenu()` de F10), sacando `PostMessageW` tanto de `MenuReader.cpp` como de `KeyboardHook.cpp`.
4. **Controladores especializados por tipo de control (`namespace bc::uiControls` en `src/game/ui/`)**:
   - Parte el monolito de 939 líneas de `MenuReader.cpp` en controladores pequeños de responsabilidad única: `ComboControl`, `EditControl`, `ListControl`, `LobbyHistoryControl` y `CampaignNavigator`.
   - `MenuReader` queda como orquestador ligero (~200-300 líneas) y dueño exclusivo del ciclo de vida de pantallas nativas y de `AutoMenuRecovery`.
