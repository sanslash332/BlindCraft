# Análisis de la problemática con el launcher y las partidas custom:

## Problemática a analizar y corregir:

Con la última actualización traída desde la rama main, cuando se mergeó el PR #1 del repositorio principal, se añadieron varias características que permitió al mod interactuar de manera más natural con la interfás gráfica de starcraft, además de añadir la capacidad de lanzar las campañas del juego desde el launcher.

Sin embargo, esta nueva funcionalidad pasó a llevar la creación de partidas personalizadas desde el mismo launcher; dejando ahora prácticamente que inservible dicha opción.

Junto a ello, la implementación de la navegación en las pantallas de creación de partidas personalizadas no quedó del todo bien integrada, ya que no es posible mover los sliders para seleccionar raza, modo de juego, o posición de los jugadores con las flechas.

A continuación en cada sección explico los problemas detectados, y cuál debería de ser el funcionamiento esperado.

### Error del launcher:

Según se conoce, desde el launcher uno puede configurar rápidamente una partida con todos sus aspectos, e iniciarla sin contratiempos. Al menos ese era el comportamiento de blindcraft antes de que fuese mezclado el pr #1.

Sin embargo a día de hoy, cuando se configura una partida personalizada desde el lanzador y se ajustan los parámetros básicos:

* mapa a utilizar
* Raza del jugador.
* Número de adversarios computador.
* Raza de cada adversario
* Tipo de partida a jugar.

Una vez que se inicia dicha partida, la configuración es ignorada en varios detalles:

1. sí se respeta el mapa elegido
2. no se respeta la raza elegida.
3. no se respeta la cantidad de oponentes ni sus razas.

### Descubrimientos hasta ahora:


Tras investigar un poco más, descubrí que el error no fue causado por la mezcla del pr #1, sino que viene desde antes.

El segundo descubrimiento es que el problema solo ocurre cuando se escoje un modo de juego diferente a cuerpo contra cuerpo (melee) o todos contra todos (refriega).
Si se escoje cualquiera de otro modo, 1 vs 1, alto contra bajo (top vs down) o partida por equipos, el problema ocurre.

Y el tercer síntoma, es que cuando se escoje un modo en el que el launcher carga bien, la partida inicia al instante. Carga starcraft, blindcraft gestiona las pulsaciones de dos o tres clicks para configurar la partida, y luego esta la inicia al instante.

Sin embargo cuando se selecciona una de las opciones que no son compatibles blindcraft llega a la pantalla de configuración de partida, selecciona el mapa, y ahí se queda pegado y no continúa.

### descubrimientos técnicos:

Tras inspeccionar `src/setup/GameSetup.cpp`, `data/bwapi.ini` y el código fuente de BWAPI 4.4.0 (`AutoMenuManager.cpp`, `GameMenu.cpp` y `Dialog.cpp`), se confirmó la causa raíz exacta de todos los síntomas observados:

1. **Lista única de tipos de partida sin distinguir modo de juego (`src/setup/GameSetup.cpp:273-292`)**:
   `GameSetup::chooseGameType()` ofrece exactamente los mismos 6 modos (`MELEE`, `FREE_FOR_ALL`, `ONE_ON_ONE`, `USE_MAP_SETTINGS`, `TOP_VS_BOTTOM`, `TEAM_MELEE`) tanto para `GameChoice::Mode::Custom` (un jugador contra la computadora, que escribe `auto_menu = SINGLE_PLAYER` en `bwapi-data\bwapi.ini`) como para `GameChoice::Mode::Host` (partida en red local, que escribe `auto_menu = LAN`).

