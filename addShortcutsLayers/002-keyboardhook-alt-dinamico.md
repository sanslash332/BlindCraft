como: jugador de BlindCraft
quiero: que el hook de teclado de Windows acepte dinámicamente las teclas Alt configuradas para disparar las subcapas de shortcuts
para: poder activar las capas con Alt+A, Alt+N, Alt+B, Alt+V o cualquier otra combinación Alt definida en keys.ini sin recompilar el programa

## contexto

KeyboardHook::handle() en src/platform/KeyboardHook.cpp actualmente tiene una lista en duro de solo 8 teclas Alt (R, G, E, D, S, W, PgUp, PgDn). Sin una lista dinámica, las combinaciones Alt+A, Alt+N, Alt+B, Alt+V (y cualquier personalización del usuario con Alt) nunca llegarían a Session.

## enlases de interés

- src/platform/KeyboardHook.h
- src/platform/KeyboardHook.cpp

## criterios de aceptación 

- KeyboardHook expone setExtraAltKeys(const std::array<bool, 256>& vks) de forma thread-safe (mediante std::atomic) para el hilo del hook de Windows.
- KeyboardHook::handle() intercepta combinaciones Alt cuando el vk está en la lista existente o en extraAltVks_ (sin interferir con Alt+Tab, Alt+F4 ni el comportamiento cuando rts_ está desactivado).
- No se agregan letras nuevas hardcodeadas en KeyboardHook.cpp.

## potenciales riesgos

- El callback de WH_KEYBOARD_LL corre en su propio hilo y debe ser extremadamente rápido y libre de bloqueos; por eso se usan std::atomic<bool> con memory_order_relaxed en vez de mutex.

## extras 

Este cambio adelanta parte de la Fase 2 del plan de refactorización de teclado documentado en .tasks/keyConfigs/anaylisis.md.

-----------

Implementada máscara atómica lock-free de 256 bits (`std::atomic<uint64_t> extraAltMask_[4]`) en `KeyboardHook` para capturar combinaciones `Alt+<vk>` dinámicamente desde `KeyMap` excluyendo siempre `Alt+Tab` y `Alt+F4`.
Archivos modificados:
- `src/platform/KeyboardHook.h`: declaración de `setExtraAltKeys` y `extraAltMask_`.
- `src/platform/KeyboardHook.cpp`: implementación de `setExtraAltKeys` e integración en `KeyboardHook::handle()`.

-------

estado: done
