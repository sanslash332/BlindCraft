como: desarrollador y mantenedor de BlindCraft
quiero: resolver los 10 hallazgos de acoplamiento de severidad alta y media detectados en la auditoría arquitectónica de la tarea 018
para: lograr una separación estricta de responsabilidades módulo a módulo sin llamadas Win32 ni lecturas directas de memoria dentro de los controles de UI ni fugas de estado interno hacia MenuReader y main.cpp

## contexto

Tras completar y probar manualmente en StarCraft 1.16.1 la refactorización de la tarea 018, una auditoría independiente de independencia de responsabilidades módulo a módulo identificó 3 hallazgos de severidad alta y 7 de severidad media que conviene limpiar antes de cerrar definitivamente esta épica:

- Alta 1.1: `ComboControl` y `EditControl` manejan `HWND` crudo, llaman directamente a `GetForegroundWindow()` e inspeccionan detalles internos de `NativeInput` (`step()`, `x()`, `y()`, `lockedToWindow()`, `clear()`).
- Alta 1.2: `ComboControl::advance()` y `finish()` reciben 5 referencias mutables al estado privado de `MenuReader` y mutan directamente su ciclo de asentamiento.
- Alta 1.3: `LobbyHistoryControl::handleScopedKey()` llama directamente a `ctx.starcraft.mode()` y `screen()` (lectura de memoria de proceso dentro de un control de UI).
- Media 2.1: Duplicación del enum `Screen` entre constantes enteras en `src/core/MenuLayout.h` y `enum class Screen` en `src/platform/Dialogs.h`, forzando `static_cast<int>` en varios módulos.
- Media 2.2: Predicados de controles (`isSingleProfileShortcut`, `usesNativeListKeys`, `isEditableField`) ubicados en `MenuView.h` en lugar de `ListControl` y `EditControl`, y duplicación del atajo de perfil único en `CampaignNavigator`.
- Media 2.3: `NativeInput::abortClick()` no envía `WM_LBUTTONUP` si un clic sin ventana fijada se aborta en el paso 3.
- Media 2.4: `ComboControl::flushRelease()` llama a `ctx.keys.isGameFocused()` dentro del callback pasado a `KeyboardHook::commitNativeAction()`, violando su contrato de no reentrada.
- Media 2.5: `MenuReader` (532 líneas) todavía embebe reglas específicas de pantallas (`joinScores`, `quiet`, `firstItem`), el monitoreo de `AutoMenuRecovery`, un include innecesario de `Launcher.h` (`findStarCraftWindow`) y despacho/protección duplicados de `ComboControl`.
- Media 2.6: `src/main.cpp` llama a `screens.flushComboRelease()` (nombre específico de Combo), inspecciona `k.screenScoped` directamente y repite la condición `Custom || Host`.
- Media 2.7: Uso de `RECT` de Win32 y aritmética manual `(left + right) / 2` en `MenuReader` y `CampaignNavigator` en lugar de `MenuLayout::rectCenter()`.

## enlases de interés

- .tasks/WORKFLOW_TEMPLATE.md
- .tasks/fixCustomGameCreationFromTheLauncher/018-refactor-arquitectura-menus-teclado-y-controles.md
- src/core/MenuLayout.h y src/core/MenuLayout.cpp
- src/platform/Dialogs.h y src/platform/Dialogs.cpp
- src/platform/NativeInput.h y src/platform/NativeInput.cpp
- src/game/ui/
- src/game/MenuReader.h y src/game/MenuReader.cpp
- src/setup/GameSetup.h
- src/main.cpp

## criterios de aceptación 

- **1.1, 2.3 y 2.4 (`NativeInput` como caja negra completa)**:
  - `NativeInput` encapsula `HWND`, verificación de primer plano (`GetForegroundWindow()`), propiedad del clic (`ClickOwner`: `General`, `Combo`, `Edit`), preparación/arrastre/liberación (`beginLockedClick`, `isLockedActive`, `isLockedPreparingAt`, `isLockedHolding`, `dragLocked`, `releaseLocked`, `abortClick(owner)`).
  - Ningún archivo de `src/game/ui/` almacena `HWND` ni llama a `GetForegroundWindow()` ni inspecciona `step()`/`x()`/`y()`.
  - `NativeInput` guarda el `HWND` resuelto en el paso 2 para que `abortClick()` siempre empareje `WM_LBUTTONDOWN` con `WM_LBUTTONUP` incluso en clics simples sin ventana bloqueada previa.
  - El callback pasado a `KeyboardHook::commitNativeAction()` ya no llama de vuelta a `ctx.keys.isGameFocused()`; la verificación de primer plano se realiza dentro de `NativeInput::releaseLocked()` sin reentrar en `KeyboardHook`.
