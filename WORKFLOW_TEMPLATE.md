# WORKFLOW_TEMPLATE.md — Flujo de trabajo para BlindCraft

Este documento establece las convenciones, procedimientos y reglas que deben seguirse para desarrollar nuevas funcionalidades, refactorizaciones y correcciones en BlindCraft.

Su objetivo es garantizar un proceso de trabajo ordenado, documentado, verificable y replicable, independientemente de la persona o agente de IA que participe en el desarrollo.

---

# PARTE A — WORKFLOW GENERAL

Esta sección define la metodología de trabajo y las convenciones documentales. Sus reglas son aplicables a cualquier iniciativa de desarrollo, independientemente de su naturaleza técnica.

## 0. Protocolo de inicio y recuperación de contexto

Antes de realizar cualquier trabajo de desarrollo, el agente debe:

1. Leer completamente este archivo (`WORKFLOW_TEMPLATE.md`).
2. Comprender las reglas generales del proceso y las convenciones técnicas aplicables al proyecto.
3. Revisar la documentación general del proyecto cuando resulte pertinente.
4. Identificar la iniciativa en la que se trabajará y revisar su documentación.
5. Leer el análisis y las decisiones técnicas de la iniciativa antes de comenzar su implementación.
6. Revisar el estado actual del repositorio y contrastarlo con la documentación disponible.
7. Identificar las historias pendientes, sus dependencias y los posibles bloqueos.
8. Determinar cuál es la siguiente historia que puede ejecutarse.

No se debe comenzar una implementación sin haber comprendido su contexto, sus objetivos y sus criterios de aceptación.

### Recuperación de contexto

El repositorio debe ser la fuente de verdad para recuperar el estado del trabajo.

No se debe asumir que el historial de conversaciones, la memoria del agente o sesiones anteriores contienen información necesaria para continuar.

Al retomar una iniciativa, revisar especialmente:

- Estado actual de la iniciativa.
- Estado de sus historias.
- Notas y registros de avance.
- Archivos modificados.
- Decisiones técnicas registradas.
- Cambios existentes en el repositorio que puedan afectar al trabajo pendiente.

La documentación debe permitir que otro agente o desarrollador pueda continuar el trabajo sin necesitar acceso a la sesión anterior.

## 1. Estructura de carpetas de las iniciativas

Para cada iniciativa nueva, crear una carpeta dentro de `.tasks/<nombreDeLaIniciativa>/` con los siguientes archivos:

1. `analisis.md`: descripción clara de la problemática, por qué existe, qué partes del código están involucradas, estado actual del repositorio y qué se quiere resolver.

2. `decisiones-tecnicas.md`: decisiones de diseño tomadas, arquitectura propuesta, alternativas descartadas, compatibilidad hacia atrás y alineación con refactorizaciones futuras.

3. Archivos de historias de usuario numerados secuencialmente (`001-titulo-corto.md`, `002-titulo-corto.md`, etc.) que dividan el trabajo en entregables pequeños, verificables y coherentes.

4. `estado.md` (recomendado): resumen del estado general de la iniciativa, historias completadas, pendientes, bloqueadas y observaciones relevantes.

5. `retrospectiva.md` (al cerrar la iniciativa): resumen de los resultados obtenidos, desviaciones respecto del análisis original, decisiones modificadas y deuda técnica pendiente.

Las historias deben tener un alcance acotado y, siempre que sea posible, representar entregables que puedan implementarse y verificarse independientemente.

La numeración establece un orden de referencia, pero no implica necesariamente que todas las historias deban ejecutarse secuencialmente.

Las dependencias entre historias deben quedar documentadas explícitamente.

## 2. Plantilla obligatoria de historias de usuario

Cada archivo numerado (`001-...md`, `002-...md`, etc.) debe seguir esta plantilla:

