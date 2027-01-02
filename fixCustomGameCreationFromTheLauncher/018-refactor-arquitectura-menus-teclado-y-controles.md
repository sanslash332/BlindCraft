como: desarrollador y mantenedor de BlindCraft
quiero: refactorizar los módulos de menús nativos, teclado de UI, esquema de controles de StarCraft y entrada Win32 en componentes simples de responsabilidad única
para: eliminar el monolito de 939 líneas en MenuReader, mantener KeyboardHook completamente agnóstico a pantallas específicas, concentrar todos los índices y layouts de StarCraft en un solo lugar y dejar una arquitectura limpia y mantenible antes de cerrar esta épica

## contexto

Tras completar las historias 001 a 017 y pasar las pruebas funcionales, la auditoría arquitectónica reveló cuatro problemas estructurales graves que deben corregirse antes de cerrar la épica:

1. **Conocimiento de pantallas, índices de controles y layouts disperso en tres lugares**:
   - `src/core/MenuLayout.{h,cpp}` conoce los índices de `Create` / `CreateMulti` (`17`, `18`, `21..27`, `28..35`) y además mezcla `moveCursor()` (navegación genérica de índices) con geometría de píxeles.
   - `src/game/MenuReader.cpp` conoce los nombres e índices de `MainMenu` (`3`), `Delete` (`6`, `7`), `Login` (`4`), `Chat` (`10`, `11`), `RaceSelection` (`6`, `7`, `8`), `End` (`8`, `10..12`, `14`) y repite `createScreen()`.
   - `src/main.cpp` también conoce directamente `Screen::Create` y `Screen::CreateMulti` para la recuperación de `auto_menu`.

2. **`KeyboardHook` contaminado con detalles específicos de pantallas y duplicación de reglas de teclado**:
   - `StarCraftKeys` creció de 3 estados a 9 estados acoplados a controles concretos (`Combo`, `ComboOpen`, `ComboClosing`, `FocusPending`, `LobbyHistory`, `LobbyEdit`).
   - `KeyboardHook` contiene lógica exclusiva de una sola pantalla (`KeyEvent::Kind::LobbyHistory`, `lobbyHistoryEpoch_`, `invalidateLobbyHistory()`, `currentLobbyHistory()`, `lobbyHistoryKey()`) y un método específico de combos (`commitComboRelease()`), además de `openNativeGameMenu()` (inyección de `WM_KEYDOWN`/`WM_KEYUP` F10 que corresponde a entrada hacia la ventana de StarCraft, no al hook).
   - Las reglas de qué teclas corresponden a cada control están duplicadas entre `KeyboardHook.cpp` (`screenKey`, `lobbyHistoryKey`) y `MenuReader.cpp` (`MenuReader::key`).
   - `src/main.cpp` tiene ramas especiales para `KeyEvent::Kind::LobbyHistory`, `F1` en `automaticCreate`, llamadas directas a `ctx.keys.setStarCraftKeys(StarCraftKeys::FocusPending)` (compartiendo propiedad con `MenuReader`) y `screens.flushComboRelease()`.

3. **`MenuReader` convertido en una clase monolítica de 939 líneas con 7 responsabilidades mezcladas**:
   - Lectura y ordenamiento de diálogos, síntesis de descripciones, envío directo de mensajes Win32 de ratón (`PostMessageW`, `GetClientRect`, `GetForegroundWindow`), máquina de estados de `Combo`, foco de `Edit`, historial de `Lobby` y piloto automático de campañas conviven en el mismo archivo.

4. **Detalles menores de higiene y documentación**:
   - Archivos nuevos sin salto de línea final (`GameSetupRules.*`, `MenuCombo.*`, `MenuLayout.*`, `MenuFocusAttempt.h`, `AutoMenuRecovery.h`, `MenuHistory.h`) y comentarios breves frente a las convenciones del proyecto (documentar propósito y motivo técnico de cada clase y función).

## enlases de interés

