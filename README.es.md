# Tourist Trophy PC · PAL SCES-533.72

[English](README.md) · [Compilación](BUILD.md) · [Arquitectura](ARCHITECTURE.md) · [Guía del jugador](PORT-PC.md) · [Progreso](PROGRESS.md) · [Licencia](LICENSE.md)

Port experimental para Windows x64. El recompilador estático transforma rutinas R5900 de PS2 en C++20 durante la compilación local. El ejecutable carga los recursos de tu propia ISO PAL. **Aún falta demostrar que se puede completar la partida.** La prioridad es terminar todos los modos en español.

## Estado comprobado el 27 de diciembre de 2026

| Área | Resultado |
| --- | --- |
| Menús | Menús y creación de perfiles en español, francés, alemán, inglés e italiano. Tarjeta virtual con guardado y recarga en español. |
| Autoescuela | Plata en Novato 1 y 2. El ejecutable recargó ambas medallas y llegó a 33 km/h en Novato 3 con la Suzuki Skywave. Quedó en la vuelta 1/3. |
| Modos | Aceleración, freno y giro analógico en Tsukuba. Rival, fracaso y reintento en Desafío. Pruebas parciales en 15 circuitos de Arcade. |
| Mando y rendimiento | Pruebas de conducción mediante guion. XInput detectado, pendiente verificar conducción física completa. En pista se han medido unos 7–12 campos/s. Quedan fallos de imagen, vídeo y sonido. |

## Compilar y ejecutar

Usa Windows x64, PowerShell 7, Visual Studio 2022 Community con herramientas C++ x64, clang++, CMake 3.24 o posterior, Ninja y 7-Zip. Añade las herramientas de consola al PATH. Se ha probado la revisión PAL SCES-533.72 1.00. Cierra coretest antes de compilar. Desde la raíz del proyecto ejecuta lo siguiente con la ruta de tu copia.

```powershell
$env:TT_DISC = 'D:\Juegos\Tourist Trophy.iso'
./dev.ps1 setup
./dev.ps1 build
ctest --test-dir build -R 'pal_services|catalog_ops|pal_blocks|core_entry' --output-on-failure
& './Tourist Trophy.exe' --iso $env:TT_DISC
```

El repositorio incluye fuentes, listas de direcciones y pruebas. Mantén en local las imágenes de disco, archivos extraídos, traducciones generadas, ejecutables, partidas, capturas y bases de análisis. El lanzador de versiones anteriores corresponde a las primeras pruebas de arranque.

## Qué queda

Hay 244.047 entradas indexadas. De 1.120.713 palabras no nulas del texto de CORE quedan 144 sin marcar, 86 posibles identificadores tras BREAK y 58 palabras de caché. Permanecen 89 puntos BREAK con parada diagnóstica, dos servicios de caché y nueve candidatos fuera del segmento principal. Estas cifras no indican el porcentaje jugable.

Pasaron las cuatro pruebas seleccionadas, incluidas 1.056 comprobaciones de memoria y cadenas. En Novato 3 cambiaron tres de quince capturas tras empezar a girar. Consulta [CONTINUAR.md](CONTINUAR.md) para reproducir la prueba y la [hoja de ruta](ROADMAP.md) para ver los objetivos pendientes.

## Prueba sin disco

Ejecuta `./tools/fliptrace/Test-Flip.ps1` para las once comprobaciones sintéticas de [Fliptrace](tools/fliptrace/README.md). El ejemplo distingue 20 avances de simulación por segundo de 60 presentaciones por segundo. Solo Fliptrace tiene licencia MIT según [LICENSE.md](LICENSE.md).