```markdown
Como: <actor>

quiero: <intención>

para: <objetivo>

## contexto

<contexto de la tarea, antecedentes, razones y detalles relevantes>

## links de interés

<lista de enlaces internos y externos que documenten,
complementen o expliquen aspectos relevantes de la tarea>

## criterios de aceptación

<lista de criterios verificables que la tarea debe cumplir
para considerarse terminada satisfactoriamente, o en el caso de no poder ser cumplidos, declararse como rechasada.>

## extras

<sección opcional con información adicional pertinente>

## potenciales riesgos

<sección opcional donde se enumeran riesgos conocidos,
dependencias problemáticas, obstáculos y posibles bloqueos>

## dependencias

<historias u otras condiciones que deben cumplirse
antes de ejecutar esta tarea>

-----------

## reporte de avance

<sección para registrar el progreso de la tarea,
archivos modificados, cambios realizados, observaciones,
decisiones tomadas durante la implementación,
regresiones, desviaciones y comentarios relevantes>

-------

estado: <backlog | to do | in progress | blocked | done | rejected>
```

### Consideraciones sobre la plantilla

- Los apartados principales deben conservarse en todas las historias.
- Los apartados de extras, potenciales riesgos y dependencias pueden permanecer vacíos cuando no corresponda agregar información.
- Los criterios de aceptación deben ser concretos, verificables y suficientemente específicos para determinar si el trabajo está terminado.
- Las dependencias deben identificar otras historias o condiciones necesarias para ejecutar la tarea.
- El reporte de avance debe conservar la intención y los requisitos originales de la historia.

Los criterios de aceptación deben contemplar tanto condiciones de éxito como condiciones que permitan identificar una imposibilidad técnica, incompatibilidad o bloqueo cuando corresponda.

Una historia no debe considerarse terminada simplemente porque su código fue implementado.

## 3. Estados de las historias

Los estados disponibles son:

| Estado | Descripción |
|---|---|
| `backlog` | Historia identificada, todavía no preparada para su ejecución. |
| `to do` | Historia definida y lista para comenzar. |
| `in progress` | Historia cuya implementación se encuentra en curso. |
| `blocked` | Historia impedida de continuar por un obstáculo identificado. |
| `done` | Historia implementada y con todos sus criterios de aceptación verificados satisfactoriamente. |
| `rejected` | Cuando la historia finalmente fue descartada porque fue imposible de realizar, o durante su ejecución salieron mejores decisiones o simplemente se consideró inútil. |


### Reglas de transición

1. Una historia debe pasar a `in progress` cuando comience su ejecución efectiva.
2. Si aparece un impedimento que imposibilita continuar, debe pasar a `blocked` y documentar el motivo.
3. Una historia bloqueada puede volver a `to do` o `in progress` cuando desaparezca el impedimento.
4. Una historia solamente puede pasar a `done` cuando todos sus criterios de aceptación hayan sido verificados.
5. No se debe marcar una historia como `done` cuando existan criterios incumplidos o sin verificar.
6. Una historia puede pasar de cualquier estado a rejected si se descubre que existe un impedimento insalbable para su realización, o en su defecto tras analizarla a más detalle no se alínea con los objetivos de la iniciativa en sí, por lo que es mejor descartarla.
7. Una tarea descartada no significa que no pueda ser aplicada en una iniciativa futura, como por ejemplo que sí aborde el tema que en esa tarea se estaba sobrepensando.
8. Los cambios de estado deben reflejarse en el propio archivo de la historia.

No se deben utilizar los estados como una mera representación del avance de escritura de código. Deben reflejar el estado real de cumplimiento de la tarea.

## 4. Integridad documental y control del alcance

La documentación de una iniciativa constituye su especificación de trabajo.

Durante la implementación:

