# Dominio 4: Audio, tonos auxiliares y voces de unidades

Archivos principales: `src/audio/Audio.h`, `src/audio/Audio.cpp`, `src/game/GameSounds.cpp`, `src/game/UnitVoices.h`, `src/game/UnitVoices.cpp`, `src/core/UnitSounds.h/.cpp`, `src/core/Sonify.h/.cpp`, `src/core/Wav.h/.cpp`.

## 1. Diagnóstico general

El núcleo de reproducción de audio (`Audio` con `miniaudio` encapsulado mediante Pimpl, `Sonify`, `Wav` y `UnitSounds`) es una de las partes más limpias del proyecto. Sin embargo, al subir hacia la capa de integración con StarCraft (`UnitVoices` y `GameSounds.cpp`), aparecen responsabilidades cruzadas con `Session` y cachés poco cuidados.

## 2. Problemas y antipatrones detectados

### 2.1. `GameSounds.cpp` metido dentro de `Session`
El archivo `src/game/GameSounds.cpp` (211 líneas) implementa la carga de sonidos de interfaz desde los MPQs de StarCraft (`loadCueSounds`, `cueSetting`, `playPlacedSound`) y los menús de selección de sonidos (`openSoundPicker`, `openSoundFolders`) como métodos de `Session`.
- Los tonos de interfaz (`Audio::setCue`) se usan también en menús fuera de la partida (`GameSetup`, `Installer`), pero como `loadCueSounds` solo se llama en el constructor de `Session`, los sonidos personalizados de StarCraft para los menús no se cargan hasta que comienza una partida.
- Mezcla la persistencia de `sound_<cue>` en `blindcraft.ini`, el catálogo `kCues[]`, la búsqueda de archivos en MPQs y la construcción de menús interactivos dentro de la clase `Session`.

### 2.2. Doble responsabilidad en `UnitVoices`
`UnitVoices` (`src/game/UnitVoices.h/.cpp`) hace dos trabajos distintos:
1. Reproducir líneas de voz de unidades (`what`, `yes`, `pissed`) con selección aleatoria y control de volumen.
2. Actuar como repositorio y decodificador genérico de archivos MPQ de StarCraft (`patch_rt.mpq`, `BrooDat.mpq`, `StarDat.mpq`), exponiendo `soundPaths()` y `loadPath(path)` para que `GameSounds.cpp` pueda cargar efectos de interfaz.

Además, `soundPaths()` (`UnitVoices.cpp:27-34`) tiene un límite mágico hardcodeado (`for (int id = 0; id < 1144; ++id)`) y elimina duplicados con `std::find` lineal dentro de un bucle (`O(n^2)`).

### 2.3. Política abrupta de caché y lectura repetida de configuración
- En `UnitVoices.cpp:44` y `UnitVoices.cpp:80`: cuando `pathCache_` supera 100 entradas o `cache_` supera 400, se hace `clear()` completo de toda la caché de golpe, provocando picos de lectura de disco/decodificación WAV justo en medio de una partida.
- En `UnitVoices.cpp:22`: `ready()` consulta `ctx_.config.getBool("unit_voices", true)` (búsqueda en `std::map` + `toLower`) en cada orden y selección de unidad.

### 2.4. Estado global del motor de audio sin separación de canales
En `Audio.cpp`, la mezcla de tonos sintetizados, efectos (`SampleFx`) y voces (`Sample`) comparte un único array fijo de 32 voces (`kMaxVoices`) y un único volumen global. Además, `Audio` recibe tipos de dominio del juego (`Terrain`, `ObjectKind`) directamente en su cabecera (`Audio.h:19-20`), acoplando el motor de audio de bajo nivel a conceptos de mapa de StarCraft.

## 3. Cómo ordenarlo de forma pragmática

1. Extraer un `StarCraftSoundArchive` dedicado a abrir los MPQs, listar rutas (`soundPaths()` usando `std::set` o `std::unordered_set` y el tamaño real de la tabla en `UnitSounds`) y decodificar/cachear WAVs.
2. Hacer que tanto `UnitVoices` como un nuevo `CueSoundManager` (fuera de `Session`) consuman `StarCraftSoundArchive`. Así `CueSoundManager` puede cargar los sonidos de interfaz al arrancar BlindCraft, antes incluso de la primera partida.
3. Mover la construcción del menú selector de sonidos a un módulo de UI de configuración, separado de `Session`.
4. Mantener la bandera `unitVoicesEnabled_` sincronizada al cambiar la opción en lugar de leer el mapa de strings en cada clic/orden.
