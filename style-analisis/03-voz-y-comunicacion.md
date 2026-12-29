# Dominio 3: Comunicación con el sistema de voz y traducción

Archivos principales: `src/speech/Speech.h`, `src/speech/Speech.cpp`, `src/game/Context.h/.cpp`, `src/core/Lang.h/.cpp`, `src/game/Describe.h/.cpp`, `src/core/EventBatcher.h/.cpp`, `src/game/Events.cpp`.

## 1. Diagnóstico general

Este dominio tiene buenas piezas base (`SpeechBackend`, `LangTable`, `Translator`, `EventBatcher`), pero sufre dos problemas claros: un archivo monolítico con 7 backends de plataforma mezclados en `Speech.cpp`, y un acoplamiento omnipresente donde toda la lógica del juego invoca voz y traducción directamente sin capa intermedia de presentación.

## 2. Problemas y antipatrones detectados

### 2.1. Archivo monolítico en `Speech.cpp` (537 líneas)
`src/speech/Speech.cpp` contiene dentro de un único namespace anónimo 7 implementaciones completas de backends muy distintos entre sí:
- NVDA (`nvdaControllerClient.dll` con carga dinámica).
- JAWS (COM `IDispatch` contra `FreedomSci.JawsApi`).
- Tolk (`Tolk.dll`).
- ZDSR (`ZDSRAPI.dll`).
- Boy (`BoyCtrl.dll`).
- Speech-Dispatcher (cliente de protocolo SSIP sobre sockets Unix/TCP para Wine/Linux).
- Windows SAPI 5 (COM `ISpVoice`).

Todo eso junto con el gestor `Speech` (historial, re-detección cada 3 segundos, ciclo de backends, eco en consola y braille) en un solo archivo hace pesada su lectura y depuración.

### 2.2. Efectos secundarios de consola dentro del subsistema de voz
- `Speech::start` (`Speech.cpp:427`) llama a `SetConsoleOutputCP(CP_UTF8)`, una configuración global de la consola de Windows que pertenece al arranque de la aplicación, no al motor de voz.
- `Speech::sayRaw` (`Speech.cpp:447-456`) escribe directamente a `stdout` (`std::fputs`/`fflush`). Mezcla salida de terminal con salida de lector de pantalla en vez de modelar la consola como un backend o listener/sink separado.

### 2.3. Lógica de negocio atada directamente a `ctx_.say` / `ctx_.announce`
En `Session`, `Commands`, `Helpers`, `RtsControls`, `GameSetup` e `Installer`, los mensajes hablados están incrustados en medio de cada algoritmo. Esto genera:
- Imposibilidad de reutilizar una acción sin que hable o interrumpa otro mensaje (por ejemplo, cuando una función llama a otra y ambas llaman a `ctx_.say` con `interrupt = true`, pisándose entre sí).
- Acoplamiento de la lógica de juego a claves de traducción específicas.

### 2.4. Bug funcional en anuncios agrupados con plurales (`Events.cpp` + `EventBatcher`)
En `Events.cpp` (líneas 63, 70, 79, 83, 93), al acumular eventos en `batcher_`, se pasa el nombre ya resuelto como texto en singular (`d_.name(u->getType())`). Luego, en `Events.cpp:120`, al vaciar el lote se llama a:
`d_.counted(item.name, item.count)`
Como recibe un `std::string` y no un `UnitType`, nunca consulta las claves `plural.<UnitType>` del archivo `.lang`. En inglés pasa desapercibido por `PLURAL_RULE=en`, pero en español (donde `PLURAL_RULE` está vacío) anuncios agrupados como "3 Marines eliminados" o "2 Pilones listos" quedan en singular ("3 Marine", "2 Pilón").

### 2.5. Responsabilidades mezcladas en `Describe.cpp`
`Describer` (`src/game/Describe.h/.cpp`) no solo traduce estado a palabras, sino que también contiene lógica de consulta espacial y reglas de juego (`unitsOnTile` filtrando tipos y ordenando por prioridad, `terrain()` evaluando walkability 4x4, `kindOf()` clasificando propiedad de unidades, `home()`). Esas son consultas del dominio del mapa, no de formateo de texto.

## 3. Cómo ordenarlo de forma pragmática

1. Dividir `src/speech/` en un archivo por backend (o agrupar los DLL simples en `DllBackends.cpp` y separar `JawsBackend.cpp`, `SapiBackend.cpp`, `SpeechdBackend.cpp` y `Speech.cpp` como coordinador).
2. Mover `SetConsoleOutputCP(CP_UTF8)` al inicio de `main.cpp` y tratar el eco a consola como un destino opcional desacoplado.
3. Guardar el `UnitType` (o su ID) en `EventBatcher` (o pasar singular y plural) para que los anuncios agrupados respeten `plural.*` en todos los idiomas.
4. Separar de `Describer` las consultas geométricas/tácticas (`terrain`, `unitsOnTile`, `kindOf`) hacia un servicio de consulta de mapa, dejando `Describer` enfocado exclusivamente en convertir datos en texto localizado.
