como: jugador que utiliza BlindCraft con teclado y lector de pantalla

quiero: que los fallos de transición detectados en la revisión se corrijan antes de la validación final

para: poder retomar el control sin perder el foco ni cambiar configuraciones por accidente

## contexto

Hallazgos de la revisión independiente de 007. No se consideran fallos los casos que solo carecen de evidencia manual.

## links de interés

- 007, revisión y lista de comprobación manual.
- `src/platform/KeyboardHook.h`, `src/platform/KeyboardHook.cpp`, `src/game/MenuReader.cpp`, `src/core/MenuCombo.cpp`, `src/main.cpp` y pruebas correspondientes.

## criterios de aceptación

- **F11 al salir de partida:** con passthrough activo al finalizar una partida, Tab y las teclas de menú no quedan capturadas y descartadas. Añadir regresión para la transición partida → menú.
- **Auto menú detenido:** entregar control sin que BWAPI siga imponiendo valores, o guiar al usuario a reiniciar en modo manual si no hay una forma segura de suspender BWAPI. Validar el caso en `Create` y que se puedan conservar los ajustes del usuario. No escribir memoria del juego ni cambiar BWAPI para forzar el traspaso.
- **Foco:** si se pierde el foco de ventana tras soltar el clic pero antes de que se confirme `activeControl`, al regresar se reintenta de forma acotada o se explica el fallo; Tab debe seguir disponible.
- **Cierre de combo:** hacer explícito el punto irreversible al publicar la liberación. Antes de ese punto, Escape/Tab deben poder cancelar si el combo está abierto; después, no se debe enviar Escape al padre ni anunciar una cancelación falsa. Tab debe conservar su navegación. Probar ambos lados de la transición.
- Repetir pruebas y revisión de las áreas modificadas; realizar después la pasada manual de 007 con el binario resultante.

## potenciales riesgos

- La recuperación de `auto_menu` depende de qué permite el cliente BWAPI; no asumir que mostrar el menú detiene su automatización.
- Un Escape entregado al padre durante el cierre puede salir de la pantalla. No resolver el intervalo con un cambio sin pruebas en el enrutamiento.

## dependencias

- Hallazgos de 007 y validación posterior con StarCraft 1.16.1.

-----------

## reporte de avance

- Se implementó la limpieza de F11 al salir de partida, el reinicio acotado del intento de foco y la separación entre preparar y publicar la liberación del combo. Durante el cierre se bloquea Escape y se difiere Tab.
- Para una instancia lanzada por BlindCraft en Custom/Host, tras tres segundos en Create/CreateMulti se ofrece F9. Al confirmar la opción Manual preseleccionada se escribe `auto_menu=OFF`, se reinicia la instancia propia y se conserva la última elección del lanzador. Se suspende el lector en esas pantallas mientras BWAPI las controla. Aviso en los 13 idiomas. No se modifica BWAPI ni se escribe memoria del juego.
- Archivos principales: `src/main.cpp`, `src/setup/GameSetup.*`, `src/game/MenuReader.*`, `src/platform/KeyboardHook.*`, `src/core/AutoMenuRecovery.h`, `src/core/MenuFocusAttempt.h`, `src/core/MenuCombo.*`, `lang/` y `tests/`.
- Validación: GCC y Clang con advertencias estrictas, 4620 comprobaciones sin fallos; MSVC Win32 Release, CTest 2/2; MinGW x86 en los módulos acordados, con excepción de los inicializadores de agregados ya existentes en el asistente. `main.cpp` se verificó en MSVC: la comprobación adicional en MinGW encuentra el include `Windows.h` de BWAPI con capitalización incompatible con el sistema de archivos.
- Revisión independiente posterior: confirma la recuperación de `auto_menu` y de foco. Detectó tres casos pendientes de teclado y concurrencia registrados en 009. No se cierra 008 ni se inicia la prueba real hasta resolverlos y repetir la revisión.
- 009 implementó los tres cambios y pasó la revalidación automática. El usuario aceptó el flujo en el cierre de 007. El desbordamiento excepcional queda registrado como deuda en 010; no se declara probado ni corregido.

-------

estado: done