como: jugador de BlindCraft
quiero: que F7 abra el chat sin que mi texto se convierta en órdenes y que las teclas reservadas funcionen según el contexto
para: poder escribir y manejar los diálogos y el editor sin efectos inesperados

## contexto

La revisión de 001–009 detectó dos problemas de encaminamiento. En Sound RTS, F7 activa el paso de teclas al juego antes de que el bucle principal envíe el Enter que abre el chat. Si se escribe enseguida, esas teclas pueden llegar como atajos de StarCraft; si cambia el foco, el Enter sintético puede llegar a otra aplicación. Además, durante una partida, un diálogo nativo leído intercepta la ruta de F11 y recibe Ctrl+Shift+F2 como si fuera F2. Mientras el editor espera un nuevo atajo, F11 cambia el paso directo y Ctrl+Shift+F2 genera un informe en vez de rechazarse como reservadas.

## enlases de interés

- [Hook: foco, diálogo y chat](../../src/platform/KeyboardHook.cpp) y [bucle principal: envío de Enter y despacho](../../src/main.cpp).
- [Lector de diálogos nativos](../../src/game/MenuReader.cpp), [despacho de sesión](../../src/game/Session.cpp) y [captura del editor](../../src/game/KeyBindings.cpp).
- [Teclas reservadas](../../src/core/KeyCombo.cpp), [guía de controles](../../docs/KEYS.md) y [pruebas del adaptador Win32](../../tests/test_keyboard_hook.cpp).
- [Historia 009 y comprobación manual pendiente](009-regresiones-y-chequeo-final.md).

## criterios de aceptación

- **F7 en Sound RTS:** distinguir chat cerrado, apertura pendiente y chat abierto. Mientras esté pendiente, las teclas de escritura no deben llegar a StarCraft ni ejecutar acciones de BlindCraft. Descartarlas; no almacenarlas ni reenviarlas. Conservar el destinatario de cada pulsación hasta su liberación para que una repetición o un keyup no cambien de ruta al abrirse o cancelarse el chat.
- **Foco y cancelación:** volver a comprobar el foco de la ventana de StarCraft inmediatamente antes de enviar Enter y cancelar si ya no está en primer plano. Escape, pérdida de foco, fin de partida o vencimiento de un plazo acotado deben cancelar la apertura pendiente sin dejar el teclado atrapado. No bloquear Alt+Tab ni Alt+F4. No tratar un `SendInput` exitoso ni un retardo fijo como confirmación de que el chat se abrió: verificar una señal fiable de StarCraft y documentar cómo se obtiene. Si falla la confirmación, no anunciar «chat abierto» ni habilitar el paso de texto como si se hubiera abierto.
- **Chat abierto:** pasar la escritura a StarCraft y conservar Enter para enviar y Escape para cancelar. No cambiar el comportamiento de Shift+Enter en Clásico.
- **Diálogo nativo leído durante la partida:** F11 alterna el paso directo en ambos sentidos. Mientras esté activado, el lector no captura las teclas normales del diálogo. Con la lectura de BlindCraft activa, Ctrl+Shift+F2 genera un solo informe por pulsación y no relee la pantalla; F2 sin modificadores sigue releyéndola.
- **Captura de un nuevo atajo:** F11 y Ctrl+Shift+F2 anuncian «tecla reservada», sin cambiar el paso directo, generar un informe ni salir de la captura. Escape sigue saliendo de la captura y devuelve al editor. Preservar las demás reservas y rutas existentes, incluido F10.
- **Verificación:** añadir regresiones para escritura durante la espera, pérdida de foco antes del Enter, confirmación, cancelación y tiempo de espera, y las rutas de F11 y Ctrl+Shift+F2 en diálogo y editor. Ejecutar pruebas portables y del adaptador Win32, análisis estricto y compilación Release Win32 según la plantilla; comprobar los flujos en Brood War y pasar una revisión independiente. Registrar los resultados y distinguir lo probado automáticamente de lo comprobado en partida.

## potenciales riesgos