- **1.2 (`ComboControl` sin mutación de estado interno de `MenuReader`)**:
  - `ComboControl::advance()` recibe `const MenuView&` (solo lectura) y devuelve un resultado tipado (`StepResult`) con el estado (`Idle`, `InProgress`, `Done`, `Cancelled`, `Failed`), dirección del control y `deferredTabs`; `MenuReader` aplica los cambios sobre sus propios miembros `shown_`, `pending_`, `item_` y `frontCurrent_`.
  - `ComboControl` expone `handleKey()` y `preserveCommitted()` para eliminar la duplicación del switch de teclas y chequeo de `comboOpen()` en `MenuReader`.
- **1.3 (`LobbyHistoryControl` sin lecturas directas de `StarCraftMemory`)**:
  - `LobbyHistoryControl::handleScopedKey()` recibe el estado `inLobbyNow` provisto por `MenuReader` y nunca invoca `ctx.starcraft`.
- **2.1 (Fuente única de `Screen` y `GameMode` en `src/core/MenuLayout.h`)**:
  - `enum class GameMode` y `enum class Screen` se definen una sola vez en `src/core/MenuLayout.h`, reutilizados por `Dialogs.h` y todos los módulos de UI sin `static_cast<int>` ni constantes enteras duplicadas.
- **2.2 (Predicados en sus clases dueñas)**:
  - `isSingleProfileShortcut` y `usesNativeListKeys` viven en `ListControl`; `isEditableField` vive en `EditControl`; `CampaignNavigator` reutiliza `ListControl::isSingleProfileShortcut`.
- **2.5 (`MenuReader` delgado y sin `Launcher.h`)**:
  - `AutoMenuMonitor` encapsula la detección de bloqueo de `auto_menu` y los anuncios de recuperación; `DialogSchemaRules` (o helpers dedicados en `src/game/ui/`) encapsula `joinScores`, ordenamiento, `quiet` y `firstItem`.
  - `MenuReader.cpp` deja de incluir `Launcher.h` y usa `ctx_.keys.gameWindow()` (eliminando también la duplicación entre `menuFrame` y `gameFrame`).
- **2.6 (`main.cpp` limpio de detalles internos de UI)**:
  - `MenuReader::flushComboRelease()` pasa a ser `MenuReader::afterKeys()`.
  - `main.cpp` usa `chosen.usesCreateAutoMenu()` en vez de duplicar `Custom || Host`, y delega la verificación de eventos de pantalla sin inspeccionar `k.screenScoped` directamente.
- **2.7 (Sin aritmética manual de `RECT` en UI)**:
  - `DialogControl::hotLayoutRect()` y `MenuView::layoutRect()` entregan `MenuLayout::Rect`; `MenuReader` y `CampaignNavigator` usan `MenuLayout::rectCenter()` en todos los clics.
- **Verificación obligatoria**:
  - Pruebas unitarias en `tests/test_core.cpp` y `tests/test_keyboard_hook.cpp` (incluyendo test de `NativeInput::abortClick()` en clic no bloqueado) al 100 por ciento en verde.
  - Compilación estricta (`-Wall -Wextra -Werror`) en `g++`, `clang++` e `i686-w64-mingw32-g++` (incluido `src/main.cpp` y enlazado de `test_keyboard_hook.exe`).
  - Auditoría final confirmando cero hallazgos altos o medios pendientes.

## potenciales riesgos

- Al usar `ctx_.keys.gameWindow()` en `MenuReader`, verificar que `main.cpp` mantenga actualizado `gameWindow` desde el inicio del bucle de menús (ya se actualiza cada 1000 ms y al entrar en partida; asegurar inicialización inmediata al conectar).

## extras 

Se aprovecha también para limpiar dos detalles triviales detectados en los mismos archivos: el `#include "../core/KeyCombo.h"` sin usar en `GameMenu.cpp` y el comentario desactualizado en `Dialogs.h:9`.

-----------