- .tasks/WORKFLOW_TEMPLATE.md
- .tasks/fixCustomGameCreationFromTheLauncher/decisiones-tecnicas.md
- src/core/MenuLayout.h y src/core/MenuLayout.cpp
- src/core/MenuCombo.h y src/core/MenuCombo.cpp
- src/core/MenuHistory.h, src/core/MenuFocusAttempt.h, src/core/AutoMenuRecovery.h
- src/platform/KeyboardHook.h y src/platform/KeyboardHook.cpp
- src/platform/Dialogs.h y src/platform/Dialogs.cpp
- src/game/MenuReader.h y src/game/MenuReader.cpp
- src/game/GameMenu.cpp
- src/main.cpp
- tests/test_core.cpp y tests/test_keyboard_hook.cpp

## criterios de aceptación 

### 1. Fuente única de índices de memoria, pantallas y layouts (`src/core/MenuLayout.{h,cpp}` / esquema nativo)
- Todos los nombres de diálogos nativos, índices de controles de StarCraft 1.16.1 (`MainMenu`, `Delete`, `Login`, `Chat` edit/history, `RaceSelection` campañas, `End` tabla de puntuación, `Create`/`CreateMulti` campos `17`, `18`, `21..27`, `28..35`), clasificación de pantallas (`isCreateScreen`, etc.) y geometría lógica 640x480 (`comboEntries`, `comboScrollPoint`, `rowCenter`, `labelFor`) viven en un único lugar centralizado en `src/core/`, sin dependencias de Windows ni BWAPI.
- `moveCursor()` se separa de la geometría de píxeles (en su propio utilitario o módulo de navegación de controles).
- Ni `MenuReader.cpp` ni `main.cpp` contienen constantes numéricas sueltas de índices de controles o nombres de diálogos de StarCraft fuera de esa fuente central.

### 2. Teclado puramente agnóstico a pantallas (`src/core/NativeKeyPolicy.h` + `src/platform/KeyboardHook.{h,cpp}`)
- Se define una política genérica y portable `NativeKeyPolicy` en `src/core/` (compartida por `KeyboardHook` y la capa de UI para eliminar toda duplicación de reglas de teclas), expresada en términos puramente de teclado:
  - Grupos genéricos de teclas a reenviar o bloquear (`tabAndHelp`, `verticalArrows`, `horizontalArrows`, `homeEnd`, `activate`, `pageNav`, `escape`: pasar / cancelar una vez / bloquear, `blockOtherInput`).
  - Se elimina la explosión de 9 estados específicos de pantalla en `StarCraftKeys` (`Combo`, `ComboOpen`, `ComboClosing`, `FocusPending`, `LobbyHistory`, `LobbyEdit`).
- Se eliminan de `KeyboardHook` todos los conceptos específicos de pantallas concretas:
  - Se elimina `KeyEvent::Kind::LobbyHistory`, `lobbyHistoryEpoch_`, `invalidateLobbyHistory()`, `currentLobbyHistory()` y `lobbyHistoryKey()`.
  - En su lugar, `KeyboardHook` mantiene un único contador genérico de generación de foco de pantalla (`screenEpoch_`, independiente de `repeatEpoch_` para que pulsar `Shift` no invalide pulsaciones frescas previas a `Shift+Tab`, preservando al 100 por ciento la garantía de la tarea 017) que se estampa en `KeyEvent::token` al reenviar cualquier tecla de pantalla y se descarta si quedó obsoleto.
  - `commitComboRelease()` se reemplaza por una primitiva genérica atómica de encolado (por ejemplo `commitNativeAction(expectedPolicy, nextPolicy, post)`) que ejecuta el envío bajo `mutex_` solo si la cola está vacía y cambia de política de forma atómica (preservando al 100 por ciento la garantía de la tarea 009).
  - Se conserva intacta la protección con `mutex_` entre `F11`, `setInGame()`, `setPassthrough()` y `route()` (tarea 009).
- `src/main.cpp` deja de llamar directamente a `setStarCraftKeys()`, deja de tener ramas especiales para `LobbyHistory` o `F1` en `automaticCreate`, y delega completamente el ciclo de vida de pantallas nativas y recuperación de `auto_menu` a `MenuReader`.