- Confirmar qué señal de apertura expone Brood War 1.16.1 antes de elegir la implementación. Si no se encuentra una confirmación fiable, registrar el bloqueo en vez de resolverlo con una espera ciega.
- Definir y probar la precedencia en la frontera entre hook, bucle principal, lector, captura del editor y paso directo. No interceptar teclas de otras aplicaciones al perder el foco.

## extras

- Responsable de implementación: Antigravity. Esta historia no cambia asignaciones ni formatos, y no amplía ni corrige la migración de `rts_keys`: queda deprecada como compatibilidad temporal hasta el inicio de beta. Los demás hallazgos de la auditoría quedan fuera del alcance de 010.

-----------

## Implementación y revisión de 010

- **Confirmación fiable de chat en Brood War 1.16.1 (`0x0068C144`)**:
  - `src/platform/Dialogs.h` y `src/platform/Dialogs.cpp`: añadido `StarCraftMemory::chatOpen()` leyendo el indicador global `"Send Message Type"` de StarCraft 1.16.1 (`0x0068C144`, EUDDB EPD 264056, `uint32_t` de 4 bytes: `0` = chat cerrado, distinto de cero = caja de chat abierta). Devuelve `std::nullopt` si la memoria de StarCraft no está adjunta o no puede leerse, sin asumir nunca éxito por `SendInput` ni por espera fija.
  - `src/core/ChatPending.h`: máquina de estados portable `PendingChatOpener` para orquestar `begin()` y `poll()` con verificación de foco, confirmación por memoria, plazo acotado (`1000 ms`), cancelación por pérdida de foco, fin de partida, Escape o memoria ilegible, y manejo de chat ya abierto sin enviar un Enter de cierre.
- **Estados de chat y precedencia en el hook (`src/platform/KeyboardHook.h` y `src/platform/KeyboardHook.cpp`)**:
  - Reemplazado `chat_` booleano por `ChatState { Closed, Pending, Open }` con token de intento (`chatPendingToken_`) en `KeyEvent::Kind::ChatPending` para descartar eventos obsoletos en cola (p. ej. `F7 -> Escape -> F7` en el mismo fotograma) y evitar doble `SendInput(Enter)`.
  - Durante `Pending`: las teclas de escritura se descartan (`remember(true, false)`) conservando el destinatario consumido hasta su liberación (`KeyPresses`) incluso tras confirmar o cancelar; `Alt+Tab` y `Alt+F4` nunca se bloquean; `Escape`, pérdida de foco, fin de partida, cambio a Clásico o vencimiento de `1000 ms` cancelan limpiamente; solo `F7` sin `Ctrl`/`Shift` dispara chat en Sound RTS; `Shift+Enter` en Clásico permanece intacto.
  - Añadidos `isGameFocused()`, `typeKeyIfFocused()` (verifica foco inmediatamente antes de `SendInput`), `isCapturingKey()`, `confirmChatOpen(token)` y `cancelChatPending(token)`.
  - Precedencia en partida: `F11` alterna paso directo en ambos sentidos incluso con un diálogo nativo abierto (y mientras está activo, `MenuReader` deja de capturar teclas del diálogo); con lectura activa, `Ctrl+Shift+F2` despacha una sola vez hacia `Session` sin releer la pantalla mientras `F2` simple sigue releyendo (`screenKey()` filtra modificadores y `starCraftKeysMs_` protege contra underflow de reloj entre hilos); durante captura del editor (`capturingKey_`), `F11` y `Ctrl+Shift+F2` se envían como teclas normales al editor sin alternar paso directo ni generar informes.
