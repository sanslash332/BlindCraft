como: jugador de BlindCraft en cualquier idioma soportado
quiero: tener mensajes y etiquetas traducidos y sincronizados en todos los archivos lang/*.lang para la pantalla de creación de partidas, los desplegables y los avisos del lanzador
para: escuchar instrucciones claras y consistentes en mi idioma sin mezclas con inglés ni marcadores rotos

## contexto

Las nuevas funcionalidades introducen claves de idioma para: títulos de pantallas nativas (`screen.Create`, `screen.CreateMulti`), anuncio y ayuda de controles desplegables (`SCREEN_COMBO`, `SCREEN_HELP_COMBO`), etiquetas semánticas de los campos de `Create` (tipo de partida, subtipo, tu raza, jugador N, raza del jugador N) y aviso amigable cuando una configuración guardada incompatible se normaliza. Además, durante el análisis se detectó que `lang/es_LA.lang` y `lang/es_ES.lang` aún no tienen traducidas las claves `SCREEN_*` y `screen.*` que fueron añadidas previamente en `lang/en.lang`.

## enlases de interés

- .tasks/fixCustomGameCreationFromTheLauncher/analisis.md
- .tasks/fixCustomGameCreationFromTheLauncher/decisiones-tecnicas.md
- lang/en.lang
- lang/es_LA.lang y lang/es_ES.lang
- tests/test_core.cpp (`testLangFiles`, `testLangBalance`)

## criterios de aceptación 

- Se añaden en `lang/en.lang` y en los 12 archivos restantes de `lang/*.lang` todas las claves nuevas introducidas por las historias `002` y `005` (títulos de pantalla `screen.Create` / `screen.CreateMulti`, `SCREEN_COMBO`, `SCREEN_HELP_COMBO`, etiquetas de campos de creación de partida y mensaje de normalización de tipo de partida guardado).
- Se traducen también en `lang/es_LA.lang` y `lang/es_ES.lang` las claves faltantes de `SCREEN_*` y `screen.*` ya existentes en `lang/en.lang` para que la navegación de pantallas nativas de StarCraft se escuche completamente en español.
- Todos los placeholders (`{0}`, `{1}`, etc.) coinciden exactamente con `lang/en.lang` en todos los idiomas.
- `tests/test_core.cpp` valida la existencia de las nuevas claves en los 13 archivos `lang/*.lang` y todos los tests de idioma pasan sin errores.

## potenciales riesgos

- Un placeholder omitido o desordenado (por ejemplo perder `{0}` en la etiqueta de jugador N) hace fallar `testLangFiles()` o mutila el mensaje hablado por el lector de pantalla.

## extras 

Ninguno.

-----------

Pendiente de revisión por sandl antes de iniciar implementación.

-------

estado: backlog
