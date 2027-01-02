como: jugador dentro de una partida

quiero: abrir el menú nativo mediante «Usar el menú propio del juego» en el menú de BlindCraft

para: acceder a las opciones nativas con el teclado

## criterios de aceptación

- La acción debe abrir el menú nativo una vez y no reabrir el menú de BlindCraft ni actuar sobre otra aplicación.
- El F10 físico conserva su comportamiento habitual.
- Cubrir la corrección con las pruebas aplicables y dejar el gesto real pendiente de confirmación del usuario.

## análisis y resultado

- La acción cerraba el menú de BlindCraft y llamaba a `SendInput(F10)` sin dirigir la tecla a StarCraft ni comprobar el resultado. Win32 trata F10 como tecla de sistema. La acción ahora publica un solo par `WM_KEYDOWN` / `WM_KEYUP` a la ventana de StarCraft, únicamente en partida y con esa ventana en primer plano. Si el envío falla se da aviso. La ruta del F10 físico no se modifica.
- Win32 comprueba el par de mensajes, la ausencia de duplicados y que una ventana en segundo plano no reciba el envío. La prueba no ejecuta StarCraft: queda por confirmar la apertura efectiva desde la opción y el comportamiento del F10 físico.

- Pasada del 1 de enero de 2027: el usuario confirmó la apertura desde el menú de BlindCraft. El rótulo en inglés se debía a que la clave solo existía en el idioma base; se añadió a los otros doce idiomas y se exige en la prueba de idiomas. Queda por oír el rótulo corregido en el juego.

- En la pasada posterior del 1 de enero de 2027, el usuario dio por correctas las correcciones anteriores, sin volver a reportar el rótulo en inglés.

estado: done