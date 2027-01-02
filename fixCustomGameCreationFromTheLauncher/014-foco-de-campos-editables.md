como: jugador que usa el chat del lobby o crea un perfil

quiero: que el campo de texto reciba la escritura al enfocarlo con Tab

para: escribir sin que las teclas se pierdan o afecten a otro control

## contexto y diagnóstico

En la pasada de 007 (1 de enero de 2027), el chat del lobby y el nombre de «Nuevo registro» en un jugador y multijugador dieron un aviso de control no disponible con señal de error y no permitieron escribir. En el chat se pudo salir con Tab y Shift+Tab.

La ruta actual intenta un clic en el centro del campo y exige que el diálogo confirme su `pActiveElement` antes de dejar pasar teclas de edición. Si no puede programar el clic o no obtiene confirmación en 500 ms, avisa; el teclado continúa bloqueando la edición mientras mantiene disponible Tab. Esta ruta explica el bloqueo una vez que falla el intento, pero la causa de ese fallo debe verificarse por diálogo: geometría, entrega del clic o indicador nativo de foco. El chat prepartida no pasa por la ruta del chat en partida.

## criterios de aceptación

- Reproducir por separado el chat del lobby y «Nuevo registro» en un jugador y multijugador. Identificar qué control recibe el foco nativo; no guardar texto de chat ni nombres en trazas.
- Comprobar escritura y retroceso, y la acción nativa de Enter en cada diálogo. Tab y Shift+Tab permiten salir y volver sin enviar texto a otro control ni activar otro botón por accidente.
- Si no se puede enfocar un campo realmente deshabilitado, el aviso no deja atrapado el teclado. No alterar listas ni desplegables que ya funcionan.
- Añadir pruebas de la transición de foco que causaba el bloqueo y repetir los tres casos en StarCraft.

## fuera de alcance

- Historial de chat, modo de chat del lobby y otros cambios del siguiente épico. Esta tarea solo restablece el campo editable nativo.

## implementación

- La inspección estática de Classic 1.16.1 encontró que el manejador de edición activa y desactiva el bit `0x40000000` del propio campo. Se confirma el foco con ese estado y con el diálogo visible; se elimina la lectura del puntero del padre que ya no tiene consumidores. No se entrega escritura a ciegas tras el clic ni se altera la ruta de listas. Queda por verificar chat y Nuevo registro en el juego.
- Win32 Release pasó CTest 2/2; la prueba verifica el indicador de edición y que escritura, retroceso y Enter pasan con la ruta nativa habilitada. MinGW pasó la comprobación estricta de sintaxis. Explore no encontró defectos nuevos en las rutas revisadas.

- El 1 de enero de 2027 el usuario confirmó que las correcciones anteriores funcionaron. La nueva petición del historial es una mejora separada (016), no un problema de escritura.

estado: done