2. **Bucle infinito en `BWAPI::AutoMenuManager::onMenuFrame()` en la pantalla `Create` (`GLUE_CREATE`)**:
   - Cuando BWAPI automatiza la creación de la partida en `AutoMenuManager.cpp` (`case BW::GLUE_CREATE` / `case BW::GLUE_CREATE_MULTI`, líneas 260-332):
     - Primero intercepta `FindFirstFileA` (`interceptFindFirstFile`), de modo que la lista de mapas de StarCraft muestra únicamente el mapa elegido. Por eso el mapa seleccionado sí se respeta siempre.
     - Luego busca el desplegable de tipo de partida (`tempDlg->findIndex(17)`, un control `Combo`) y ejecuta:
       `if (gt != GameTypes::None && gt != GameTypes::Unknown && (int)gameTypeDropdown->getSelectedValue() != gt) { gameTypeDropdown->setSelectedByValue(gt); break; }`
   - En StarCraft 1.16.1, la pantalla de partida personalizada de un jugador (`GLUE_CREATE`, diálogo `Create`) **solo incluye los modos propios de un jugador** en el desplegable `index 17`: `MELEE` (2), `FREE_FOR_ALL` (3) y `USE_MAP_SETTINGS` (10). Los modos `ONE_ON_ONE` (4), `TOP_VS_BOTTOM` (15) y `TEAM_MELEE` (11) son exclusivos de multijugador (`GLUE_CREATE_MULTI`).
   - Al elegir `ONE_ON_ONE`, `TOP_VS_BOTTOM` o `TEAM_MELEE` con `auto_menu = SINGLE_PLAYER`:
     - `gameTypeDropdown->getSelectedValue()` devuelve el valor por defecto (`MELEE`), que es distinto de `gt`.
     - `setSelectedByValue(gt)` recorre `pdwData[0..bStrs-1]`, no encuentra `gt`, devuelve `false` y deja la selección intacta.
     - BWAPI ejecuta `break;` y aborta ese fotograma **antes** de llegar a:
       - `GameImpl::_changeRace(0, ...)` (raza del jugador, línea 306),
       - `GameImpl::_changeRace(i, ...)` (razas de los enemigos, línea 310),
       - cierre de espacios sobrantes `tempDlg->findIndex(21 + i)` (cantidad de oponentes, líneas 313-318),
       - pulsación del botón OK `tempDlg->findIndex(12)` (línea 330).
     - En el siguiente fotograma se repite exactamente lo mismo, dejando a StarCraft bloqueado indefinidamente en la pantalla `Create`. Si el usuario inicia manualmente la partida desde ahí, arranca con las razas y oponentes por defecto del mapa, ignorando toda la configuración del lanzador.

3. **Falla adicional detectada en `game_type_extra` para modo `Host` (LAN) (`src/setup/GameSetup.cpp:281-285`)**:
   - Para `TOP_VS_BOTTOM`, `GameSetup::chooseGameType()` calcula `c->gameTypeExtra = "1 vs " + std::to_string(std::max(1, c->enemies))`, pero en `Mode::Host` nunca se pregunta `chooseEnemies()`, por lo que `c->enemies` conserva un valor antiguo de `blindcraft.ini` (por ejemplo `1`).
   - En mapas de 4 o más jugadores, el desplegable secundario (`index 18`) de `TOP_VS_BOTTOM` ofrece opciones que suman la cantidad de espacios del mapa (por ejemplo `3 vs 1`, `2 vs 2`, `1 vs 3`), no `1 vs 1`. Si `game_type_extra` no coincide con ninguna cadena del desplegable, `AutoMenuManager.cpp` (líneas 294-299) llama a `extraDropdown->setSelectedByString(...)` y ejecuta `break;` en el mismo bucle infinito.
   - Lo mismo puede suceder si `TEAM_MELEE` envía un valor en `game_type_extra` que no coincide con el texto exacto del desplegable del mapa o si se deja una configuración previa incompatible guardada en `blindcraft.ini` (`setup_mode=custom` + `setup_game_type=ONE_ON_ONE`) y el jugador usa "Jugar de nuevo" (`SETUP_AGAIN`).

4. **Observación sobre `USE_MAP_SETTINGS` en un jugador**:
   - Aunque `USE_MAP_SETTINGS` sí existe en el desplegable de `GLUE_CREATE`, en ese modo los mapas con configuración propia pueden bloquear o fijar las razas y espacios de jugadores según el archivo del mapa, por lo que las opciones de cantidad/raza de oponentes pueden ser sobrescritas por el propio mapa.
   - Para jugar 1 contra 1 frente a la computadora en un jugador en StarCraft 1.16.1, el modo nativo correcto es `MELEE` (o `FREE_FOR_ALL`) con 1 oponente.

Referencias de código inspeccionadas:
- `src/setup/GameSetup.h` y `src/setup/GameSetup.cpp` (`lastChoice`, `chooseGameType`, `writeBwapiIni`)
- `data/bwapi.ini`
- BWAPI 4.4.0: `BWAPI/Source/BWAPI/AutoMenuManager.cpp` (líneas 260-332), `BWAPI/Source/BWAPI/GameMenu.cpp` (`_changeRace`), `BWAPI/Source/BW/Dialog.cpp` (`setSelectedByValue`, `setSelectedByString`)


