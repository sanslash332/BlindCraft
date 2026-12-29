como: desarrollador de BlindCraft
quiero: migrar las pruebas de síntesis y cálculo sonoro del núcleo a sus archivos dedicados y abrir la carpeta tests/audio para el dominio de reproducción de audio
para: mantener separadas las pruebas de DSP/matemáticas sonoras y preparar la cobertura del motor src/audio

## contexto

En `tests/test_core.cpp` existen 4 bloques de pruebas ligados a sonido (`testWav`, `testSonify`, `testMoveSound`, `testUnitSounds`) que prueban módulos de `src/core/`, mientras que `src/audio/Audio.cpp` todavía no cuenta con carpeta ni pruebas propias en `tests/audio/`.

## enlases de interés

- tests/test_core.cpp
- src/core/Wav.h, src/core/Sonify.h, src/core/MoveSound.h, src/core/UnitSounds.h
- src/audio/Audio.h y src/audio/Audio.cpp

## criterios de aceptación 

- Se migran las pruebas de los módulos de sonido de `src/core/` a archivos individuales en `tests/core/`:
  - `tests/core/test_wav.cpp` (`Wav`)
  - `tests/core/test_sonify.cpp` (`Sonify`)
  - `tests/core/test_move_sound.cpp` (`MoveSound`)
  - `tests/core/test_unit_sounds.cpp` (`UnitSounds`)
- Se retiran esas 4 funciones de `tests/test_core.cpp`.
- Se crea la carpeta `tests/audio/` con pruebas iniciales sobre lógica verificable de `src/audio/` (por ejemplo límites de volumen, paneo o utilidades puras extraíbles sin hardware de audio; o pruebas condicionales en build completo con miniaudio cuando aplique), documentando claramente en `tests/CMakeLists.txt` qué pruebas corren en `BLINDCRAFT_TESTS_ONLY=ON` y cuáles en build completo.
- Todos los tests de audio y núcleo compilan con 0 advertencias y pasan en CTest.

## potenciales riesgos

- `src/audio/Audio.cpp` depende de `miniaudio` y dispositivos de salida reales; cualquier prueba que corra en CI/Linux sin tarjeta de sonido debe evitar inicializar hardware real o probar únicamente lógica pura/sin dispositivo.

## extras 

Si en una refactorización posterior los módulos `Wav`, `Sonify`, `MoveSound` y `UnitSounds` se movieran de `src/core/` a `src/audio/`, sus archivos `test_*.cpp` podrán moverse en bloque a `tests/audio/` sin cambiar una línea de lógica.

-----------

Pendiente de inicio.

-------

estado: backlog