1. No modificar unilateralmente la intención original de una historia.
2. No eliminar ni debilitar criterios de aceptación para justificar una implementación incompleta.
3. Registrar en el reporte de avance cualquier desviación respecto de la especificación original.
4. Documentar las decisiones técnicas nuevas o modificadas.
5. Si aparece una incompatibilidad o imposibilidad técnica, documentarla y evaluar las alternativas antes de alterar el alcance.
6. Los cambios de alcance deben quedar justificados y registrados.
7. No modificar historias futuras para acomodarlas silenciosamente a decisiones tomadas durante la implementación.
8. si durante el análisis se descubre que la tarea es insalbable, no hay que modificarla para ajustarla a un objetivo diferente o un enfoque diferente. Si simplemente la tarea se vuelve imposible y todo su enfoque no es salbable con unos ligeros ajustes de los criterios de aceptación porque solo uno o un par ya no aplican, la tarea se rechasa.


### Correcciones y nuevas historias

Es importante distinguir entre dos situaciones:

- **Defecto de implementación:** cuando una historia no cumple sus criterios de aceptación, debe corregirse y continuar abierta hasta satisfacerlos.
- **Ampliación de alcance:** cuando aparece un requisito nuevo, una funcionalidad adicional o una mejora que no estaba contemplada originalmente, debe registrarse como una nueva historia.

Las nuevas historias deben continuar la numeración secuencial de la iniciativa.

No se debe utilizar la creación de nuevas historias para dar por terminadas historias originales que todavía presentan incumplimientos.

## 5. Reglas generales de calidad técnica

Independientemente de la iniciativa, se deben respetar los siguientes principios:

1. Priorizar el mantenimiento a largo plazo por sobre soluciones inmediatas que generen deuda técnica innecesaria.
2. Evitar hardcodeo innecesario siempre, sin pero que valga, y favorecer configuraciones, abstracciones y componentes reutilizables cuando corresponda.
3. No agrandar antipatrones existentes ni replicar soluciones deficientes por conveniencia.
4. Mantener una arquitectura modular, con responsabilidades bien delimitadas.
5. Respetar las convenciones y patrones existentes en el repositorio, salvo que exista una justificación documentada para modificarlos.
6. Evitar modificaciones fuera del alcance de la iniciativa.
7. No introducir dependencias innecesarias.
8. Mantener o ampliar la cobertura de pruebas cuando corresponda.
9. Documentar clases, funciones y componentes cuando sea necesario para explicar su propósito, comportamiento o decisiones técnicas no evidentes.
10. La documentación tiene que ser simple, breve y efectiva. No textos ultra largos, pero tampoco fraces mínimas. Tiene que ir directo al grano, más aún si son comentarios inline.
11. Respetar el idioma de la documentación ya existente. Si se detetta que el repositorio usa inglés, seguir en inglés. Totalmente independiente al idioma de esta documentación y las historias, que es siempre español.
12. No inventar funcionalidades, comportamientos o contratos que no estén respaldados por los requisitos o la arquitectura existente.

Las decisiones técnicas relevantes deben quedar documentadas en `decisiones-tecnicas.md` o en el reporte de avance de la historia correspondiente.

## 6. Implementación y verificación de historias

Durante la ejecución de una historia:

1. Revisar los archivos y componentes involucrados antes de modificarlos.
2. Comprender sus responsabilidades y dependencias.
3. Identificar posibles efectos colaterales.
4. Implementar únicamente los cambios necesarios para satisfacer los requisitos.
5. Agregar o actualizar pruebas cuando corresponda.
6. Ejecutar las pruebas pertinentes.
7. Verificar individualmente los criterios de aceptación.
8. Registrar los archivos modificados y los resultados obtenidos en el reporte de avance.
9. Actualizar el estado de la historia.

Cuando una historia no pueda completarse, registrar claramente qué se realizó, qué falta y qué impide continuar.

No se debe declarar una prueba como satisfactoria si no fue ejecutada efectivamente.

## 7. Revisión independiente

Las iniciativas deben someterse a una revisión independiente antes de considerar finalizada su implementación.

La revisión debe realizarse, preferentemente, mediante un segundo agente de IA que no haya participado directamente en la implementación de los cambios revisados.

