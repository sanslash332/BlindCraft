# Decisiones técnicas: refactorización de la suite de tests (refactorTests)

## 1. Sin frameworks externos pesados

BlindCraft mantiene cero dependencias externas en `BLINDCRAFT_TESTS_ONLY=ON` para que las pruebas compilen en menos de dos segundos en Linux, macOS y Windows (MSVC). Por ello, no se introducirá GoogleTest ni Catch2. En su lugar, se extraerá un harness propio mínimo y bien documentado en `tests/common/TestHarness.h` que provea:

- Contadores `checks` y `failures` por ejecutable.
- Macros `CHECK(cond)` y `CHECK_EQ(a, b)` con archivo y línea exactos en caso de fallo.
- Función o helper de reporte final (`bc::test::summary()`) con código de salida `0` si hay cero fallos y `1` en caso contrario.
- Rutas de datos/assets inyectadas por CMake (`BLINDCRAFT_TEST_DATA`, `BLINDCRAFT_LANG_DIR`, `BLINDCRAFT_KEYMAPS_DIR`).

## 2. Estructura espejo de `src/`

La jerarquía dentro de `tests/` reflejará los dominios reales de `src/`, colocando dentro de cada carpeta un archivo por lógica a probar (donde cada archivo puede agrupar varias pruebas unitarias e integraciones de esa lógica):

- `tests/common/`
  - `TestHarness.h`: utilidades y macros compartidas.
- `tests/core/`
  - Utilidades, texto y configuración: `test_text.cpp`, `test_config.cpp`, `test_ini_file.cpp`, `test_cmd_line.cpp`, `test_event_batcher.cpp`, `test_journal.cpp`.
  - Idiomas y localización: `test_lang.cpp`, `test_plural.cpp`, `test_names.cpp`, `test_lang_files.cpp` (incluye auditoría informativa de balance).
  - Teclado, acciones y keymaps: `test_key_combo.cpp`, `test_action_registry.cpp`, `test_key_map.cpp`, `test_key_map_files.cpp` (incluye alternativas, overrides, colisiones y auditoría de balance).
  - Mapas y formatos de StarCraft: `test_direction.cpp`, `test_map_overview.cpp` (incluye `MainExits`), `test_crc32.cpp`, `test_star_key.cpp`, `test_iso_image.cpp`, `test_chk_info.cpp`.
  - Audio y síntesis en `core`: `test_wav.cpp`, `test_sonify.cpp`, `test_move_sound.cpp`, `test_unit_sounds.cpp`.
- `tests/audio/`
  - Pruebas de `src/audio/` (lógica de mezcla, paneo, volumen y carga cuando sea testeable sin dispositivo real o bajo compilación condicional).
- `tests/game/`
  - Pruebas de lógica de `src/game/` desacoplada de BWAPI (por ejemplo `Menu`/`MenuStack`, reglas de resolución/swap, formateo de mensajes o utilidades puras).
- `tests/platform/`
  - Pruebas de `src/platform/` (lógica portable de rutas/detección/filtrado y pruebas condicionales de `KeyboardHook` o helpers Win32).
- `tests/setup/`
  - Pruebas de `src/setup/` (validación y parsing de configuración de partidas, instalación y recuperación de mapas).
- `tests/speech/`
  - Pruebas de `src/speech/` (cola de mensajes, historial `repeatLast`/`previous`, truncado y selección de backend sin depender de un lector de pantalla activo).

## 3. Registro en CMake y CTest

Se agregará un archivo `tests/CMakeLists.txt` (incluido desde el `CMakeLists.txt` raíz cuando `enable_testing()` está activo) con una función reutilizable `bc_add_unit_test(NAME <nombre> SOURCES <archivo> [LIBS <libs>])`:

- Cada archivo `test_*.cpp` compila como un ejecutable ligero enlazado contra `blindcraft_core` (y las bibliotecas adicionales que correspondan).
- Se registra en CTest con nombre jerárquico por dominio, por ejemplo `core.text`, `core.key_map`, `core.lang_files`, `game.menu`, `speech.history`, etc.
- Permite correr toda la suite con `ctest --test-dir build-tests --output-on-failure` o un único dominio/módulo con `ctest --test-dir build-tests -R "^core\\.key_"`.
- Mantiene compilación estricta (`/W4 /utf-8` en MSVC y `-Wall -Wextra` en GCC/Clang) también para los objetivos de test, no solo para `blindcraft_core`.

## 4. Estrategia de migración sin pérdida de cobertura

La migración se ejecutará por dominios de forma incremental:

1. Primero se crea `tests/common/TestHarness.h` y la infraestructura en `tests/CMakeLists.txt`.
2. Cada dominio migra sus pruebas desde `tests/test_core.cpp` a sus archivos dedicados, verificando que la suma de `checks` y casos cubiertos nunca disminuya.
3. En paralelo se crean los dominios hoy descubiertos (`audio`, `game`, `platform`, `setup`, `speech`) con pruebas reales sobre lógica portable y documentación clara sobre qué pruebas requieren build Win32 o extracción previa de dependencias de BWAPI/Win32.
4. Solo cuando el 100 por ciento de las pruebas originales esté migrado y verificado se elimina `tests/test_core.cpp`.

## 5. Alternativas descartadas

- **Dejar un único ejecutable compilando múltiples `.cpp` con un `main.cpp` central**: reduce el tamaño de cada archivo, pero mantiene un único target `core` en CTest, impide filtrar tests por dominio desde CTest y obliga a mantener manualmente una lista global de declaraciones `extern void testX()` en un archivo central.
- **Integrar GoogleTest por `FetchContent`**: añade tiempo de descarga/compilación y dependencia de red para `BLINDCRAFT_TESTS_ONLY=ON`, rompiendo el flujo offline ultraligero actual.
