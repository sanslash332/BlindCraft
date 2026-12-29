como: jugador y desarrollador de BlindCraft
quiero: contar con una clase portable KeyMap en src/core que soporte secciones INI, carga en cascada por idioma y generación automática de keys.ini
para: configurar las subcapas de shortcuts sin teclas hardcodeadas y sentar la base reutilizable del futuro sistema de atajos personalizables

## contexto

Actualmente BlindCraft solo remapea teclas de Sound RTS mediante pares tecla-a-tecla en blindcraft.ini y no soporta perfiles por idioma ni acciones nombradas. Necesitamos un KeyMap portable en src/core/ que cargue valores por defecto, los combine en cascada con keymaps/en.keys, keymaps/<langCode>.keys y keys.ini del usuario, y pueda probarse en Linux con test_core.

## enlases de interés

- src/core/KeyCombo.h y src/core/KeyCombo.cpp
- src/core/IniFile.h y src/core/IniFile.cpp
- .tasks/addShortcutsLayers/decisiones-tecnicas.md

## criterios de aceptación 

- Existe src/core/KeyMap.h y src/core/KeyMap.cpp compilando dentro de blindcraft_core sin dependencias de Windows ni BWAPI.
- Soporta múltiples actionId asociados a una misma KeyCombo dentro de un mismo contexto (para hotkeys compartidos por raza/edificio).
- Soporta reasignación limpia en cascada (al sobrescribir un actionId, se limpia su combinación anterior) y desvinculación con "none" o vacío.
- Implementa carga en cascada de 4 niveles: defaults en código -> keymaps/en.keys -> keymaps/<langCode>.keys -> keys.ini del usuario.
- Implementa ensureUserKeysFile() creando keys.ini con explicación, ejemplo comentado y advertencia de sobrescritura/colisiones solo si el archivo no existe.
- Incluye helpers para consultar combinaciones de una acción, acciones de una combinación y las teclas Alt usadas en un contexto.

## potenciales riesgos

- Un usuario podría escribir combinaciones mal formadas en keys.ini; el parser debe ignorar líneas inválidas sin fallar ni corromper las demás teclas.
- El archivo keys.ini nunca debe sobrescribirse si ya existe en disco.

## extras 

Se incluye el catálogo oficial completo de defaults de StarCraft: Brood War para [quick.triggers], [quick.actions], [quick.produce], [quick.build] y [quick.build_advanced].

-----------

Implementado `KeyMap`, `QuickLayer`, `quickLayerContext` y `quickLayerFromTriggerId` en el núcleo portable `src/core/`.
Archivos creados/modificados:
- `src/core/KeyMap.h`: declaración de `QuickLayer` y `KeyMap` con documentación detallada.
- `src/core/KeyMap.cpp`: tabla oficial completa por defecto de StarCraft: Brood War para las 4 capas y sus disparadores, carga en cascada de 4 niveles, parseo INI seguro, extracción de `altVksInContext` y generación atómica de `keys.ini` mediante `ensureUserKeysFile`.
- `CMakeLists.txt`: agregado `src/core/KeyMap.cpp` a `blindcraft_core` y `BLINDCRAFT_KEYMAPS_DIR` a `test_core`.

-------

estado: done
