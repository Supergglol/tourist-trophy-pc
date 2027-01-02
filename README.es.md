# Tourist Trophy PC · PAL SCES-533.72

[English](README.md) · [Compilación](BUILD.md) · [Arquitectura](ARCHITECTURE.md) · [Guía del jugador](PORT-PC.md) · [Progreso](PROGRESS.md) · [Licencia](LICENSE.md)

Port experimental para Windows x64. El recompilador estático transforma rutinas R5900 de PS2 en C++20 durante la compilación local. El ejecutable carga los recursos de tu propia ISO PAL. **Aún falta demostrar que se puede completar la partida.** La prioridad es terminar todos los modos en español.

## Estado de desarrollo

**Build 72b · código experimental.** El lanzador guarda la opción 16:9. Ultra rendimiento escala 640×512 a 1920×1080 con filtro bicúbico. Siguen pendientes el renderizado 1080p nativo y los 60 fotogramas distintos por segundo. Esta actualización incluye fuentes, pruebas y documentación. Los instaladores anteriores pueden diferir.

[Resultados y límites de la 72b](docs/72b.md) · [Rendimiento medido](docs/performance-72.csv) · [Compilación local](BUILD.md)

[Resultados técnicos y límites de las pruebas](COMPATIBILITY.md) · [Plan de desarrollo](ROADMAP.md)
## Prueba para Windows x64

Busca **Tourist-Trophy-PAL-Setup.exe** en [Releases](https://github.com/Supergglol/tourist-trophy-pc/releases). El instalador experimental sin firma compila el port en tu equipo con tu propia ISO PAL SCES-533.72 v1.00. Reserva varios GB para las herramientas de C++. El asistente pide permiso antes de instalar dependencias con WinGet. Consulta la [guía de instalación](PORT-PC.md).

## Estado de las pruebas locales

| Área | Resultado |
| --- | --- |
| Menús | Menús y creación de perfiles en español, francés, alemán, inglés e italiano. Tarjeta virtual con guardado y recarga en español. |
| Autoescuela | Se recuperaron medallas de Novato 1–4 tras volver a cargar la tarjeta virtual. Queda por verificar el resto de la escuela. |
| Garaje en español | El guion seleccionó los nueve iconos. Estado mostró dos vistas distintas. En el perfil de prueba se veía una plata y una moto. |
| Modos | Aceleración, freno y giro analógico en Tsukuba. Rival, fracaso y reintento en Desafío. |
| Arcade en español | Los guiones cargaron **45 combinaciones distintas de circuito y moto** en 31 circuitos con 26 motos de cinco grupos de cilindrada. En Hong Kong se observó movimiento y un choque contra la barrera. Falta verificar vueltas y carreras completas. |
| Mando y rendimiento | Conducción por guion en la 72 sin presentación en ventana. Tsukuba 25,03 FPS y Fuji 21,51 FPS. Quedan por validar el mando físico, la imagen y el sonido. |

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

El proyecto no distribuye el código generado del juego. El recompilador lo genera en local a partir de tu imagen de disco.

## Progresión en español y verificación

La prueba posterior de Novato 6 llegó a la pista y a la pantalla de fracaso. Sigue pendiente verificar la medalla.

Para revisar las trazas y capturas locales, ejecuta `./tools/Measure-ArcadeCoverage.ps1`. Cada combinación de circuito y moto seleccionada cuenta una sola vez, aunque varias posiciones del selector carguen el mismo modelo. Para ver Estado con una copia privada de una partida, ejecuta `./tools/Test-PalGarageMenus.ps1 -Estado -Pages 6 -SavedCard RUTA_A_LA_TARJETA`. Las seis capturas mostraron dos vistas distintas.

## Comprobaciones anteriores del 27 de diciembre de 2026

Hay 244.047 entradas indexadas. De 1.120.713 palabras no nulas del texto de CORE quedan 144 sin marcar, 86 posibles identificadores tras BREAK y 58 palabras de caché. Permanecen 89 puntos BREAK con parada diagnóstica, dos servicios de caché y nueve candidatos fuera del segmento principal. Estas cifras no indican el porcentaje jugable.

Pasaron las cuatro pruebas seleccionadas, incluidas 1.056 comprobaciones de memoria y cadenas. En Novato 3 cambiaron tres de quince capturas tras empezar a girar. Consulta [CONTINUAR.md](CONTINUAR.md) para reproducir la prueba y la [hoja de ruta](ROADMAP.md) para ver los objetivos pendientes.

## Prueba sin disco

Ejecuta `./tools/fliptrace/Test-Flip.ps1` para las once comprobaciones sintéticas de [Fliptrace](tools/fliptrace/README.md). El ejemplo distingue 20 avances de simulación por segundo de 60 presentaciones por segundo. Solo Fliptrace tiene licencia MIT según [LICENSE.md](LICENSE.md).
