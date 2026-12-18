# Tourist Trophy PC · prototipo de recompilación

**Estado experimental. Todavía no ejecuta el juego completo.** El lanzador verifica tu ISO, compila tramos del ELF y del interior de CORE.TT a x64, ejecuta las pruebas y analiza el arranque. No se distribuyen archivos del juego.

## Uso en Windows x64

1. Usa una imagen ISO obtenida legalmente de tu propio disco. Solo se ha validado una imagen PAL SCES-53372 1.00. Una copia distinta, incluso legítima, puede tener otro hash. La comprobación SHA-256 verifica los bytes, no la titularidad.
2. Usa Windows PowerShell 5.1 incluido en Windows. Instala Visual Studio 2022 Community con VC x64 en la ruta estándar, Clang, CMake 3.24+, Ninja y 7-Zip. Los ejecutables clang++, cmake, ninja y 7z deben estar en PATH.
3. Descarga TTLauncher-win64.zip de Releases y extrae todo el contenido. Abre TTLauncher.exe y elige tu ISO. Si usas el repositorio fuente, abre Launcher.cmd y pega la ruta completa de la ISO, o ejecuta `.\Launcher.cmd "D:\Juegos\Tourist Trophy.iso"`.
4. Comprueba que CTest indique 3/3 y aparezcan tres referencias a core.tt. Los archivos extraídos y generados permanecen en build. No distribuyas esa carpeta.

[Primer hito](docs/viabilidad.md) · [Análisis de arranque](docs/arranque.md)

[Procesamiento de CORE.TT y límites del arranque](docs/core.md)
