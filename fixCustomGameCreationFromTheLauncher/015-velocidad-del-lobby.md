Como: jugador que consulta los ajustes de la sala

quiero: poder cambiar la velocidad si StarCraft ofrece un control nativo en la sala

para: ajustar la partida desde el teclado

## contexto

En el panel derecho de la sala ya creada se lee «Velocidad, 4», pero ni Intro ni las flechas laterales cambian el valor.

## links de interés

- [Decisiones técnicas](decisiones-tecnicas.md)

## criterios de aceptación

- Identificar el tipo de control y su comportamiento nativo antes de ofrecer interacción.
- Si no existe un control interactivo en esa sala, conservar la lectura y documentar la limitación sin cambiar la velocidad local ni simular una modificación de la partida.

## dependencias

- Lectura de diálogos de StarCraft Classic 1.16.1.

-----------

## reporte de avance

- El `rez\gluChat.bin` de `patch_rt.mpq` declara tanto el rótulo (índice `-1`) como el valor (índice `22`) como texto izquierdo (tipo `9`, sin bandera de eventos). No declara ningún deslizador. El ejecutable asigna a `22` un callback genérico de etiqueta y actualiza su texto desde los datos de la partida. No hay un control de velocidad que el lector pueda accionar en ese panel, tampoco por ser anfitrión. Se conserva la lectura sin cambios.
- El deslizador nativo sí existe **antes de abrir la sala**, junto a la selección de mapa en `CreateMulti` (`rez\gluCreat.bin`, índice `16`). El usuario lo encontró y confirmó que funciona el 1 de enero de 2027. La historia sigue descartada porque el panel de la sala es de solo lectura. Añadir acceso por teclado al deslizador de creación no formó parte del cierre.

-------

estado: rejected