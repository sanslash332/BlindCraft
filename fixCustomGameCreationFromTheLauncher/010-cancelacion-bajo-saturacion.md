como: jugador que cancela un cambio en un desplegable nativo

quiero: que la cancelación no se pierda si el hilo principal se retrasa y se llena la cola de teclado

para: que el juego no confirme un valor que ya había cancelado

## contexto

Explore detectó en la revisión de 009 que la cola descarta la entrada más antigua al llegar a 256 eventos. Si descarta Escape o Tab antes de procesarlo y la cola se vacía después, el envío de la liberación puede confirmar la fila destino. Es un caso de saturación; no bloquea la pasada manual habitual de 007.

## criterios de aceptación

- Probar de forma determinista una cancelación recibida antes de liberar el combo y seguida de suficientes eventos para saturar la cola.
- No confirmar el valor destino en ese caso, preservar la navegación aplicable y mantener acotada la cola.
- Verificar que una cancelación de una operación anterior no afecta al siguiente combo y que Escape tras la liberación sigue sin llegar al diálogo padre.

## dependencias

- Orden de eventos implementado en 009.

## reporte de avance

- Se cierra fuera del alcance aceptado de esta épica el 1 de enero de 2027. El hallazgo queda como deuda técnica para una futura historia de enrutamiento; no se implementó la corrección ni se ejecutó la prueba determinista de saturación.

estado: rejected