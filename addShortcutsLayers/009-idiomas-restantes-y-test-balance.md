como: mantenedor y traductor de BlindCraft
quiero: añadir las claves QUICK_* al resto de archivos de idioma y contar con una prueba informativa de balance para lang/ y keymaps/
para: mantener todos los idiomas sincronizados y detectar al instante qué claves faltan o sobran en algún idioma o mapa de teclas sin bloquear la compilación

## contexto

En la historia 005 se añadieron las 8 claves `QUICK_*` únicamente a `en.lang`, `es_LA.lang` y `es_ES.lang`. Faltaban en los otros 10 idiomas (`de_DE`, `fr_FR`, `it_IT`, `pt_BR`, `pl_PL`, `ru_RU`, `ja_JP`, `ko_KR`, `zh_CN`, `zh_TW`). Además, conviene contar con un test de balance puramente informativo (advertencias en consola, sin fallar CTest) que reporte desbalances en `lang/*.lang` y `keymaps/*.keys` respecto a los archivos base (`en.lang` y `en.keys`).

## enlases de interés

- lang/*.lang
- keymaps/*.keys
- src/core/KeyMap.h y src/core/KeyMap.cpp
- tests/test_core.cpp

## criterios de aceptación 

- Todos los 10 archivos `.lang` restantes incluyen las 8 claves `QUICK_*` traducidas y con los mismos marcadores `{0}` / `{1}` que `en.lang`.
- `tests/test_core.cpp` incluye una prueba informativa de balance para `lang/*.lang` que advierte (sin fallar) si algún idioma tiene claves faltantes o diferentes en cantidad respecto a `en.lang` o al resto de idiomas, listando las claves faltantes concretas.
- `tests/test_core.cpp` incluye una prueba informativa de balance para `keymaps/*.keys` que advierte (sin fallar) si algún archivo de keymap tiene menos o distintas claves explícitas respecto a `en.keys`, listando la cantidad y qué claves hereda o omite.
- `KeyMap` expone un método limpio de inspección de claves cargadas (por ejemplo `entries()` o `allBindings()`) para poder auditar el balance sin volver a parsear manualmente en el test.
- Pasan CTest, linting estricto (`g++`, `clang++`) y la revisión independiente del subagente.

## potenciales riesgos

- Los tests de balance NO deben llamar a `CHECK(false)` cuando falten claves en archivos secundarios (especialmente en `keymaps/*.keys` donde los idiomas QWERTY heredan intencionalmente de `en.keys`, o en `lang/en.lang` que intencionalmente no lista todos los `unit.*` de español). Deben emitir mensajes `WARN` claros y útiles sin hacer fallar el proceso.

## extras 

Si hay muchas claves faltantes (por ejemplo en un `.keys` que hereda por completo de `en.keys`), el aviso debe resumir claramente el conteo y listar las primeras claves o indicar herencia completa para que la salida sea cómoda de leer incluso con lector de pantalla.

-----------

Añadidas las 8 claves `QUICK_*` a los 10 archivos `.lang` restantes e implementados los tests informativos de balance para `lang/` y `keymaps/`.
Archivos modificados:
- `lang/{de_DE,fr_FR,it_IT,pt_BR,pl_PL,ru_RU,ja_JP,ko_KR,zh_CN,zh_TW}.lang`: añadidas las 8 claves `QUICK_*` traducidas con paridad exacta de placeholders `{0}` y `{1}`.
- `src/core/KeyMap.h` y `src/core/KeyMap.cpp`: añadido `KeyMap::allActionKeys()` para inspección determinista de claves cargadas.
- `tests/test_core.cpp`: añadidos `testLangBalance()` y `testKeyMapBalance()` (puramente informativos, nunca fallan CTest; reportan `WARN` cuando falta alguna clave o hay desajuste en `en.keys` vs defaults e `INFO` para extras o herencia limpia), más `#include <algorithm>` explícito detectado por el subagente revisor.

Verificación:
- `ctest --test-dir build-tests --output-on-failure`: 373 checks, 0 fallos; 0 claves faltantes frente a `en.lang` en los 12 idiomas, y 222/222 claves en paridad total en `en.keys`, `es_LA.keys` y `es_ES.keys`.
- `g++` y `clang++` (`-std=c++17 -Wall -Wextra -Wpedantic`): 0 errores, 0 advertencias.
- Subagente revisor independiente: aprobado tras incorporar `#include <algorithm>` y los dos ajustes de legibilidad del reporte.

-------

estado: done
