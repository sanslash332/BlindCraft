# Auditoría arquitectónica y de mantenibilidad de BlindCraft

## 1. Propósito de este análisis

Este conjunto de documentos evalúa la estructura completa del código fuente de BlindCraft (14.682 líneas en `src/`) con un objetivo pragmático: identificar qué hace difícil leer, entender y ampliar el proyecto para una persona sin depender de asistentes de IA.

No se busca una arquitectura académica ni sobreingeniería, sino señalar antipatrones concretos, duplicidades, clases sobrecargadas y cruces entre dominios que hoy generan fricción al mantener el software.

## 2. Lo que SÍ está bien hecho en el proyecto

Antes de enumerar los problemas, conviene reconocer las partes sanas que sirven como base:

1. Separación `src/core/` portable y testeable: los módulos puros en `src/core/` (`Lang`, `Text`, `KeyCombo`, `EventBatcher`, `Direction`, `Sonify`, `UnitSounds`, `Wav`, `IsoImage`, `StarKey`, `ChkInfo`, `MapOverview`) no dependen de Windows ni de BWAPI y se compilan y prueban de forma aislada con `BLINDCRAFT_TESTS_ONLY=ON`.
2. Abstracción polimórfica de `SpeechBackend` (`src/speech/Speech.h`): la interfaz base para lectores de pantalla es clara y fácil de entender.
3. Encapsulamiento de `Audio` con Pimpl (`src/audio/Audio.h/.cpp`): aísla bien `miniaudio` y el hilo de audio del resto del programa.
4. Comentarios explicativos de intención ("el porqué") en los encabezados de varios archivos.

## 3. Mapa de dominios analizados

Cada dominio cuenta con su propio informe detallado en esta carpeta:

1. `01-partida-e-interfaces.md`: Partida, interfaces de jugabilidad (Sound RTS y Clásico), órdenes, helpers y eventos (`Session` y sus 14 archivos `.cpp`).
2. `02-teclado-y-atajos.md`: Captura de teclado, hook de Windows, ventana de menús y personalización de atajos (`KeyboardHook`, `KeyWindow`, `ConsoleInput`, `KeyBindings`, `KeyCombo`).
3. `03-voz-y-comunicacion.md`: Lectores de pantalla, síntesis de voz, traducción y anuncio de eventos (`Speech`, `Context`, `Lang`, `Describe`, `EventBatcher`).
4. `04-audio-y-sonidos.md`: Motor de tonos auxiliares, sonidos de interfaz de StarCraft y voces de unidades (`Audio`, `GameSounds`, `UnitVoices`, `UnitSounds`).
5. `05-proceso-starcraft-y-lanzador.md`: Ciclo de vida principal, inyección de BWAPI, control de procesos y ventanas de StarCraft (`main.cpp`, `Launcher`, `Win`, `Wine`).
6. `06-instalador-y-configuracion-inicial.md`: Instalador de CDs/ISOs/parches y configurador previo de partida (`Installer`, `GameSetup`, `MapRecovery`).
7. `07-configuracion-y-persistencia.md`: Carga, validación y guardado de configuraciones, archivos INI y `Context` (`Config`, `IniFile`, `Context`).

## 4. Hallazgos transversales más críticos

### 4.1. Dos grandes Clases Dios (God Classes)
- `Session` (`src/game/Session.h`, 373 líneas en cabecera y más de 4.800 líneas en 14 archivos `.cpp`): concentra estado de partida, dos interfaces de usuario completas, menú de juego, remapeo de teclas, selector de sonidos, helpers automáticos y tracking.
- `Installer` (`src/setup/Installer.cpp`, 1.715 líneas en un solo archivo): mezcla menús interactivos, búsqueda de discos/ISOs, extracción MPQ, descargas HTTP, ejecución de parches, reparación de archivos corruptos y verificación previa al arranque.

### 4.2. Intersección constante entre lógica, presentación, voz y configuración
En casi todo `src/game/`, una misma función:
- Lee teclado (`vk`, modificadores).
- Consulta o modifica estado de BWAPI.
- Lee y guarda directamente claves sueltas en `ctx_.config` (`saveConfig()`).
- Reproduce tonos (`ctx_.audio.*`) y envía frases al lector de pantalla (`ctx_.say(...)`).

Al no separar la ejecución de una acción de su presentación (voz y audio), resulta muy difícil reutilizar operaciones entre interfaces o probar la lógica de partida de forma aislada.

### 4.3. Duplicidad recurrente
- Acciones globales y marcadores duplicados entre Sound RTS y Clásico (`Session.cpp` vs `RtsControls.cpp`, `bookmarks_` vs `markers_`).
- Filtro de unidades secundarias (`isClutter` / `isClutterType` / `ignoredType`) copiado con pequeñas variaciones en 4 archivos (`RtsControls.cpp`, `Helpers.cpp`, `Tracking.cpp`, `Events.cpp`).
- Logging a `BlindCraft.log` implementado 3 veces por separado (`main.cpp`, `Installer.cpp`, `GameSetup.cpp`).
- Utilidad `lower()` reimplementada en `Session.cpp` y `GameSounds.cpp` existiendo `toLower()` en `src/core/Text.h`.
- Dos lectores/escritores INI incompatibles (`Config` sin secciones y `IniFile` con secciones).

### 4.4. `Context` como bolsa global (Service Locator)
`Context` (`src/game/Context.h`) agrupa configuración, idioma, voz, audio, hook de teclado, reloj, ruta de StarCraft y callback de log en una sola estructura mutable que se pasa a casi todas las clases. Esto oculta las dependencias reales de cada módulo y facilita que cualquier parte del código modifique cualquier subsistema (por ejemplo, que un manejador de teclas guarde el archivo `.ini` entero en disco).

### 4.5. Bug funcional descubierto por el acoplamiento de presentación
En `src/game/Events.cpp` (línea 120), los eventos agrupados por `EventBatcher` guardan el nombre ya traducido en singular y luego llaman a `d_.counted(item.name, item.count)` pasando `std::string` en lugar de `UnitType`. Esto impide que se usen las claves `plural.*` en idiomas no ingleses (como español) para anuncios agrupados de unidades listas, perdidas, eliminadas o avistadas.

## 5. Prioridad sugerida de saneamiento

Si se decide ordenar el proyecto gradualmente sin reescribirlo desde cero, el orden con mayor retorno de claridad para un desarrollador humano es:

1. Centralizar configuración tipada (`Settings`) y un logger único (`Logger`). Es rápido, bajo riesgo y limpia decenas de strings mágicos y duplicidades.
2. Separar teclado e interfaces de jugabilidad (`ActionId`, `KeyMap`, `IGameplayInterface`, `KeyboardHook` agnóstico), tal como se detalló en `.tasks/keyConfigs/anaylisis.md`.
3. Extraer de `Session` los subsistemas independientes que no pertenecen a la UI (tracking/niebla de guerra, helpers automáticos, selector de sonidos, menú de juego).
4. Partir `Installer.cpp` en módulos cohesivos (detección de medios, parcheo/reparación, verificación de arranque, asistente interactivo) y simplificar `run()` en `main.cpp`.
5. Dividir los backends de `Speech.cpp` en archivos pequeños por lector de pantalla y desacoplar `UnitVoices` de la lectura genérica de MPQs.
