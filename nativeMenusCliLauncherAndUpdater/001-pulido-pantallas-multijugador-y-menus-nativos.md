como: jugador con lector de pantalla que navega las pantallas multijugador de StarCraft
quiero: que MenuReader y MenuLayout reconozcan, etiqueten y operen de forma fiable todas las pantallas de multijugador (ConnSel, GameSel, CreateMulti, Chat y diálogos auxiliares de carga/guardado/contraseña)
para: crear, buscar, unirme y configurar partidas en red local o Battle.net completamente desde los menús propios de StarCraft sin usar el ratón

## contexto

Tras la épica `fixCustomGameCreationFromTheLauncher`, `MenuReader` ya soporta desplegables (`Type::Combo`) y sincronización básica de foco en `Create`. Sin embargo, el flujo completo de multijugador atraviesa pantallas adicionales (`ConnSel`, `GameSel`, `CreateMulti`, `Chat` y popups de contraseña/carga/guardado) que tienen controles sin etiqueta semántica (espacios de jugador, computadoras, equipos, nombre y contraseña de partida), actualizaciones dinámicas de la lista de partidas y botones que cambian de estado habilitado/deshabilitado.

## enlases de interés

- .tasks/nativeMenusCliLauncherAndUpdater/analisis.md
- .tasks/nativeMenusCliLauncherAndUpdater/decisiones-tecnicas.md
- src/core/MenuLayout.h y src/core/MenuLayout.cpp
- src/game/MenuReader.h y src/game/MenuReader.cpp
- src/platform/Dialogs.h y src/platform/Dialogs.cpp

## criterios de aceptación 

- `MenuLayout` incorpora metadatos y etiquetas semánticas claras para las pantallas multijugador:
  - `ConnSel` (`Screen::Connect`): lista de protocolos de conexión y botones.
  - `GameSel` (`Screen::GameList`): lista de partidas disponibles, Unirse, Crear partida y Cancelar.
  - `CreateMulti` (`Screen::CreateMulti`): cuadro de nombre de partida, contraseña, lista de mapas, tipo de partida y subtipo de equipos/reglas.
  - `Chat` (`Screen::Lobby`): espacios de jugadores (abierto, cerrado, computadora, nombre), desplegables de raza y equipo, estado de listo/descarga, botón Iniciar partida (`index 7`) y Cancelar.
  - `Load` / `Save` y diálogos modales (`gluPEdit`, `gluPOk`, contraseña).
- En `GameSel`, cuando la lista de partidas se actualiza en segundo plano (aparecen o desaparecen salas), `MenuReader` mantiene la estabilidad de navegación sin interrumpir con relecturas constantes de toda la pantalla.
- En `CreateMulti`, pasar con `Tab` entre `Edit` (nombre/contraseña), `List` (mapas) y `Combo` (tipo/subtipo de partida) sincroniza correctamente `pActiveElement` y permite escribir, mover listas y cambiar desplegables sin cruces de foco.
- En `Chat`, el botón Iniciar partida anuncia claramente si está disponible o deshabilitado y notifica cuando queda listo para iniciar.
- Se agregan pruebas unitarias en `tests/test_core.cpp` cubriendo las reglas de etiquetas y ordenamiento de controles en `MenuLayout` para las pantallas multijugador.

## potenciales riesgos

- Los índices de controles de `Chat` y `CreateMulti` pueden variar ligeramente según el tipo de partida (por ejemplo `Top vs Bottom` añade separadores de equipo); `MenuLayout` debe combinar índices conocidos con respaldo geométrico seguro para nunca fallar ni omitir controles visibles.

## extras 

Ninguno.

-----------

Pendiente de revisión por sandl.

-------

estado: backlog
