como: jugador que recorre los menús de StarCraft con Tab

quiero: poder usar las listas nativas de mapas, nombres de jugador y tipo de partida en red

para: cambiar su selección sin perder el acceso a los demás controles

## criterios de aceptación

- Tab y Shift+Tab permiten entrar y salir de las listas, y las teclas de navegación permiten cambiar la selección.
- Entrar en una lista no debe activar otra fila ni otro control; una lista sin selección inicial sigue siendo utilizable.
- Mantener el comportamiento de los desplegables ya aprobado en la prueba manual de 007.
- Añadir regresiones y dejar las pantallas reales pendientes de confirmación del usuario.

## análisis y resultado

- El lector mantuvo las listas en `FocusPending` hasta confirmar `pActiveElement` tras pulsar una fila visible ya seleccionada. Si no había una fila utilizable o no llegaba esa confirmación, no pasaban las teclas de lista. Se restaura la entrega de teclas a StarCraft al recorrer listas normales, sin clic automático ni requisito de selección. Tab sigue a cargo de BlindCraft. El atajo de perfil único usa el mismo botón Aceptar identificado para la navegación de campaña.
- Se elimina el cálculo de puntos de foco de listas y el aviso de selección obsoleto; la confirmación de foco queda en campos editables y la geometría de filas en los desplegables. No se modifica la transacción de los desplegables.
- Win32 comprueba que pasan las teclas de lista y que Tab y Shift+Tab se capturan. No confirma qué control recibe esas teclas dentro del juego: comprobar mapas, nombres de jugador y tipo en red, incluyendo vuelta desde un desplegable o campo de texto y listas sin selección previa.

- Pasada del 1 de enero de 2027: el usuario confirmó navegación con flechas en mapas, nombres de jugador y tipo de conexión multijugador. Los hallazgos nuevos sobre raza en el lobby y campos de texto se registran por separado en 013 y 014.

estado: done