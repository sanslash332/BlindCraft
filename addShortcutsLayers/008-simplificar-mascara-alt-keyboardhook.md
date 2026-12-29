como: desarrollador humano de BlindCraft
quiero: reemplazar la máscara empaquetada de 4 enteros de 64 bits en KeyboardHook por un arreglo directo de 256 std::atomic<bool>
para: eliminar operaciones de bits innecesarias (`>> 6` y `& 63`) y dejar el acceso a las teclas Alt dinámicas completamente directo y fácil de leer

## contexto

En la historia 002 se implementó `extraAltMask_[4]` como un bitset manual de 4 x `uint64_t` (32 bytes). Aunque funcional, requiere aritmética de bits (`vk >> 6` y `vk & 63`) que dificulta la lectura sin aportar un beneficio real de memoria o rendimiento frente a un arreglo de 256 bytes (`std::atomic<bool> extraAltKeys_[256]`). Además, en binarios x86 de 32 bits un `std::atomic<bool>` usa instrucciones nativas simples de 1 byte sin requerir operaciones atómicas de 64 bits.

## enlases de interés

- src/platform/KeyboardHook.h
- src/platform/KeyboardHook.cpp
- .tasks/addShortcutsLayers/decisiones-tecnicas.md

## criterios de aceptación 

- `KeyboardHook` almacena `std::atomic<bool> extraAltKeys_[256]` inicializado explícitamente a `false` en el constructor para portabilidad estricta MSVC C++17 `/permissive-`.
- `setExtraAltKeys()` asigna directamente `extraAltKeys_[vk].store(...)` protegiendo siempre `VK_TAB` y `VK_F4`.
- `KeyboardHook::handle()` consulta directamente `extraAltKeys_[vk].load(std::memory_order_relaxed)` sin desplazamientos ni máscaras de bits.
- Se actualiza `decisiones-tecnicas.md`, pasan CTest y las validaciones con `g++`, `clang++` y `i686-w64-mingw32-g++`, y un subagente revisa el cambio.

## potenciales riesgos

- Asegurar que `vk` siempre esté acotado a `0..255` antes de indexar `extraAltKeys_[vk]` (ya garantizado por `const DWORD vk = k.vkCode & 0xFF;` en `handle()`).

## extras 

Ninguno.

-----------

Simplificado `KeyboardHook` reemplazando `extraAltMask_[4]` (4 x `uint64_t`) por `std::atomic<bool> extraAltKeys_[256]` inicializado explícitamente a `false` en el constructor, eliminando toda aritmética de bits.
Archivos modificados:
- `src/platform/KeyboardHook.h`: cambiado `extraAltMask_[4]` por `extraAltKeys_[256]` con inicialización explícita en el constructor.
- `src/platform/KeyboardHook.cpp`: acceso directo `extraAltKeys_[vk].store(...)` y `extraAltKeys_[vk].load(...)` manteniendo la exclusión de `VK_TAB` y `VK_F4`.
- `src/game/QuickCommands.cpp`: agregado `#include <array>` explícito (higiene IWYU señalada en la revisión).
- `.tasks/addShortcutsLayers/decisiones-tecnicas.md`: actualizado para reflejar `extraAltKeys_[256]`.

Verificación:
- `ctest --test-dir build-tests --output-on-failure`: 373 checks, 0 fallos.
- `i686-w64-mingw32-g++ -std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion`: 0 errores, 0 advertencias.
- Subagente revisor independiente: APROBADO (0 problemas bloqueantes en historias 007 y 008).

-------

estado: done
