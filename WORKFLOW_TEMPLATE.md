# Plantilla de flujo de trabajo para tareas en BlindCraft

Este archivo reúne las instrucciones y convenciones para ejecutar funcionalidades o refactorizaciones en BlindCraft de forma ordenada, documentada y replicable por cualquier persona o agente de IA.

## 1. Estructura de carpeta de la tarea

Para cada iniciativa nueva, crear una carpeta dentro de `.tasks/<nombreDeLaIniciativa>/` con los siguientes archivos:

1. `analisis.md`: descripción clara de la problemática, por qué existe, qué partes del código están involucradas y qué se quiere resolver.
2. `decisiones-tecnicas.md`: decisiones de diseño tomadas, arquitectura propuesta, alternativas descartadas, compatibilidad hacia atrás y alineación con refactorizaciones futuras.
3. Archivos de historias de usuario numerados secuencialmente (`001-titulo-corto.md`, `002-titulo-corto.md`, etc.) que dividan el trabajo en entregables pequeños, verificables e independientes.

## 2. Plantilla obligatoria de historias de usuario

Cada archivo numerado (`001-...md`, `002-...md`, ...) debe seguir exactamente esta plantilla:

```markdown
como: <actor>
quiero: <intención>
para: <objetivo>

## contexto

<contexto de la tarea previo>

## enlases de interés

<lista de enlases con información de interés que sea relevante para la tarea>

## criterios de aceptación 

<lista de criterios de aceptación a cumplir en la tarea>

## potenciales riesgos

<sección opcional donde se listan riesgos>

## extras 

<sección opcional con más información>

-----------

<sección libre para ir colocando notas de avances, comentarios e información relebante de la tarea. indica los archivos que se van modificando y los cambios realizados>

-------

estado: <estado actual de la tarea: backlog, to do, in progress, blocked, done>
```

## 3. Reglas de calidad técnica

1. Pensar siempre en el mantenimiento a largo plazo: evitar hardcodeo, no agrandar antipatrones existentes y construir las nuevas funcionalidades sobre piezas reutilizables y modulares.
2. Comentar clases y funciones explicando qué hacen, cuál es su propósito y por qué se eligió una construcción técnica particular (incluyendo referencias si fue necesaria investigación).
3. Mantener el núcleo de lógica pura en `src/core/` sin dependencias de Windows ni BWAPI siempre que sea posible, para garantizar compilación y pruebas unitarias portables.
4. Respetar la accesibilidad: mensajes claros para lector de pantalla, nunca dejar al usuario atrapado en un modo de teclado, y mantener sincronizados los archivos de idioma (`lang/*.lang`).

## 4. Verificación obligatoria antes de cerrar una iniciativa

1. Pruebas unitarias y pruebas de integración realizables ejecutadas y pasando (`cmake -S . -B build-tests -DBLINDCRAFT_TESTS_ONLY=ON && cmake --build build-tests && ctest --test-dir build-tests --output-on-failure`).
2. Compilación con advertencias estrictas / linting (por ejemplo `-Wall -Wextra` en `g++` y `clang++`, y verificación de sintaxis con `i686-w64-mingw32-g++` para módulos de plataforma Windows cuando aplique).
3. Doble chequeo mediante un subagente revisor independiente que audite el diff, los tests, los casos borde y la coherencia con los criterios de aceptación.
4. Si la revisión detecta fallos o mejoras necesarias, registrar la reiteración como una nueva historia numerada (por ejemplo `007-correcciones-revision.md`), resolverla y volver a validar.
5. Actualizar el campo `estado:` y la sección de notas/archivos modificados de cada historia de usuario conforme se avanza hasta llegar a `done`.
