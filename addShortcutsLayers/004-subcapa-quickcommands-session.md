como: jugador ciego de StarCraft en modo Sound RTS
quiero: activar las subcapas Actions (Alt+A), Train/Upgrades (Alt+N), Build (Alt+B) y Advanced Build (Alt+V) y pulsar una sola tecla para ejecutar órdenes inmediatas o armar órdenes con objetivo
para: dar órdenes de combate, producción y construcción rápidamente sin tener que recorrer toda la lista con la tecla A

## contexto

En Sound RTS, elegir una orden con A puede tomar muchas pulsaciones. Con el KeyMap y los MenuItem etiquetados, necesitamos el módulo de ejecución en partida (src/game/QuickCommands.cpp) conectado a Session::onKey(), Context y cycleLanguage().

## enlases de interés

- src/game/Session.h y src/game/Session.cpp
- src/game/RtsControls.cpp
- src/game/Info.cpp
- src/game/Context.h y src/main.cpp

## criterios de aceptación 

- Se crea src/game/QuickCommands.cpp con lógica limpia y comentada para: recargar KeyMap y sincronizar KeyboardHook, disparar una subcapa desde [quick.triggers], manejar la tecla siguiente en modo "aciertas o nada" y anunciar la ayuda contextual con F1.
- Las órdenes inmediatas se ejecutan al instante y además actualizan orderKey_ y lastRunOrder_ para que pulsar Enter enseguida repita o encole otra unidad/acción del mismo tipo.
- Las órdenes con objetivo (incluidas construcciones) arman orderKey_ y anuncian la orden reutilizando el mismo aviso de construibilidad que cycleOrder().
- Pulsar cualquier tecla dentro de la subcapa (acierte, falle, Escape o F1) siempre cierra la subcapa inmediatamente.
- Abrir F10, pausar, cambiar de esquema de controles o terminar la partida resetea quickLayer_ a None.
- Cambiar de idioma con cycleLanguage() recarga automáticamente KeyMap con el nuevo idioma y actualiza las teclas Alt en KeyboardHook.
- Context inicializa keymapsDir y userKeysPath en main.cpp y llama ensureUserKeysFile().

## potenciales riesgos

- En replays u observador no deben poder dispararse subcapas de órdenes; deben anunciar NOT_IN_REPLAY igual que A/Enter/Backspace.
- Al activar una subcapa, si follow_ estaba activo, las acciones que arman construcciones u órdenes deben respetar la coherencia visual/sonora sin mensajes contradictorios.

## extras 

Si el usuario pulsa la tecla de una orden inmediata con Shift presionado (ej. Shift+M dentro de Alt+N), se pasa queueNext_ = true por coherencia con Shift+Enter.

-----------

Implementado el controlador de subcapas en modo "aciertas o nada" y conectado al ciclo de vida de `Session`, `Context`, `main.cpp`, `RtsControls.cpp` e `Info.cpp`.
Archivos creados/modificados:
- `src/game/QuickCommands.cpp`: `reloadQuickKeyMap()`, `tryTriggerQuickLayer()`, `handleQuickKey()`, `speakQuickLayerHelp()`.
- `src/game/Session.h` y `src/game/Session.cpp`: estado `quickKeys_` / `quickLayer_`, interceptación previa a `applyRemap`, limpieza segura ante F10, Pausa, Chat, Passthrough, cambio de controles y fin de partida.
- `src/game/RtsControls.cpp`: extraídos `setOrderFocus()` y `announceSelectedOrder()` compartidos con `cycleOrder()`.
- `src/game/Info.cpp`: recarga de `KeyMap` y `KeyboardHook` al cambiar idioma en vivo con `cycleLanguage()`.
- `src/game/Context.h` y `src/main.cpp`: inicialización de `keymapsDir`, `userKeysPath` y creación automática de `keys.ini` mediante `KeyMap::ensureUserKeysFile()`.

-------

estado: done