### Comportamiento esperado:

obviamente el comportamiento esperado que la partida simplemente inicie respetando cada una de las configuraciones seleccionadas.

En el caso de que una de las opciones no esté disponible, o el launcher no las pueda alcanzar, blindcraft debería de notificarlo de manera amigable al usuario y explicándole que dicha opción no está disponible.

O, si es que dicha opción en el juego realmente no está disponible para esa modalidad, que blindcraft simplemente no la de como alternativa.

Según ando investigando, aparentemente para modo libre de un jugador (contra computador) solo están las opciones de usar ajustes del mapa, refriega (melee) y todos contra todos. las otras opciones básicas como arriba contra abajo, 1 vs 1, etc, son exclusivas del multijugador.



## Error de navegación en menú principal:


Con la actualización del  pr #1, ahora se puede navegar naturalmente  por el menú de starcraft con las flechas, enter, escape, y tab, además de las teclas rápidas nativas del menú. La gran mayoría de los menús funcionan bien, exceptuando el de crear partida personalizada.


Una vez ingresas a dicho menú, la primera sección en la que queda el cursor es la selección de mapas. se mueve bien y funciona a la perfección. puedes navegar con arriba / abajo por cada mapa.

Luego, con tab puedes saltar entre las diferentes sub-opciones de la pantalla. como ver el tipo de modo de juego, cada uno de los jugadores y su raza seleccionada.

Sin embargo, cuando te posicionas en una de estas opciones que son un menú desplegable y que uno debería de poder cambiar, con las flechas no altera la opción. las flechas siguen movimiendo la selección de mapa; como que si el navegador de blindcraft ubiese movido la mitad de su dcontexto a la nueva opción, pero no la manipulación con las flechas.

Obviamente esto solo te permite cambiar el mapa, pero ninguna de las otras opciones.
 
### descubrimientos

Al revisar cómo funciona la pantalla de creación de partida personalizada (`Create` en un jugador y `CreateMulti` en multijugador) frente al resto de los menús de StarCraft:

- Las pantallas que funcionan bien (`MainMenu`, `RaceSelection`, `Login`, `End`) tienen principalmente botones, textos o una única lista principal a la que StarCraft le da foco automáticamente al abrirse.
- En cambio, la pantalla `Create` combina a la vez una lista principal de mapas (`Type::List`) y múltiples menús desplegables (`Type::Combo`): tipo de partida (`index 17`), configuración extra de equipos (`index 18`), estado de cada espacio de jugador 2 a 8 (`index 21..27`) y raza de cada jugador 1 a 8 (`index 28..35`).
- Cuando se entra a `Create`, StarCraft coloca su foco interno en la lista de mapas. Al presionar `Tab` en BlindCraft, el cursor interno de `MenuReader` avanza hacia los desplegables y anuncia sus valores actuales, pero el foco real dentro de StarCraft jamás abandona la lista de mapas.
- Además, cada desplegable se anuncia genéricamente como "List" sin indicar a qué campo corresponde (tipo de partida, tu raza, jugador 2, etc.) porque las etiquetas de texto estático quedan agrupadas aparte al inicio de la pantalla.

### Descubrimientos técnicos

Al analizar `src/platform/Dialogs.h`, `src/platform/Dialogs.cpp`, `src/game/MenuReader.h`, `src/game/MenuReader.cpp` y `src/platform/KeyboardHook.cpp` se identificaron seis puntos de falla concretos que producen el problema:

1. **`DialogControl::isList()` mezcla `Type::List` y `Type::Combo` (`src/platform/Dialogs.h:52`)**:
   `bool isList() const { return type == Type::List || type == Type::Combo; }` trata los desplegables (`cCOMBO`, tipo 13) de forma idéntica a las listas fijas (`cLIST`, tipo 12).

2. **`MenuReader::wantedKeys()` entrega las flechas y Enter a StarCraft cuando el cursor está sobre un `Combo` (`src/game/MenuReader.cpp:228-233`)**:
   `const bool typing = c.type == DialogControl::Type::Edit || (c.isList() && c.entries.size() > 1);` devuelve `StarCraftKeys::Typing` para todo `Combo` con más de una opción. En `KeyboardHook.cpp:21-32` (`screenKey()`), el modo `Typing` solo intercepta `Tab`, `F1` y `F2`, dejando pasar `Up`, `Down`, `Home`, `End`, `Return` y `Space` directamente a StarCraft.

