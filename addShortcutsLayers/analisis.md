# Análisis de la problemática: Subcapas de shortcuts rápidos

## 1. Problema actual

En el esquema Sound RTS de BlindCraft, el jugador ejecuta acciones sobre su selección actual recorriendo una lista plana con la tecla `A` (y `Shift+A`) hasta dar con la orden deseada, para luego confirmarla con `Enter`.

Aunque este mecanismo es excelente para jugadores nuevos porque les permite descubrir todas las posibilidades de cada unidad o edificio, resulta lento en situaciones reales de partida o combate cuando el jugador ya sabe exactamente qué quiere construir, entrenar o ordenar (por ejemplo, construir una Barraca o entrenar un Marine con rapidez).

## 2. Referencia de interacción y adaptación a StarCraft

En SoundRTS original existe una pulsación modal de un solo paso (`Alt+A` seguido de una letra) que selecciona inmediatamente la orden correspondiente para la selección actual.

En StarCraft: Brood War, sin embargo, un mismo trabajador tiene hasta 14-16 edificios distintos (divididos en el juego original en Construcciones Básicas y Construcciones Avanzadas), además de acciones generales y producción/mejoras de edificios. Agrupar todo en una sola subcapa provocaría colisiones de letras imposibles de resolver con comodidad.

Por ello, el diseño más natural para StarCraft divide los comandos rápidos en cuatro subcapas temáticas:
1. Acciones (`Actions`): órdenes básicas y habilidades de unidades/edificios (atacar, mover, patrullar, detenerse, despegar, aterrizar, asedio, enterrar, camuflaje, cargar, descargar, estimulantes, tormenta psiónica, etc.).
2. Entrenar y mejoras (`Train / Upgrades`): entrenamiento de unidades, anexos, mutaciones de unidades/edificios, investigaciones y mejoras del edificio seleccionado.
3. Construcción básica (`Build`): edificios básicos del trabajador seleccionado (Barraca, Depósito, Refinería, Pilón, Acceso, Criadero, Estanque, etc.).
4. Construcción avanzada (`Advanced Build`): edificios avanzados del trabajador seleccionado (Fábrica, Puerto estelar, Armería, Núcleo cibernético, Forja, Espiral, Caverna, etc.).

## 3. Restricciones técnicas y de arquitectura del proyecto actual

El análisis previo del código reveló tres restricciones clave que esta funcionalidad debe respetar para no empeorar la deuda técnica:

1. `MenuItem` (`src/game/Menu.h`) actualmente solo guarda el texto traducido (`label`), sin identificador estable ni categoría; esto impide mapear teclas sin romperse al cambiar de idioma.
2. `KeyboardHook` (`src/platform/KeyboardHook.cpp:170`) tiene una lista fija en duro de solo 8 teclas `Alt` permitidas en Sound RTS. Si las subcapas se disparan con combinaciones `Alt` configurables, el hook debe aceptar una tabla dinámica en lugar de seguir agregando letras en duro.
3. Las teclas no deben quedar hardcodeadas en `RtsControls.cpp`, sino en un sistema de `KeyMap` por contextos compatible con la refactorización futura de todo el teclado, con soporte nativo para perfiles por idioma (similar a `lang/`) y sobrescritura personal del usuario en `keys.ini`.

## 4. Requisitos funcionales definidos con el usuario

1. Disparadores por defecto:
   - `Alt+A`: capa `Actions`
   - `Alt+N`: capa `Train / Upgrades` (`Produce`)
   - `Alt+B`: capa `Build` (construcciones básicas)
   - `Alt+V`: capa `Advanced Build` (construcciones avanzadas)
2. Ejecución inteligente según el tipo de orden:
   - Órdenes sin objetivo ni confirmación adicional (entrenar unidad, mejorar, investigar, anexo, mutación, detenerse, mantener posición, despegar, modo asedio/tanque, enterrar/desenterrar, camuflaje, estimulantes, descargar todo, fusionar arcontes, cancelar): se ejecutan al instante y además dejan enfocada esa orden en `orderKey_` (y `lastRunOrder_`), de modo que pulsar `Enter` inmediatamente después repita o encole otra unidad del mismo tipo.
   - Órdenes con objetivo o posición (construcciones, mover, atacar, patrullar, reparar, aterrizar, punto de reunión, cargar objetivo/aquí, descargar allá, subir a transporte, habilidades con objetivo): dejan armada la orden en `orderKey_` y la anuncian (incluyendo si cabe construir en la casilla actual), dejando al jugador listo para navegar y pulsar `Enter` o `B`.
3. Comportamiento estricto "aciertas o nada":
   - Al pulsar cualquier tecla dentro de una subcapa activa, la subcapa siempre se cierra (tanto si acierta como si falla o es Escape), evitando cualquier riesgo de quedar atrapado en el modo de escucha.
4. Tablas de teclas por idioma y archivo de usuario:
   - Carpeta `keymaps/` con archivos `<langCode>.keys` siguiendo la misma cascada que `lang/`: idioma activo -> inglés (`en.keys`) -> defecto en código, con `keys.ini` del usuario como máxima prioridad.
   - `keys.ini` se crea automáticamente si no existe, con comentarios explicativos, un ejemplo comentado y una advertencia explícita de que las personalizaciones ahí definidas sobrescriben el idioma activo y pueden generar colisiones bajo responsabilidad del usuario hasta que exista interfaz de validación.
