# Dominio 2: Manejo de teclado y atajos

Archivos principales: `src/platform/KeyboardHook.h/.cpp`, `src/platform/KeyWindow.h/.cpp`, `src/platform/ConsoleInput.h/.cpp`, `src/game/KeyBindings.cpp`, `src/core/KeyCombo.h/.cpp`, `src/game/Menu.cpp`, `src/game/Session.cpp`, `src/game/RtsControls.cpp`.

Nota: El análisis exhaustivo del acoplamiento entre esquemas de teclado e interfaces de jugabilidad ya está documentado en `.tasks/keyConfigs/anaylisis.md`. Aquí se resumen los problemas estructurales del dominio de entrada en su conjunto.

## 1. Diagnóstico general

El manejo de entrada de teclado está fragmentado en tres orígenes distintos y múltiples filtros ad-hoc sin una arquitectura unificada de enrutamiento ni un modelo real de acciones configurables.

## 2. Problemas y antipatrones detectados

### 2.1. Tres fuentes de teclado distintas sin interfaz común
- `KeyboardHook` (`src/platform/KeyboardHook.h/.cpp`): hook global de bajo nivel `WH_KEYBOARD_LL` que consume teclas mientras StarCraft está en primer plano.
- `KeyWindow` (`src/platform/KeyWindow.h/.cpp`): ventana Win32 propia para menús fuera de partida (y lectura de texto con un control `EDIT`), que además envuelve internamente a `ConsoleInput`.
- `ConsoleInput` (`src/platform/ConsoleInput.h/.cpp`): lectura de eventos de consola como respaldo.

Aunque todos producen `KeyEvent`, la decisión de quién lee de dónde vive repartida en `main.cpp` (con dos bucles diferentes: `console.poll` fuera de partida y `ctx.keys.poll` durante la conexión/partida) y en `Installer.cpp`.

### 2.2. Hook de Windows contaminado con reglas de juego
`KeyboardHook::handle` (`src/platform/KeyboardHook.cpp:100-198`) mezcla transporte de eventos de bajo nivel con reglas de negocio de alto nivel:
- Conoce `rts_` (`setRtsControls`).
- Tiene una lista en duro de 8 teclas `Alt+*` permitidas solo en Sound RTS (línea 170).
- Decide en duro que `F7` abre chat en Sound RTS y `Shift+Enter` en Clásico (líneas 180-194).
- Decide en duro que `F9` abre configuración fuera de partida y `F11` alterna passthrough.

Consecuencia directa: si un usuario personaliza una acción de Sound RTS a una combinación como `Alt+Q`, el hook de Windows ni siquiera se la entrega a BlindCraft.

### 2.3. Personalización implementada como parche tecla-a-tecla
- `KeyBindings.cpp` solo existe para Sound RTS (en Clásico está oculto por `if (rts_)` en `GameMenu.cpp:116`).
- `remap_` traduce `tecla física -> tecla por defecto` en lugar de `tecla -> ActionId`.
- El código de `RtsControls.cpp` sigue escaneando códigos virtuales en duro.
- `rtsBindings()` duplica manualmente el catálogo de teclas y omite varias combinaciones activas en `rtsKey()`.
- Las teclas reservadas (`F10`, `F11`, `F7`, `Escape`, `ImprPant`, `Ctrl+Shift+F1`) están repetidas en tres archivos (`KeyboardHook.cpp`, `Session.cpp` y `KeyBindings.cpp`).

### 2.4. Hack de chat repartido entre tres capas
Para abrir el chat en Sound RTS con `F7`:
1. `KeyboardHook` intercepta `VK_F7`, activa `chat_` y encola `Kind::ChatStarted` con `vk = VK_F7`.
2. `main.cpp:354` inspecciona ese caso especial y llama a `KeyboardHook::typeKey(VK_RETURN)` para inyectar Enter en StarCraft.
3. `Session::onKey` recibe el mismo evento y solo dice `"CHAT_OPEN"`.
4. `Events.cpp:27` reenvía el texto capturado por BWAPI (`SendText`).

Esa coordinación en cuatro archivos sin una abstracción de "modo chat" es muy difícil de rastrear para alguien nuevo en el código.

## 3. Cómo ordenarlo de forma pragmática

1. Hacer que `KeyboardHook` sea puramente mecánico: recibe una tabla de combinaciones `Alt` activas y el disparador de chat configurado por el perfil activo, sin saber nada de `rts_`.
2. Introducir `ActionId`, `ActionRegistry`, `KeyMap` (por contexto) e `InputRouter` en `src/core/` y `src/game/` (detallado en `.tasks/keyConfigs/anaylisis.md`).
3. Permitir personalización de teclas tanto en Sound RTS como en Clásico desde un único formato legible de `accion = combinacion`.
4. Encapsular el flujo de chat y passthrough en un único controlador de entrada en vez de repartirlo entre `KeyboardHook`, `main.cpp` y `Session.cpp`.