3. **`MenuReader::move()` nunca sincroniza el foco real de StarCraft (`pActiveElement`) (`src/game/MenuReader.cpp:354-366`)**:
   Al presionar `Tab` o flechas, `MenuReader` solo cambia su índice interno `item_`, sin informar ni hacer clic en StarCraft. Como `pActiveElement` (offset `0x3E` del diálogo padre en `RawDialog::dialog`, que `Dialogs.cpp` hoy ni siquiera lee) permanece en la lista de mapas, cualquier flecha arriba/abajo que `KeyboardHook` deja pasar en modo `Typing` sigue moviendo la lista de mapas en StarCraft, mientras `MenuReader::update()` solo vigila cambios en `shown_.items[item_]` (el `Combo` inmóvil).

4. **`MenuReader::activate()` y `Enter`/`Space` sobre un `Combo` disparan el botón por defecto (`OK`) en vez de abrir el desplegable**:
   - Con `StarCraftKeys::Typing`, presionar `Enter` sobre un `Combo` pasa `Enter` a StarCraft y activa el botón por defecto (`OK`), iniciando la partida por accidente.
   - Incluso si `Enter` llegara a `MenuReader::activate()` (`MenuReader.cpp:380-387`), el bloque `if (c.isList())` busca el botón con flag `kDefaultButton` y lo pulsa, en lugar de interactuar con el desplegable.

5. **Ausencia de interacción específica para `Type::Combo` y pérdida de contexto al abrir/cerrar popups**:
   - En StarCraft 1.16.1, un control `cCOMBO` no cambia de valor con flechas mientras está cerrado: requiere un clic izquierdo sobre su rectángulo (`c.rect`) para abrir su lista desplegable emergente, y luego seleccionar una fila de esa lista (clic en el renglón calculado a partir de `rect`, `firstShown`, `rowHeight` y `rowsShown`, campos que `Dialogs.cpp:197-199` ya lee pero `MenuReader` todavía no usa).
   - Además, `MenuReader::show()` (`MenuReader.cpp:283-295`) reinicia siempre `item_ = firstItem(shown_)` y vuelve a leer toda la pantalla cuando cambia el diálogo superior en `kDialogList`. Sin recordar qué control tenía foco antes de abrir el desplegable emergente, al cerrarse el popup el cursor regresaría inmediatamente a la lista de mapas y releería toda la pantalla `Create`.

6. **Limitaciones de `KeyboardHook` y accesibilidad de etiquetas**:
   - `KeyboardHook.cpp` (`screenKey`) no intercepta `Left`, `Right` ni `Escape` en ningún estado de `StarCraftKeys`.
   - `Dialogs.cpp` no lee todavía `pActiveElement` (`0x3E`), `current` (`bCurrStr`, `0x48`) ni `direction` (`bDirection`, `0x4C`).
   - En `MenuReader::describe()` y `lang/*.lang`, los `Combo` se anuncian como `SCREEN_LIST` sin etiqueta semántica (en `Create` hay hasta 17 desplegables seguidos) y las traducciones de `SCREEN_*` / `screen.*` faltan en `lang/es_LA.lang` y `lang/es_ES.lang` (además de no existir todavía `screen.Create` ni `screen.CreateMulti` en `lang/en.lang`).

Referencias de código inspeccionadas:
- `src/platform/Dialogs.h` y `src/platform/Dialogs.cpp` (`RawDialog`, `readControl`, `dialogs`)
- `src/game/MenuReader.h` y `src/game/MenuReader.cpp` (`look`, `wantedKeys`, `describe`, `show`, `update`, `key`, `move`, `activate`, `work`)
- `src/platform/KeyboardHook.h` y `src/platform/KeyboardHook.cpp` (`StarCraftKeys`, `screenKey`, `route`)
- BWAPI 4.4.0: `BWAPI/Source/BW/Dialog.h` (`_dlg::pActiveElement`, `_list`, `ctrls::cCOMBO`), `BWAPI/Source/Detours.cpp` (`DrawDialogHook`)

### comportamiento esperado

Que en la pantalla de ajuste de partidas, existan métodos para poder ajustar y cambiar todas las opciones que salen en dicha pantalla.
Ya sea con comandos simples de usar las flechas luego de enfocar con tab las secciones correspondientes, o sino algún comando alternativo... si es que por alguna razón no se pueden usar las flechas. nada más.