Implementación completada y verificada para los 10 hallazgos (3 altos y 7 medios), más las limpiezas menores y los 3 ajustes detectados en la auditoría independiente final:

- `src/core/MenuLayout.h`, `src/core/MenuLayout.cpp`, `src/core/AutoMenuRecovery.h`, `src/core/MenuCombo.h`: fuente única de `enum class GameMode` y `enum class Screen` en `namespace bc`; `MenuLayout::Rect` y `Point` con operadores `==`/`!=`; `AutoMenuRecovery` tipado con `std::optional<Screen>`; `MenuCombo::cancelled()`.
- `src/platform/Dialogs.h`, `src/platform/Dialogs.cpp`: eliminados los enums duplicados; añadidos `DialogControl::hotLayoutRect()` y `GameDialog::layoutRect()`; actualizado el comentario obsoleto de la cabecera.
- `src/platform/NativeInput.h`, `src/platform/NativeInput.cpp`: caja negra completa con `ClickOwner` (`None`, `General`, `Combo`, `Edit`), `beginLockedClick`, `isLockedActive`, `isLockedPreparing`, `isLockedPreparingAt`, `isLockedTargeting`, `isLockedHolding`, `dragLocked`, `releaseLocked`, `needsEarlyPoll` y `abortClick(expectedOwner)`; el paso 2 fija `click_.target` para que `abortClick()` siempre empareje `WM_LBUTTONUP` en `(-1, -1)` incluso en clics sin ventana fijada; `releaseLocked()` verifica foco directamente sin reentrar en `KeyboardHook`.
- `src/game/ui/MenuView.h`, `ListControl.{h,cpp}`, `EditControl.{h,cpp}`, `ComboControl.{h,cpp}`, `LobbyHistoryControl.{h,cpp}`, `CampaignNavigator.{h,cpp}`: eliminados `HWND`, `GetForegroundWindow()`, `RECT` y lecturas directas de `StarCraftMemory` de todos los controles; predicados movidos a `ListControl` y `EditControl` y reutilizados en `CampaignNavigator`; `ComboControl::advance()` devuelve `StepResult` sin mutar estado privado de `MenuReader` y expone `handleKey()` y `preserveCommitted()`; `LobbyHistoryControl::handleScopedKey()` recibe `inLobbyNow`.
- `src/game/ui/AutoMenuMonitor.{h,cpp}` y `src/game/ui/DialogFormatter.{h,cpp}`: extraídos el monitoreo de bloqueos de `auto_menu` y las reglas específicas de pantalla (`buildView`, `joinScores`, `isQuietText`, `spokenTexts`, `initialFocus`, `screenTitle`, `controlLabel`), registrados en `CMakeLists.txt`.
- `src/game/MenuReader.{h,cpp}`, `src/setup/GameSetup.h`, `src/main.cpp`, `src/game/GameMenu.cpp`: eliminado `Launcher.h` de `MenuReader`, unificado `tick()` entre `menuFrame()` y `gameFrame()`, renombrado `flushComboRelease()` a `afterKeys()`, añadido `ownsInGameKey()`, añadido `GameChoice::usesCreateAutoMenu()`, inicializado `lastWindowCheck = 0` en arranque y reconexión en `main.cpp`, y eliminado `#include "../core/KeyCombo.h"` sin usar en `GameMenu.cpp`.
- Pruebas actualizadas y ampliadas en `tests/test_core.cpp` y `tests/test_keyboard_hook.cpp` (incluyendo verificación de `NativeInput::abortClick()` en clic no bloqueado en paso 3 y respeto de `ClickOwner`).

Validación ejecutada:
- `ctest --test-dir build-tests --output-on-failure`: 4713 comprobaciones, 0 fallos.
- `clang++ -std=c++17 -Wall -Wextra -Werror -fsyntax-only` sobre core y `tests/test_core.cpp`: limpio.
- `i686-w64-mingw32-g++ -std=c++17 -Wall -Wextra -Werror` enlazando `test_keyboard_hook.exe` y comprobando `Dialogs.cpp`, `KeyboardHook.cpp`, `NativeInput.cpp`, todos los módulos de `src/game/ui/`, `MenuReader.cpp`, `GameMenu.cpp` y `src/main.cpp`: limpio.
- Auditoría independiente de solo lectura posterior: 10 de 10 puntos resueltos, cero hallazgos altos o medios pendientes y cero regresiones.

-------

estado: done
