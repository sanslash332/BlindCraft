# Dominio 7: Configuración, persistencia y contexto global

Archivos principales: `src/core/Config.h/.cpp`, `src/core/IniFile.h/.cpp`, `src/core/CmdLine.h/.cpp`, `src/game/Context.h/.cpp`.

## 1. Diagnóstico general

La configuración de BlindCraft es simple de usar a nivel de archivo plano, pero a nivel de código carece de un esquema centralizado: está repartida como claves de texto sueltas por todo el proyecto, convive con un segundo motor INI incompatible y depende de `Context` como bolsa global mutable.

## 2. Problemas y antipatrones detectados

### 2.1. Dos implementaciones INI distintas e incompatibles
El proyecto mantiene dos parsers/escritores de archivos `.ini` en `src/core/`:
1. `Config` (`src/core/Config.h/.cpp`): lee pares `clave = valor` planos, ignora líneas que empiezan por `[` (sin soporte de secciones) y al guardar (`serialize`) regenera todo el archivo desde un `std::map`, borrando cualquier comentario o estructura que el usuario haya escrito en `blindcraft.ini`.
2. `IniFile` (`src/core/IniFile.h/.cpp`): sí soporta secciones `[seccion]`, preserva comentarios, orden de líneas y saltos CRLF/LF, pero solo se utiliza para `bwapi.ini`.

Tener un único motor INI con secciones permitiría, por ejemplo, guardar configuraciones de teclas por esquema (`[keys.soundrts]`, `[keys.classic]`) o helpers (`[helpers]`) en `blindcraft.ini` de manera ordenada y sin destruir comentarios del usuario.

### 2.2. Configuración "Stringly-Typed" y valores por defecto duplicados
No existe una estructura `Settings` que declare todas las opciones del programa, sus tipos y sus valores por defecto. En su lugar, más de 40 claves de texto aparecen esparcidas en casi todos los archivos:
- `"controls"` (`Session.cpp`)
- `"rts_keys"` (`KeyBindings.cpp`)
- `"square_size"` (`RtsControls.cpp`, leído y parseado con `std::atoi` en cada llamada a `squareSize()`)
- `"build_layer"` (`RtsControls.cpp`, `Navigation.cpp`, `BuildLayer.cpp`)
- `"speak_coordinates"` (`Describe.cpp`, `Navigation.cpp`, `Session.cpp`)
- `"camera_follows_cursor"` (`Navigation.cpp`)
- `"unit_voices"` (`GameMenu.cpp`, `UnitVoices.cpp`)
- `"starcraft_sounds"` y `"sound_<cue>"` (`GameSounds.cpp`)
- `"starcraft_music"` y `"starcraft_sfx"` (`main.cpp`, `GameMenu.cpp`)
- `"helper_*"` (`Helpers.cpp`)
- `"setup_*"` (`GameSetup.cpp`, `Session.cpp`)

Problemas que esto causa a un humano:
- No hay un único lugar en el código donde ver todas las opciones existentes y sus valores por defecto.
- Un error tipográfico en una clave de texto pasa desapercibido al compilar.
- Se repiten valores por defecto en múltiples archivos (si cambia en uno y no en otro, el comportamiento se vuelve inconsistente).
- Opciones consultadas con mucha frecuencia (como `square_size`, `unit_voices` o `helper_*`) hacen búsquedas en `std::map` + `toLower()` repetidamente en lugar de leer un campo booleano o entero en memoria.

### 2.3. Escritura a disco dispersa en acciones de interfaz
`ctx_.saveConfig()` se invoca directamente desde más de 20 sitios repartidos entre `Session.cpp`, `RtsControls.cpp`, `GameMenu.cpp`, `KeyBindings.cpp`, `GameSounds.cpp`, `Helpers.cpp`, `Info.cpp` y `GameSetup.cpp`. Cada cambio menor (como pulsar volumen arriba tres veces seguidas) serializa todo `blindcraft.ini`, crea un `.tmp` y lo renombra en disco tres veces.

### 2.4. `Context` como Service Locator global
`Context` (`src/game/Context.h`) junta en una sola estructura pública mutable:
- `Config`, `configPath`, `langDir`, `langCode`, `Translator`
- `Speech`, `Audio`, `KeyboardHook`
- `nowMs` (reloj global mutable)
- `scDir` (ruta de instalación)
- `log` (callback de logging)

Como casi todas las clases reciben `Context&`, cualquier módulo puede acceder y mutar cualquier subsistema sin que su cabecera declare qué necesita realmente.

## 3. Cómo ordenarlo de forma pragmática

1. Crear una estructura tipada `Settings` (con campos concretos y valores por defecto definidos una sola vez) que se cargue al inicio desde `Config` / `IniFile` y se serialice de vuelta al guardar.
2. Unificar `Config` sobre `IniFile` (o añadir soporte de secciones y preservación de comentarios) para poder organizar `blindcraft.ini` en secciones claras (`[general]`, `[audio]`, `[helpers]`, `[keys.soundrts]`, `[keys.classic]`).
3. Centralizar el guardado mediante un método o marca `dirty` (por ejemplo, guardar al cerrar un menú o con un pequeño debounce de 500 ms en el bucle principal) en vez de reescribir el archivo en cada pulsación repetida.
4. Reducir el paso de `Context&` completo en clases nuevas o refactorizadas: inyectar solo las dependencias concretas que cada clase necesita (por ejemplo, `Settings&`, `Translator&`, `Audio&`, `Logger&`) para que las dependencias sean explícitas al leer la cabecera.
