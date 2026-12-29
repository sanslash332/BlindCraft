# Dominio 1: Partida e interfaces de jugabilidad

Archivos principales: `src/game/Session.h`, `Session.cpp`, `RtsControls.cpp`, `Navigation.cpp`, `Selection.cpp`, `Commands.cpp`, `BuildLayer.cpp`, `MapInfo.cpp`, `Helpers.cpp`, `Tracking.cpp`, `Events.cpp`, `Info.cpp`, `GameMenu.cpp`, `Menu.h`, `Menu.cpp`.

## 1. Diagnóstico general

Este es el corazón del programa y el punto donde se concentra la mayor deuda estructural. En lugar de tener componentes cohesivos que colaboren entre sí, el proyecto definió una sola clase `Session` y repartió sus métodos en 14 archivos `.cpp` distintos.

Partir una clase enorme en muchos `.cpp` solo oculta el tamaño del archivo, pero NO divide responsabilidades: todos esos archivos tienen acceso total a los más de 60 atributos privados de `Session.h` y modifican estado cruzado libremente.

## 2. Problemas y antipatrones detectados

### 2.1. God Class (`Session`)
`Session` (`src/game/Session.h`, 373 líneas) cumple al menos 11 roles diferentes:
1. Controlador de interfaz Sound RTS (cuadrícula de casillas, zoom, objetivo, seguimiento, ciclo de órdenes).
2. Controlador de interfaz Clásica (cursor cuadro a cuadro, filtros, modo selección por categorías).
3. Ejecutor de comandos de StarCraft (`Commands.cpp`, 963 líneas).
4. Sistema de menús de partida, práctica/trucos y confirmaciones (`GameMenu.cpp`).
5. Gestor de atajos de teclado y captura interactiva (`KeyBindings.cpp`).
6. Gestor y selector de sonidos de interfaz (`GameSounds.cpp`).
7. Motor de automatizaciones opcionales (`Helpers.cpp`, 726 líneas: trabajadores, producción continua, suministros, batallas, defensa, autofusión).
8. Rastreador de niebla de guerra, numeración de unidades y trabajos de construcción/movimiento (`Tracking.cpp`).
9. Procesador de eventos de BWAPI y alertas (`Events.cpp`).
10. Analizador de construibilidad y capa sonora de construcción (`BuildLayer.cpp`).
11. Analizador estratégico del mapa (`MapInfo.cpp`).

### 2.2. Intersección de interfaz, lógica de juego y salida de voz/audio
Prácticamente ningún método de `Session` devuelve un resultado estructurado: casi todos hacen cálculo + acción en BWAPI + `ctx_.audio.*` + `ctx_.say(...)` en el mismo cuerpo.
Ejemplos concretos:
- En `RtsControls.cpp:645-660`, el `case 'C'` dentro del manejador de teclado calcula directamente los suministros multi-raza de BWAPI, formatea el texto y lo envía a voz.
- En `Session.cpp:209-215` y `RtsControls.cpp:893-899`, el manejo de volumen cambia el motor de audio, convierte a string, guarda el `.ini` completo en disco y anuncia el porcentaje por voz, duplicado en ambos sitios.
- En `Commands.cpp`, la ejecución de órdenes está plagada de 7 bifurcaciones `rts_ && !zoom_` (líneas 86, 132, 235, 285, 544, 609, 632) mezcladas con la lógica de movimiento, reparación, carga de transportes y ataque.

### 2.3. Duplicidad de estado y código entre interfaces y módulos
- Marcadores de mapa duplicados: `bookmarks_[3]` + `bookmarkSet_[3]` para Clásico (`Session.h:323-324`) y `markers_[4]` para Sound RTS (`Session.h:158`).
- Acciones globales duplicadas en `Session.cpp` y `RtsControls.cpp`: volumen, velocidad, pausa, cambio de voz, cambio de idioma, sonidos on/off, ir a base, ir a última alerta, repetir mensaje, escribir traducciones faltantes.
- Clasificación de unidades "ruido/ignoradas" duplicada en 4 lugares con criterios ligeramente distintos:
  - `isClutter` en `RtsControls.cpp:26`
  - `isClutterType` en `Helpers.cpp:28`
  - `isClutter` en `Tracking.cpp:15`
  - `ignoredType` en `Events.cpp:15`
- Función auxiliar `lower()` reimplementada localmente en `Session.cpp:56` y `GameSounds.cpp:47` cuando ya existe `toLower()` en `src/core/Text.h`.

### 2.4. Menús acoplados a reconstrucción recursiva
En varios menús (`GameMenu.cpp`, `KeyBindings.cpp`, `GameSounds.cpp`, `Helpers.cpp`), al pulsar una opción el callback destruye y reconstruye el menú entero llamando de nuevo a `open...Menu(page, item)` con `menus_.clear()` y `menus_.pushQuiet(...)`. Esto dificulta mantener una pila de navegación limpia y hace que cada menú necesite recordar índices `pageAt`/`itemAt` a mano.

## 3. Cómo ordenarlo de forma pragmática

1. Dejar `Session` como coordinador liviano del ciclo de vida de una partida (`onStart`, `onFrame`, `onEvent`, `onKey`).
2. Extraer componentes con estado propio y responsabilidades claras:
   - `UnitTracker` (numeración de unidades, niebla de guerra, `BuildJob`, `MoveJob`, transportes).
   - `MatchHelpers` (trabajadores, producción, suministros, batallas, defensa, autofusión, rally).
   - `SoundRtsInterface` y `ClassicInterface` detrás de `IGameplayInterface`, exponiendo un `SpatialFocus` común para que `Commands`, `BuildLayer` y `MapInfo` nunca pregunten por `rts_`.
   - `CommandExecutor` (lógica de órdenes de BWAPI) y `UnitRules` (una única definición de `isClutter` / `ignoredType` / `isSoldier`).
3. Unificar los marcadores y acciones globales en un solo lugar.
4. Separar el cálculo/acción de la presentación verbal cuando la función tenga lógica compleja (por ejemplo, devolver una estructura de resultado o estado antes de formatear el mensaje).
