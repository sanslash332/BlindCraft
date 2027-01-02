como: jugador con lector de pantalla navegando la pantalla de creación de partida de StarCraft
quiero: poder enfocar con Tab cada desplegable (tipo de partida, subtipo, estado de cada jugador y raza de cada jugador) y cambiar sus opciones con las flechas o mediante un selector accesible, escuchando siempre qué opción estoy modificando
para: configurar y lanzar partidas personalizadas desde los menús propios de StarCraft sin usar el ratón ni perder el contexto de navegación

## contexto

En `src/game/MenuReader.cpp`, `MenuReader` trata los `Type::Combo` igual que los `Type::List`, no sincroniza el foco real de StarCraft (`pActiveElement`), no posee un mecanismo para abrir un desplegable y elegir una entrada mediante clics sobre su lista emergente, y al cambiar el diálogo superior en `kDialogList` reinicia `item_` al primer elemento (`firstItem`), devolviendo el cursor a la lista de mapas y releyendo toda la pantalla. Además, los desplegables se anuncian sin distinguir su tipo ni su etiqueta semántica.

## enlases de interés

- .tasks/fixCustomGameCreationFromTheLauncher/analisis.md
- .tasks/fixCustomGameCreationFromTheLauncher/decisiones-tecnicas.md
- .tasks/fixCustomGameCreationFromTheLauncher/003-lectura-foco-y-geometria-controles-dialogs.md
- .tasks/fixCustomGameCreationFromTheLauncher/004-soporte-teclado-para-desplegables-en-keyboardhook.md
- src/game/MenuReader.h y src/game/MenuReader.cpp
- src/main.cpp

## criterios de aceptación 

- **Separación de `Combo` frente a `List` en `MenuReader::wantedKeys()` y `MenuReader::activate()`**:
  - Sobre un `Type::Combo` con opciones, `wantedKeys()` devuelve el modo de desplegable (`StarCraftKeys::Combo` / `ComboOpen`), nunca `Typing`.
  - Pulsar `Enter` o `Space` sobre un `Type::Combo` jamás activa el botón `kDefaultButton` (`OK`) del diálogo.
- **Cambio fiable de opciones en `Type::Combo` desde teclado (Esquema A confirmado)**:
  - Al enfocar un desplegable habilitado (`!c.disabled()`):
    - `Up` / `Down` y `Left` / `Right` seleccionan la opción anterior o siguiente del desplegable.
    - `Home` / `End` seleccionan la primera o última opción.
    - `Tab` / `Shift+Tab` mueven el foco al siguiente o anterior control utilizable de la pantalla (igual que en `Type::List`).
    - `Enter` / `Space` reanuncia o confirma la opción actual sin pulsar nunca el botón `OK` por accidente.
    - `Escape` cancela un cambio de desplegable en curso si el popup nativo estuviera abierto, sin cerrar el diálogo padre.
  - Internamente, `MenuReader` ejecuta una máquina de estados acotada con timeout (nunca se bloquea) que:
    1. Recuerda el diálogo padre (`address`) y el control `Combo` (`address`) para restaurar el foco exacto tras la selección.
    2. Hace clic en `c.rect` para abrir el menú desplegable nativo de StarCraft.
    3. Detecta la lista emergente del desplegable en `kDialogList` (incluso si ocurriera en un diálogo dentro de partida, sin descartarla por falta de botones cuando se espera un popup de combo).
    4. Calcula con `MenuLayout` las coordenadas `(x, y)` de la fila destino y hace clic en ella (manejando desplazamiento si el desplegable tuviera barra de scroll).
    5. Al volver al diálogo padre (`Create` / `CreateMulti`), restaura `item_` en el mismo `Combo` sin volver a la lista de mapas ni releer toda la pantalla, y anuncia únicamente la opción recién elegida y su posición (`X de Y`).
  - Si el desplegable está deshabilitado o tiene 0/1 opciones, reproduce sonido de error y anuncia estado no disponible sin enviar clics inválidos.
