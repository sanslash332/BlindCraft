como: jugador de BlindCraft
quiero: que los atajos no ejecuten órdenes involuntarias y que un fallo de lectura no destruya mis personalizaciones
para: poder probar el refactor en Brood War sin arriesgar una partida ni la configuración guardada

## contexto

En el chequeo final se contrastaron las historias 001–008 con el árbol guardado y la base `69a9993`. Se conservan los identificadores publicados de `[rts]`; los defaults incluyen `units.all_both`, `order.repeat_queue` y las alternativas de `kind1.map` a `kind7.map`; los 13 idiomas contienen las nuevas claves `KB_*`. Las declaraciones del editor y del hook están presentes. Esas comprobaciones fueron estáticas: no se reutilizaron los resultados históricos como si fueran una ejecución nueva.

## enlases de interés

- [Repetición en el hook](../../src/platform/KeyboardHook.cpp#L119-L137), [filtro Alt y ruta normal](../../src/platform/KeyboardHook.cpp#L194-L232), [despacho Clásico de M](../../src/game/Session.cpp#L453-L454) y [orden de movimiento BWAPI](../../src/game/Commands.cpp#L154-L166).
- [Carga del archivo personal](../../src/game/KeyBindings.cpp#L109-L118), [guardado](../../src/game/KeyBindings.cpp#L187-L194) y [lectura con límite de tamaño](../../src/core/KeyMap.cpp#L723-L735).

## criterios de aceptación

- **Grave — una combinación mantenida no debe convertirse en otra acción.** En Clásico, asignar `Alt+M` a Ayuda, seleccionar unidades y mantener `M` pulsada al soltar Alt. Tras el retardo de repetición, el hook vuelve a calcular los modificadores y entrega `M` normal: Clásico ejecuta Mover hacia el cursor. El filtro actual de repeticiones solo se aplica mientras Alt sigue pulsada. La repetición no deberá cambiar de acción ni de destinatario hasta liberar la tecla principal. Cubrir tanto el paso de `Alt+M` a `M` como el cambio de Ctrl/Shift mientras se mantiene Alt. La reevaluación de modificadores ya existía en la base, pero el editor nuevo habilita este caso en Clásico.
- **Grave — conservar el archivo personal que no se pudo leer.** Con un archivo existente mayor de 512 KiB, la carga devuelve error, la sesión sigue con los defaults y editar un atajo (o migrar datos antiguos) puede reemplazar el archivo y perder las asignaciones. Distinguir un archivo ausente de uno existente que no pudo leerse; avisar y no reemplazar este último. Añadir una comprobación de conservación del contenido cuando falte acceso o se supere el límite. El problema ya estaba en la base; lo amplía el nuevo alcance del editor.
- **Moderado — migración y guardado.** Verificar la convivencia de `rts_keys` con un archivo personal ya personalizado: hoy se carga primero el archivo personal y la migración puede sobrescribirlo. No desechar remapeos sin migrar ni marcar la migración como terminada si no se pudo conservar el origen. Verificar también un error de escritura diferido al cerrar el temporal: no se debe renombrar ni anunciar éxito si no se completó el cierre. Las colisiones introducidas a mano no deben cambiar de ganador solo por ordenar las entradas al guardar, ni propagarse al intercambiar varias acciones a la vez.
- **Moderado — Alt fuera del contexto activo.** Comprobar que un atajo personal asignado solo a `[classic.select]` no se consuma en Navegación y que una tecla de una capa rápida cerrada no se consuma solo por existir en esa capa. Verificar también los diálogos nativos de StarCraft: una combinación personalizada con Alt no debe activar un control por confundirse con la tecla simple.
- **Moderado — repetición en menús y órdenes.** Mantener Enter o Espacio al abrir el submenú de una acción no debe seleccionar la primera opción antes de que el usuario suelte la tecla; mantener Escape al cancelar una captura no debe cerrar también el editor restaurado. Verificar por separado la repetición de una tecla reasignada a Pausa y la política de conflicto en subcapas rápidas cuando dos órdenes con el mismo atajo están disponibles a la vez (se comparte por diseño entre razas, pero el conflicto simultáneo queda sin anunciar).
- **Leve — documentación y cobertura.** Unificar la numeración duplicada `008` y aclarar la decisión de Pausa en capas rápidas: la primera 008 registra que no se cambiaba; la segunda la modifica y el código actual aplica esa modificación. Separar la paridad de `KB_*` de las traducciones preexistentes de campañas. Añadir pruebas de integración del hook y del editor, que no forman parte del ejecutable de pruebas portables.
- Después de corregir los bloqueantes, ejecutar CTest en Linux y Windows, el análisis estricto con GCC/Clang/MinGW y compilar Release Win32. Hacer una prueba manual de la secuencia Alt/soltar Alt, del editor y de los diálogos en Brood War.

-----------

Revisión estática del código y de los criterios de todas las historias, con auditores independientes. Se descartaron por comprobación directa las alertas sobre defaults ausentes, guardias defensivas ausentes y declaraciones faltantes: sí están en el árbol guardado. No se modificó código; las pruebas de esta revisión y la nueva compilación de Windows se dejaron sin ejecutar al confirmar los bloqueantes.

## Implementación y revisión de 009

- Se conserva el destinatario de cada pulsación hasta su liberación. Un cambio de combinación o de contexto invalida repeticiones pendientes. El adaptador Win32 tiene una prueba reproducible que inyecta estructuras de eventos directamente en su función de encaminamiento sin instalar el hook en el escritorio.
- El editor guarda antes de activar cambios. Ante error de lectura conserva el archivo y habla el aviso; ante fallo de escritura conserva el mapa activo. La migración es íntegra o conserva `rts_keys`, el guardado comprueba el cierre del temporal y el orden de colisiones se conserva al recargar.
- Los menús no repiten Enter, Espacio ni Escape. Pausa cancela una capa rápida y alterna el estado solo una vez, según 008b (que sustituye la decisión anterior de 008a). El conflicto entre órdenes rápidas disponibles se anuncia sin ejecutar ninguna.
- El chequeo de claves nuevas del editor y del mensaje de ambigüedad verifica los 13 idiomas. No es una afirmación de paridad de las 38 entradas de campaña preexistentes.
- La revisión independiente detectó un hilo sin unir si fallaba la instalación del hook; el arranque espera ahora su resultado y une el hilo incluso cuando falla. Las pruebas portables cubren guardado, orden de colisiones, reasignación y migración.

### Verificación del 28 de diciembre de 2026

- CTest Linux: 1/1; la suite portátil informó 4375 comprobaciones, cero fallos.
- CTest Windows Release Win32: 2/2 (`core` y `keyboard_hook`).
- Análisis estricto GCC, Clang y MinGW: pasó en el núcleo de teclas/configuración y, con MinGW, también en el adaptador y su prueba Win32. Se corrigió el estrechamiento de `tellg()` antes de comparar el límite en 32 bits.
- Tras pasar las pruebas, se compiló BlindCraft Release Win32. El ejecutable es PE32 x86 y los recursos de idioma y teclas coinciden con el código fuente. Una segunda revisión independiente no encontró bloqueantes en la corrección del ciclo de vida del hook. Se mantiene la recomendación de editar el archivo personal con BlindCraft cerrado: la comprobación de cambios externos y el reemplazo no son una única operación para editores concurrentes.

### Comprobación manual de Brood War

Pendiente en una partida con BWAPI: mantener Alt+M, soltar Alt y comprobar que no se mueve ninguna unidad; cambiar Ctrl o Shift sin soltar M; probar selección/navegación y diálogo nativo; mantener Enter/Espacio al abrir el editor y Escape al cancelar; añadir, borrar, reiniciar y recargar un atajo; confirmar Pausa una vez y una orden rápida ambigua sin ejecutar. Repetir con una copia personal superior a 512 KiB y comparar su contenido antes y después. La prueba automatizada del adaptador no sustituye esta prueba del escritorio y del juego.

-------

estado: in progress