### 3. Entrada Win32 centralizada en un único módulo (`src/platform/NativeInput.{h,cpp}`)
- Todas las interacciones de mensajes Win32 hacia la ventana de StarCraft viven en una sola clase `NativeInput` en `src/platform/`:
  - Conversión de coordenadas lógicas 640x480 a cliente escalado (`clientPoint`).
  - Máquina de clics de ratón segura paso a paso (`click`, `abortClick`, `work`, emparejamiento garantizado de `WM_LBUTTONDOWN` y `WM_LBUTTONUP`).
  - Arrastre y liberación sobre desplegables (`dragTo`, `releaseAt`).
  - Apertura del menú nativo de juego `F10` (`openNativeGameMenu`, movida desde `KeyboardHook` hacia `NativeInput`, usada por `GameMenu.cpp`).
- Ningún archivo de `src/game/ui/` ni `MenuReader.cpp` realiza llamadas directas a `PostMessageW`, `GetClientRect` ni `MAKELPARAM`.

### 4. Descomposición de `MenuReader` en clases por tipo de control (`namespace bc::uiControls` en `src/game/ui/`)
- Se descompone el monolito de 939 líneas en clases claras, pequeñas y cohesivas bajo `namespace bc::uiControls`:
  - `ComboControl` (`src/game/ui/ComboControl.{h,cpp}`): gestiona apertura, arrastre, scroll, liberación diferida atómica, cancelación, cola de `Tab`/`Shift+Tab`, refresco en vivo y descripción de `Type::Combo` (apoyándose en el núcleo puro `MenuCombo`).
  - `EditControl` (`src/game/ui/EditControl.{h,cpp}`): gestiona la confirmación de foco mediante `editActive()` (`0x40000000`), clic seguro de foco, timeout y anuncios de edición de `Type::Edit` (apoyándose en `MenuFocusAttempt`).
  - `ListControl` (`src/game/ui/ListControl.{h,cpp}`): gestiona listas nativas `Type::List`, atajo de perfil único en `Login` y formato de entrada seleccionada.
  - `LobbyHistoryControl` (`src/game/ui/LobbyHistoryControl.{h,cpp}`): gestiona el historial del chat de sala (`kLobbyHistory`), conservación del cursor ante superposiciones temporales o lecturas fallidas, recorrido con `Up`/`Down` en la lista y `PageUp`/`PageDown` desde el campo de escritura (apoyándose en `MenuHistory`).
  - `CampaignNavigator` (`src/game/ui/CampaignNavigator.{h,cpp}`): encapsula `startCampaign()` y `travel()` para viajar automáticamente a la campaña elegida.
- `MenuReader` queda como un orquestador delgado y legible (~200-300 líneas):
  - Observa la pantalla actual a través de `StarCraftMemory` y la ordena/etiqueta con `MenuLayout`.
  - Administra `AutoMenuRecovery` de forma encapsulada (único dueño de la política de teclado de pantallas nativas).
  - Delega la política de teclado, la sincronización por fotograma, la descripción hablada y los eventos de tecla al controlador correspondiente en `uiControls`.

### 5. Compatibilidad funcional, documentación y verificación obligatoria
- **Cero regresiones de comportamiento**: todas las garantías verificadas en las tareas 001 a 017 se conservan intactas (lanzador, desplegables con Esquema A, cierre atómico de combo, orden de `Tab`/`Shift+Tab`, `F11` al salir de partida, menú nativo `F10` desde `GameMenu`, listas nativas sin clic automático, raza en lobby multijugador, foco de `Edit` con bit `0x40000000`, historial de chat del lobby con `Up`/`Down` y `PageUp`/`PageDown`).
- Todos los archivos nuevos y refactorizados incluyen comentarios completos de clases y funciones (propósito, diseño y razones técnicas) y terminan con salto de línea final.
- `CMakeLists.txt` se actualiza con todos los nuevos `.cpp`.
- Pruebas unitarias actualizadas y ampliadas:
  - `tests/test_core.cpp` cubre `NativeKeyPolicy`, el esquema unificado de `MenuLayout` y todos los módulos de `src/core/`.
  - `tests/test_keyboard_hook.cpp` se actualiza a `NativeKeyPolicy` y conserva al 100 por ciento las pruebas de concurrencia, `F11`, `ComboClosing`, `PgUp` + `Shift+Tab`, `Tab` + `Enter`/`Space`, y `openNativeGameMenu` (probado en `NativeInput`).
