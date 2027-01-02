# Compilar y comprobar

## 72b · compilación desde los fuentes

En una consola x64 de Visual Studio 2022 con PowerShell 7, LLVM, CMake, Ninja, 7-Zip y el SDK de Windows con `dxc.exe`, comprueba que no haya otro `coretest`. Desde la raíz, las dos pruebas siguientes usan datos sintéticos y funcionan sin disco.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
cmake --build build --target pal_wide_test spu_retrigger_test pal_road_shader
ctest --test-dir build -R "pal_wide_output|spu_retrigger" --output-on-failure
```

Para compilar el juego, configura `TT_DISC` antes de ejecutar CMake o coloca tu propia imagen PAL como `Tourist Trophy TRRS.iso` en la raíz. Mantén `TT_DISC` al jugar desde PAL-Preview si el lanzador no localiza el disco.

```powershell
cmake --build build --target play_pal_preview
./tools/build_launcher.ps1 -Directory build/PAL-Preview
$env:TT_DISC=(Get-Item -LiteralPath 'Tourist Trophy TRRS.iso').FullName
& './build/PAL-Preview/Jugar.exe'
```

Usa el ejecutable predeterminado si solo compilaste una variante. Los comandos de versiones anteriores pueden depender de perfiles y cachés privados. Las pruebas de campaña requieren capturas locales de Novato 5 y 6 y un `coretest` actualizado. La verificación en copia limpia cubrió las dos pruebas sintéticas y el shader. La compilación local del juego reutilizó objetos previos.

## Build independiente Ultra67

Comprobar que no hay coretest activo. Regenerar el shader con `./tools/build_road.ps1 -Output (Join-Path $PWD 'build/pal_road_dxil.h')`. Usar las instrucciones de la 66 con gfx67 en los comandos de entrenamiento, compilación y verificación. Usa objetos sin cambios de gfx66 y perfil propio de 19 escenas. Con carpetas nuevas ejecutar desde la raíz `./build/gfx67/package.ps1` para CTest, copias de configuración y guardados de Ultra66, lanzador y comprobaciones --check. Conservar la entrega existente.

## Build independiente Ultra66

Comprobar que no hay coretest activo antes de compilar. Desde la raíz ejecutar `./tools/build_road.ps1 -Output (Join-Path $PWD 'build/pal_road_dxil.h')`. Con vcvars64, Ninja y LLVM configurados ejecutar desde build `python3.12 gfx66/build.py train`, desde la raíz `python3.12 build/gfx66/train.py` y desde build `python3.12 gfx66/build.py release play_pal_preview graphics_test ipu_test video_test pss_audio_test` y repetir con compat. Requiere salidas nuevas y objetos no modificados de gfx65. Conservar el perfil de 19 escenas para repetir con prefijos release y compat.

Desde la raíz, `./build/gfx66/package.ps1` prepara una carpeta nueva Ultra66 con copias de configuración y guardados de Ultra65. No ejecutar sobre la entrega existente. Los ejecutables de prueba y de juego usan el shader compilado en la biblioteca de cada variante. Verificar con `python3.12 build/gfx66/private.py release` y `python3.12 build/gfx66/verify.py release otra_prueba`, repetir con compat y otro nombre de salida.

## Build independiente Ultra65

Comprobar que no hay coretest activo. Regenerar el shader desde la raíz con `./tools/build_road.ps1 -Output (Join-Path $PWD 'build/pal_road_dxil.h')`. Desde build con vcvars64, LLVM y Ninja configurados ejecutar `python3.12 gfx65/build.py train`. Desde la raíz generar el perfil con `python3.12 build/gfx65/train.py` en 19 escenas. Desde build ejecutar `python3.12 gfx65/build.py release play_pal_preview graphics_test ipu_test video_test pss_audio_test` y repetir con compat. Requiere directorios de salida nuevos y los objetos sin cambios de gfx64/release y gfx64/compat. Para repetir con el perfil existente usar nombres de carpeta nuevos de prefijo release y compat.

En build/gfx65/Ultra65 se incluyen ambas variantes, Graphics.ini, PAL-Saves y Jugar HD.cmd de la 64. Generar el lanzador desde la raíz con `./tools/build_launcher.ps1 -Directory build/gfx65/Ultra65`. Para comparar imágenes usar `python3.12 build/gfx65/verify.py release otra_prueba` y `python3.12 build/gfx65/verify.py compat otra_portable` con carpetas nuevas.

## Build independiente Ultra64

Comprobar que no hay coretest activo. Con vcvars64, Ninja y LLVM configurados y el shader sin cambios de la 63, ejecutar desde build `python3.12 gfx64/build.py train`. Desde la raíz generar el perfil de 19 escenas con `python3.12 build/gfx64/train.py`. Desde build ejecutar `python3.12 gfx64/build.py release play_pal_preview graphics_test ipu_test video_test pss_audio_test` y repetir con compat. Requiere directorios de destino nuevos y objetos sin cambios de gfx63/release3 y gfx63/compat3. Se puede reutilizar el perfil existente con otros nombres de salida de prefijo release y compat.

En build/gfx64/Ultra64 colocar ambos ejecutables con Graphics.ini, PAL-Saves y Jugar HD.cmd de la 63. Desde la raíz generar el lanzador con `./tools/build_launcher.ps1 -Directory build/gfx64/Ultra64`. Para comparar imágenes usar `python3.12 build/gfx64/verify.py release otra_prueba` y `python3.12 build/gfx64/verify.py compat otra_portable` con carpetas nuevas.

## Build independiente Ultra63

El paquete final usa release3 y compat3. Usar esos prefijos con una carpeta nueva si se repite la compilación. Los primeros binarios release y compat de la 63 quedaron descartados por una diferencia en la intro. Las carpetas de comprobación válidas son verified3 y portable3.

Comprobar que no hay coretest activo antes de compilar. Desde la raíz generar el nuevo shader con `./tools/build_road.ps1 -Output (Join-Path $PWD 'build/pal_road_dxil.h')`. Desde build, con vcvars64, Ninja y LLVM configurados, ejecutar `python3.12 gfx63/build.py release3 play_pal_preview graphics_test ipu_test video_test pss_audio_test` y repetir con compat3. Requiere directorios de destino nuevos, objetos de gfx62/release y gfx62/compat y el perfil gfx63/scene.profdata generado con `python3.12 gfx63/build.py train` desde build y `python3.12 build/gfx63/train.py` desde la raíz en 19 escenas. Para repetir, usar otros nombres con prefijo release o compat. Conservar ambos ejecutables en build/gfx63/Ultra63 y generar el lanzador desde la raíz con `./tools/build_launcher.ps1 -Directory build/gfx63/Ultra63`. Se mantienen Graphics.ini, PAL-Saves y Jugar HD.cmd de la 62.

Para las pruebas desde la raíz, `python3.12 build/gfx63/verify.py release3 otra_prueba` y `python3.12 build/gfx63/verify.py compat3 otra_portable` comparan con la 62. Usar carpetas de destino nuevas. Con TT_REPLAY_HD, TT_SCENE_HD, TT_GRID_GPU y TT_SAMPLE_GEOMETRY a 1 se puede usar TT_VERIFY_PRIVATE=1 para comprobar la ejecución diferida y TT_VERIFY_ROADS=1 por separado para comprobar cada lote. Quitar ambas variables antes de cronometrar.

## Build independiente Ultra62

Comprobar antes que no haya coretest activo. Desde la raíz generar el nuevo shader con `./tools/build_road.ps1 -Output (Join-Path $PWD 'build/pal_road_dxil.h')`. Desde build con vcvars64, Ninja y LLVM configurados ejecutar `python3.12 gfx62/build.py release play_pal_preview graphics_test ipu_test video_test pss_audio_test` y repetir con compat. Requiere directorios de destino nuevos, objetos sin cambios de gfx61/release y gfx61/compat y el perfil gfx59/scene.profdata. Para repetir usar otros nombres con prefijo release o compat. Conservar los dos ejecutables separados en build/gfx62/Ultra62 y compilar desde la raíz con `./tools/build_launcher.ps1 -Directory build/gfx62/Ultra62`. Se mantienen Graphics.ini, PAL-Saves y Jugar HD.cmd de la 61.

Desde la raíz, `python3.12 build/gfx62/verify.py release otra_prueba` y `python3.12 build/gfx62/verify.py compat otra_portable` comparan con la 61. Usar carpetas de destino nuevas. En frame_replay activar TT_REPLAY_HD, TT_SCENE_HD, TT_GRID_GPU, TT_SAMPLE_GEOMETRY y TT_VERIFY_PRIVATE a 1 para comparar las muestras completas por separado. Desactivar TT_VERIFY_PRIVATE antes de medir rendimiento.

## Build independiente Ultra61

Comprobar que no haya coretest activo. Desde la raíz generar el shader con `./tools/build_road.ps1 -Output (Join-Path $PWD 'build/pal_road_dxil.h')`. Desde build, con vcvars64, Ninja y LLVM configurados, ejecutar `python3.12 gfx61/build.py release play_pal_preview graphics_test ipu_test video_test pss_audio_test` y repetir con compat. Requiere directorios de salida nuevos, los objetos sin cambios de gfx60/release3 y compat3 y el perfil gfx59/scene.profdata. Usar nombres nuevos con prefijo release o compat para repetir.

Desde la raíz, el paquete build/gfx61/Ultra61 contiene los dos ejecutables, Graphics.ini con Ultra, Renderer=12, GpuGrid=GPU y Geometry=Auto, PAL-Saves, Jugar HD.cmd y el lanzador compilado con `./tools/build_launcher.ps1 -Directory build/gfx61/Ultra61`. Las verificaciones de capturas se repiten con `python3.12 build/gfx61/verify.py release otra_prueba` y `python3.12 build/gfx61/verify.py compat otra_portable`. Elegir nombres de salida nuevos.

## Paquete final Ultra60b

Tras generar release2 y compat2 como se indica debajo, ejecutar desde build `python3.12 gfx60/relink.py release3 play_pal_preview graphics_test ipu_test video_test pss_audio_test` y repetir con compat3. Se recompila gs_compute.cpp con la espera ajustada. Usar ambos ejecutables en build/gfx60/Ultra60b y ejecutar desde la raíz `./tools/build_launcher.ps1 -Directory build/gfx60/Ultra60b`.

## Build 60 · shader DXIL

El objetivo CMake pal_road_shader usa tools/build_road.ps1 y dxc.exe del SDK de Windows. Se verificó la configuración Ninja aislada en build/gfx60/cmakecheck, con resultado idéntico al de `./tools/build_road.ps1 -Output (Join-Path $PWD 'build/pal_road_dxil.h')`. El bytecode queda integrado en los ejecutables.

Compilación incremental local desde build con vcvars64 y LLVM. Ejecutar `python3.12 gfx60/incremental.py release2 play_pal_preview graphics_test ipu_test video_test pss_audio_test` y la variante compat2 usando destinos nuevos. Recompila gs_compute.cpp y frame_capture.cpp y vuelve a enlazar con los objetos sin cambios de la 59. Conserva su perfil para AVX2. La compatible usa SSE4.1. Desde la raíz `./tools/build_launcher.ps1 -Directory build/gfx60/Ultra60` recompila y comprueba el lanzador.

## Build 59

La carpeta independiente es build/gfx59/Ultra59. Se generó scene.profdata con 19 escenas y se enlazaron release y compat con gfx59/full.py. El ajuste final de la clave de caché recompila triangle.cpp y vuelve a enlazar con `python3.12 gfx59/final.py release2 play_pal_preview graphics_test ipu_test video_test pss_audio_test` desde build, después compat2. El script necesita los objetos previos y directorios de destino nuevos. El lanzador se compila aparte desde la raíz con `./tools/build_launcher.ps1 -Directory build/gfx59/Ultra59`. El paquete usa release2 y compat2.

## Lanzador de la build 58

Con los ejecutables y Graphics.ini ya colocados, ejecutar `./tools/build_launcher.ps1 -Directory build/gfx58/Ultra58`. El script compila src/Launcher.cs con el compilador de .NET Framework y comprueba la selección sin arrancar el juego. No modifica las partidas ni el fichero de ajustes.

La build local reutiliza el núcleo de gfx46 y los comandos Ninja. Desde build con vcvars64 y LLVM en PATH, `python3.12 gfx58/full.py release play_pal_preview graphics_test ipu_test video_test pss_audio_test` necesita la carpeta de destino libre y el perfil scene.profdata de 19 escenas. La variante compat prescinde del perfil. Desde la raíz, `python3.12 build/gfx58/verify.py release nueva_comparacion` crea un directorio nuevo y compara con gfx57.

Ejecutar desde la raíz en PowerShell 7 x64. Entorno comprobado con VS 2022 Community, Clang 23.1.4, CMake 4.5 y Ninja 1.13.2. Conservar la ISO original en la raíz o definir TT_DISC. No duplicar coretest.

    .\REANUDAR-TT.cmd --check
    .\REANUDAR-TT.cmd

El segundo comando prepara el entorno x64, compila Release y ejecuta la observación. Comprobar build/extend.log y build/trace.log, además del código de salida. La compilación de diagnóstico optimiza triangle.cpp para la CPU local. Ejecutar PROBAR-TSUKUBA.cmd para entregar el control a XInput tras las opciones o PROBAR-ARCADE.cmd para elegir la pista manualmente. Esc cierra.

En una consola de desarrollo x64, después de configurar el proyecto y con la traza anterior preservada, ejecutar las pruebas afectadas. CORE puede escribir registros.

    cmake --build build --target coretest probe
    ctest --test-dir build -R "pal_blocks|core_entry" --output-on-failure

## Análisis local

JDK 25 de Adoptium, Python 3.15 y SQLite integrado. Instalador con SHA-256 fijado para [Ghidra 12.2](https://github.com/NationalSecurityAgency/ghidra/releases/tag/Ghidra_12.2_build) y [Emotion Engine Reloaded 2.1.39](https://github.com/chaoticgd/ghidra-emotionengine-reloaded/releases/tag/v2.1.39). El proyecto existente está en build/ghidra/PAL.gpr. Cerrar Ghidra antes del modo headless. El script usa una unidad temporal porque Ghidra rechaza las comas de la ruta.

Solo para una instalación nueva, tras generar los binarios locales con REANUDAR-TT, ejecutar en orden

    .\tools\InstallAnalysis.ps1
    py tools/IndexPAL.py --verify
    .\tools\AnalyzePAL.ps1 -Image boot -Import
    .\tools\AnalyzePAL.ps1 -Image core -Import

Para consultas habituales

    .\tools\AnalyzePAL.ps1 -Address 4c1a44
    py tools/IndexPAL.py --addr 4c1a44 --limit 400
    .\tools\AnalyzePAL.ps1 -Image core

La primera consulta genera pseudocódigo si falta. La segunda solo consulta SQLite. La tercera actualiza el índice de entradas locales. Usar -Refresh tras cambios manuales en el proyecto. Se comprueban hashes de imagen y scripts. Si cambia CORE, importar la nueva imagen antes de consultar. Mantener el proyecto anterior. El índice separa boot y core, con tablas functions, refs, labels, blocks y vista calls.

## Ampliación del catálogo local de CORE

Para una compilación normal basta con `./dev.ps1 build`. El manifiesto local `src/recompiler/core_catalog.txt` se consume después de los grafos existentes. El ejecutable usa código estático. La exploración dinámica con `-Step` está limitada al motor de pruebas.

Para regenerar el manifiesto tras actualizar el análisis de Ghidra, cierra coretest y usa Python 3.11 o posterior desde la raíz.

    python tools/InventoryPal.py --seed
    ./dev.ps1 build
    python tools/InventoryPal.py
    python tools/IndexPAL.py --image core
    ctest --test-dir build -R "catalog_ops|pal_blocks|core_entry" --output-on-failure

El inventario comprueba el SHA-256 del CORE frente a FUNCTIONS.db antes de leer funciones y referencias. Para detectar métodos indirectos también examina secuencias de al menos tres registros de ocho bytes con ajuste de objeto cero y dos funciones distintas conocidas. La dirección que sigue al ajuste debe estar alineada a ocho bytes dentro del segmento de código. Este criterio deja fuera otras formas de llamada indirecta. Los candidatos solo intervienen cuando el programa original alcanza su dirección, después de resolver los servicios del port.

`build/catalog-issues.tsv` distingue excepciones BREAK, servicios del host, candidatos fuera del segmento de código y traducciones pendientes. La tabla `blocks` de FUNCTIONS.db cuenta inicios de bloques generados. La ejecución y las capturas siguen siendo necesarias para verificar los modos y el progreso.

## Referencia independiente

Con el port cerrado, tools/ReferencePAL.ps1 usa PCSX2 1.6.0 instalado en Program Files (x86), configuración y BIOS propias. Abre una instancia de referencia con tarjetas desactivadas y directorios aislados en .tt-local/reference. Tras cargar, ejecutar `py tools/IndexPAL.py --reference` para cotejar BOOT2, SHA-256 local, CRC esperado y entrada del ELF en el registro. Esta prueba solo cubre la identificación y el arranque.
