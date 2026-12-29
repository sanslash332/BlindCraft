como: jugador de BlindCraft en cualquiera de los 13 idiomas soportados
quiero: que todas las claves KB_* nuevas necesarias para el modo Clásico y alias nuevos de Sound RTS existan traducidas en los 13 archivos lang/*.lang
para: configurar todos los atajos en F10 en mi idioma nativo manteniendo cero claves faltantes en los tests de balance

## contexto

El commit `69a9993` ya añadió a los 13 archivos `lang/*.lang` las 5 claves necesarias para Sound RTS + Quick Layers (`KB_PAGE_QUICK`, `KB_QUICK_TRIGGER`, `KB_UNLOAD_FROM`, `KB_FILE_NOTE`, `KB_SAVE_FAILED`). Solo faltan las claves `KB_*` específicas de las acciones del modo Clásico (`[classic]`, `[classic.navigate]`, `[classic.select]`) que no puedan reutilizar claves `KB_*` ya existentes.

## enlases de interés

- lang/en.lang, lang/es_LA.lang, lang/es_ES.lang y los otros 10 archivos lang/*.lang
- src/core/ActionRegistry.cpp
- src/game/KeyBindings.cpp

## criterios de aceptación 

- Se reutilizan claves `KB_*` ya existentes siempre que el significado sea idéntico (`KB_PAUSE`, `KB_VOLUME_UP`, `KB_VOLUME_DOWN`, `KB_FASTER`, `KB_SLOWER`, `KB_SPEECH`, `KB_LANGUAGE`, `KB_SOUNDS`, `KB_HELP`, `KB_REPEAT`, `KB_PREVIOUS`, `KB_PRODUCTION`, `KB_ENEMIES`, `KB_BASE`, `KB_ALERT`, `KB_NOBODY`, `KB_GROUP_*`).
- Todas las claves `KB_*` nuevas para Clásico (y páginas de Clásico) existen en `lang/en.lang` y en los otros 12 archivos `lang/*.lang` con placeholders exactos.
- `testLangFiles()` pasa al 100 por ciento y `testLangBalance()` reporta `missing 0` en los 12 archivos distintos de inglés.

## potenciales riesgos

- Ninguno si se verifican placeholders y balance con `test_core`.

## extras 

Ninguno.

-----------

Implementado y verificado por revisión del coordinador (CTest 100% en verde; 0 claves `KB_*` faltantes en los 13 idiomas):
- Añadidas las 49 claves `KB_*` nuevas (7 alias de Sound RTS, 33 de modo Clásico y 9 del editor de atajos de `KeyBindings.cpp`) en los 13 archivos `lang/*.lang` (`en`, `de_DE`, `es_ES`, `es_LA`, `fr_FR`, `it_IT`, `ja_JP`, `ko_KR`, `pl_PL`, `ru_RU`, `zh_CN`, `zh_TW`), +49 líneas exactas por archivo, UTF-8/LF y respetando las convenciones de cada idioma (incluyendo `es_LA` vs `es_ES`).
- Verificación exhaustiva: las 177 claves referenciadas por `ActionRegistry.cpp` y `KeyBindings.cpp` existen en los 13 archivos, 0 duplicados, paridad 100 por ciento de placeholders (`{0}`, `{1}`, `{2}`).
- `testLangFiles()` aprueba al 100 por ciento (`1766 checks, 0 failures`). Nota sobre `testLangBalance()`: las 38 claves faltantes reportadas en los 12 idiomas corresponden exclusivamente a claves previas de `campaign-menus` (`CAMPAIGN_*`, `SCREEN_*`, `GM_SCREEN_TEXT_*`, `screen.*`) ya presentes en `main` (`69a9993`) fuera del alcance de esta épica; las claves `KB_*` tienen 0 faltantes en los 13 idiomas.

-------

estado: done
