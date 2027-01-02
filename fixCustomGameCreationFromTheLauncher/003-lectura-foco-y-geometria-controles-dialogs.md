como: desarrollador de BlindCraft
quiero: ampliar Dialogs para distinguir List de Combo, leer el control activo real de StarCraft (pActiveElement) y agregar lógica portable en src/core para calcular geometría de clics y etiquetas contextuales de controles
para: que MenuReader sepa con precisión qué tipo de control está enfocando, dónde está realmente el foco interno de StarCraft y en qué coordenadas exactas hacer clic sobre listas y desplegables

## contexto

En `src/platform/Dialogs.h`, `isList()` agrupa `Type::List` y `Type::Combo` en la misma categoría. En `src/platform/Dialogs.cpp`, la estructura `RawDialog::dialog` omite leer `pActiveElement` (offset `0x3E`), y aunque `readControl()` ya extrae `firstShown`, `rowHeight` y `rowsShown`, no expone `current` (`bCurrStr`, `0x48`) ni `direction` (`bDirection`, `0x4C`). Además, los desplegables de la pantalla `Create` carecen de texto propio (`c.text` vacío), por lo que el lector de pantalla no indica a qué campo o jugador pertenece cada uno.

## enlases de interés

- .tasks/fixCustomGameCreationFromTheLauncher/analisis.md
- .tasks/fixCustomGameCreationFromTheLauncher/decisiones-tecnicas.md
- src/platform/Dialogs.h y src/platform/Dialogs.cpp
- CMakeLists.txt
- tests/test_core.cpp

## criterios de aceptación 

- En `src/platform/Dialogs.h`:
  - `DialogControl` diferencia explícitamente `isListBox()` (`type == Type::List`), `isCombo()` (`type == Type::Combo`) y `hasEntries()` (o `isList()` documentado con claridad para lectura de `entries`).
  - `DialogControl` añade los campos `current` (`bCurrStr`, inicializado a `-1` si está fuera de rango) y `direction` (`bDirection`).
  - `GameDialog` añade `uint32_t activeControl = 0;` leído desde `RawDialog::dialog::activeElement` (offset `0x3E`, validado con `static_assert(sizeof(RawDialog) == 0x56)`).
- Se mantiene estrictamente el principio de solo lectura sobre la memoria de `StarCraft.exe` (`PROCESS_VM_READ`, sin `WriteProcessMemory`).
- Se crea `src/core/MenuLayout.h` y `src/core/MenuLayout.cpp` (registrado en `blindcraft_core` en `CMakeLists.txt`, sin dependencias de Windows ni BWAPI) con:
  - Función pura para calcular las coordenadas `(x, y)` de clic de una fila `targetIndex` dentro de una lista o desplegable abierto a partir de su rectángulo, `firstShown`, `rowHeight`, `rowsShown` y cantidad de entradas, devolviendo resultado seguro cuando la fila está fuera de rango o no es visible.
  - Función pura para resolver la etiqueta semántica de controles conocidos en `Create` / `CreateMulti` (`index 17` tipo de partida, `18` ajuste de tipo de partida, `21..27` espacio de jugador 2..8, `28` tu raza / jugador 1, `29..35` raza de jugador 2..8) y asociación espacial genérica de etiquetas de texto cercanas para controles sin nombre en otros diálogos.
- Se agregan pruebas unitarias portables en `tests/test_core.cpp` cubriendo geometría de filas (visibles, con desplazamiento `firstShown > 0`, fuera de pantalla, `rowHeight == 0`, bordes 640x480) y resolución de etiquetas en `Create` y diálogos genéricos.

## potenciales riesgos

- Un desplazamiento incorrecto en `RawDialog::dialog` rompería la lectura de `firstChild` (`0x42`). Se debe verificar el offset exacto con `offsetof` / `static_assert` comparándolo contra `BW::dialog` de BWAPI 4.4.0 (`_dlg::pActiveElement` en `0x3E` y `pFirstChild` en `0x42`).

## extras 

Ninguno.

-----------

Fase 1: `src/platform/Dialogs.h` y `src/platform/Dialogs.cpp` distinguen lista y combo y leen `activeControl`, `current` y `direction` sin escribir en StarCraft. Se comprobaron tamaño y offsets contra BWAPI 4.4.0. La revisión detectó que el rectángulo nativo es inclusivo: `DialogControl::layoutRect()` lo convierte a límites semiabiertos antes de usarlo en `MenuLayout`.

`src/core/MenuLayout.h` y `src/core/MenuLayout.cpp` se registraron en `CMakeLists.txt`; `tests/test_core.cpp` cubre filas visibles, scroll, datos inválidos, bordes y etiquetas conocidas y genéricas. `src/game/MenuReader.cpp` solo cambia `isList()` a `hasEntries()` para preservar el comportamiento actual. La integración del foco, etiquetas y popup queda en 005.

Validado con CTest portable (GCC y Clang), compilación y CTest de MSVC Win32, y comprobación de sintaxis MinGW x86 con `-Wall -Wextra -Werror` para los módulos de plataforma modificados.

-------

estado: done