- **Bucle principal, lector nativo y sesión (`src/main.cpp`, `src/game/Session.cpp`, `src/game/MenuReader.cpp`)**:
  - `src/main.cpp`: adjunta `ctx.starcraft` al iniciar partida; procesa `ChatPending` validando token vigente, limpia estado modal en `Session`, verifica foco y `chatOpen()` antes de `typeKeyIfFocused(vkey::Return)` y espera confirmación de `0x0068C144 != 0` en cada fotograma; si se cancela tras haber enviado Enter y StarCraft alcanzó a abrir el chat, cierra la caja huérfana con `typeKeyIfFocused(vkey::Escape)`. Prioriza `PassthroughOn/Off`, `Ctrl+Shift+F2` y `isCapturingKey()` sobre `screens.reading()`.
  - `src/game/Session.cpp`: `captureKey(k)` corre antes que `Ctrl+Shift+F2` y `F10` (ambos y `F11` anuncian `KB_RESERVED` sin salir de captura); `ChatPending` y `ChatStarted` limpian `quickLayer_` y `menus_` para no dejar menús ni capas armadas bajo el chat.
  - `src/game/MenuReader.cpp`: defensa adicional en `F1` y `F2` para ignorar combinaciones con `Ctrl`/`Shift`.
- **Pruebas de regresión**:
  - `tests/test_core.cpp`: añadido `testPendingChatOpener()` (pérdida de foco antes y después de Enter, memoria ilegible, chat ya abierto, confirmación normal, timeout, fin de partida y cancelación por Escape en el hook).
  - `tests/test_keyboard_hook.cpp`: añadidas regresiones completas de `F7` pendiente/confirmación/cancelación (`Escape`, pérdida de foco, timeout, fin de partida, `F7 -> Escape -> F7`, `Ctrl+F7`, cambio a Clásico), continuidad de repetición y keyup, `Alt+Tab`/`Alt+F4`, `Shift+Enter` en Clásico, diálogo nativo con `F11` y `Ctrl+Shift+F2` vs `F2`, y captura de editor con `F11`/`Ctrl+Shift+F2`/`F10`/`Escape`.

### Verificación automatizada (28 de diciembre de 2026)

- CTest Linux (`build-tests`): 1/1 (`core`), `4405 checks, 0 failures`.
- Compilación Release Win32 con MSVC (`build-windows-x86/Release/BlindCraft.exe`, `test_core.exe`, `test_keyboard_hook.exe`): compilada sin errores.
- Pruebas nativas Windows Release Win32:
  - `build-windows-x86/Release/test_keyboard_hook.exe`: aprobado (código de salida `0`, 0 fallos).
  - `build-windows-x86/Release/test_core.exe`: aprobado (`4405 checks, 0 failures`).
- Análisis estricto (`-std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion`):
  - `g++` y `clang++` sobre `ActionRegistry.cpp`, `KeyMap.cpp`, `KeyCombo.cpp`, `Config.cpp`: 0 advertencias.
  - `i686-w64-mingw32-g++` sobre `KeyboardHook.cpp`, `Dialogs.cpp` y `tests/test_keyboard_hook.cpp` (análisis estricto + compilación y enlazado Win32 completo de `test_keyboard_hook.exe`): 0 errores, 0 advertencias.
- Revisión independiente con subagente (`research`) sobre 009 y 010: primera pasada detectó 2 críticos (token de `ChatPending` para evitar doble Enter y precedencia de `isCapturingKey()` sobre diálogo nativo), 2 advertencias (limpieza de `menus_`/`quickLayer_` y cierre de caja de chat huérfana tras Escape) y 2 menores (guardia de reloj `starCraftKeysMs_` y `setRtsControls(false)`/`!ctrl && !shift` en `F7`). Todas aplicadas y confirmadas en segunda pasada independiente con 0 críticos, 0 advertencias y 0 menores.

### Pendiente en partida real con Brood War

- Comprobación manual en partida real de Brood War 1.16.1: verificar `F7` en Sound RTS (confirmación real vía `0x0068C144`, escritura rápida inmediata, cancelación con `Escape`, cambio de foco con `Alt+Tab`, envío con `Enter`), `Shift+Enter` en Clásico, `F11` y `Ctrl+Shift+F2` vs `F2` sobre un diálogo nativo en partida, y `F11`/`Ctrl+Shift+F2`/`Escape` durante la captura del editor de atajos.

-------

estado: in progress