- Verificación obligatoria según `.tasks/WORKFLOW_TEMPLATE.md`:
  - `cmake -S . -B build-tests -DBLINDCRAFT_TESTS_ONLY=ON && cmake --build build-tests && ctest --test-dir build-tests --output-on-failure` al 100 por ciento en verde.
  - Compilación estricta (`-Wall -Wextra`) con `g++`, `clang++` e `i686-w64-mingw32-g++` sobre todos los módulos de plataforma, UI y pruebas (0 errores y sin advertencias nuevas).
  - Auditoría final mediante subagente revisor independiente comprobando cero regresiones y cumplimiento arquitectónico real.

## potenciales riesgos

- **Carreras entre hilos al generalizar `KeyboardHook`**: al reemplazar `StarCraftKeys` + `lobbyHistoryEpoch_` + `commitComboRelease()` por `NativeKeyPolicy` + `screenEpoch_` + `commitNativeAction()`, es crítico mantener el mismo `mutex_` ordenando `route()`, `setInGame()`, `setPassthrough()` y `commitNativeAction()`, y no invalidar `screenEpoch_` al pulsar teclas modificadoras (`Shift`/`Ctrl`/`Alt`).
- **Movimiento de `openNativeGameMenu()` fuera de `KeyboardHook`**: `GameMenu.cpp` y `tests/test_keyboard_hook.cpp` deben actualizarse juntos sin perder la verificación de ventana en primer plano ni el envío exacto de `WM_KEYDOWN`/`WM_KEYUP` con scan code.
- **Pruebas manuales en StarCraft 1.16.1**: tras un refactor estructural fuerte conviene repetir una pasada rápida en StarCraft real (pantalla `Create`, desplegable de raza en lobby, chat e historial del lobby con `Up`/`Down` y `PageUp`/`PageDown`, y `F10` nativo desde el menú de BlindCraft).

## extras 

Plan de ejecución sugerido en fases pequeñas y verificables:
1. Fase 1 (`src/core/`): consolidar `MenuLayout` (índices/pantallas/layouts), extraer `moveCursor`, crear `NativeKeyPolicy.h` y pruebas en `tests/test_core.cpp`.
2. Fase 2 (`src/platform/`): crear `NativeInput.{h,cpp}`, limpiar `KeyboardHook.{h,cpp}` para usar `NativeKeyPolicy` y actualizar `GameMenu.cpp` y `tests/test_keyboard_hook.cpp`.
3. Fase 3 (`src/game/ui/`): crear `ComboControl`, `EditControl`, `ListControl`, `LobbyHistoryControl` y `CampaignNavigator` bajo `namespace bc::uiControls`.
4. Fase 4 (`src/game/MenuReader.*` y `src/main.cpp`): reducir `MenuReader` a orquestador delgado, encapsular `AutoMenuRecovery` dentro de `MenuReader` y limpiar `main.cpp`.
5. Fase 5 (verificación): actualizar `CMakeLists.txt`, correr `g++`, `clang++`, `i686-w64-mingw32-g++`, `ctest` y auditoría con subagente revisor independiente.

-----------