- **Sincronización de foco al volver a `Type::List` y `Type::Edit`**:
  - Cuando el jugador se mueve a un `Type::Edit` o `Type::List` cuyo `address != shown_.activeControl`, `MenuReader` sincroniza el foco en StarCraft con un clic seguro (en el centro del `Edit`, o en la fila ya seleccionada y visible de la `List` para no cambiar accidentalmente de mapa) antes de entregar `StarCraftKeys::Typing`.
- **Anuncios claros para lector de pantalla**:
  - `MenuReader::describe()` anuncia los `Type::Combo` usando `SCREEN_COMBO` e incluye su etiqueta contextual resuelta por `MenuLayout` (por ejemplo tipo de partida, tu raza, jugador 2, raza del jugador 2).
  - `F1` sobre un `Combo` lee la ayuda específica (`SCREEN_HELP_COMBO`) explicando claramente cómo cambiar la opción y cómo moverse al siguiente control.
- **Protección ante bloqueos inesperados de `auto_menu`**:
  - Si `menuFrame(true)` toma el control porque `auto_menu` quedó detenido en `Create`, el usuario puede navegar y ajustar todas las opciones normalmente sin quedar atrapado.

## potenciales riesgos

- El temporizado entre abrir el desplegable (`WM_LBUTTONUP`) y que StarCraft construya su lista emergente puede variar entre Windows nativo y Wine; la máquina de estados debe basarse en observar la aparición/cierre real en `kDialogList` con timeout acotado (por ejemplo 1500 ms) y cancelación limpia si el usuario pulsa `Tab` o `Escape`.
- Al hacer clic sobre una `Type::List` para devolverle foco (`pActiveElement`), hacer clic en el centro geométrico podría seleccionar un mapa distinto al actual; debe calcularse siempre la fila de `c.selected` si está visible (`firstShown <= selected < firstShown + rowsShown`).
- En la primera prueba real con StarCraft 1.16.1 conviene registrar trazas breves en `BlindCraft.log` si un popup de combo falla en abrirse para facilitar el diagnóstico inmediato.

## extras 

Esquema A confirmado por sandl: continuidad total con `Type::List` (`Up`/`Down` y `Left`/`Right` cambian el valor del desplegable, `Tab`/`Shift+Tab` cambian de control).

## dependencias

- 003 y 004, lectura de foco, geometría y enrutamiento de teclado.

-----------

## reporte de avance

- Fase 2: `MenuReader` integra el Esquema A, conserva la identidad del diálogo y del combo y anuncia el valor confirmado. Restaura el foco nativo de listas y campos solo con un punto seguro; no entrega las teclas de edición hasta verificar `activeControl`. Conserva el atajo para un único perfil en Login.
- Desviación verificada por inspección estática de StarCraft 1.16.1: la lista emergente no es otro diálogo. El mismo control se expande con `CTRL_TOP` al recibir la pulsación; la fila se resalta con el ratón mantenido y la liberación confirma. El lector espera la expansión y el resaltado, entonces suelta y verifica `bCurrStr`. Tab/Escape intentan restaurar la fila original antes de soltar; no se envía Escape al diálogo padre. Si no hay un punto seguro de scroll dentro del lienzo, se informa de fallo en vez de apuntar a otro control.
- Archivos: `src/game/MenuReader.cpp`, `src/game/MenuReader.h`, `src/platform/Dialogs.cpp`, `src/platform/Dialogs.h`, `src/core/MenuCombo.*`, `src/core/MenuLayout.*`, `CMakeLists.txt`, `tests/test_core.cpp` y `lang/en.lang`.
- Evidencia: GCC y Clang, 4579 comprobaciones sin fallos; MSVC Win32 Release, CTest 2/2; sintaxis MinGW x86 con `-Wall -Wextra -Werror` para lector, adaptador y hook. La revisión independiente llevó a cubrir la apertura en ambos sentidos y el límite de desplazamiento.
- Las pruebas y correcciones de 007, 009 y 012–014 completan la navegación. El usuario confirmó los combos y la recuperación de listas y aceptó el flujo al cierre del 1 de enero de 2027. No se registraron por separado todos los gestos de borde de la matriz original.

-------

estado: done
