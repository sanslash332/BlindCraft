como: jugador que navega los menús de StarCraft con teclado

quiero: que se respete el orden de las teclas durante un cambio de desplegable y al volver al menú

para: evitar cambios no deseados o perder el control al terminar una partida

## contexto

La revisión independiente de 008 encontró tres casos que las pruebas secuenciales no cubren:

1. El hook puede encolar Escape o Tab después de que el hilo principal agote la cola, pero antes de que publique el `WM_LBUTTONUP`. La tecla se procesa tarde y ya no puede cancelar el cambio.
2. Las pulsaciones sucesivas de Tab se pisan en lugar de conservarse. Dos Tab avanzan una vez; Tab seguido de Shift+Tab retrocede en vez de compensarse.
3. Si el hook procesa F11 con una lectura antigua del estado de partida, puede volver a activar passthrough después de que el hilo principal lo haya limpiado al salir.

## links de interés

- 008, correcciones y revalidación.
- `src/platform/KeyboardHook.*`, `src/game/MenuReader.*`, `src/main.cpp`, `tests/test_keyboard_hook.cpp` y `tests/test_core.cpp`.

## criterios de aceptación

- Hacer que la recepción de cancelación y la publicación irreversible de la liberación estén ordenadas entre hilos. Una cancelación recibida antes de confirmar no debe escoger la fila destino; después de confirmar no debe llegar Escape al padre.
- Conservar las pulsaciones de Tab y Shift+Tab durante el cambio, revisar orden y repetición, y cubrir los dos ejemplos del contexto.
- Hacer que F11 no pueda dejar passthrough activo al salir de una partida, aun cuando se intercalen la tecla y el cambio de modo. Cubrir la transición y la navegación posterior.
- Añadir regresiones dirigidas y repetir las compilaciones, las pruebas y la revisión independiente antes de la pasada manual.

## dependencias

- Revisión de 008 y posterior validación manual de 007.

-----------

## reporte de avance

- El hook ordena en el mismo mutex el enrutamiento y la publicación de la liberación nativa. Una tecla pendiente impide el envío; tras un envío exitoso, `ComboClosing` bloquea Escape y conserva Tab para el lector. F11 y el fin de partida también comparten ese mutex.
- Los Tab diferidos se aplican por orden, saltan controles no utilizables y anuncian el destino final. Se cubren dos Tab, Tab seguido de Shift+Tab, el límite de la cola antes/después de publicar la liberación y la intercalación de F11 con el fin de partida.
- Validación: GCC y Clang estrictos, 4624 comprobaciones sin fallos en cada uno; MSVC Win32 Release y CTest 2/2; sintaxis estricta MinGW x86 en el lector, diálogos, hook y prueba del hook.
- Revisión independiente con Explore: no encontró bloqueos para la pasada manual. Identificó que el desbordamiento de la cola puede expulsar una cancelación ya recibida; se registra en 010, sin implementar. Durante el cierre, flechas, Home/End y Enter/Espacio no se reproducen; solo Tab y Shift+Tab se difieren. El cierre se basa en la cobertura automatizada y la aceptación global de 007, sin una ejecución manual separada de todas las intercalaciones.

-------

estado: done