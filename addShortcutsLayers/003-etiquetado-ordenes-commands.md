como: desarrollador de BlindCraft
quiero: etiquetar cada MenuItem generado por actionMenu y buildPage con un orderId estable, su capa QuickLayer y si es inmediato o requiere objetivo
para: que las subcapas de shortcuts puedan resolver órdenes de forma independiente del idioma sin duplicar la lógica de disponibilidad de BWAPI

## contexto

Actualmente MenuItem solo guarda el texto traducido (label) y su callback (run). Para conectar los shortcuts con las órdenes reales de la selección actual en cualquier idioma, cada ítem debe llevar un identificador interno estable y metadatos de capa y ejecución inmediata.

## enlases de interés

- src/game/Menu.h
- src/game/Commands.cpp
- src/game/RtsControls.cpp

## criterios de aceptación 

- MenuItem en src/game/Menu.h añade orderId, layer (QuickLayer) e immediate con valores por defecto que mantienen compatibilidad total con todos los menús existentes.
- actionMenu() en src/game/Commands.cpp asigna orderId, layer (Actions o Produce) e immediate a todas las órdenes, entrenamientos, anexos, mutaciones, investigaciones, mejoras y habilidades.
- buildPage() en src/game/Commands.cpp asigna orderId ("build.<BWAPI_Name>"), layer (Build o BuildAdvanced según la clasificación oficial de StarCraft) e immediate = false.
- currentOrders() preserva estos metadatos al reunir las órdenes de la selección actual.

## potenciales riesgos

- Al agregar campos a MenuItem con valores por defecto en C++17, todas las inicializaciones agregadas existentes como {label, callback} y {label, callback, keepOpen} siguen siendo 100% válidas siempre que los nuevos campos vayan al final de la estructura.

## extras 

Los ítems generados dinámicamente como "Todas las larvas" o "Seguir entrenando" quedan con orderId vacío (o propio) para no interferir con los atajos normales de entrenamiento individual.

-----------

Extendida la estructura `MenuItem` y etiquetadas todas las órdenes, habilidades, entrenamientos, anexos, mutaciones, investigaciones, mejoras y edificios básicos/avanzados sin duplicar lógica de disponibilidad de BWAPI.
Archivos modificados:
- `src/game/Menu.h`: añadidos `orderId`, `layer` e `immediate` con valores por defecto compatibles.
- `src/game/Commands.cpp`: añadidos `isAdvancedBuilding()`, `isImmediateTech()` y etiquetado completo en `actionMenu()` y `buildPage()`.

-------

estado: done