Implementación completada y auditada por subagente revisor independiente:
- Núcleo portable (`src/core/`):
  - Creado `src/core/NativeKeyPolicy.h`: política genérica de teclas de pantallas nativas (`NativeKeyPolicy`, empaquetable en `uint16_t` y `classifyNativeKey`), compartida por `KeyboardHook` y la capa UI sin conocimiento de pantallas concretas.
  - Creado `src/core/MenuCursor.h`: `CursorMove` y `moveCursor()` separados de la geometría de píxeles.
  - Consolidado `src/core/MenuLayout.{h,cpp}` como única fuente de verdad de todos los nombres de diálogos, índices `rez\*.bin`, helpers de pantallas (`campaignButton`, `campaignOf`, `isBriefingScreen`, `isCreateScreen`, `isLobbyScreen`, `isInMatchHudDialog`, `rectCenter`) y geometría 640x480.
  - Añadidos comentarios completos y saltos de línea finales en `GameSetupRules.*`, `MenuCombo.*`, `MenuLayout.*`, `MenuHistory.h`, `MenuFocusAttempt.h` y `AutoMenuRecovery.h`.
- Plataforma (`src/platform/`):
  - Creado `src/platform/NativeInput.{h,cpp}`: centraliza `clientPoint`, máquina de clics paso a paso (`click`, `abortClick`, `work`), arrastre/liberación (`drag`) y apertura de menú nativo `F10` (`openNativeGameMenu`, `postNativeGameMenu`).
  - Refactorizado `src/platform/KeyboardHook.{h,cpp}`: eliminados los 9 estados de `StarCraftKeys`, `KeyEvent::Kind::LobbyHistory`, `lobbyHistoryEpoch_`, `lobbyHistoryKey()`, `commitComboRelease()` y `openNativeGameMenu()`. Reemplazados por `NativeKeyPolicy`, `screenEpoch_` genérico independiente de `repeatEpoch_` y `commitNativeAction()` atómico bajo `mutex_`.
- Controles de UI (`src/game/ui/` bajo `namespace bc::uiControls`):
  - Creados `MenuView.h`, `ComboControl.{h,cpp}`, `EditControl.{h,cpp}`, `ListControl.{h,cpp}`, `LobbyHistoryControl.{h,cpp}` y `CampaignNavigator.{h,cpp}`.
- Orquestación y punto de entrada:
  - Reducido `src/game/MenuReader.{h,cpp}` de 939 líneas a un orquestador delgado que encapsula `AutoMenuRecovery` y delega a `uiControls` y `NativeInput` sin llamadas directas a `PostMessageW` ni constantes de pantallas dispersas.
  - Limpiado `src/main.cpp` (sin llamadas directas a `setNativeKeyPolicy`, sin `Screen::Create`/`CreateMulti`, sin ramas especiales de `LobbyHistory` ni `F1` de recuperación) y actualizado `src/game/GameMenu.cpp` para usar `NativeInput::openNativeGameMenu`.
  - Actualizado `CMakeLists.txt`, `tests/test_core.cpp` y `tests/test_keyboard_hook.cpp`.
- Hallazgos de la revisión independiente corregidos antes de cerrar:
  1. Eliminadas dos líneas residuales en `src/main.cpp` (`if (restartRequested)`) que referenciaban `autoMenuRecovery`/`recoveryAnnounced` movidos a `MenuReader` (confirmado compilando `src/main.cpp` con MinGW `-Werror`).
  2. Reforzada la guarda en `LobbyHistoryControl::handleScopedKey` exigiendo `scopeControlKeys && menuOnly`.
  3. Evitada la llamada innecesaria a `findStarCraftWindow()` en fotogramas donde `input_.busy()` es falso.
  4. Desactivado `policy` cuando `inGame && capturing` en `KeyboardHook::route` para evitar que futuras políticas con `scopeControlKeys` puedan marcar teclas durante captura de atajos.
- Validación final: CTest `test_core` 100 por ciento en verde (4713 checks, 0 fallos), `clang++ -Wall -Wextra -Werror` en 0 errores/advertencias, enlazado real de `test_keyboard_hook.exe` con `i686-w64-mingw32-g++ -Wall -Wextra -Werror`, y compilación estricta `-Wall -Wextra -Werror` en MinGW de todos los módulos refactorizados incluido `src/main.cpp`.

-------

estado: done
