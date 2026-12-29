como: jugador de BlindCraft en español u otro idioma soportado
quiero: disponer de archivos de keymaps preconfigurados por idioma en la carpeta keymaps/ y traducciones de los avisos nuevos en los archivos .lang
para: usar atajos coherentes con mi idioma desde el primer momento y recibir mensajes hablados claros al usar las subcapas

## contexto

BlindCraft soporta múltiples idiomas en lang/. Para que la cascada keymaps/<lang>.keys -> keymaps/en.keys -> defaults funcione de inmediato y la distribución compilada incluya la carpeta keymaps/, debemos crear los archivos .keys, actualizar los archivos .lang y añadir el copiado de keymaps/ en CMakeLists.txt.

## enlases de interés

- lang/en.lang, lang/es_LA.lang, lang/es_ES.lang
- CMakeLists.txt

## criterios de aceptación 

- Existe keymaps/en.keys con el mapeo completo oficial de StarCraft: Brood War para las 4 subcapas y sus disparadores.
- Existen keymaps/es_LA.keys y keymaps/es_ES.keys adaptados a español sin colisiones dentro de una misma unidad/edificio/raza.
- Existen archivos .keys para los demás idiomas presentes en lang/ heredando limpiamente de en.keys con comentarios claros.
- Los archivos lang/en.lang, lang/es_LA.lang y lang/es_ES.lang incluyen las claves de voz necesarias para las subcapas (nombres de capas, sin órdenes en la capa, atajo no disponible, cancelado, ayuda de capa).
- CMakeLists.txt registra src/core/KeyMap.cpp, src/game/QuickCommands.cpp y copia el directorio keymaps/ junto a lang/ en POST_BUILD.

## potenciales riesgos

- Colisiones accidentales de letras dentro de una misma raza en Build/BuildAdvanced o dentro de un mismo edificio en Produce al adaptar a español; se deben verificar automáticamente mediante pruebas.

## extras 

En las pruebas de integración verificaremos que todos los archivos en keymaps/*.keys se cargan sin errores y sin colisiones inválidas dentro de un mismo edificio o raza.

-----------

Creados los archivos de keymaps para los 13 idiomas de `lang/`, añadidas las claves de voz para las subcapas en los archivos `.lang` y actualizado el build para distribuir `keymaps/`.
Archivos creados/modificados:
- `keymaps/en.keys`, `keymaps/es_LA.keys`, `keymaps/es_ES.keys` (tablas completas sin colisiones por raza/edificio/unidad).
- `keymaps/{de_DE,fr_FR,it_IT,pt_BR,pl_PL,ru_RU,ja_JP,ko_KR,zh_CN,zh_TW}.keys` (heredando limpiamente de `en.keys`).
- `lang/en.lang`, `lang/es_LA.lang`, `lang/es_ES.lang`: añadidas 8 claves `QUICK_*`.
- `CMakeLists.txt`: añadido `QuickCommands.cpp` y copiado de `keymaps/` en `POST_BUILD`.

-------

estado: done