El agente revisor debe recibir acceso a:

- Análisis original de la iniciativa.
- Decisiones técnicas.
- Historias y criterios de aceptación.
- Código modificado y diff correspondiente.
- Resultados de las pruebas ejecutadas.

La revisión debe considerar:

1. Cumplimiento de los criterios de aceptación.
2. Coherencia con las decisiones técnicas.
3. Calidad y mantenibilidad del código.
4. Casos borde y posibles regresiones.
5. Cobertura y calidad de las pruebas.
6. Cambios innecesarios o fuera de alcance.
7. Cumplimiento de las convenciones técnicas del proyecto.

El agente revisor debe evaluar la implementación de forma independiente y no asumir que las decisiones del implementador son necesariamente correctas.

### Gestión de observaciones

Si la revisión encuentra incumplimientos de criterios de aceptación, deben corregirse creando una historia nueva de correcciones. No se debe mezclar historias completadas y gestionadas por el agente principal, con las observaciones y errores que haya detectado el revisor. Si los errores involucran componentes muy diferentes entre sí de funcionalidades diametralmente opuestas, se crean mejor tareas de correcciones separadas.


Si encuentra mejoras adicionales o requisitos no contemplados originalmente, deben registrarse como nuevas historias cuando corresponda.

Después de cada ronda de correcciones se deben repetir las verificaciones afectadas y, cuando sea necesario, solicitar una nueva revisión independiente.

Una revisión aprobada no reemplaza la ejecución efectiva de las pruebas automatizadas.

## 8. Cierre de iniciativas

Una iniciativa solamente puede considerarse finalizada cuando:

1. Todas sus historias se encuentran en estado `done` o `rejected`según la situación.
2. Se han verificado los criterios de aceptación de todas las historias.
3. Se han ejecutado satisfactoriamente las pruebas unitarias y de integración pertinentes.
4. Se ha realizado la revisión independiente.
5. Se han corregido los defectos identificados durante la revisión.
6. Se han actualizado los documentos generales afectados por los cambios.
7. Se han documentado las desviaciones respecto del análisis original.
8. Se ha registrado la deuda técnica que permanezca pendiente.
9. Se ha completado la retrospectiva de la iniciativa.

Las mejoras adicionales que no sean necesarias para cumplir el alcance original pueden permanecer registradas como trabajo futuro, sin impedir necesariamente el cierre de la iniciativa.

La documentación de cierre debe permitir comprender qué se consiguió, qué cambió y qué quedó pendiente.

---

# PARTE B — CONVENCIONES TÉCNICAS ESPECÍFICAS DE BLINDCRAFT

Esta sección contiene restricciones y decisiones arquitectónicas propias de BlindCraft.

A diferencia de la parte anterior, estas reglas no constituyen convenciones universales del workflow: responden a las características y objetivos particulares de este proyecto.

## 9. Arquitectura y mantenibilidad

1. Mantener el núcleo de lógica pura en `src/core/`, evitando dependencias de Windows y BWAPI siempre que sea posible.
2. Favorecer que los componentes del núcleo puedan compilarse y probarse independientemente de la plataforma de ejecución.
3. Las dependencias con Windows, BWAPI y otras interfaces externas deben permanecer delimitadas en sus respectivas capas de integración.
4. No introducir dependencias de plataforma en componentes del núcleo por conveniencia.
5. Mantener las interfaces entre el núcleo y las capas externas claramente definidas.
6. Priorizar soluciones que permitan ampliar la compatibilidad y las capacidades de accesibilidad sin comprometer la arquitectura existente.
7. Priorizar un diceño arquitectónico modular de responsavilidad única. Evitando al 100% tener trabajo duplicado en módulos diferentes.

## 10. Convenciones de documentación del código

Comentar clases y funciones explicando:

- Qué hacen.
- Cuál es su propósito dentro de la arquitectura.
- Qué responsabilidades tienen.
- Por qué se eligió una construcción técnica particular cuando no resulte evidente.

