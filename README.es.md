# Tourist Trophy PC · prototipo de recompilación

[English](README.md) · [Investigación](docs/research.md) · [Hoja de ruta](ROADMAP.md) · [Contribuir](CONTRIBUTING.md) · [Licencia](LICENSE.md)

## Prueba sin archivos del juego

Desde la raíz, ejecuta en PowerShell 7:

    ./tools/fliptrace/Test-Flip.ps1
    ./tools/fliptrace/Measure-Flip.ps1 tools/fliptrace/sample.txt 0 10

El ejemplo da 20 fotogramas de simulación por segundo aunque la pantalla indique 60 presentaciones por segundo. Solo la carpeta tools/fliptrace tiene licencia MIT. Los avances en el menú descritos en el informe corresponden a una compilación local separada.

## Prototipo público de arranque

**Estado experimental. Todavía no ejecuta el juego completo.** El lanzador verifica tu ISO, compila tramos del ELF y del interior de CORE.TT a x64, ejecuta las pruebas y analiza el arranque. No se distribuyen archivos del juego.

## Uso en Windows x64

1. Usa una imagen ISO obtenida legalmente de tu propio disco. Solo se ha validado una imagen PAL SCES-53372 1.00. Una copia distinta, incluso legítima, puede tener otro hash. La comprobación SHA-256 verifica los bytes, no la titularidad.
2. Usa Windows PowerShell 5.1 incluido en Windows. Instala Visual Studio 2022 Community con VC x64 en la ruta estándar, Clang, CMake 3.24+, Ninja y 7-Zip. Los ejecutables clang++, cmake, ninja y 7z deben estar en PATH.
3. Descarga TTLauncher-win64.zip de Releases y extrae todo el contenido. Abre TTLauncher.exe y elige tu ISO. Si usas el repositorio fuente, abre Launcher.cmd y pega la ruta completa de la ISO, o ejecuta `.\Launcher.cmd "D:\Juegos\Tourist Trophy.iso"`.
4. Comprueba que CTest indique 4/4 y aparezcan tres referencias a core.tt. Los archivos extraídos y generados permanecen en build. No distribuyas esa carpeta.

[Primer hito](docs/viabilidad.md) · [Análisis de arranque](docs/arranque.md)

[Procesamiento de CORE.TT y límites del arranque](docs/core.md)
