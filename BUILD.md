# Compilar y comprobar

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