Cuando una decisión técnica requiera investigación, incluir referencias a la documentación o fuentes que la fundamenten.

Evitar comentarios redundantes que simplemente repitan el código. Los comentarios deben aportar información útil para comprender y mantener el proyecto.

## 11. Reglas de accesibilidad

La accesibilidad es un requisito fundamental de BlindCraft y debe considerarse durante todo el desarrollo.

1. Los mensajes dirigidos al usuario deben ser claros, comprensibles y adecuados para su interpretación mediante lectores de pantalla.
2. Nunca se debe dejar al usuario atrapado en un modo de teclado sin una forma accesible de salir de él.
3. Los modos de interacción deben disponer de mecanismos claros para entrar, salir y consultar su estado.
4. La información relevante del juego debe exponerse de manera coherente y accesible.
5. Los cambios de estado y eventos importantes deben comunicarse de forma que el usuario pueda comprender lo que está ocurriendo.
6. Las nuevas funcionalidades deben considerar las implicaciones de accesibilidad desde su diseño, no únicamente durante su implementación.
7. Mantener sincronizados los archivos de idioma ubicados en `lang/*.lang`.
8. Cualquier texto nuevo o modificado debe contemplar su correspondiente actualización en los archivos de idioma pertinentes.

No se deben introducir funcionalidades que comprometan la independencia del jugador o que requieran información visual inaccesible para completar una operación esencial.

## 12. Verificación técnica obligatoria

Antes de cerrar una iniciativa, ejecutar las pruebas y verificaciones que correspondan al alcance de los cambios.

### 12.1. Pruebas unitarias y de integración

Ejecutar:

```bash
cmake -S . -B build-tests -DBLINDCRAFT_TESTS_ONLY=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

Las pruebas deben finalizar satisfactoriamente.

Si alguna prueba no puede ejecutarse por limitaciones del entorno, documentar expresamente la situación y no presentarla como una prueba aprobada.

### 12.2. Compilación y advertencias

Verificar la compilación con advertencias estrictas cuando corresponda.

Considerar especialmente:

- `g++` con `-Wall -Wextra`.
- `clang++` con `-Wall -Wextra`.
- Verificación de sintaxis y compatibilidad con `i686-w64-mingw32-g++` para módulos específicos de Windows cuando aplique.

Las advertencias introducidas por los cambios deben analizarse y corregirse cuando corresponda.

No se deben ocultar advertencias mediante supresiones indiscriminadas.

### 12.3. Revisión de compatibilidad

Los cambios deben considerar su impacto sobre:

- El núcleo independiente de plataforma.
- La integración con BWAPI.
- Los módulos específicos de Windows.
- Los mecanismos de accesibilidad.
- Los archivos de idioma.
- Las funcionalidades existentes que puedan verse afectadas.

La verificación debe ser proporcional al alcance de la iniciativa, pero no debe omitirse ninguna comprobación relevante.

---

# PARTE C — CRITERIOS FINALES DE TRABAJO

Las siguientes reglas resumen las expectativas fundamentales para cualquier agente que participe en BlindCraft:

1. Leer y respetar este workflow antes de comenzar.
2. Comprender el análisis y las decisiones técnicas antes de implementar.
3. Trabajar mediante historias de usuario acotadas y verificables.
4. No modificar unilateralmente los requisitos originales.
5. Priorizar la arquitectura, la portabilidad y la accesibilidad.
6. Registrar los avances y las decisiones en el repositorio.
7. No declarar terminadas tareas cuyos criterios de aceptación no hayan sido verificados.
8. Someter los cambios a revisión independiente.
9. Corregir los defectos detectados y repetir las verificaciones pertinentes.
10. Mantener la documentación coherente con el estado real del código.

**Principio fundamental:** el repositorio debe contener toda la información necesaria para comprender, ejecutar, verificar y continuar cualquier iniciativa, independientemente del agente o desarrollador que participe en ella.