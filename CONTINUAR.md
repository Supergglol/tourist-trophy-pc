# Relevo vigente · carrera PAL

## 72b · estado de la rama

Desde una copia del índice sin disco se ejecutaron los comandos de [BUILD.md](BUILD.md). Pasaron pal_wide_output y spu_retrigger, y se generó el shader DXIL. Sigue pendiente recompilar el juego completo desde cero y medir la ventana 72b. Conservar las partidas fuera de Git. [Resultados y tareas pendientes](docs/72b.md).

## 72b / objetivo 16:9 1920x1080 60 FPS

Usar [Wide72b](build/ee72/Wide72b/Jugar.exe). No sobrescribir tarjetas. Antes de compilar comprobar Get-Process coretest,clang*,ninja,ctest,lld* -ErrorAction Ignore. Bajo vcvars64 en build, python3.12 ee72/make.py release y compat por separado. ee72/wide.py solo recompila play_pal y probe sobre los objetos 72. Desde raiz ./build/ee72/wide.ps1 solo para destino nuevo. ./build/ee72/reportb/test.ps1 OK. En build con vcvars64, cl /std:c++20 /EHsc /O2 /Foee72/wide.obj /Feee72/wide.exe ../tests/pal_wide.cpp y ee72/wide.exe track-fps/97ced1339f05b3ad/1/PAL-Logs/desktop-2679.bmp. draw.cpp es una copia de drawPal para ensayo GDI, regenerar si cambia. Pruebas OK.

./tools/Test-PalCampaignFast.ps1 -Full OK tras recompilar coretest con ee72/core.py incremental para tests, reutilizando objetos EE existentes. python3.12 build/ee72/compare.py compara Ultra72 previa al cambio de presentacion, con python3.12 tools/Test-PalTrackFps.py --source build/ee72/Ultra72 --reference build/track-fps/37de13a1d67349bf 1 0. Fuji 21,51 y Tsukuba 25,03. No medir el filtro con --route-test y TT_DESKTOP_FRAMES porque omite la ventana. Siguiente paso medir pal-present.log y pal-timing.log interactivos, confirmar modo panoramico del juego y proyeccion, perfilar GS y EE antes de plantear cadencia 60 sin acelerar PAL. En campania sigue pendiente el trabajador 15 y confirmar premio tras victoria y recarga por ruta normal.

## 71 · relevo de rendimiento

Usar [Jugar.exe](build/ee71/Ultra71/Jugar.exe) en Ultra rendimiento, F9 para ver presentaciones. Registros en PAL-Logs. La tarjeta de la 71 es copia de la 70B. No sobrescribirla al recompilar.

Antes de compilar comprobar que no haya coretest, clang, ninja ni ctest. En build bajo vcvars64 ejecutar `python3.12 ee71/make.py release` y `python3.12 ee71/make.py compat`. El script incremental reutiliza objetos locales de gfx46, gfx67, ee68 y el despachador de ee70/ram2. El script de empaquetado ee71/package.ps1 solo sirve para crear una carpeta nueva. Desde raíz `python3.12 tools/Test-PalTrackFps.py --source build/ee71/Ultra71 --reference build/track-fps/37de13a1d67349bf 1 0` y el mismo comando con `--sync-gs 0 1` en lugar de los dos índices finales. Para repetir sin caché usar otro número de --trial. Comprobar el mensaje PAL GS FIFO active solo en paralelo. `python3.12 build/ee71/compare.py` analiza ambas pasadas originales. Para las repeticiones aisladas activar TT_NATIVE_FAST=1 y TT_FIFO_REPLAY=1 y ejecutar frame_replay.exe de ee71/release o ee71/compat con build/ee70/fuji2645.bin, build/contra-baseline.bin y build/motegi3300.bin, un BMP de salida y 8 repeticiones. No usar fuji-gas.bin.

Control sin cola → con cola. Tsukuba 19,72 → 25,95 FPS, Fuji 18,26 → 21,23 FPS en conducción por guion. Imágenes y pasos coincidentes. Pendiente llegar a 33,33 ms en todos los campos. Medir esperas del productor al llenar la cola y en las barreras de lectura antes de cambiar el tamaño de lote. Repetir en otros desplazamientos del selector y contrastar con ultima-partida.txt de juego manual. No atribuir el tiempo de VIF del productor al coste completo del GS.

## 70 · control de 30 FPS por circuito

Desde raíz, `python3.12 tools/Test-PalTrackFps.py --require-30 1 0` revisa Fuji y Tsukuba. Devuelve 2 si existen intervalos por debajo del objetivo. Para probar otros desplazamientos usar índices del selector, sin índices se recorre hasta volver al primer identificador de circuito o alcanzar el límite de seguridad. Las variantes con igual recurso deben confirmarse aparte. El guion guarda resultados por hash del ejecutable y reutiliza pruebas terminadas. No ejecutar dos barridos del mismo hash simultáneamente. Registro vigente con TT_TEST_STEER=16000, TT_TEST_STEER_AT=2496 y acelerador. La prueba anterior sin valor de eje no verificaba giro.

`python3.12 tools/Test-PalTrackFps.py --source build/ee70/ram2/release --reference build/track-fps/37de13a1d67349bf --require-30 1 0` compara las imágenes y el contador de pasos con la 70. Para recompilar el prototipo local, comprobar antes que no estén activos coretest, clang, ninja ni ctest. En build con vcvars64 ejecutar `python3.12 ee70/ram2/generate.py` y `python3.12 ee70/ram2/make.py release`. El despachador usa las trazas locales del campo 2250 y pal-pc.log. La captura build/ee70/fuji2645.bin es del control SIN giro y sirve para las comparativas gráficas aisladas de vu/bench.py y join/bench.py.

Resultado de 8505 bloques, Fuji 17,42 y Tsukuba 20,20 FPS. Pendiente reducir tiempo del GS principal y ejecución EE. Siguiente paso, aislar en un mismo proceso el coste del campo EE frente a VIF con entradas repetibles, medir sin compilación concurrente y repetir los recorridos antes de promover candidatos. La 70 sigue disponible en Ultra70. No publicar extracciones ni código generado.

Prueba independiente en build/ee70/Prueba70B/Jugar.exe. Lanzador y ejecutable AVX2 comprobados con --check. El lanzador y los registros identifican la familia 70. El ejecutable compatible es el anterior SSE4.1 de la 70. Tarjeta duplicada sin sincronización.

## 70 · entrega para prueba manual

Abrir [Jugar.exe](build/ee70/Ultra70/Jugar.exe) en Ultra rendimiento, 640 × 512. Copia de la tarjeta de la 69. F9 muestra FPS de presentación. Si falla, revisar PAL-Logs/ultimo-fallo.log y prueba-visual.log o partida-anterior.log si volvió a arrancar. Para cuelgues mirar hora y último flip en pal-timing.log y pal-present.log. La carpeta fast/fault y otras copias de laboratorio contienen fallos provocados, no confundir con Ultra70.

Tras descartar coretest, ninja y clang activos, desde build en MSVC x64 usar `python3.12 ee70/make30.py release` y `python3.12 ee70/make30.py compat` con los objetos locales de gfx46, gfx67 y ee68. Desde la raíz `./build/ee70/fast/package.ps1` actualiza solo los binarios y el lanzador en Ultra70. `./build/ee70/check30.ps1` repite en una copia el error por límite 100 y Tsukuba ES por guion hasta 2775. `python3.12 build/ee70/metrics.py fast/bench` y `python3.12 build/ee70/fast/compare.py fast/bench` verifican la medición de entrega. Resultado 30,06 FPS medios en 2517–2750, p95 37,67 ms, 618567808 pasos y 10/10 imágenes exactas frente a ee70/final. Sin ventana ni mando. No confundir con 30 estables. Medir más circuitos y picos en 2250, separar procesamiento VIF y tiempo de los bloques EE antes de tocar el ritmo PAL.

`./dev.ps1 core-only` y `./tools/Test-PalCampaignFast.ps1 -Full` pasaron con cuatro sesiones en 7240 ms, 18 432 casos de licencias y perfiles idénticos. En campaña, 0x111614 → 0x11165c y 0x2fa450 para desafíos, 0x2fdee0 para garaje, 0x2639e0 y 0x263cc8 para las series. La prueba de 0x263a40 se detiene antes de 0x2f3058 por necesitar el trabajador 15 en 0x4fde94. Para 0x304410 → 0x3044c0 → 0x304410 construir destino nuevo con 0x304128. Siguiente paso pendiente de campaña, validar premio y clasificación al ganar por la vía normal y recargar la tarjeta. Sin pruebas de completabilidad total.

### 70 · último pase de Fuji y diagnóstico de escritorio

Desde raíz, `./build/ee70/route.ps1 -Label fuji2` y `python3.12 build/ee70/fuji.py fuji2` repiten la ruta de fuji. Resultado anterior 16,01 FPS en 188 intervalos y 642691250 pasos al flip 2750. No usar fuji-gas.bin como referencia exacta sin recapturar. Los prototipos de build/ee70/bands, spin y edges no se integraron. Próximo paso, registrar el mismo tramo actual con TT_RECORD_FRAME y TT_FRAME_PATH, verificarlo contra la propia 70 y separar tiempos de VIF, CPU y presentación con el equipo libre. Contrastar con ultima-partida.txt del jugador.

Sin coretest activo, `./build/ee70/report/test.ps1` compila en una copia y prueba PalReport.cs con fallo controlado real y muestras sintéticas. Resultado OK, informe de incidencia conservado. Jugar.exe --check en Ultra70 devolvió 0. Al salir del juego iniciado desde el lanzador, el proceso del lanzador escribe PAL-Logs/ultima-partida.txt y, ante código no nulo o nueva excepción, ultima-incidencia.txt. Un cierre forzado de ambos procesos puede impedir el resumen. No abrir una sesión de prueba sobre la tarjeta del jugador.

## 69 · prioridad de comprensión y progreso, sin optimizar

**Para comprobar cambios en segundos** usar `./tools/Test-PalExamFast.ps1` con coretest vigente. Pasa 18432 combinaciones binarias en cada uno de dos estados en 2,73 s. `./tools/Test-PalExamFast.ps1 -Full` pasó en 8,10 s con ambos despachos, 1280 vectores de predicados y revisión de evidencias guardadas. Si cambia el núcleo, antes de compilar comprobar que no haya coretest ni ninja activos y ejecutar `./dev.ps1 core-only`. La prueba rápida no abre la ISO ni modifica la tarjeta. Para cambios de interfaz o integración repetir `./tools/Test-PalDebugExam.ps1 -Control` y `./tools/Test-PalDebugExam.ps1`. Control verificado sin acceso con cuatro medallas, acceso debug con las cinco ausentes sustituidas solo durante la consulta. Los comandos de revisión con -ReviewRun comprueban resultados históricos sin jugar.

El siguiente paso es extender el método de estados en memoria a la concesión del premio y la actualización de la clasificación, manteniendo una prueba separada de guardado y recarga por la ruta normal. Los informes de 18432 casos se limitan a cinco condiciones de licencia. No prueban la obtención de medallas en pista ni las carreras.

Desde la raíz en pwsh 7 comprobar que no haya coretest ni ninja activos antes de compilar. [Lanzador 69](build/ee69/Ultra69/Jugar.exe) independiente, con copia del perfil de 68. Para volver a enlazar desde build con vcvars64, ejecutar `python3.12 ee69/make.py release` y `python3.12 ee69/make.py compat`. El script de empaquetado local presupone destino nuevo. Mantener intactos los perfiles personales.

1. `./tools/Test-PalDebugExam.ps1` usa el guardado histórico de N4 en otra carpeta, nueve consultas a 2fa620 y bronce transitorio solo en las cinco calificaciones ausentes. [Detalle](build/debug-exam-es-f2b3391a-ee16-4301-a276-75a93eb9668b-2540.bmp.png) y [pista](build/debug-exam-es-f2b3391a-ee16-4301-a276-75a93eb9668b-2900.bmp.png) de N10 confirmados. La tarjeta y su respaldo coinciden al final. No usar estos ensayos para acreditar medallas. El atajo está excluido de TT_DESKTOP.
2. `./tools/Invoke-PalMedalBatch.ps1 -ResumeVerified -Plan build/lesson6-69.csv -Execute` ya ejecutado. Fallo inicial de lectura de tarjeta antigua corregido. N6 terminó en retirada. `./tools/Test-PalSaveChain.ps1 -Lesson 6 -PreviousCard build/menu-es-e9f1f2c5-d2cb-4bfd-adc6-73ac7def7e56-card/PAL-slot1.ttmc -SaveRun menu-es-2463eda7-e6c4-48e3-adc9-000f38bdfab4 -ReloadRun desktop-reload-53f53b8c-89b0-44f9-93d3-c86e4a554c32` pasó en dos sesiones. Ver build/ee69/chain.json.
3. `python3.12 -B tools/TestPalNestedCalls.py` compara antes de invocar el destino. 84 casos en 65 entradas nuevas. Restan 1108 sin vector conforme en la unión de estos informes. No sumar esto a las coberturas de VU, IOP, SIF o renderizado. `./tools/Test-PalMatrix.ps1 -Current` pasó incluida la prueba de enlaces temporales de tarjeta con permisos del host.

Siguiente paso. Identificar con el original las comprobaciones de clase y premios tras N10. Aislar cada prueba de depuración y repetirla sin el atajo. Para la vía real quedan N5 a N10, clases posteriores, premios y carreras completas. Ninguna sesión nueva usó mando físico. No hay un desbloqueo universal ni evidencia de que se pueda completar al 100 %.

## Ocho JALR · comprobación de la 68

REA identificó el ejecutable x64 03e250d1. En la copia de Ultra68, --route-test ES con TT_TRACE_TRANSFERS=1, TT_SCENE_HD=0, acelerador por guion y giro desde 2496, Tsukuba alcanzó 2750 con 618567808 pasos. Sin mando físico ni vuelta completa. [Traza](build/jalr69/run/PAL-Logs/desktop-boot.log) con 31098 pares y sin Local step ni untranslated PC. Ninguna de las ocho fuentes en la traza ni en 354763 filas de 22 archivos .edges.tsv. Los dos argumentos de 2cbf60 y los dos handles de 32cac4 eran nulos, ocho pares de 337b10 distintos entre sí en la comparación.

[Prueba](tests/pal_jalr8.cpp) con los objetos de 68, ejecutar desde la raíz `./build/jalr69/run-tests.ps1` o tras configurar CMake `cmake --build build --target check_pal_jalr8`. [Resultado](build/jalr69/check.log). Se verificó el enlace incremental local. No se recompiló el juego. El test rechaza TT_TRACE_TRANSFERS para no contaminar los registros. CheckPalGuardSources, CheckPalCallbackWrites, CheckPalListAlias y CheckPalAllocationEdges pasan.

32cac4, 337b10 y 33c390 toman la tabla del objeto +5c, ajuste con signo en +8 y método en +c. Cinco handles publicados en skin-ram por sitio, con retornos de 541e70, 540440 y 53f5a0 y pila restaurada. Ensayos aislados, no contextos naturales de constructor. En 337b10 se inicia el caso positivo tras comparar iteradores. La comparación previa evita la llamada en 64 pruebas alineadas. 50d368 recibe el destino de [s3], distinto del selector de [s0+12]. El constructor 511aa4 instaló 511a18. Retorno correcto con selector de prueba −1, los 28 intervalos originales tienen selector nulo. 2cbf60, 489138, 5117d8 y 53ef68 pasan 4096 comprobaciones de operandos sin ejecutar destinos artificiales. No hay evidencia de un callback instalado en sus rutas examinadas.

No se descuentan sitios del inventario de destinos observados por ensayos condicionales. Falta observar llamadas naturales o demostrar que las guardias no se habilitan para todos los estados legales. Si se retoma, rastrear escrituras a los siete campos +54+12n, 5a81b8 y 57c60c, y reentrada de 337328. Mantener sin cambios los destinos dinámicos.

## Build 68 · entradas interiores EE

[Abrir Ultra68](build/ee68/Ultra68/Jugar.exe). REA confirmó CORE ccc1b57d. FUNCTIONS.db contiene 24529 funciones del texto principal con entrada ya generada. AuditPalWords.py deja 86 ordinales de importación sin marcar. No implica cobertura funcional completa.

Añadidas 222018, 4658d8, 47b6d0, 4ce768 y 4ce7a8 a src/recompiler/core_race.txt. Desde build ejecutar `./extend.exe core-local.bin core.inc ../src/recompiler/core_race.txt ee68/core_race.inc core_paths.inc core_extra.inc core_live.inc core_menu.inc`. Se conservan las 17637 entradas y se añaden cinco sin huecos. Usar ee68/make.py release y compat con vcvars64 y salidas nuevas. Enlace incremental con objetos de la 67. Desde la raíz ejecutar `./build/ee68/check.ps1` para comparar los cuerpos generados extraídos con la entrada ocho bytes antes, tras dos NOP. 20480 coincidencias. --route-test español TT_TEST_FLIPS=450 dio 56541500 pasos como en 67. Sin conducción ni mando físico.

Pendiente verificar destinos dinámicos de build/pal-indirect-remaining.tsv. Próximo paso, registrar receptor y destino en 32cac4, 337b10 y 33c390 en las rutas de interfaz. No asignar destinos por conjetura. Mantener separados los ordinales y las nueve reubicaciones fuera del texto.

## Build 67 · iluminación en GPU y profundidad parcial

[Abrir Ultra67](build/gfx67/Ultra67/Jugar.exe) · [Tsukuba](build/gfx67/check_routes.csv) · [Fuji](build/gfx67/final_comparison.csv) · [Render alternado](build/gfx67/repeat.csv) · [Posiciones](build/gfx67/lanes.txt).

Experimental. Mantener la 66 como referencia de carrera. Se perfilaron los primeros consumidores CPU en build/gfx67/tri.cpp. El sprite 0x15e de luz forzaba sincronización. Pasar luz y sombreado a DX12 solo desplazó la espera a una copia 0x11e. Se aislaron superficies externas, incluido PSMCT16 de textura, y se mantuvo el color en GPU cuando la geometría externa solo necesitaba probar Z. CPU procesa luz por parejas. Procedimientos en BUILD.md y ARCHITECTURE.md.

Desde la raíz, python3.12 con scripts de build/gfx67. verify.py release verified y drive_check.py compat portable (usar carpetas nuevas) coinciden con la 66 en 134 y 8 imágenes. private.py release y private.py compat TT_POOL=1 TT_GPU_LANES=2 coinciden con CPU en 66 y 16 muestras. Con TT_VERIFY_ROADS=1 y cuatro vías, 176 lotes correctos. CTest 4/4 por variante. --check correcto.

`python3.12 build/gfx67/repeat.py release` alterna 66 y 67 en cuatro escenas. Páginas por vía 408 → 321 y 343 → 270 en 2517 y 2600. En 2517 hay dos consumos Z separados por nuevas escrituras, las lecturas suben de dos a tres y la espera media de 11,43 a 13,93 ms. En 2600 las lecturas bajan de tres a dos. En 2700 y 2750 siguen en una. Render aislado mejora 2,5 %, 2,9 % y 4,3 % en 2517, 2600 y 2750, retrocede 1 % en 2700. La comparación de ab.py con cuatro, seis y ocho posiciones y TT_EARLY_ROADS=1000 no arroja ganador uniforme.

`./build/gfx67/routes.ps1` requiere carpetas nuevas. Para consultar resultados ejecutar check_routes.py y final_comparison.py de gfx67. Conducción con guion y sin vuelta completa ni mando físico. Coinciden los 12 BMP y los pasos en 2750. En 57 intervalos de Tsukuba 10,29 → 10,23 FPS y en 36 de Fuji 10,65 → 10,46 frente a registros de 66. En Fuji Auto cambia de seis a cuatro vías. Ningún intervalo llega a 20 ms. No se demuestra mejora global. El bloqueo sigue siendo la repetición de la rasterización en las vías CPU y la dependencia Z de los destinos auxiliares. Siguiente paso, tratar el destino 417 de paso 4 en GPU con sus pruebas de Z y medir el coste de lectura de la textura resultante frente a los dos consumos de profundidad.

## Build 66 · interpolación DX12 y listas de teselas

[Abrir Ultra66](build/gfx66/Ultra66/Jugar.exe) · [Tsukuba](build/gfx66/check_routes.csv) · [Fuji](build/gfx66/final_comparison.csv) · [Diagnóstico](build/gfx66/profile.csv) · [Render](build/gfx66/transfers.csv) · [Menús](build/gfx66/menus.csv).

Ultra conserva nueve posiciones y el selector quince. Se precalcula un inverso por triángulo DX12 y se corrigen los pesos con FMA en doble precisión. Filas conservadoras para triángulos grandes, cobertura final exacta por posición. Envíos al resolver dependencias, sin adelantar cada lote grande. Auto compara CPU y GPU4/6/8. Ver BUILD.md y ARCHITECTURE.md.

CTest 4/4 por variante. Lanzador y ejecutables pasan --check. Verificación contra 65 de 134/134 imágenes por variante, incluidas 48 consecutivas y 15 de menús por modo. Coinciden memoria y color en 66 muestras privadas AVX2 y 16 compatibles con un trabajador. 176 lotes adicionales con TT_VERIFY_ROADS sin diferencias. tiles.py comprueba cobertura de 450000 filas.

Desde la raíz, `./build/gfx66/routes.ps1` requiere carpetas de ruta nuevas. Para revisar registros usar python3.12 con check_routes.py y final_comparison.py de build/gfx66. Prueba de conducción con acelerador y giro por guion, sin mando físico ni vuelta completa. Resumen frente a los registros de 65, sin atribuir toda la diferencia a la optimización por la variación entre sesiones. Tsukuba 57 intervalos 9,85 → 10,29 FPS y Fuji 36 intervalos 9,42 → 10,65. Auto elige 4 y 6 posiciones GPU respectivamente. Coinciden los 12 BMP y los pasos a 2750. Ningún intervalo de conducción cumple los 20 ms.

Mediciones aisladas con python3.12 en build/gfx66 mediante bench.py release, menus.py y ab.py release,TT_ROAD_TIMES=1 seguido de profile.py desde la raíz. El diagnóstico suma tiempos de las cuatro vías por cuadro, incluida la primera iteración. Las esperas se solapan. En 24 repeticiones de cuatro escenas los despachos de una posición pasan de 662/678 a 384/505 en sesiones distintas. En 2517 el sombreado DX12 pasa de 19,56 ms en proto (ya sin envíos adelantados, shader anterior) a 11,21 ms en release. En bench alternado el render mejora un 7,1 %, 2,6 % y 6,8 % en 2517, 2700 y 2750 y empeora 0,5 % en 2600. Menús entre −2,8 % y +2,5 % de tiempo. No cae el número de lecturas. El recorte conservador en 2700 pasa de 113,25 a 114 páginas por vía. Siguiente paso, identificar el primer consumidor CPU de cada página de color y Z, limitar las descargas a las que necesita y medir los pases de sprites y el GS principal. Falta optimizar el selector y medir una vuelta completa.

## Build 65 · sombreado y teselas

[Abrir Ultra65](build/gfx65/Ultra65/Jugar.exe) · [Tsukuba](build/gfx65/check_routes.csv) · [Comparativa](build/gfx65/final_comparison.csv) · [Fuji consecutivo](build/gfx65/pair.csv) · [Render](build/gfx65/transfers.csv) · [Menús](build/gfx65/menus.csv).

Ultra DX12 mantiene las nueve posiciones. Se recortan filas de teselas y se agrupan referencias en orden. Se omite trabajo de color innecesario al evaluar alfa y se vectoriza la modulación constante AVX2. Ver ARCHITECTURE.md y BUILD.md. CTest 4/4 por variante. Contra la 64 coinciden 134/134 imágenes por variante, con menús y secuencias HD y Ultra. Coinciden 50000 filas sintéticas y 368 lotes de carretera.

Desde la raíz, `./build/gfx65/routes.ps1` reproduce las rutas con --route-test en carpetas nuevas (reservar antes los resultados existentes). Para revisar los registros ejecutar con python3.12 los scripts check_routes.py, final_comparison.py y pair.py de build/gfx65. Acelerador y giro por guion, sin mando físico ni vuelta completa. Coinciden las 12 capturas y los pasos en 2750. Tsukuba en 57 intervalos de conducción da 9,85 → 9,85 FPS. En los primeros 27 da 9,86 → 9,61. Fuji en 36 da 10,36 → 9,42 frente al registro anterior. En la repetición consecutiva da 8,46 → 8,12 FPS. Variación entre sesiones y regresión en Fuji.

Medición aislada con `python3.12 build/gfx65/bench.py release`, stages.py y menus.py. En menús 1760–2060 el tiempo de reproducción baja un 2,8–14,7 %, con retrocesos de hasta 0,48 ms en los ligeros. En carrera el render cambia entre −7,6 % y +21,5 % de tiempo según escena. Las lecturas por vía no bajan. Las nueve muestras aún cuestan 47–60 ms y el procesamiento de paquetes 15–21 ms frente a 20 ms para el cuadro completo. No sustituir la 64 como referencia. Conviene medir por lote la preparación CPU y el tiempo DX12 con marcas GPU, aislar 2700 y separar sombreado independiente de la posición de las operaciones que dependen de cobertura, textura, profundidad y mezcla.

[Auditoría aportada](build/gfx65/audit_fps.csv) · [HD frente a Ultra](build/gfx65/hd_compare.csv). La auditoría mide repeticiones aisladas en otra sesión. Para conducción se ejecutó `./build/gfx65/hd_routes.ps1` en copias con Mode=HD y TT_SCENE_HD=0. Revisar con `python3.12 build/gfx65/hd_compare.py`. Tsukuba HD 21,21 FPS (47,14 ms) y Fuji HD 19,68 (50,81 ms), mismos pasos. Ninguno de los 93 intervalos en cada modo cumple 20 ms. Prioridad para 66, medir tiempos por lote y distribución de posiciones antes de compartir listas conservadoras con prueba exacta por posición. Los 644/669 envíos de una posición del diagnóstico aportado miden frecuencia, no coste.

## Build 64 · geometría compartida

[Abrir Ultra64](build/gfx64/Ultra64/Jugar.exe) · [Tsukuba](build/gfx64/check_routes.csv) · [Comparativa](build/gfx64/final_comparison.csv) · [Tiempos de render](build/gfx64/transfers.csv) · [Menús](build/gfx64/menus.csv). Se mantienen Ultra, Geometry=Auto, Renderer=12, GpuGrid=GPU, UltraSelector=1 y las nueve posiciones. El plan común calcula una sola vez orientación, área, límites y coeficientes de aristas. En 2517 incluye 19785 triángulos. La cobertura, la preparación de teselas DX12 y el sombreado siguen dependiendo de la posición. Ver ARCHITECTURE.md y BUILD.md.

Desde la raíz, `python3.12 build/gfx64/raw.py` compara con el recorrido sin plan en cuatro escenas de carrera y tres de menú. Siete coincidencias en las imágenes base, 1080p y los datos sin procesar. CTest 4/4 por variante y --check de ambos ejecutables y el lanzador. Los 134 casos de verified y los 134 de portable igualaron la 63 en HD y Ultra, incluidas las secuencias consecutivas y los menús. TT_VERIFY_ROADS confirmó 368 lotes y TT_VERIFY_PRIVATE confirmó las 66 muestras DX12 AVX2, 17 SSE4.1 con un trabajador y 4 DX11.

`python3.12 build/gfx64/check_routes.py` compara Tsukuba en ventanas de 20 fotogramas. Las tres ventanas de carrera bajan de 10,27 a 9,85 FPS. En la 64 automática la calibración eligió CPU por 0,03 ms frente a seis posiciones GPU. `python3.12 build/gfx64/final_comparison.py` compara nueve intervalos por ventana. Tsukuba pasa de 10,21 a 9,86 y Fuji de 10,59 a 10,36, con cuatro posiciones aceleradas en Fuji. No hubo intervalos de 20 ms o menos en los 168 medidos incluyendo las demás ventanas. Doce imágenes idénticas y pasos a flip 2750 iguales, 618567808 y 642691250. Pruebas con acelerador y dirección por guion, sin mando físico ni vuelta completa. Las comparaciones de ruta usan los registros previos de la 63.

`python3.12 build/gfx64/bench.py release` alternó ambas versiones en la misma sesión. Con cuatro posiciones aceleradas, la suma de las medianas de render fue 299,02 ms en la 63 y 297,83 ms en la 64 (−0,4 %). En 2750 aumentó un 1,1 %. `python3.12 build/gfx64/menus.py` midió 102,62 frente a 105,49 ms en confirmación y 99,52 frente a 98,15 en parrilla. Son tiempos de repetición y no equivalen a FPS de juego.

Repetición con ejecutables consecutivos y Geometry=Auto en [pair.csv](build/gfx64/pair.csv), comando `python3.12 build/gfx64/pair.py`. En las ventanas de carrera de Tsukuba la 63 dio 8,59 FPS y la 64 dio 10,07. Ambas usaron cuatro posiciones GPU. La ventana 2250 retrocedió de 7,96 a 6,96 FPS con un máximo de 240,10 ms. La 63 varía mucho entre sesiones. No atribuir el cambio completo a la geometría. `python3.12 build/gfx64/mixed.py` verifica la prueba de seis posiciones forzadas, 9,94 FPS con las mismas imágenes y pasos. Se conserva Auto.

Bloqueo de 50 FPS. `python3.12 build/gfx64/stages.py` midió 45,96–55,95 ms solo para las muestras mixtas y otros 3,86–4,20 ms de composición. Para la 65 medir la preparación de listas de teselas frente a la interpolación y el sombreado por píxel. Probar listas de teselas conservadoras por triángulo con desplazamientos acotados, sin reutilizar profundidad ni color de otra posición. Verificar con raw.py, TT_VERIFY_ROADS y TT_VERIFY_PRIVATE.

## Build 63 · doble búfer DX12 y capas de pantalla

[Abrir Ultra63](build/gfx63/Ultra63/Jugar.exe) · [Tsukuba en la misma sesión](build/gfx63/check_routes.csv) · [Ventanas originales](build/gfx63/final_comparison.csv) · [Transferencias](build/gfx63/transfers.csv) · [Etapas](build/gfx63/stages.csv) · [Menús](build/gfx63/menus.csv). El paquete vigente se compiló con release3 y compat3. Los primeros ejecutables de la 63 mostraban diferencias en la introducción y Arcade (1176 y 1280). La segunda revisión corrigió las imágenes, pero las repeticiones de conducción y confirmación empeoraron un 15 %. Se retiró la extensión del dibujo de capas y HUD. La versión final comparte la interpretación de GIF entre las quince posiciones del selector y utiliza un perfil nuevo de 19 escenas. Utilizar solo los resultados de release3 y compat3 para la validación final.

Ver ARCHITECTURE.md y BUILD.md. La primera lista de comandos inicia la geometría mientras la CPU prepara la segunda. El shader comprueba los límites de los índices de textura antes de decidir si necesita la división corregida. AVX2 agrupa las coordenadas de capas y evita cálculos RGB cuando solo se escribe alfa. Se mantienen los nueve puntos de Ultra, UltraSelector=1, GpuGrid=GPU y Geometry=Auto. El ajuste automático prueba geometría CPU y dos repartos de cuatro o seis muestras en GPU.

Las dos variantes pasaron CTest 4/4, --check y 134 comparaciones por variante contra la 62 en verified3 y portable3. El lanzador pasó --check. TT_VERIFY_ROADS validó 368 lotes frente a CPU. TT_VERIFY_PRIVATE confirmó VRAM, RGB e imagen previa a composición en 66 muestras DX12 AVX2, otras 17 SSE4.1 con un trabajador y 4 DX11.

Desde la raíz, `python3.12 build/gfx63/check_routes.py` compara Tsukuba en ventanas de 20 fotogramas de las dos builds en esta sesión. Las tres ventanas de carrera pasan de 9,66 a 10,27 FPS. `python3.12 build/gfx63/final_comparison.py` compara los nueve intervalos originales por ventana con los registros anteriores de la 62. Tsukuba pasa de 9,87 a 10,21 FPS y Fuji de 10,10 a 10,59. Las 12 capturas y los pasos a flip 2750 coinciden, 618567808 y 642691250. Ambas rutas seleccionaron cuatro posiciones GPU. Son mediciones de trabajo con acelerador y dirección por guion, sin mando físico ni vuelta completa. No extrapolar a otros circuitos. Ninguno de los 168 intervalos de la versión final cumplió 20 ms, incluidas las demás ventanas.

En `python3.12 build/gfx63/bench.py release3`, alternando las dos versiones con cuatro posiciones aceleradas, la suma de medias de espera por posición en 2517, 2600, 2700 y 2750 bajó de 50,10 a 26,92 ms. Las lecturas y páginas no aumentaron. La suma de medianas del tiempo de render bajó de 316,23 a 307,86 ms (−2,6 %). El fotograma 2700 empeoró un 4,3 %. No sumar las esperas de posiciones simultáneas.

En `python3.12 build/gfx63/menus.py`, con seis medidas calientes por versión y escena, el tiempo de repetición de conducción bajó de 105,45 a 100,86 ms y confirmación de 107,60 a 101,97 ms. La parrilla pasó de 101,53 a 101,16 ms. Arcade aumentó de 9,71 a 10,44 ms, circuitos de 21,29 a 21,32 ms y color de 79,43 a 79,80 ms. Son repeticiones de imágenes con posprocesado, no FPS interactivos.

Bloqueo de 50 FPS. `python3.12 build/gfx63/stages.py` midió 44,74–57,08 ms de muestras mixtas y otros 3,80–4,61 ms de composición GPU. Se conserva la rasterización CPU del GS principal y parte de las muestras privadas. Próximo paso para la 64 — instrumentar por separado las franjas PAL, el coste de preparar teselas y el sombreado repetido por posición. Probar compartir listas conservadoras de cobertura entre las muestras, con validación estricta de bordes y profundidad. Vigilar el retroceso en 2700. Perfilar de nuevo la transición 1860 del selector antes de tocar las capas.

## Build 62 · datos residentes en DX12

[Abrir Ultra62](build/gfx62/Ultra62/Jugar.exe) · [Circuitos](build/gfx62/comparison.csv) · [Lecturas](build/gfx62/transfers.csv) · [Etapas](build/gfx62/stages.csv). Se mantienen Ultra, Geometry=Auto, Renderer=12, GpuGrid=GPU, UltraSelector=1, la cuadrícula 3×3 y la simulación original. El paquete independiente contiene AVX2 y SSE4.1. La cola conserva color, Z y las versiones de las texturas entre lotes. Se ejecutan en GPU borrados enmascarados de páginas modificadas, la conversión completa alfa a Z y escrituras de alfa compatibles. Ver ARCHITECTURE.md y BUILD.md.

Desde la raíz, `python3.12 build/gfx62/compare.py` comprueba las doce imágenes exactas y los pasos a flip 2750, 618567808 en Tsukuba y 642691250 en Fuji. Con el mismo guion de acelerador y dirección que en la 61, las ventanas de carrera seleccionadas pasan de 9,38 a 9,87 FPS en Tsukuba y de 9,60 a 10,10 FPS en Fuji. Son tiempos de trabajo en ráfagas, sin mando físico ni vuelta completa. Tsukuba eligió geometría mixta y Fuji CPU, con composición GPU en ambos. Las diferencias entre sesiones no aíslan el efecto del cambio. Hay retrocesos puntuales en 2600, 2700, 2750 y 2562. Ninguno de los 108 intervalos medidos, incluidas las otras ventanas, cumplió los 20 ms.

`python3.12 build/gfx62/bench.py release` alternó ambas versiones en cuatro escenas con cuatro muestras aceleradas. Por cada posición GPU, la suma de las lecturas medias de 2517, 2600, 2700 y 2750 bajó de 18 a 7 y las páginas de 1686,25 a 977,25 (−42 %). El tiempo de espera acumulado por posición pasó de 37,07 a 46,48 ms y la suma de medianas de render de 302,52 a 307,68 ms (+1,7 %). No sumar las esperas de trabajadores solapados. La reducción del tráfico no aceleró esas repeticiones en conjunto. La mayor regresión fue 2517, de 83,09 a 87,39 ms.

Los dos ejecutables pasaron CTest 4/4 por variante. Ambos y el lanzador pasaron --check. Las 134 comparaciones por variante contra la 61 coincidieron en imagen base, datos sin procesar e imagen 1080p, con 48 capturas consecutivas y 15 de menús en cada modo. TT_VERIFY_ROADS validó 368 lotes. TT_VERIFY_PRIVATE comparó 66 muestras completas DX12 con CPU en AVX2 y otras 34 con un trabajador en SSE4.1, más 4 muestras DX11 en AVX2. Coincidieron VRAM, RGB e imagen previa a composición.

Bloqueo de 50 FPS. `python3.12 build/gfx62/stages.py` midió 48,94–59,28 ms de muestras mixtas y otros 3,68–4,14 ms de composición GPU. Aún hay accesos CPU a la escena, franjas PAL y GS principal. En la 62 se retrasan los envíos hasta una dependencia o hasta agotar el espacio de subida, lo que puede reducir el solapamiento. Próximo paso para la 63 — enviar pronto el trabajo de geometría con doble búfer de comandos y subidas, conservar las páginas en GPU y esperar únicamente al llegar al primer consumidor CPU. Contrastar sobre todo 2517 con TT_VERIFY_PRIVATE y la comparación alterna antes de cambiar el modo automático.

## Build 61 · Ultra DX12

[Abrir build 61](build/gfx61/Ultra61/Jugar.exe) · [Circuitos](build/gfx61/comparison.csv) · [Etapas](build/gfx61/stages.csv) · [Reparto](build/gfx61/offload.csv). Paquete independiente AVX2 y SSE4.1. Renderer=12, Geometry=Auto, GpuGrid=GPU, UltraSelector=1. Se amplió la rasterización DX12 de texturas, transparencias, niebla y profundidad. Los lotes privados pueden continuar entre paquetes GIF. Ver ARCHITECTURE.md y BUILD.md.

Desde la raíz, `python3.12 build/gfx61/compare.py` comprueba 12 capturas idénticas a la 60b y los pasos a flip 2750, 618567808 en Tsukuba y 642691250 en Fuji. Tsukuba pasa de 8,54 a 9,38 FPS y Fuji de 8,86 a 9,60 en las ventanas de carrera seleccionadas. Son tiempos de trabajo con acelerador y dirección por guion, sin mando físico ni vuelta completa. Se midieron 54 intervalos por circuito contando todas las ventanas. Ninguno cumplió 20 ms. En Fuji 2295 hay una regresión de 8,19 a 8,13. No se verificaron los demás circuitos.

Ambas variantes pasaron CTest 4/4, --check y 134 comparaciones por variante contra 60b, incluidas 48 capturas consecutivas y 15 de menús en cada modo. El lanzador pasó --check. TT_VERIFY_ROADS validó 352 lotes privados en cuatro escenas. Pruebas adicionales de DX11 con cuatro trabajadores en 2517 y 2600 y de SSE4.1 con un trabajador en 2600 coinciden con la referencia de imagen.

`python3.12 build/gfx61/offload.py` compara la CPU, cuatro muestras GPU, todas las muestras privadas compatibles y el intento de acelerar también el GS principal. Las 16 combinaciones coinciden. En 2517 la mediana de render sube de 80,89 ms en CPU con composición GPU a 124,19 ms con todas las muestras privadas en GPU. En la ruta real el ajuste automático eligió mixto en Tsukuba y CPU para geometría en Fuji. Se mantienen nueve posiciones. En `python3.12 build/gfx61/bench.py release` el tiempo de la repetición aislada bajó un 8,4 %, 6,8 % y 3,1 % en 2517, 2600 y 2700, y aumentó un 4,3 % en 2750.

Bloqueo pendiente para 50 FPS. La 61 aún procesa en CPU el GS principal, las operaciones incompatibles y parte de las muestras. `python3.12 build/gfx61/stages.py` midió 45–63 ms solo para las muestras mixtas, con otros 3,66–4,09 ms de composición GPU. En 2517 se observaron seis lecturas de 797 páginas en total por muestra privada con GPU forzada. Próximo paso para la 62 — mantener color y profundidad residentes, clasificar qué consumidor provoca cada lectura y compartir la preparación de teselas entre las posiciones. Verificar cada cambio con TT_VERIFY_ROADS y los mismos pasos de simulación.

## Build 60 · rasterización conjunta DX12

[Ejecutable de inicio](build/gfx60/Ultra60b/Jugar.exe) · [Circuitos](build/gfx60/comparison_b.csv) · [Etapas](build/gfx60/stages_b.csv). La versión final local es Ultra60b, compilada con release3 y compat3. Mantiene Ultra y GPU. La 59 sigue separada. Ver ARCHITECTURE.md para el despacho de hasta nueve muestras por grupo. En 24 repeticiones de cuatro escenas se agruparon 504 lotes compatibles en 235 despachos. No toda la rasterización se ejecuta en GPU.

Desde la raíz, `python3.12 build/gfx60/compare_b.py` verifica las doce imágenes y los pasos a flip 2750 (618567808 y 642691250). Con acelerador por guion y sin mando físico ni vuelta completa, Tsukuba pasa de 8,66 FPS en la 59 con GPU a 8,54. Fuji pasa de 9,00 en la 59 automática a 8,86. Ninguno de los 108 intervalos cumple 20 ms. La primera 60 dio 8,06 y 8,59. La revisión evita esperar a reunir los ocho pases cuando se reutiliza el centro. Aún hay regresión media frente a la 59.

Ambas variantes pasaron --check y CTest 4/4. La primera 60 igualó 134 referencias por variante. Tras el ajuste de espera se repitieron 28 casos Ultra por variante con coincidencia completa y se verificaron 152 lotes frente a CPU. `python3.12 build/gfx60/stages_b.py` registra 56–78 ms de muestras y 3,78–4,15 ms de composición en las cuatro escenas. Próximo paso para la 61 — medir por separado la preparación de teselas, las primitivas que siguen en CPU y el tiempo de transferencia de páginas antes de ampliar el shader. Mantener el GS central y comparar con la 59 en la misma sesión.

## Build 59 · geometría DX12 en las nueve posiciones

[Jugar.exe](build/gfx59/Ultra59/Jugar.exe) · [Mediciones](build/gfx59/comparison.csv) · [Etapas](build/gfx59/stages.csv). Local y experimental. Se deja Ultra, DX12, Geometry=GPU y GpuGrid=GPU. En el campo 2517 se procesaron 31 934 triángulos compatibles en nueve pases privados. Cuando se reaprovecha el centro del GS son ocho. Hubo 152/152 lotes idénticos a CPU. Siguen en CPU las operaciones sin equivalencia y los lotes pequeños. Los ajustes del menú e intro se detallan en GRAPHICS.md.

En Tsukuba con acelerador por guion, la 58 repetida alcanzó 8,84 FPS, la 59 automática 8,19 y la 59 con GPU forzada 8,66. Los peores intervalos de esas ráfagas fueron 133,36, 147,25 y 122,79 ms, respectivamente. Fuji automático dio 9,00 frente al histórico de 10,12. Los doce BMP y pasos de simulación coinciden en ambas rutas automáticas. Ninguno de sus 108 intervalos llega a 20 ms. Sin mando físico ni vuelta completa. No se alcanza la meta y hay regresión de rendimiento medio.

Desde raíz, `python3.12 build/gfx59/paired.py` compara Tsukuba y `python3.12 build/gfx59/compare.py` contrasta ambas rutas automáticas. `python3.12 build/gfx59/bench.py release2` dio entre 1,3 y 6,3 % más tiempo que la 58 en cuatro escenas. Con `python3.12 build/gfx59/stages.py`, las muestras ocupan 53–71 ms y la composición 4,5–4,7 ms. Próximo paso para la 60 — perfilar primitivas aún en CPU, compartir el armado de teselas entre muestras y agruparlas en un despacho con dimensión Z, conservando el orden y las dependencias de VRAM. Comparar de nuevo con la 58 en la misma sesión.

## Build 58 · DirectX 12 parcial y lanzador

[Jugar.exe](build/gfx58/Ultra58/Jugar.exe) · [Mediciones](build/gfx58/comparison.csv) · [Etapas](build/gfx58/stages.csv). Local hasta v1.0. Ultra conserva las nueve posiciones. DX12 compone el fotograma y procesa lotes compatibles de geometría en un trabajador. Renderer=11 permite comparar.

AVX2 y compatible pasan --check, 4/4 CTest y 134/134 comparaciones por variante con la 57 en HD y Ultra. Las rutas por guion con acelerador, sin mando físico ni vuelta completa, igualan los doce BMP y los pasos a flip 2750 (618567808 y 642691250). En las ráfagas elegidas Tsukuba pasa de 8,71 a 9,77 FPS y Fuji de 9,15 a 10,12. Ninguno de los 108 intervalos cumple 20 ms. Los resultados históricos de la 57 no aíslan el efecto de DX12.

Comandos desde la raíz con Python 3.12 — `python3.12 build/gfx58/compare.py`, `python3.12 build/gfx58/stages.py`, `python3.12 build/gfx58/api.py release`. En la propia 58 con DX11 frente a DX12 los tiempos respectivos son 82,33/86,46, 80,18/79,19, 68,45/69,40 y 73,89/73,81 ms. DX12 no gana de forma uniforme. Generar muestras aún consume 48,38–58,42 ms frente a 3,84–4,21 ms de composición final en estas repeticiones.

Próximo paso para la 59: agrupar las nueve coberturas de un mismo lote por tesela en GPU, manteniendo color y Z por muestra entre lotes hasta que el GS necesite leerlos. Validar primero el flip 2600 contra la CPU con TT_VERIFY_ROADS y comprobar las imágenes sin esa variable. Preservar el GS central y el reloj PAL.

## Build 57 · preparación común de la geometría

[Principal AVX2](build/gfx57/Ultra57/Tourist%20Trophy.exe) · [Compatible SSE4.1](build/gfx57/Ultra57/Tourist%20Trophy%20Compatible.exe) · [Resultados](PERFORMANCE.md) · [Diseño](ARCHITECTURE.md).

En las escenas de carrera con resolución completa se decodifican una sola vez los paquetes GIF posteriores al prefijo común y se montan los triángulos antes de repartir las muestras. La cobertura, los colores y la profundidad siguen calculándose en cada posición. TT_RAW_GIF=1 permite comparar con el recorrido anterior. No cambia la cadencia PAL. Las dos variantes pasan --check, CTest 4/4 y 134/134 comparaciones cada una contra la 56 en HD y Ultra. La compatible se probó en el mismo PC con dos hilos de rasterización y sin GPU para las capturas.

Con acelerador por guion y sin mando físico ni vuelta completa, las ráfagas de Tsukuba pasan de 8,92 a 8,71 FPS y Fuji de 8,87 a 9,15. Los doce BMP y pasos de simulación coinciden en ambas rutas. Ninguno de los 108 intervalos llega a 20 ms. No se demuestra una aceleración uniforme.

Desde la raíz, `python3.12 build/gfx57/compare.py`, `python3.12 build/gfx57/paired.py release` y `python3.12 build/gfx57/stages.py`. En las dos escenas de recta las muestras privadas consumen 61–65 ms. El siguiente paso es agrupar por teselas la cobertura de las nueve posiciones de un triángulo, manteniendo el orden de mezcla, la profundidad y las dependencias de textura. Comparar primero 2517 y 2600 antes de ampliar a más escenas.

## Build 56 · sincronización de memoria gráfica

[Principal AVX2](build/gfx56/Ultra56/Tourist%20Trophy.exe) · [Compatible SSE4.1](build/gfx56/Ultra56/Tourist%20Trophy%20Compatible.exe) · [Mediciones](PERFORMANCE.md) · [Diseño](ARCHITECTURE.md).

Se aplaza la lectura de páginas modificadas por la GPU hasta que la CPU las necesita o se completa la muestra. Se optimizaron también escrituras de color, interpolación y carga PSMT4. Se conserva el reloj PAL y la cuadrícula Ultra. En dos escenas de recta la espera en Map baja de 4,15 a 2,89 y de 2,95 a 2,29 ms. El coste dominante sigue en las muestras privadas, 61–65 ms de 88–92 ms gráficos. Los tiempos se solapan.

Ambas variantes pasan --check, CTest 4/4 y 134/134 comparaciones con la 55 cada una. En la principal, las ráfagas con acelerador por guion dan 8,92 FPS en Tsukuba y 8,87 en Fuji frente a 8,57 y 9,17 en la 55. Coinciden los doce BMP y los pasos en 2750. Ninguno de los 108 intervalos cumple 20 ms. No hubo mando físico, vuelta completa ni equipo de gama baja real.

Desde la raíz, `python3.12 build/gfx56/compare.py`, `python3.12 build/gfx56/sync.py release` y `python3.12 build/gfx56/stages.py`. Próximo paso, compartir la decodificación de comandos GIF y preparar las primitivas una sola vez para todas las posiciones de la cuadrícula con color y Z privados. Validar primero 2517, 2600 y la ventana 2745 de Fuji, donde el trabajo medido aumentó.

## Build 55 · geometría por GPU en Ultra

[Principal AVX2](build/gfx55/Ultra55/Tourist%20Trophy.exe) · [Compatible SSE4.1](build/gfx55/Ultra55/Tourist%20Trophy%20Compatible.exe) · [Mediciones](PERFORMANCE.md) · [Diseño](ARCHITECTURE.md).

Direct3D 11 procesa lotes compatibles de geometría, texturas, niebla y profundidad de una muestra privada. GpuGrid=Auto y Geometry=Auto. No se reducen las muestras ni se altera la simulación. La mayor parte de la geometría sigue en CPU. Ambas variantes pasan 4/4 CTest, --check y 134/134 comparaciones con la 54 cada una. La compatible se probó en el mismo PC con dos hilos de rasterización y sin GPU para las capturas. No hay validación en otro ordenador.

En la principal, las ráfagas con acelerador por guion dan 8,57 FPS en pista en Tsukuba y 9,17 en Fuji frente a 8,55 y 8,82 en la 54. Sin vuelta completa ni mando físico. Ninguno de los 108 intervalos alcanzó 20 ms. Los doce BMP y los pasos del flip 2750 coinciden con la 54. Repetir con `python3.12 build/gfx55/compare.py` y `python3.12 build/gfx55/geometry.py release`. Bloqueo actual, sincronización entre lotes y rasterización repetida en CPU. Próximo paso, registrar lectores y escritores de páginas del GS para mantener color y Z en GPU hasta la primera lectura real de CPU.

## Build 54 · carrera en Ultra con composición D3D11

[Principal AVX2](build/gfx54/Ultra54/Tourist%20Trophy.exe) · [Compatible SSE4.1](build/gfx54/Ultra54/Tourist%20Trophy%20Compatible.exe) · [Pruebas](PERFORMANCE.md) · [Arquitectura](ARCHITECTURE.md).

Las dos variantes comparten Graphics.ini en Ultra, GpuGrid=Auto, UltraSelector=1 y copia de PAL-Saves de Ultra53. Se trasladaron a D3D11 la reconstrucción de filas PAL, la combinación de nueve muestras y el contraste final de carrera. La geometría continúa en CPU. Se mantiene la cadencia PAL. CTest 4/4 por variante y dos series de 134/134 comparaciones exactas con la 53 en HD y Ultra. La compatible se probó también con dos hilos de renderizado y sin GPU en el mismo PC. Falta una máquina antigua real.

Con acelerador por guion y sin mando físico, la 54 llega a 8,55 FPS de trabajo en pista en Tsukuba y 8,82 en Fuji. La 52 histórica daba 8,98 y 7,26. No se midió conducción en vivo de la 53. Las doce capturas y los pasos de la simulación coinciden con la 52. Ningún intervalo de los 108 registrados cumple los 20 ms. No se completó una vuelta ni se alcanzaron 50 FPS.

Ejecutar `python3.12 build/gfx54/compare.py` para comprobar recorridos y `python3.12 build/gfx54/paired.py release` para aislar CPU y GPU. La RTX 3060 reduce el tiempo gráfico de las dos escenas de recta entre un 4,8 % y un 4,9 % en esta última prueba. El cuello de botella sigue en rasterizar las primitivas de cada muestra. El siguiente paso es mantener color y profundidad privados en GPU y agrupar dibujos compatibles antes de sincronizar con la CPU.

## Build 53 · revisión de Ultra y Direct3D

[Ejecutable de investigación](build/gfx53/Ultra53/Tourist%20Trophy.exe) · [Mediciones](PERFORMANCE.md) · [Diagnóstico](ARCHITECTURE.md). En la 52 se aceleraron mezcla, niebla y texturas. Tsukuba pasó de 7,48 a 8,98 FPS en pista y Fuji bajó de 8,62 a 7,26 FPS respecto a la medición histórica de la 51. Queda pendiente aislar la caída de Fuji. Se interrumpió el control adicional antes de la carrera al cambiar la prioridad a revisar el port.

La 53 separa las muestras privadas de Ultra del contexto de Direct3D, restaura el paralelismo y las operaciones PAL con GPU y mide los tiempos de cada fase. Mantiene CPU por defecto. CTest 4/4, --check devuelve 0 y 134/134 comparaciones HD y Ultra coinciden con la 52. La 53 se probó con capturas guardadas, sin nueva conducción en vivo ni mando físico. La ruta experimental con lotes ya coincide con CPU en las cuatro capturas de Tsukuba, pero tarda más en la recta. En CPU se midió entre 0,1 % y 1,8 % más tiempo que la 52 en las repeticiones alternadas.

Ejecutar `python3.12 build/gfx53/stages.py` para reproducir el desglose. Solo gráficos y filtro consumen 93–98 ms en dos escenas de recta frente a 20 ms disponibles. Próximo paso, agrupar las muestras privadas en GPU manteniendo los datos en sus recursos y comprobar consumidores antes de aplazar lecturas de memoria del GS. No alterar los campos PAL. No se han logrado 50 FPS.

## Build 51 · Ultra51

[Ejecutable independiente](build/gfx51/Ultra51/Tourist%20Trophy.exe) · [Mediciones y comandos](PERFORMANCE.md). Se optimizaron niebla, profundidad, composición, HUD e iluminación en CPU sin cambiar la simulación ni reducir muestras. CTest 4/4 y 134/134 comparaciones HD y Ultra idénticas a la 50. En Tsukuba los tres tramos antes de la escapatoria dan 7,02–7,88 FPS frente a 5,01–6,22 en la 50. Fuji Speedway 2005 da 8,48–8,76 FPS en recta. Acelerador por guion, sin mando físico ni vuelta completa. Sigue sin ser jugable a 50 FPS.

Ejecutar `python3.12 build/gfx51/route.py` para leer las ráfagas y `python3.12 build/gfx51/bench.py release` para aislar el renderizado. Solo los gráficos consumen 120–128 ms en dos escenas de Tsukuba frente a 20 ms disponibles. Antes de continuar con otras funciones, perfilar y compartir la preparación de comandos de las nueve muestras GS de carrera manteniendo estados privados y validar con `python3.12 build/gfx51/verify.py release otra_carpeta_nueva`.

## Build 50 · Ultra50

[Ejecutable local](build/gfx50/Ultra50/Tourist%20Trophy.exe) · [HD por sesión](build/gfx50/Ultra50/Jugar%20HD.cmd) · [Configuración](build/gfx50/Ultra50/Graphics.ini). Mode=Ultra y UltraSelector=1. Se copió PAL-Saves desde Ultra49. Se mantiene la cadencia PAL y la cuadrícula de muestras de la 49. No se usa interpolación temporal. Las mezclas de paneles y varias pasadas de niebla e iluminación tienen rutas SIMD con comprobaciones del estado del GS. La caché evita inicializar las zonas que nunca se leerán fuera de los tramos cubiertos. El enlace de release usa los objetos vigentes de gfx46/core y perfil LLVM local scene2.profdata de 16 capturas para triangle.cpp y frame_capture.cpp.

CTest 4/4. [Verificación HD y Ultra](build/gfx50/verified/results.csv) con 126/126 estados crudos, BMP GS y presentaciones a 1080p idénticos a la 49. En el recorrido ES por guion hasta 2261 se mantienen 520829968 pasos en 2250. Las 42 capturas coinciden con la 49 y las 33 con reproducción aislada coinciden también. No hubo retorno al escalado básico. El HUD de las secuencias de carrera se conserva. La variación de las miniaturas del circuito entre 1400 y 1401 sigue presente. No se comprobó conducción con mando físico.

Desde la raíz, `python3.12 build/gfx50/check.py` verifica las capturas guardadas. `python3.12 build/gfx50/verify.py release otra_matriz` requiere una carpeta nueva. Para repetir la compilación local con entorno VS x64 y Ninja desde build, comprobar antes que no hay coretest ni compilación activa y ejecutar `python3.12 gfx50/full.py otra_build play_pal_preview graphics_test ipu_test video_test pss_audio_test`. No reutilizar objetos tras cambios de disposición de GraphicsBus.

[Comparación](build/gfx50/comparison.txt). La mediana del selector baja de 116,65 a 105,31 ms, la de opciones de 146,20 a 134,01 ms y la de parrilla de 171,66 a 143,95 ms.

No se alcanzan 50 FPS estables. El selector, las opciones y la parrilla siguen muy por encima de 20 ms. Los picos en 1441 y el cambio de color cerca de 1760 requieren aislar tiempos de carga y ejecución del juego. Priorizar la separación del coste de preparar geometría, copiar VRAM y repetir las muestras. La presentación PAL sigue a 50 Hz. Un presupuesto de 1,25 ms para 800 FPS está fuera del rendimiento medido.

## Menús 49 · Ultra49

[Ejecutable local](build/gfx49/Ultra49/Tourist%20Trophy.exe) con Mode=Ultra, UltraSelector=1 y copia de la partida de PAL48. Usar Ultra49. PAL49 es el control previo a optimizar las transiciones. Se mantienen los 15 puntos de muestreo del selector y los 9 de carrera. Al repetir un fotograma se reinicia la capa de interfaz para impedir acumulaciones. La presentación de las transiciones reutiliza el fondo del GS y conserva el recorte, la posición y el canal alfa. Se aceleran copias, sombras, reflejos, gradación del fondo y mezclas del selector. La caché comprueba las capas, los colores y el fondo de cada tramo. Sin cambios en la simulación.

Desde la raíz, `python3.12 build/gfx49/desktop.py` compara las capturas guardadas. `python3.12 build/gfx49/verify.py release otra_matriz` requiere una carpeta nueva. [Matriz HD y Ultra](build/gfx49/verified/results.csv). [Transición del circuito](build/gfx49/Ultra49/PAL-Logs/desktop-1440.bmp) · [Cilindrada](build/gfx49/Ultra49/PAL-Logs/desktop-1480.bmp) · [Ficha de moto](build/gfx49/Ultra49/PAL-Logs/desktop-1655.bmp) · [Carga](build/gfx49/Ultra49/PAL-Logs/desktop-2010.bmp).

CTest 4/4. Guion ES hasta 2261 sin mando físico. En 2250 se mantienen 520829968 pasos. 42 capturas de escritorio directas, 33/33 iguales a la reproducción independiente. Frente a la 48 solo cambian 1440 y 2010 entre las capturas comunes del ejecutable. En las 126 reproducciones se conservan estado crudo e imagen GS. Solo cambian las transiciones 1439–1441 y 2010–2011 en las imágenes HD y Ultra. Sigue habiendo variación local en las miniaturas del circuito entre 1400 y 1401. El HUD de las secuencias de carrera permanece idéntico.

[Mediciones](GRAPHICS.md). Pendiente llegar a 20 ms de ciclo completo. Hay regresión en transiciones, primera entrada a cilindrada (71,15 a 80,13 ms) y parrilla. Próximo paso, perfilar por separado la geometría de la parrilla y las pasadas repetidas del selector, validar menús fuera del guion y medir intervalos interactivos.

## Menús 48 · PAL48

[Ejecutable independiente](build/gfx48/PAL48/Tourist%20Trophy.exe) con Ultra, UltraSelector=1 y copia de la partida de Prueba47. Usar PAL48, las carpetas Prueba48 y Menus48 contienen pruebas intermedias. Se respeta el recorte de la vista previa sobre el fondo del circuito. La selección por cilindrada usa composición a resolución de salida y caché de miniaturas. La ficha de la moto, los iconos y las opciones de conducción se dibujan sobre la escena una vez. Se recuperaron degradados y mezcla aditiva de la interfaz. El GS principal sigue ejecutando todos los dibujos.

Desde la raíz, `python3.12 build/gfx48/check_menus.py` compara la salida de escritorio guardada. `python3.12 build/gfx48/verify.py menus nueva_revision` necesita una carpeta de resultados nueva. [Matriz HD y Ultra](build/gfx48/tested/results.csv). [Circuito 47](build/gfx48/base/PAL-Logs/desktop-1400.bmp) · [Circuito 48](build/gfx48/PAL48/PAL-Logs/desktop-1400.bmp) · [Cilindrada](build/gfx48/PAL48/PAL-Logs/desktop-1480.bmp) · [Moto](build/gfx48/PAL48/PAL-Logs/desktop-1655.bmp).

CTest 4/4. Guion ES hasta 2112 sin prueba física del mando. En 2100 se mantienen 491149150 pasos. 114/114 estados crudos y BMP GS idénticos al control 47, salida 1080p distinta en 48 casos de menús. Las 27 capturas de escritorio coinciden antes y después de la caché y 15/15 coinciden con la reproducción aislada. En parejas consecutivas son idénticas las zonas medidas de idioma, cilindrada, cabecera y nombre de la moto. Hay variaciones en los bordes de las miniaturas del circuito entre 1400 y 1401. 1440 y 2010 siguen por la vía básica en transición. Pendiente comprobar otros recorridos y separar animación de vibración residual.

[Medianas gráficas](build/gfx48/menus-ms.txt) en ms con python3.12 build/gfx48/benchmark.py, orden 47/48/48/47. Título 10,78 a 11,09. Circuito 36,62 a 37,38. Cilindrada 13,34 a 24,36 por el nuevo dibujo HD. Selector 234,25 a 231,70. Opciones 367,11 a 285,54. No hay 50 FPS estables. Próximo paso, reutilizar la composición de las capas estáticas de cilindrada y perfilar los pases 3D del selector.

## Gráficos 47 · Ultra en Windows x64

[Prueba47](build/gfx47/Prueba47/Tourist%20Trophy.exe) · [Mediciones](build/gfx47/ABBA.txt) · [Comparación](build/gfx47/compare/results.csv). Mode=Ultra y UltraSelector=1. Partida copiada desde Prueba46. El ejecutable registró 1280 líneas de muestras en el selector y 1536 en Tsukuba. CTest 4/4. Guion ES hasta 2261 sin acelerador ni prueba física del mando. En 2250 se mantienen 520829968 pasos. Coinciden con 46 las 18 capturas de escritorio y 150/150 reproducciones HD y Ultra, incluidas 48 consecutivas por modo en cinco tramos. Siguen discrepando 20 referencias históricas por modo respecto a su estado original.

Desde la raíz, `python3.12 build/gfx47/desktop.py` comprueba la salida guardada. `python3.12 build/gfx47/verify.py final control2` requiere un directorio de salida nuevo. `python3.12 build/gfx47/time.py` compara las dos versiones. El selector baja de 249,59 a 158,81 ms y Tsukuba queda en 134–158 ms gráficos. Sigue pendiente alcanzar 20 ms de ciclo completo. Próximo paso, perfilar por separado la geometría y los pases de color en cada muestra de carrera. Mantener los lotes de filas en los trabajadores, pues quitarlos cambió la captura 2248 y empeoró los tiempos.

## Gráficos 46 · escritorio Ultra verificado

[Prueba46](build/gfx46/Prueba46/Tourist%20Trophy.exe) · [Informe](GRAPHICS.md). Se mantiene Mode=Ultra y se copió la partida de Prueba45 sin cambiar la original. F9 muestra la ruta activa. Jugar HD.cmd inicia HD para la sesión. La prueba anterior omitía el enlace real de escritorio. Los objetos antiguos daban una imagen distinta al repetir los comandos GIF. Recompilar los 32 objetos CORE y catálogo junto al rasterizador y el ejecutable corrigió el fallo. No volver a enlazar objetos anteriores a los cambios de GraphicsBus.

Desde la raíz, python3.12 -B build/gfx46/desktop.py valida las capturas guardadas. 10/10 con verificación y 18/18 sin ella en el ejecutable, hasta flip 2261 con guion ES y sin acelerador. 150/150 estados crudos preservados, CTest 4/4. No se verificó conducción física. Coste Ultra en Tsukuba 156–163 ms y selector 260 ms por reproducción. Pendiente reducir tiempo de muestras y comprobar más menús con recorridos reales. La limpieza retiró 21,93 GB de resultados regenerables y archivos PCH antiguos. Usar gfx45/matrix y perf43/final-matrix como referencias, ver inventarios en gfx46.

## Gráficos 45 · corrección de fase PAL

[Prueba45](build/gfx45/Prueba45/Tourist%20Trophy.exe) · [Informe](GRAPHICS.md). HD por defecto. Capturados 48 flips en cinco series con guion ES de Tsukuba hasta 2530, sin acelerador ni prueba física. HD y Ultra conservan RGB, VRAM y volcados crudos en 96/96 reproducciones nuevas. En la región superior de Tsukuba los desplazamientos verticales enteros pasaron de 22/22 a 0/22 en cada modo. HD mantiene una transición global con desplazamiento y cuatro en la región central. Ultra mantiene el detalle en ambas fases y verifica 24 centros de carrera y ocho de selector. Las 27 históricas coinciden en crudo con el control en ambos modos. Persisten 20 discrepancias históricas. CTest 4/4, --check y --boot-test 420 correctos.

Repetir desde raíz con python3.12 -B build/gfx45/verify.py nueva build/gfx45/final/frame_replay.exe y python3.12 -B build/gfx45/check.py nueva. Control 44 y CSV en build/gfx45. El bloqueo sigue siendo el coste de Ultra, especialmente el selector, y la falta de una prueba de presentación en movimiento. Siguiente paso, perfilar las dos pasadas de la moto en página 352, seguir el HUD en las transiciones HD restantes y medir la ventana real sin modificar el reloj del juego.

## Gráficos 44 · prueba local independiente

[Prueba44](build/gfx44/Prueba44/Tourist%20Trophy.exe) · [Informe gráfico](GRAPHICS.md). El lote 43 sigue como control. HD recupera detalle de la superficie 640×512 en 21 escenas. Ultra experimental valida el centro de una cuadrícula 1920×1536 en esas 21. Salida 1920×1080 con 1440×1080 activos. Legacy reproduce 27/27 BMP HD del 43. Los tres modos conservan el estado crudo de 27/27. Referencia adjunta a los paquetes 7/27. CTest 4/4, --check y --boot-test hasta flip 420. Sin prueba de conducción ni mando físico.

Desde la raíz, python3.12 -B tools/AuditPalRows.py build/gfx44/v6/frame_replay.exe build/perf43/final-matrix build/gfx44/otra-auditoria en carpeta nueva. Resultados actuales en build/gfx44/report6. Bloqueo de exactitud en páginas 160 y 80. Próximo paso, registrar fases XYOFFSET y dibujos de HUD en el paquete 91 de tsu-coast y comparar una secuencia nueva de flips consecutivos con tools/PalJitter.py. No inferir el primer dibujo incorrecto del último cambio de un byte.

## Lote 43 · validación local

Ejecutable final en `build/perf43/Prueba43/Tourist Trophy.exe`, SHA-256 C55D8B68FD6288F895E8778FB7F93A7BBE59E218C86BD63948AECC3A5774F355. La carpeta Lote43 contiene una prueba intermedia. El 42 sigue intacto. ABBA de paquetes en ms del 42 al 43, selector 25,79 → 13,56, contrarreloj 22,68 → 20,38, Motegi 14,20 → 11,91, dividida 18,84 → 17,63. Apertura 905 sube 0,016 ms. La primera imagen del selector baja de 40,76 a 35,95 ms. Sin medida interactiva del 43 ni prueba de 50 Hz sostenidos.

Pasaron 4/4 CTest, 4096 dibujos sintéticos, --check y --boot-test. En el flip 400 coincide el estado volcado de 40 425 777 bytes con el control 42. Las 27 capturas coinciden entre versiones en BMP y datos crudos, 7/27 cumplen la referencia RGB y VRAM. Persisten 20 fallos históricos. GPU experimental desactivada por defecto. No se probaron conducción, guardado ni latencia física. Detalle en PERFORMANCE.md.

En la última manual del 42 hubo 40,725 ms/flip de 4650 a 5900. El pico 3800–3850 alcanzó 67,18 ms/flip y 1,483 millones de pasos por flip. No atribuir todo el tiempo fuera del VIF al EE. El 43 deja muestras de PC en pal-pc.log por ventana de 50 flips. Son frecuencias de paso. TT_NO_PC_SAMPLES=1 las desactiva y TT_TRACE_RPC=1 recupera el detalle de argumentos. Próximo paso, cruzar muestras y tiempos de la siguiente ejecución en la misma escena antes de elegir unidades de recompilación. El arranque por sí solo no acredita una ruta de carrera.

Comandos desde la raíz con un directorio de resultados nuevo

    python3.12 -B tools/PalWindows43.py build/perf43/Prueba43/PAL-Logs build/perf43/manual43.csv
    python3.12 -B tools/BenchPal41.py build/perf43/frame_replay.exe build/frame_replay.exe build/perf43/repeticion build/contra-baseline.bin build/motegi3300.bin build/split-2820.bin build/hd-source-1180.bin build/hd-opening905.bin build/hd-opening1030.bin build/hd-opening1340.bin --warmup 2 --samples 18
    python3.12 -B tools/ComparePalFrames.py build/perf43/frame_replay.exe build/frame_replay.exe build build/perf43/repeticion-raw --raw

El primer comando necesita la sesión interactiva. El último devuelve 2 por fallos de referencia y 1 ante divergencias entre versiones. Se reutilizaron los objetos generados con build/perf43/relink.py desde build. Cambiar el directorio release al repetir el enlace.


## Diagnóstico posterior al lote 42 · sin cambios del juego

Sigue vigente build/perf42/Lote42/Tourist Trophy.exe. No hay sesión de carrera del 42 en PAL-Logs. En la última manual del 41, de 2300 a 4150, hubo 44,93 ms/flip y 31,62 ms de VIF inclusivo. En la ventana de 1550 a 1600 hubo 68,74 ms/flip y solo 7,40 ms de VIF. En capturas del 42 el principal coste sostenido fue el dibujo por bandas y el selector mostró 9,91 ms en 48 dibujos de 8 bits sin caché. Diagnóstico local en build/perf42/diagnostico. Ver PERFORMANCE.md. No se modificaron fuentes de producción ni el ejecutable, no se midieron FPS interactivos nuevos.

Desde raíz, los perfiles ya compilados se pueden repetir con un destino nuevo, sin otra prueba simultánea.

    $env:TT_REPLAY_HD=1
    ./build/perf42/diagnostico/coarse.exe build/contra-baseline.bin build/perf42/diagnostico/otra-contra.bmp 14
    ./build/perf42/diagnostico/detail.exe build/hd-source-1180.bin build/perf42/diagnostico/otro-selector.bmp 14

Bloqueo de atribución, falta una carrera del 42 con cadencia y perfil EE. Próximo experimento para carrera, medir por lote la ruta de píxel y su cobertura, después comparar reparto según carga y reducción de barreras con la referencia intacta. Para el selector verificar reutilización en capturas consecutivas antes de ampliar cachés. No sumar fases inclusivas.

## Lote 42 · AVX2, superficies GS y vídeo HD

Ejecutable local build/perf42/Lote42/Tourist Trophy.exe. SHA-256 B7E87C83F88A1A5B73798EA237FB42B666AE162965A6E9214436419CFC2A5E4C. El lote 41 y las variantes intermedias se conservan. Se mantiene la temporización PAL, salida 1920×1080, audio y ruta CPU. El último registro manual del 41 llega al flip 4150, con 22,49 y 23,43 imágenes cambiadas/s y cero descartes en las dos últimas ventanas. No hay medición interactiva del 42.

ABBA final en build/perf42/abba42, 24 muestras calientes por versión y escena. Tiempo de paquetes sin lectura TFR1 ni post HD. Contra 26,00 a 20,43 ms, Motegi 16,98 a 12,50, split 23,56 a 17,93, selector 26,78 a 23,91, apertura 905 de 2,59 a 1,28. Son costes parciales. 27/27 BMP y volcados gráficos idénticos entre versiones, siete referencias completas y veinte fallos históricos. 4096 triángulos de prueba coinciden. CTest 4/4, --check y --boot-test correctos, 297 campos, 53 IRQ y 295 informes. Estado del flip 400 idéntico al control 41 repetido. Sin prueba de conducción, progresión, guardado ni latencia física en la nueva build.

El informe PERFORMANCE.md separa tiempos de paquetes, lectura y postprocesado. Se reutilizaron los objetos de CORE y catálogo. Compilación con entorno VS x64 y Ninja tras descartar otros procesos. build/perf42/linkHD.py y linkFinal.py registran las rutas independientes usadas y requieren destinos nuevos. No reutilizar las carpetas con datos. Desde la raíz para repetir con la caché actual y respaldos previos.

    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw "ocupado"}
    cmake --build build --target video_test pss_audio_test graphics_test ipu_test frame_replay play_pal_preview coretest
    ctest --test-dir build -R 'graphics_dma|ipu_setup|pal_video|pss_audio' --output-on-failure
    python3.12 -B tools/ComparePalFrames.py build/perf42/frame_replay.exe build/frame_replay.exe build build/perf42/nueva-matriz --raw
    python3.12 -B tools/BenchPal41.py build/perf42/control.exe build/frame_replay.exe build/perf42/nueva-abba build/contra-baseline.bin build/motegi3300.bin build/split-2820.bin build/hd-source-1180.bin build/hd-opening905.bin build/hd-opening1030.bin build/hd-opening1340.bin --warmup 2 --samples 12

El 2 de ComparePalFrames indica fallos históricos, el 1 indica divergencia. Bloqueo actual, falta la traza de uso real del lote 42. Siguiente paso, comparar las ventanas 2900–2950 y 4100–4150 con manual41 solo si coinciden escena y carga. Cruzar pal-timing, pal-scanout, pal-vif y pal-present. El VIF inclusivo contiene trabajo GS. No duplicar el coste. Continuar con el coste de las capas del selector y las bandas de escena.

## Lote 41 · rendimiento y coherencia de memoria

Prueba local en build/perf41/Prueba-PAL/Tourist Trophy.exe, SHA-256 44566AD28E086902C8F9D304B93BB48C09CCF82923EC379A9B3FD92DDE3D9A70. Se conserva el lote 40. Pool persistente para GS y HD, lotes adicionales con comprobación de páginas y separación de Z. D3D11 por páginas residentes y encadenamiento EE opcionales, desactivados de serie. Sin cambio de reloj, contenido, audio o resolución.

En build/perf41/session/summary.csv, ABBA de replay y post HD, 24 muestras calientes por versión. Bajo carga externa estimada del 70 al 97 % en el conjunto de tandas, contra 228,41 a 88,19 ms, Motegi 86,57 a 42,92 y split 288,73 a 106,37. La carga fue variable. No son FPS jugables ni una réplica de carrera. 27/27 BMP de campo y HD iguales al control del lote 40, 27/27 estados iguales al control instrumentado. Solo 7/27 coinciden con RGB y VRAM grabados. Siguen las 20 divergencias históricas. 4/4 CTest, --check y --boot-test correctos, 297 campos, 53 IRQ de temporizador, 295 informes de mando. Sin conducción ni prueba física. Ver PERFORMANCE.md.

Comandos desde la raíz en entorno VS x64, siempre con un destino nuevo. Antes de compilar comprobar coretest, ninja, clang, cl, msbuild y cmake. Se reutilizaron los objetos generados con los comandos Ninja de compilación y enlace en build/perf41/link2.py y link3.py. Estos scripts apuntan a salidas ya ocupadas. Para una recompilación ordinaria preservar antes los ejecutables y las salidas.

    cmake --build build --target video_test pss_audio_test graphics_test ipu_test frame_replay play_pal_preview coretest
    ctest --test-dir build -R 'graphics_dma|ipu_setup|pal_video|pss_audio' --output-on-failure
    python3.12 -B tools/ComparePalFrames.py build/perf41/pool.exe build/frame_replay.exe build build/perf41/otra-raw --raw
    python3.12 -B tools/BenchPal41.py build/perf41/base.exe build/frame_replay.exe build/perf41/otra-abba build/contra-baseline.bin build/motegi3300.bin build/split-2820.bin build/hd-source-1180.bin build/hd-opening905.bin build/hd-opening1030.bin build/hd-opening1340.bin --warmup 2 --samples 12

Bloqueo de medición. El lote 40 y el 41 solo aportan arranque hasta flip 400. La CPU llegó a saturarse por trabajo externo. Próximo paso, contrastar ABBA con carga baja y cruzar pal-timing, pal-present, pal-scanout y pal-vif en una carrera de la misma ejecución. TT_PROFILE_DISPATCH=1 mide aciertos de carrera y catálogo. Evitar sumar VIF inclusivo al trabajo gráfico que contiene. Consultar PERFORMANCE.md para cifras, límites y variantes.

## Lote 40 · coste de carrera y prueba independiente

Carpeta build/perf40-d0276301df0e477dad8927552b976c9c/prueba40/Tourist Trophy.exe. SHA-256 518A476942A0238146A8DE40C05CEC2031172C9370BEE1A84B82A91008DE2B20. Se conserva el EXE raíz y las pruebas previas. En pal-present.log del lote 39 hubo 11,18 y 11,44 imágenes cambiadas/s con cero descartes al final. Los flips 2900 a 2950 tardaron 3875 ms. El productor tardó más que la presentación en esos intervalos.

Cambios en código local. VU1 460 transforma dos componentes por vez y reutiliza la matriz. Rasterización con AVX2 para tres estados de niebla, índices de paleta precalculados y pases completos de franjas independientes en paralelo en CPU. TT_SERIAL_STRIPS=1 conserva el camino anterior para esas franjas. Se descartó la variante de 64 colas por resultados mixtos. Historial circular EE y control de presupuesto conservan el umbral. Presentación directa evita copia de escena y detección innecesaria de líneas duplicadas. Sin cambios de reloj PAL.

En ab4.log antes de añadir la medición VIF de escritorio, ABBA, 24 muestras calientes por binario, mediana de replay_ms + hd_post_ms sin EE ni pantalla. Contra 55,58 a 53,36 ms, Motegi 34,52 a 32,46, split 81,70 a 78,10, apertura 4,89 a 5,16. Las primeras tandas variaron según carga. No acredita tiempo real. En final-matrix/summary.csv los BMP de campo y 1080p coinciden entre versiones en 27/27 capturas. Solo 7/27 coinciden con RGB y VRAM de referencia. Persisten 20 fallos de ambas versiones. CTest 4/4 y --check y --boot-test con ISO devuelven 0, 297 campos, 53 interrupciones y 295 informes de mando. Sin conducir. El arranque generó pal-vif.log. Falta medir la nueva versión durante carrera.

Desde raíz con VS activado y sin coretest ni compilaciones concurrentes. Conservar capturas y binarios previos. Usar otro destino nuevo en cada ejecución.

    cmake --build build --target video_test pss_audio_test graphics_test ipu_test frame_replay play_pal_preview coretest
    ctest --test-dir build -R 'graphics_dma|ipu_setup|pal_video|pss_audio' --output-on-failure
    python -B tools/ComparePalFrames.py build/perf40-d0276301df0e477dad8927552b976c9c/frame_replay.exe build/frame_replay.exe build build/perf40-d0276301df0e477dad8927552b976c9c/siguiente

Salida 2 por diferencias históricas, 1 si cambia la comparación o no hay muestras. --warm 12 añade ABBA. En prueba40/PAL-Logs cruzar pal-scanout.log, pal-present.log, pal-vif.log y pal-timing.log por intervalos de 50 flips de la siguiente ejecución interactiva. VIF es inclusivo y puede contener subidas y dibujo, evitar sumarlos dos veces. Aislar las barreras del rasterizador y las lecturas de vuelta antes de activar D3D. En 15 capturas la primera diferencia VRAM cae en la página 160 y en cinco en la 80.

## Lote 39 · rasterización y órdenes SPU2

Prueba separada en build/perf39-d0276301df0e477dad8927552b976c9c/prueba/Tourist Trophy.exe. SHA-256 0ECE7801A8DB523EBF68D302E34FFD431CF33006D91469E62EE592D913D3B570. Ejecutable de raíz intacto. CTest 4/4, --check y --boot-test con ISO devuelven 0. Arranque de 297 campos, 53 interrupciones y 295 informes de mando. Sin conducir. El arranque con TT_TEST_TRACK_OUTPUT=1 y TT_TRACE_SPU_KEYS=1 no registró KON en desktop-boot.log. Audio audible pendiente.

SSE2 en pesos e interpolación de triángulos. Seis imágenes HD idénticas entre versiones. Cuatro coincidencias de RGB y VRAM con referencia. Persisten divergencias previas en fuji-gas y tsu-throttle (2). En ab2.log, muestra 11 de 20 ordenadas tras descartar primera de cada serie ABBA, suma replay_ms + hd_post_ms sin EE ni presentación. Contra 52,46 a 51,17 ms, Motegi 34,27 a 31,68, partida dividida 80,12 a 78,56, apertura 4,83 a 4,84. Variabilidad alta, Motegi empeoró en ab.log. No acredita 60 FPS. Salida escalada 1920×1080, F10 anamórfico, sin ampliar cámara.

PDISPU2.IRX op 4 en 0x11b8 y 0x161c combina flags de los dos núcleos separados por 0x1d0. KOFF 0x1000 toma +1b8 y KON 0x800 toma +1b4. Worker 0xfec excluye KON de KOFF. +4 selecciona escrituras parciales (0x1328). Mezclador anfitrión de 48 voces, conserva registros y reinicia al recibir KON. Pruebas sintéticas de la voz 47. ENDX invitado sin cambios. Pendientes envolventes, efectos, música y comprobación con muestras reales de carrera.

Desde raíz con entorno VS tras descartar coretest, Ninja y compiladores activos, conservar copia previa de frame_replay.exe y PAL-Preview.

    cmake --build build --target video_test pss_audio_test graphics_test ipu_test frame_replay play_pal_preview coretest
    ctest --test-dir build -R 'graphics_dma|ipu_setup|pal_video|pss_audio' --output-on-failure
    $env:TT_REPLAY_HD='1'
    build/frame_replay.exe build/motegi3300.bin build/motegi-nuevo.bmp 11

Repetir con salida inédita. Ver build2.log y ab2.log del lote. Próximo paso, contrastar KON y KOFF con una captura RPC 4 que contenga voces activas, medir coste de rasterización por bandas y localizar la primera escritura divergente en Fuji y Tsukuba antes de modificar el camino GPU.

## 30/12/2026 · Lote 38, presentación y audio

Build separada build/hd38-d0276301df0e477dad8927552b976c9c/prueba/Tourist Trophy.exe, SHA-256 C98BFB0197E5690D99FA58238D612DD4878219A94A7F5BDAD76FB223CA0F9C37. Raíz sin cambios del lote 37. --check y --boot-test con ISO por argumento devolvieron 0. 297 campos, 53 interrupciones de temporizador, 295 informes de mando con XInput conectado sin conducir. La prueba técnica no acredita el audio audible, carreras ni campaña.

Se retiró la mezcla temporal de la presentación de diagnóstico. El hilo consume nuevas entregas por número de serie y registra presentaciones, imágenes cambiadas y descartes en pal-present.log. La imagen activa habitual es 1440×1080 en salida 1920×1080 con barras. F10 alterna expansión anamórfica, solo apropiada con contenido ya preparado para 16:9. No amplía el campo de visión. Monitor pequeño recibe escala. PAL mantiene periodos de 20 ms, sin interpolación ni cambios de simulación. El filtro SSE2 procesa cuatro píxeles por grupo y entrega a otro búfer, ahorrando la copia intermedia. XAudio2 evita reenviar volumen y tono si siguen iguales. CTest 4/4 (pal_video, pss_audio, graphics_dma, ipu_setup). Contraste escalar en todos los píxeles incluidos bordes y alfa.

Medianas del filtro aislado en ms, 40 muestras calientes alternadas por versión. contra-baseline 2,069 a 0,631, motegi3300 1,758 a 0,488 y split-2820 1,954 a 0,527. 126 imágenes iguales. Mediana de cinco muestras calientes de replay_ms + hd_post_ms con TT_REPLAY_HD=1, sin EE ni presentación. Motegi 44,70 ms, contra-baseline 56,07 ms, split 97,59 ms y apertura 6,27 ms. No son FPS de juego. Los cuatro coinciden en RGB y VRAM. fuji-gas y tsu-throttle difieren de la referencia guardada incluso con el binario previo, ambos devuelven 2. gs-bike1658 no admite el formato. Las seis imágenes HD generadas coinciden entre binarios. No hay certificación de ausencia de errores visuales ni de 60 FPS.

Directorio build/hd38-d0276301df0e477dad8927552b976c9c. Conservar copias de frame_replay y de la vista previa anterior. Comprobar procesos antes de compilar. Desde la raíz en pwsh 7 con entorno de VS y clang++:

    cmake --build build --target video_test pss_audio_test graphics_test ipu_test frame_replay play_pal_preview coretest
    ctest --test-dir build -R 'graphics_dma|ipu_setup|pal_video|pss_audio' --output-on-failure
    $env:TT_REPLAY_HD='1'
    & ./build/frame_replay.exe build/motegi3300.bin build/motegi-nuevo.bmp 6
    clang++ -O3 -ffp-contract=off -std=c++20 tools/BenchPalFinish.cpp -o build/bench-hd.exe
    & ./build/bench-hd.exe build/motegi-nuevo.bmp.1080.bmp

Ver bench.log, ctest.log, final-*.log, build2.log y build3.log. Para probar la copia separada, seleccionar la ISO de la raíz. Siguiente paso localizar primer paquete con divergencia en Fuji y Tsukuba. Capturas TFR1 dependen de la versión. No activar TT_GPU por defecto sin validar tiempos calientes y fidelidad. Perfilar pasadas costosas en capturas de carrera, comprobar audio de motos y panorámico real. No extrapolar tiempos del filtro a rendimiento del juego.

## 30/12/2026 · Lote 37, optimización de escritorio y callbacks

Por petición del usuario, Tourist Trophy.exe actualizado en raíz. SHA-256 1C0B7A6FADF4DE9B2466FC0B4A12F39E9818DA1365011E6C5F701F0A58D9BF42. Anterior AD759C965519F9C2CD07C54320ECC98AEB21F840E41D573846DBF9C17F440655 en build/opt37-5932f57714dd4f9e8f6884157cdb223a/before/Tourist Trophy.exe y .original. --check de la ISO PAL en raíz devolvió 0. Archivo incorrecto rechazado en copia con código 2. Sin jugar ni tocar partidas.

CNG SHA-256 completo y lectura secuencial, diagnóstico con menos vaciados, servicios y entrega de IRQ separados del despacho frecuente. Tres --boot-test por versión, tiempos totales 11370/10910/11101 ms antes y 8925/8891/8664 ms después. Medianas 11101 y 8891 ms (19,9 % menos). Tramo 150–400, medianas 2250 y 2125 ms. Mismo SHA-256 de los seis registros desktop-boot.log y mismos pasos en los seis puntos. No extrapolar a carreras ni FPS.

Compilación 8/8, auditoría 23/23, 1.056 servicios y 168.064 lecturas MCSERV. Caché limitada de decodificación inmutable y semillas 52–54. 17.459 de 24.529 entradas generadas y enlazadas alcanzaron retorno (+46, 40 de prefijo y 6 sin comparación). Solo prefijo 5.897, sin comparar 1.173. Cero diferencias en 90.687, 63.598 y 47.289 vectores. Ocho saltos pendientes.

Arranque privado sin tarjeta ni mando. La captura de 72 palabras por evento coincide en las 52 anteriores con el lote 36. 1.432 rutas directas, 66 MCSERV y 300 con SignalSema sin divergencia en efectos observados. Se contrastan cantidad y último ID de SignalSema, no toda la secuencia. 4 casos con dos señales. Contexto de kernel condicional con IE/EIE del Status 10011, sin verificar la transición de privilegio ni toda la memoria del IOP. 1.798 retornos aislados RPC_END y 15 corrupciones detectadas.

Preservar pal-{prefix,pending}-before37.tsv y pal-before-batch37.tsv. Usar rg en PATH. La captura ya existe, no sobrescribir. Script de medición bench2.ps1 bajo build/opt37-5932f57714dd4f9e8f6884157cdb223a (primer intento bench.ps1 esperaba ocho puntos y hay seis). Usar nombre de carpeta nuevo por serie. El enlazador avisó de DllMain de xinput.lib. No reinstalar el ejecutable sin autorización.

    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw 'ocupado'}
    cmd.exe /d /c 'call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" && cmake --build build --target pal_diff coretest card_test catalog_ops_test unaligned_test ipu_test graphics_test play_pal_preview' *> build/diff-batch37.log
    & ./tools/Test-PalRpcDelivery.ps1
    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --diff --check --disc-strb --edges build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac *> build/swarm-batch37.log
    & ~/AppData/Local/Python/bin/python.exe -B tools/RankPalDiff.py build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --before build/pal-before-batch37.tsv
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py --prefixes

Captura original en carpeta build con TT_VERIFY_RPC=1 y TT_DISC absoluto, sin TT_CARD ni TT_PAD_SEQUENCE, cmd.exe /d /c "coretest.exe --stream <core-local.bin >NUL 2>rpc-boot37.log". Ver rpc37-final.log. El primer intento del oráculo rechazó Status de usuario en SYNC. El control de privilegios se conserva. Próximo paso verificar entrada y salida real de excepción, capturar cada señal y validar payloads IOP. 233 entradas siguen en 4fe324. No sumar pruebas de callbacks a los retornos globales.

## 30/12/2026 · Lote 36, respuestas RPC e interrupciones SIF

Compilación privada 5/5, auditoría 23/23, 1.056 comprobaciones de servicios sin diferencias y 168.064 lecturas MCSERV. Semillas 50 y 51. 17.413 de 24.529 entradas generadas y enlazadas alcanzaron retorno (+36, 13 antes sin comparar y 23 de prefijo). 5.934 solo prefijo y 1.182 sin comparar. Las matrices dieron 90.641, 63.590 y 47.279 vectores respectivamente, cero diferencias y ninguna pérdida de retorno. Ocho saltos pendientes. Se conservó el ejecutable público del lote 35.

Arranque privado sin tarjeta ni guion, 297 campos de vídeo, 53 interrupciones de temporizador, 0 informes de mando. La captura rpc-irq36.bin contiene 1.798 respuestas RPC_END a lo largo del arranque, 23 BIND y 1.775 CALL. El contador al final de la sesión indica 1.796 paquetes SIF y tiene alcance distinto. Verificados campos definidos, liberación del paquete, estado del cliente, retorno de IRQ y un rearme por respuesta. El control detectó 15 corrupciones deliberadas en copias en memoria. Se añadió validación de rango y manejador antes de escribir en eeBuffer.

Pruebas adicionales fuera del 23/23. Decodificación independiente desde 5010f0 con la tabla de skin-ram.bin, 1.432 casos síncronos y 66 condicionales de tarjeta con callback 4dfee0 sin diferencias en los efectos observados. Otros 300 sin iSignalSema requieren observar SignalSema y callback real. 1.798 comparaciones nativas hasta el retorno de 5015e8 con clientes aislados sin callback ni semáforo. No sumarlas al inventario global. No valida toda la carga útil del IOP ni la campaña.

Repetir la verificación guardada con & ./tools/Test-PalRpcDelivery.ps1 (build/rpc36-final2.log). Para recapturar preservar antes los ficheros, nunca truncar rpc-irq36.bin. El primer intento con --stream sin entrada binaria abortó. Usar core-local.bin por stdin y separar la salida binaria de stderr como en rpc-boot36d.log. Comandos desde la raíz con rg en PATH.

    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw 'ocupado'}
    cmd.exe /d /c 'call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" && cmake --build build --target pal_diff coretest card_test catalog_ops_test unaligned_test ipu_test graphics_test' *> build/diff-batch36.log
    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw 'ocupado'}
    $env:TT_DISC=(Get-Item -LiteralPath 'Tourist Trophy TRRS.iso').FullName
    $env:TT_VERIFY_RPC='1'; $env:TT_CARD=$null; $env:TT_PAD_SEQUENCE=$null
    Set-Location -LiteralPath build
    if(Test-Path rpc-irq36.bin){throw 'captura previa'}
    cmd.exe /d /c "coretest.exe --stream <core-local.bin >NUL 2>rpc-boot36d.log"
    $rc=$LASTEXITCODE; Get-Content rpc-boot36d.log -Tail 4;exit $rc
    # Volver a la raíz en una nueva sesión de pwsh.
    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --diff --check --disc-strb --edges build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac *> build/swarm-batch36.log
    & ~/AppData/Local/Python/bin/python.exe -B tools/RankPalDiff.py build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --before build/pal-before-batch36.tsv
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py --prefixes

Conservar pal-{prefix,pending}-before36.tsv y pal-before-batch36.tsv. Siguiente paso instrumentar SYSCALL 66 en 4fdf84 además de −67 en 4fdf94, capturar cliente+1c/+20 y tabla antes de cada IRQ. En la prueba condicional con skin-ram, evento 69 pasó por 478c08 y alcanzó 4fdf84. No asumir el mismo callback durante todo el arranque. 233 entradas siguen en 4fe324. FILEIO de IOPRP300.IMG contiene el registro de 80000001 (módulo 19910, offsets 2518/251c y 2538), falta validar disponibilidad en el estado CORE. SIFCMD BIND escribe +14/+1c y +20/+24/+28 en hexadecimal. No inferir +10/+18 sin estado del pool.

## 30/12/2026 · Lote 35, SYSCALL 119 y ejecutable de prueba

A petición del usuario se actualizó Tourist Trophy.exe en la raíz. SHA-256 AD759C965519F9C2CD07C54320ECC98AEB21F840E41D573846DBF9C17F440655. Anterior B992E53ED39FD3C4EBFEF0DF7B3F119E5A7B361ACB3BFFF077F59409F6FA2F47 en build/backup35-170f210e77db43d7a05ee0777846e57c/Tourist Trophy.exe, con preview.exe anterior en la misma carpeta. Copia probada en build/desktop35-170f210e77db43d7a05ee0777846e57c. --check y --boot-test devolvieron 0 con la ISO PAL, 297 campos, 53 interrupciones de temporizador y 1.796 paquetes SIF. --check repetido en raíz con salida 0. No se usaron partidas ni mando. Build local de prueba con TT_FAST_TRACE, sin certificar campaña, portabilidad o versión final.

Compilación 9/9, auditoría 23/23, 1.056 servicios y 168.064 lecturas MCSERV. Semillas 40–49. De 24.529 entradas generadas y enlazadas, 17.377 con retorno (+95, 65 de prefijo y 30 sin comparar), 5.957 solo prefijo y 1.195 sin comparar. Cero diferencias en 90.605 vectores de retorno, 63.582 de primera y 47.268 de segunda llamada. Sin pérdidas de retorno. Ocho saltos pendientes.

Session::receiveCommand valida la longitud de BIND y CALL antes de modificar el buzón. Ocho regresiones directas. TestPalSifSubmission compara registros, cambios de memoria, descriptores y comando de 64 bytes al alcanzar 4fe324. 644/709 casos de 227 entradas coinciden. Se excluyeron 53 descriptores de datos, 9 por presupuesto de escritura y 3 por cabecera. La carga útil completa, respuesta RPC, interrupción y rearme no se compararon. No sumar esta evidencia a retornos.

ABI privada de 3.504 bytes. Conservar build/pal-{pending,prefix}-before35.tsv y build/pal-before-batch35.tsv. Comandos utilizados con rg en PATH. Para otra compilación preservar primero los dos ejecutables actuales. No repetir la instalación sin nueva autorización.

    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw 'ocupado'}
    cmd.exe /d /c 'call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" && cmake --build build --target pal_diff coretest card_test catalog_ops_test unaligned_test ipu_test graphics_test play_pal_preview' *> build/diff-batch35.log
    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --diff --check --disc-strb --edges build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac *> build/swarm-batch35.log
    & ~/AppData/Local/Python/bin/python.exe -B tools/TestPalSifSubmission.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/RankPalDiff.py build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --before build/pal-before-batch35.tsv
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py --prefixes

Ver build/swarm-batch35.log, build/pal-sif-submission.tsv, build/profile35.log y build/prefix35.log. Próximo paso capturar el estado SIF previo a BIND con servicio observado, validar eeBuffer, sent, registro del manejador 5010f0, DMA y rearme. Investigar SID 80000001 sin asumir respuesta de servidor.

## 30/12/2026 · Lote 34, CACHE y CreateSema

Compilación privada 4/4. Auditoría 21/21 con tarjeta temporal, incluidos 168.064 cotejos MCSERV. 17.282/24.529 entradas enlazadas alcanzaron retorno (+203, de ellas 169 con prefijo previo y 34 sin comparar), 6.013 solo prefijo, 1.234 sin comparación. Cero diferencias en 90.510 vectores de retorno, 63.559 de primera llamada y 47.225 de segunda. Ninguna pérdida de retorno. Ocho saltos pendientes, sin prueba de campaña ni mando físico.

Se añadieron semillas 34–39, alias RAM 20000000–21ffffff, comparación de TagLo y los 128 tags limpios, DXLTG, DXWBIN y DXIN. CACHE 24 solo si se descarta coincidencia de página, sin DMA concurrente. El presupuesto de referencia crece a 6.144 instrucciones al alcanzar CACHE indexada. Seis barridos y tres copias por alias verificados. SYSCALL 64 en Flow con IDs 3–31 ocupados y hasta 16 altas consecutivas, límites 1–255, atributo cero. Se cotejan ID, límite y contador. 30 casos directos y 9 exclusiones. Sin validar borrado y reutilización en esta matriz.

Repetición de 757 casos históricos con misma semilla. 180 retornos nativos coincidentes de 55 entradas (122 vectores de creación y 58 de caché). 465 casos llegan a 4fe324. En el perfil actualizado 233 entradas de solo prefijo alcanzan allí SYSCALL 119. Verificar estado SIF y descriptores DMA antes de admitir esa ruta.

ABI privada de 3.408 bytes. Conservar build/pal-before-batch34.tsv y build/pal-{pending,prefix}-before34.tsv. Comandos en pwsh con rg en PATH. Auditoría ejecutada con acceso a enlaces físicos de la tarjeta temporal.

    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw 'ocupado'}
    cmd.exe /d /c 'call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" && cmake --build build --target pal_diff coretest card_test catalog_ops_test unaligned_test ipu_test graphics_test' *> build/diff-batch34.log
    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --diff --check --disc-strb --edges build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac *> build/swarm-batch34.log
    & ~/AppData/Local/Python/bin/python.exe -B tools/TestPalCacheAliases.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/CheckPalThreadCohort.py --cache-create
    & ~/AppData/Local/Python/bin/python.exe -B tools/RankPalDiff.py build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --before build/pal-before-batch34.tsv
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py --prefixes

Resultados en build/cohort34.log, pal-cache-create.tsv, profile34.log y prefix34.log. No ejecutar dos coretest simultáneos.

## 30/12/2026 · Lote 33, sincronización y memoria capturada

24.529 entradas generadas y enlazadas. 17.079 con retorno (+240, de ellas 227 con prefijo y 13 sin comparación previa), 6.164 solo prefijo y 1.286 sin evidencia. Sin pérdidas de retorno. Cero diferencias en 90.055 vectores de retorno, 63.500 de primera llamada y 47.154 de segunda. Hay 205 prefijos condicionales nuevos con receptor sintético, lectura de tabla y firma de instrucciones cotejada. No confirman destinos observados. Siguen 8 saltos pendientes.

El comparador de Flow incluye 41, 50, 66, 68 y 69 además de 47. Prioridades sin cambio de hilo, un despertar pendiente y semáforos binarios sintéticos 4–31. Comprueba permisos y prioridades finales. Excluye esperas bloqueantes y contextos no modelados. No valida por sí mismo el contrato de PS2. Dos ventanas capturadas de 16 KiB en total, con corrección del desplazamiento de TOP. Repetición histórica de 1.335 entradas de prueba, 206 coincidencias en 121 funciones (94 de 479e98, 90 de 69, 11 de 68, 7 de 41 y 4 de 50). VIF1 admite relleno 0 < CL < WL solo con ROW o protección. Sin pruebas de campaña ni mando físico.

Compilación privada 52/52 y reenlace incremental, CTest 4/4. Auditoría 19/20 en entorno restringido. card-check salió con 158 al crear un enlace físico. Repetición independiente fuera del entorno restringido correcta con 168.064 lecturas en build/card33-retest.log. No editar el resultado original de pal-audit.json.

Formato de prueba de 2.760 bytes. Preservar pal-{prefix,pending}-before33.tsv y pal-before-batch33.tsv en build. Repetir compilación y CTest del lote 32 con logs diff-batch33.log, diff-batch33b.log y ctest33.log. Comandos desde la raíz con PATH de rg del lote 32.

    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --diff --check --disc-strb --edges build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac *> build/swarm-batch33.log;exit $LASTEXITCODE
    & ~/AppData/Local/Python/bin/python.exe -B tools/CheckPalThreadCohort.py --kernel
    & ~/AppData/Local/Python/bin/python.exe -B tools/RankPalDiff.py build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --before build/pal-before-batch33.tsv
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py --prefixes
    Push-Location build
    .\card_test.exe *> card33-retest.log
    Pop-Location

Próximo paso. Revisar CACHE en 4fe7c4 (155 entradas de prefijo) y creación de semáforos en 4fdf64 (117). No ignorar efectos de caché. Los agentes agotaron cuota antes de entregar generate_siblings. La semilla 31 se implementó en DiffPal con firma y lecturas, sin exigir descriptor de miembro.

## 30/12/2026 · Relevo de SYSCALL 47

En pwsh 7 desde la raíz. Conservar build/pal-prefix-before32.tsv y build/pal-before-batch32.tsv. La auditoría usa la primera como regresión histórica obligatoria de 195 entradas. Compilación en diff-batch32.log y diff-batch32b.log. El enlazador avisó sobre DllMain de xinput.lib. Dos agentes alcanzaron su límite de uso en la revisión posterior. Las implementaciones ya estaban integradas. El segundo lote añade comparación explícita del hilo elegido y comprueba cambios de prioridad, sueño y despertar. Prevalece build/swarm-batch32b.log.

    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw 'ocupado'}
    cmd.exe /d /c 'call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" && cmake --build build --target pal_diff coretest card_test catalog_ops_test unaligned_test ipu_test graphics_test'
    ctest --test-dir build -R 'graphics_dma|ipu_setup|unaligned_memory|catalog_ops' --output-on-failure
    $env:PATH="$HOME\AppData\Local\Programs\Microsoft VS Code\resources\app\node_modules\@vscode\ripgrep\bin;$env:PATH"
    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --diff --check --disc-strb --edges build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac *> build/swarm-batch32b.log
    & ~/AppData/Local/Python/bin/python.exe -B tools/RankPalDiff.py build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --before build/pal-before-batch32.tsv
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py --prefixes
    & ~/AppData/Local/Python/bin/python.exe -B tools/CheckPalThreadCohort.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/TestPalThreadId.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/PalBudgetPaths.py build/pal-prefix-before32.tsv --native
    & ~/AppData/Local/Python/bin/python.exe -B tools/DiffPal.py --pc 100290 --seed 12

No ejecutar otra instancia de coretest durante los lotes de Flow. El formato privado pasó de 2.240 a 2.752 bytes. Para reproducir volcados anteriores usar su versión original. Los fallos nuevos con flow=true se reproducen con coretest.exe --pal-flow-diff y los argumentos de pal_diff, incluido skin-ram.bin. Los demás usan pal_diff.exe. En los perfiles, las semillas 12–15 tienen escenarios de planificación 1+semilla%3. No dar por ciertas otras respuestas de servicios.


Auditoría 20/20. De 24.529 entradas generadas y enlazadas, 16.839 alcanzaron al menos un retorno comparado (+921, de ellas 847 con prefijo previo y 74 sin evidencia anterior). Quedan 6.184 solo con prefijo (1.221 primera llamada y 4.963 segunda) y 1.506 sin comparación (−153). Cero diferencias en 89.408 vectores de retorno, 63.258 de primera llamada y 47.013 de segunda. Las matrices se solapan. Servicios 1.056 sin diferencias, 168.064 lecturas MCSERV, 9/9 reubicadas y 8/586 saltos pendientes. Sin candidata ni certificación de campaña.

Prueba adicional CheckPalThreadCohort fuera del 20/20. De 1.337 casos históricos de 617 entradas detenidos en 4fde54, con la misma semilla llegaron al retorno 215 casos de 110 entradas, todos coincidentes. La referencia excluyó 453 por límite, 320 por dominio de memoria, 320 por otra SYSCALL, 17 por 11.10.02 y 12 por JALR. Ver build/thread-cohort32.log y build/pal-thread-cohort.tsv. En toda la matriz de retornos, con otras semillas incluidas, 1.236 vectores de 456 entradas usaron el servicio.

Siguiente lote. De los 320 casos que llegan a otro servicio, 113 paran en 4fddf4 (41), 84 en 4fde84 (50), 56 en 4fdfa4 (68) y 47 en 4fdfb4 (69). Verificar precondiciones y efectos sobre colas y semáforos antes de ampliar el comparador. Entre los prefijos, 153 entradas alcanzan 479e98 fuera de la captura y 142 llegan a 4fdfa4. Priorizar capturas válidas sin rellenar memoria desconocida.

## 30/12/2026 · Relevo de retornos y MCSERV 12

En PowerShell 7 desde la raíz. Conservar build/pal-before-batch31.tsv como línea base de 2.339 sin cobertura y 8.014 solo con prefijos. Consultar build/diff-batch31.log y build/swarm-batch31b.log. En el entorno restringido, CreateHardLinkW falló en la prueba de tarjeta con retorno 158. La ejecución con permisos para enlaces físicos pasó sin modificar la prueba. El enlazador avisó sobre DllMain de xinput.lib.

    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw 'ocupado'}
    cmd.exe /d /c 'call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" && cmake --build build --target pal_diff coretest card_test catalog_ops_test unaligned_test ipu_test graphics_test'
    ctest --test-dir build -R 'graphics_dma|ipu_setup|card_persistence' --output-on-failure
    $env:PATH="$HOME\AppData\Local\Programs\Microsoft VS Code\resources\app\node_modules\@vscode\ripgrep\bin;$env:PATH"
    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --diff --check --disc-strb --edges build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac *> build/swarm-batch31b.log
    & ~/AppData/Local/Python/bin/python.exe -B tools/RankPalDiff.py build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --before build/pal-before-batch31.tsv
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py --prefixes

El segundo perfil conserva las primeras exclusiones de retorno de las semillas 12–15 en pal-prefix-stops.tsv. El primero cubre entradas sin ninguna comparación en pal-pending-stops.tsv. Ambos se regeneran después de la auditoría. Cada entrada puede aparecer en varias categorías. Reproducir la semilla 18 solo con --calls --edges y la misma traza. Las semillas 19–23 son sintéticas. PalVirtualFixtures valida el prefijo, sin llamar al método virtual. MCSERV 12 no certifica el resto de la tarjeta ni la progresión.

Auditoría final swarm-batch31b 18/18 y CTest seleccionadas 3/3. CORE 24.529 entradas generadas y enlazadas, 15.918 con retorno comparado, 6.952 solo con prefijos, 1.659 sin comparación. Las tres matrices suman 195.075 vectores sin discrepancias (85.683 al retorno, 62.951 hasta la primera llamada, 46.441 hasta la segunda). De 2.339 sin evidencia previa, 412 llegaron al retorno, 150 a la primera llamada y 118 a la segunda sin retorno. De 8.014 solo con prefijos, 1.330 llegaron al retorno. Ninguna pérdida de retorno anterior. Servicios 1.056 sin diferencias, 168.064 lecturas MCSERV, despacho reubicado 9/9. Siguen abiertos 8/586 JALR.

Siguiente lote. De los 6.952 solo con prefijo, 617 se detienen en 4fde54 con alguna semilla 12–15. Ejemplo 100290 con semilla 12, paso 96. Contrastar SYSCALL 47 con el hilo realmente activo en Flow antes de admitirlo en el comparador. No asignar un ID constante. Revisar 507040 (195 entradas) y 462e5c (193) por presupuesto. De las 1.659 sin comparar, 1.337 tienen alguna dirección baja y 521 algún JALR sin receptor válido. No sumar estas categorías. El código de MCSERV 12 está integrado con límites explícitos. No repetir el análisis de la rama como ausente.

## 29/12/2026 · Relevo de captura y scratchpad

Resultado vigente en build/pal-audit.json y build/swarm-snapshot30e.log. Auditoría 18/18, CTest seleccionadas 3/3, servicios 1.056 sin diferencias y 168.064 lecturas MCSERV. Sin prueba de mando físico ni candidata.

En pwsh 7, comandos de esta tanda. Compilación por objetivos en diff-snapshot30.log y recompilación privada final en diff-snapshot30e.log. Advertencia de enlace DllMain en xinput.lib. Primer AuditPal con --edges para las matrices falló por importación local de Path. Ya corregido. El perfil también cubre la exclusión previa al primer opcode por alias de retorno.

    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw 'ocupado'}
    cmd.exe /d /c 'call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" && cmake --build build --target pal_diff coretest card_test catalog_ops_test unaligned_test ipu_test graphics_test'
    ctest --test-dir build -R 'graphics_dma|ipu_setup|card_persistence' --output-on-failure
    $env:PATH="$HOME\AppData\Local\Programs\Microsoft VS Code\resources\app\node_modules\@vscode\ripgrep\bin;$env:PATH"
    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --diff --check --disc-strb --edges build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac *> build/swarm-snapshot30e.log
    & ~/AppData/Local/Python/bin/python.exe -B tools/RankPalDiff.py build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv
    & ~/AppData/Local/Python/bin/python.exe -B tools/ProfilePalPending.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/DiffPal.py --pc 367e10 --calls --seed 17 --edges build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv

Los casos de proceso con snapshot=true requieren añadir skin-ram.bin como quinto argumento del ejecutable privado tras core-local.bin. Los prefijos admiten JAL y JALR con entrada CORE identificada. La semilla 16 elige el primer receptor candidato por tabla y se registra en receivers. La 17 requiere --calls y --edges. El perfil pal-pending-stops.tsv muestra la primera exclusión por semilla 12–15 y entrada, con categorías solapadas. Conservar build/pal-diff-before-snapshot30.tsv como base.

De las 5.761 entradas antes sin comparación, 2.516 llegaron al retorno, 516 solo hasta la segunda llamada y 390 solo hasta la primera. Quedan 2.339. Ninguna entrada perdió su retorno ni toda su cobertura. En total, 14.176 entradas con retorno (73.761 vectores), 16.445 con primera llamada (58.504) y 12.080 con segunda (40.981). Cero diferencias en los tres lotes. Tras descontar solapamientos, 8.014 solo con prefijos. De 2.098 destinos JALR observados e indexados quedan 123 sin comparación. Permanecen 8/586 saltos sin destino concreto.

Próximo paso. En 43d798 revisar el objeto de +10 y la carga 43d7a4, en 42d250 la llamada de 42d274. Hay 1.748 entradas con alguna dirección baja, 633 fuera de la captura cargada y 591 con JALR sin resolver en alguna semilla. No admitir punteros nulos como memoria válida. El constructor 3836f0 llama a 34fb20. En 34fb58 y 34fb78 consta 43b660. Con la tabla 5dabd0 y cadena 5a81d0 el ensayo condicional se detiene en 462f34. Falta un contexto real antes de continuar esa cadena. Para MCSERV 12 investigar cambio de directorio por puerto y ranura según MCMAN 1f00 y 9d88. Conservar barra inicial y verificar rutas relativas, salida DMA y fallo antes de activar el selector.

## 29/12/2026 · Relevo de llamadas y STRB

Resultado final confirmado en pal-audit.json y swarm-multijal29d-audit.log. Pasaron 16/16 comprobaciones y 5/5 CTest seleccionadas. No se probó mando físico ni se preparó candidata.

En PowerShell 7, comprobar procesos antes de cada compilación. Los objetivos se compilaron por grupos. Para repetirlos juntos con cambios de fuentes usar

    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw 'ocupado'}
    cmd.exe /d /c 'call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" && cmake --build build --target pal_diff coretest card_test catalog_ops_test unaligned_test ipu_test graphics_test'
    ctest --test-dir build -R 'unaligned_memory|card_persistence|catalog_ops|graphics_dma|ipu_setup' --output-on-failure
    & ~/AppData/Local/Python/bin/python.exe -B tools/CheckPalActionContexts.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/DiffPal.py --pc 4457f0 --calls 4
    $env:PATH="$HOME\AppData\Local\Programs\Microsoft VS Code\resources\app\node_modules\@vscode\ripgrep\bin;$env:PATH"
    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --diff --check --disc-strb --edges build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac *> build/swarm-multijal29d-audit.log
    & ~/AppData/Local/Python/bin/python.exe -B tools/RankPalDiff.py build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv

Logs en build/diff-multijal29.log, diff-vif29.log, diff-child29b.log y swarm-multijal29d-audit.log. El enlazador avisó sobre DllMain de xinput.lib. No ejecutar el objetivo de escritorio. Las tres matrices se regeneran en paralelo con --diff. Para reproducir errores de proceso de pal_diff usar desde build el binario privado con argumentos pal-repro-<hash>.bin, salida nueva, listado nuevo y core-local.bin. Para diferencias de estado usar --pc y --seed con el mismo --calls N del lote afectado.

CORE conserva 24.529/24.529 entradas identificadas, con definición generada y símbolo enlazado en pal_diff. Se compararon 8.886 al retorno (61.069 vectores), 14.191 hasta la primera JAL (51.937) y 9.257 hasta la segunda (32.583), sin discrepancias. Las cohortes se solapan. Contando cada entrada una vez hay 8.886 con retorno, 9.882 solo con prefijos y 5.761 sin comparación. Las rutas acotadas no certifican funciones completas. Siguen abiertos 8/586 JALR, cinco desconocidos y tres excepcionales.

En 4457f0 llegaron dos vectores a la cuarta llamada sin diferencias y dos salieron del dominio de memoria. La semilla 0 alcanza 4fde50, antes de SYSCALL 47 en 4fde54. No simular GetThreadId sin un hilo válido. El siguiente paso es comprobar el contrato de hilo activo y reproducir 383800 y 367e10 con objetos capturados. El ranking build/pal-diff-next.tsv separa los dos prefijos. En la matriz de retorno quedaron 119.933 exclusiones de memoria, 33.860 por presupuesto y 5.704 por MMI 1c.08. Desglosar por suboperación. En STRB, conservar el éxito del programa 16 del hijo en el frame 39. Ver build/pal-action-contexts29.tsv antes de trabajar en las siete secuencias raíz pendientes.

## 29/12/2026 · Última verificación con datos CORE

Auditoría final 10/10, 1.056 comparaciones de servicios sin discrepancias y 168.064 lecturas MCSERV. La compilación de pal_diff exige ahora pasar core-local.bin como cuarto argumento del ejecutable privado. Los scripts ya lo hacen.

En PowerShell 7, mantener el PATH de rg de abajo. Antes de compilar comprobar que no haya coretest, ninja, clang, cl, msbuild o cmake activos. Usar el comando vcvars64 de abajo solo si cambian fuentes. Build por objetivos correcta en diff-div18.log, diff-fp18.log y diff-data18.log. Para un cambio solo del comparador C++ basta --target pal_diff. Las últimas pruebas usaron la copia nueva de Test-PalTransfers.ps1.

    & ~/AppData/Local/Python/bin/python.exe -B tools/DiffPal.py --pc 47b790
    & ~/AppData/Local/Python/bin/python.exe -B tools/TestPalFpHigh.py
    & ~/AppData/Local/Python/bin/python.exe -B tools/DiffPal.py --calls
    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --diff --check --disc-strb --edges build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-diff-data18-audit.log
    & ~/AppData/Local/Python/bin/python.exe -B tools/RankPalDiff.py build/swarm-copy-0213bf74-2c25-4c6e-a992-e5539fa08e0e/trace.edges.tsv

55.303 vectores al retorno, 49.478 hasta JAL, cero diferencias. 8.118 entradas con retorno, 10.011 solo con prefijo y 6.400 sin ambos. Nuevo orden de trabajo en build/pal-diff-next.tsv. De 2.098 destinos JALR del inventario vistos en esta traza, 295 con retorno, 1.407 solo con prefijo y 396 sin comparación. La prioridad deriva de sitios distintos, no de frecuencia. 4457f0 recibe 192 sitios y encuentra opcode 10 hexadecimal (COP0). Seguir su llamada 452e80 y comparar estado CP0 antes de admitirla. 383800 y 367e10 reciben 119 y 47 sitios y requieren objetos fuera del dominio. Preparar fixtures con memoria real comprobando precondiciones, sin inventar datos del sistema. Para prefijos añadir --calls al reproducir por --pc y --seed.

MCSERV 18 ya tiene rama para directorios persistidos. Quedan raíz TMC1 sin longitud histórica, ficheros y siete selectores. No ejecutar 16/17 sobre partidas, ambos son destructivos. Mantener el rechazo explícito mientras falte soporte de estado sin formato. Siguen abiertos los 8 JALR y la compatibilidad completa.

## 29/12/2026 · Relevo diferencial

PowerShell 7 en raíz. Primer AuditPalRoutes falló por falta de rg en PATH. Añadir solo en la sesión. Comprobar procesos antes de compilar y no lanzar el destino general de escritorio.

    $env:PATH="$HOME\AppData\Local\Programs\Microsoft VS Code\resources\app\node_modules\@vscode\ripgrep\bin;$env:PATH"
    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw 'ocupado'}
    cmd.exe /d /c 'call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" && cmake --build build --target pal_diff coretest card_test catalog_ops_test'
    ctest --test-dir build -R "card_persistence|catalog_ops" --output-on-failure
    pwsh -NoProfile -File tools/Test-PalTransfers.ps1
    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --diff --check --disc-strb --edges build/swarm-copy-47eac67b-be1e-4fb2-b517-36156cdac075/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-diff-audit.log
    & ~/AppData/Local/Python/bin/python.exe -B tools/DiffPal.py --pc 1005b8 --seed 0
    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPalMcserv.py

Ejecución incremental por objetivos, 2/2 CTest, arranque ES 850 por guion, auditoría 8/8. Tras la auditoría se amplió y ejecutó por separado AuditPalMcserv para producir pal-mcserv-clients.tsv. 5.017 entradas comparadas en 35.813 vectores sin diferencias. Consultar pal-diff-coverage.tsv para exclusiones por PC. Los casos con PC o semilla explícitos preservan el informe completo. No confundir 24.529 símbolos enlazados con equivalencia. Diagnóstico de primera diferencia al retorno, no paso a paso. Avisos de getenv y DllMain de xinput.lib.

Prioridad siguiente, seguir 48b498 → 4e0af0 → 4e0bb0 (selector 18) → MCSERV ee4 → MCMAN export 23, verificar contrato con RAM centinela y tarjeta temporal antes de implementar. Investigar 16/17 sin formatear partidas, y 53 sin suponer que corresponde a 51. GetInfo d8c condiciona sus salidas a +c/+10/+14, el puente escribe tres campos siempre. En la nueva traza hay peticiones 0/0/1 y 1/1/1. No inventar los bytes indeterminados de la DMA. Ampliar el oráculo con un dominio de memoria mayor y FPU, VU y excepciones. Siguen pendientes los contextos STRB y el mando físico.

Categoría 5 excepcional para 50d368, 5117d8 y 53ef68. Categoría 6 desconocida para 2cbf60, 32cac4, 337b10, 33c390 y 489138. Las hipótesis de lista de 337b10 no están demostradas globalmente. Véanse los antecedentes debajo.

## Recursos STRB de la ISO y llamadas condicionales · 8 JALR pendientes

Sin nuevos destinos positivos. Inventario de 586 sitios, 10 históricos y 568 con evidencia aislada o condicional. Quedan 8, tres con tablas candidatas. Sin conducción, cambios del ejecutable público ni escritura en partidas personales.

- Integración central, tools/CheckPalDiscStrb.py y tests/pal_disc_strb_tests.inc. Firma STRB contrastada con REA en skin-ram.bin a 1a22e80. Se inspeccionaron 7.026 registros comprimidos con cabecera c5eef7ff al inicio de sector y la ISO en bruto. 62 recursos comprimidos y 5 directos que cumplen el formato (tabla a +208 y base cero). 67 apariciones, 47 contenidos distintos por igualdad de bytes. Copia local privada ignorada build/pal-disc-strb-local.bin, nunca distribuir. No cubre otros formatos ni contenedores anidados.
- La rutina original 32b230 retornó con pila restaurada en los 67 casos. 1.658 descriptores, 151 botones, 564 referencias de estado válidas sin acciones. Punteros, tamaños y bytes de 1.459 entradas de programa comprobados tras reubicar (93 secuencias distintas, 137 entradas de acción raíz contando repeticiones). No implica haber ejecutado todos los programas. No se asignó ningún destino a 33c390.
- Agente list_guard, tools/CheckPalListAlias.py. 337aec evita 337b10 con pila alineada, nodo válido, lista íntegra y temporal intacto. 779 muestras, 233 pares distintos, residuos 0 y 8 módulo 16. Agente callback, tools/CheckPalCallbackWrites.py. 21 palabras borradas, cuatro registros en +50, siete campos de +54 nulos por captura para 489138. Los dos llamadores directos de 2cbf60 pasan cero. No se descartan alias calculados.
- Agente card_next, src/runtime/pal_card.hpp y tests/card.cpp. Al montar se exige un solo bit de tipo 10 o 20 hexadecimal. Seis casos de corrupción de tipo en tarjeta temporal.
- Antes de compilar comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. Con vcvars64 ejecutar cmake --build build --target coretest card_test y ctest --test-dir build -R card_persistence --output-on-failure (1/1). Incremental posterior solo coretest. Logs swarm-disc8.log y swarm-strb8.log, avisos getenv y DllMain de xinput.lib. Arranque pwsh -NoProfile -File tools/Test-PalTransfers.ps1 sobre copia ES con hash conservado. Límite 850, 727 campos, 128 IRQ, 725 informes por guion y 16.892 pares, sin escritura en 124.

    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --disc-strb --edges build/swarm-copy-00e8f9dc-1f4f-49a3-81ea-53665b6346ca/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-disc8-audit.log

Auditoría 4/4, 1.056 comparaciones de servicios sin diferencias y 168.064 lecturas comparadas de MCSERV. Próximo paso identificar los llamadores y contextos reales de los programas distintos de los 33 ya ejecutados, seguir las escrituras a los handles antes de 32cac4 y 33c390 y comprobar alias de manejadores. No asumir que todas las acciones se pueden llamar con el contexto de skin-ram. No hay candidata completa.

## Scripts STRB originales y validación de tarjeta · 8 JALR pendientes

Auditoría integrada 4/4, 1.056 comparaciones de servicios sin diferencias y 168.064 lecturas comparadas de MCSERV. De 586 sitios, 10 históricos, 568 aislados o condicionales y 8 pendientes (3 con tablas candidatas). 1.356 observaciones aisladas de condiciones, incluidas repeticiones. Ninguna habilita esos ocho saltos. Sin conducir, modificar partidas personales, publicar ni sustituir el ejecutable público. Sin candidata completa.

- Integración, tests/pal_root_script_tests.inc y tests/pal_caller_tests.inc. 33/33 entradas de acción de 1a7e490 y 1a7e780 (17 y 16) sobre copias independientes de skin-ram.bin con handle vacío. El primer supuesto de frame cero falló al estar la raíz capturada en 52. Se usa el frame de cada entrada de la tabla original, sin asumir continuidad temporal. Ejecución desde 32ca1c pasando por 511758, 337328, 338fb0 y 339048. Verificados código y longitud, retorno a 339010 con pila restaurada, publicación en el handle, bytes intactos y llegada a 32cd58 con enlace 32caf8.
- tools/AuditPal.py rechazó inicialmente los destinos adicionales de 337a70 y 338150 y luego 33895c. Confirmados en RAM los métodos de tabla +34 (3376f0, 33c8b8), +44 (330c98, 3381d0) y callback 27bc20 en 1a7e7b0. Ahora exige los conjuntos completos, las 33 acciones distintas y los tres pases de hijos. Son cinco destinos nuevos en sitios ya contabilizados.
- Agente child_scripts, tests/pal_child_script_tests.inc y tools/CheckPalButtons.py. Cinco creaciones anidadas por captura, 15/15 verificadas hasta retornar al creador. La segunda captura fallaba por reutilización del heap. Se recarga la imagen antes de cada serie. 6 recursos STRB contando repeticiones, 24 botones, 90 referencias válidas y ninguna con acciones. Solo se encontraron las tres imágenes compatibles en build.
- Agente guard_scripts, tools/CheckPalGuardSources.py. Comprobados CORE, referencias directas, literales, pares LUI acotados, cinco tablas con 28 selectores nulos y nueve posiciones vacías en tres capturas. No descarta alias calculados. Ambos análisis se ejecutan con --check --edges.
- Agente card_scripts, src/runtime/pal_card.hpp y tests/card.cpp 140–143. Montaje comprueba clave, nombre y terminador antes de aceptar una tarjeta. Se conserva relleno tras NUL. Pruebas sobre tarjeta temporal.

Comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. Con vcvars64 ejecutar cmake --build build --target coretest card_test y ctest --test-dir build -R card_persistence --output-on-failure (1/1). Incremental posterior solo coretest, aviso de enlace DllMain de xinput.lib. Desde build con TT_TRACE_TRANSFERS=1 ejecutar ./coretest.exe --pal-caller. Logs swarm-script8.log y swarm-script8-check.log. Desde raíz pwsh -NoProfile -File tools/Test-PalTransfers.ps1 con copia ES, límite 850, 727 campos, 128 IRQ, 725 informes por guion, 16.892 pares, cero escrituras en slot 124 y hash de copia intacto.

    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-11fafa51-35f9-4060-a7d6-ceb9dbca25da/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-script8-audit.log

Siguiente paso. Seguir escrituras indirectas al handle durante reentrada y buscar recursos STRB adicionales fuera de las tres RAM, sin fabricar callbacks ni receptores. Analizar posibles alias en registros y manejadores de asignación. Sigue pendiente demostrar progresión completa, mando físico y multijugador.

## Condiciones instrumentadas, asignación real y respaldo transaccional · 8 JALR pendientes

Sin nuevos destinos positivos. 586 sitios de partida, 10 históricos y 568 con evidencia aislada o condicional. Quedan ocho sin destino, tres con tablas candidatas. 495 observaciones de condiciones en pruebas aisladas (incluyen repeticiones), dos durante el arranque en español, ambas con argumento nulo para 2cbf60. No se ha demostrado que sean inalcanzables en todos los estados. Sin conducción, cambios de partidas personales ni modificación del ejecutable público.

- Integración central, tests/flow.hpp y tools/AuditPal.py. TT_TRACE_TRANSFERS registra PAL guard con sitio, bloque, dirección de referencia y valor. pending_guard_counts separa los casos aislados del log asociado a --edges. Un fallo por falta de import de Path y otro por sobrescribir la traza de llamadas al leer las trazas de heap se corrigieron antes de la auditoría final. Las trazas antiguas sin instrumentar dan null. En tests/pal_ex10_tests.inc probé la segunda modalidad de 50d290 con puntero de reanudación, 28 por captura, 84 adicionales a las 336 comparaciones anteriores. Sigue sin haber selectores no nulos.
- Agente handle8, tests/pal_link8_tests.inc. 32cac4 y 33c390 se evitan con descriptor sin scripts, ahora pasando por 511758 y 337328 completos hasta publicación. 337968 completo con heap de las capturas, dos inserciones por captura, sin alias entre nodo+8 y sp+60. La integración corrigió la expectativa del iterador devuelto en 337af0 tras comprobar la carga de sp+0 en 337ae0. Es el centinela anterior en lista vacía. Sigue pendiente analizar la reentrada con scripts.
- Agente handlers8, tests/pal_reg8_tests.inc. Reubicación de 39 grupos y 84 descriptores por captura con los dos llamadores de 2cbf60. Tres registros de callbacks y comprobación con 46 objetos por captura, 488eec usa +50+12*n, distinto de +54+12*n en 489138. Los agentes agotaron cuota tras entregar estos archivos. Compilación y pruebas centralizadas.
- Agente card8, src/runtime/pal_card.hpp y tests/card.cpp 134–139. Copia a .bak.new y sustitución del respaldo tras copia completa. Fallos durante preparación y reemplazo mediante bloqueo de archivos sobre copia privada, comprobación del respaldo y reintento.

Comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. Con vcvars64 ejecutar cmake --build build --target coretest card_test. ctest --test-dir build -R card_persistence --output-on-failure pasó 1/1. Incrementales posteriores solo coretest, aviso lld-link sobre DllMain de xinput.lib. Desde build con TT_TRACE_TRANSFERS=1 ejecutar ./coretest.exe --pal-caller. Logs swarm-g8.log y swarm-g8-check.log. Desde raíz pwsh -NoProfile -File tools/Test-PalTransfers.ps1 con copia ES, límite 850, 727 campos, 128 IRQ, 725 informes por guion, 16892 pares, ninguna escritura al slot 124 y hash de copia intacto.

    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-604b4e7b-ce42-46db-8489-99ebdbc53ff6/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-g8-audit.log

Resultado 4/4, 1056 comparaciones de servicios sin diferencias y 168064 lecturas MCSERV. Próximo paso, recuperar descriptores con acciones desde las capturas y trazar reentradas en 337328. Verificar alias calculados de los registros y escrituras en 5a81b8/57c60c. Los ocho siguen en build/pal-indirect-remaining.tsv. Evitar recontar controles negativos como destinos.

## Intérprete de expresiones y pruebas de condiciones · 8 JALR pendientes

10 → 8, tres con tablas candidatas. 586 sitios de partida, 10 históricos y 568 con evidencia aislada o condicional. Dos nuevos sitios con destinos concretos. Auditoría 4/4. Sin conducción, cambios de partidas personales ni modificación del ejecutable público. No acredita compatibilidad completa.

- Integración central, tests/pal_nested_tests.inc. La cabecera 9ec300 enlaza por +7c con el entorno que apunta de vuelta a ella y en +14 guarda un receptor con tabla 5bb1d8 en las tres capturas. Programa de prueba de un registro desde 2e5060, opcodes C0 y C1 de la tabla 5f6140. 2e4f04 → 266120 y 2e4f8c → 266090. Comprobados argumentos, avance y valores de pila con selectores 0 y 3. Se detiene después del segundo resultado. No hay evidencia de un archivo real con esa secuencia. tools/AuditPal.py comprueba trazas y añade pending_guard_observations a indirect_batch para distinguir condiciones verificadas de destinos concretos y avisar de nuevas aristas.
- Agente exception10, tests/pal_ex10_tests.inc. 112 comparaciones por captura (336), cinco tablas, 28 intervalos sin selector en +12, sin llamada a 50d368. Los gestores 5a81b8 y 57c60c están vacíos ante 5117d8/53ef68. 511740 escribe el primero y aún no se ha demostrado una instalación. No poner callbacks ficticios.
- Agente handle10, tests/pal_h10_tests.inc. 32cac4 y 33c390 reciben un handle vacío antes de 337328. Se verifica la continuación por separado si sigue vacío. El ensayo inicial se detenía en un delay slot 33c3bc y falló la lectura posterior. La integración añadió el segundo handle en +74 y ejecuta hasta retorno. 33c410..424 solo modifica +8 del enlace antiguo, +4 permanece sobre sí mismo. Falta seguir el constructor con sus scripts y reentrada. 337b10 requiere igualdad entre sp+60 y nodo+8 tras enlazar, incompatible con una reserva separada de la pila en el camino probado.
- Agente card10, src/runtime/pal_card.hpp y tests/card.cpp 130–133. Rechazo de directorios con datos y entradas con padre inexistente o no directorio antes de actualizar la copia de seguridad. Pruebas sobre imagen privada con dos inversiones independientes de bit de tipo, respaldo y restauración en la misma instancia.

Comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. Con vcvars64 ejecutar cmake --build build --target coretest card_test. ctest --test-dir build -R card_persistence --output-on-failure pasó 1/1. Incrementales posteriores solo coretest, aviso lld-link sobre DllMain de xinput.lib. Desde build con TT_TRACE_TRANSFERS=1 ejecutar ./coretest.exe --pal-caller. Logs swarm-g10.log y swarm-g10-check.log. Desde raíz pwsh -NoProfile -File tools/Test-PalTransfers.ps1 con copia ES, límite 850, 727 campos, 128 IRQ, 725 informes por guion, 16892 pares, ninguna escritura al slot 124 y hash de copia intacto.

    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9a985490-47f2-4839-afce-b4df024e67f4/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-g10-audit.log

Resultado 4/4, 1056 comparaciones de servicios sin diferencias y 168064 lecturas MCSERV. Próximo paso en build/pal-indirect-remaining.tsv. Ocho casos abiertos. Para 489138 los stores de 488b30 y 488b38 van a +5c y +68, no a las posiciones leídas +54 y +60. Investigar registros indexados. Para 2cbf60 los dos llamadores directos pasan cero. Buscar otras entradas. Mantener los seis casos restantes descritos arriba en seguimiento sin atribuirles destinos por hipótesis.

## Registro de callbacks y condiciones de llamada · 10 JALR pendientes

20 → 10, cinco con tablas candidatas. 586 sitios de partida, 10 históricos y 566 con evidencia aislada o condicional. Diez sitios nuevos y 12 pares de PC y destino. Los tres agentes agotaron cuota sin entregar cambios. Integración central en tests/pal_nested_tests.inc, tests/pal_tree35_tests.inc y tools/AuditPal.py. Sin cambios del runtime ni del escritorio, sin conducción ni acceso a partidas personales.

- 2f3c38 y 2f3c60 desde registros 5814a8/5814c0, hasta entrada sin destruir recursos. 2bfb64 con constructor 2be518 y sufijo 2bfb44 (2bfb48 interior). 48ed34 con modos de salto de línea, hasta escritura sin enviar nada al host. 47e180 con sección privada y terminador. 338924 desde 1ec0c0 con un registro y nombre de prueba, retorno y marca 80. 33895c recupera por 32d430 los tres callbacks registrados por 32d410. Inicio corregido de 1ceafc a 1ceaf8 y análogos.
- 431a50 y 431f20 → 44aa20 con valor real del árbol hermano de 35b5ec, clave del primer nodo. Búsqueda sin caché desde 447cf8 por tramos, sin bloqueo ni actualización de caché. Corregido enlace de 447d80 a 447d88, parar allí antes de destruir temporales sin caché. 431f44 → 451fc0 con constructor 451b58 y cadena vacía. Esto solo acredita los consumidores para esa entrada, no la clave del fichero ni todos los tipos posibles.
- Pruebas negativas en las tres capturas, sin descontar sitios. 2cbf60 recibe callback nulo en 2cb878 y 2cc694 y se comprueba una iteración. 489138 recorre siete entradas nulas desde 59b150+54. 337b10 no se alcanza con nodo privado válido, 337aec bifurca a 337b20. No se declaran inalcanzables para otros estados.

Comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. Con vcvars64 ejecutar cmake --build build --target coretest. Aviso lld-link sobre DllMain de xinput.lib. Desde build con TT_TRACE_TRANSFERS=1 ejecutar ./coretest.exe --pal-caller. Logs swarm-g20.log y swarm-g20-check.log. Desde raíz con la traza histórica existente:

    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-4d397627-08a5-49ae-b421-27f492ddd488/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-g20-audit.log

Resultado 4/4, 1056 comparaciones de servicios sin diferencias y 168064 lecturas MCSERV. Próximo paso en build/pal-indirect-remaining.tsv. 2e4f04 y 2e4f8c consumen a3 de 2e4750 desde +14 del objeto de 2e4fd8 o 2e5060. 32cac4 y 33c390 requieren puntero tras 337328. Investigar 50d368 y 5117d8 en manejo de excepciones. En 53ef68 seguir escrituras del global 57c60c y distinguir salida por syscall 4 de llamada con puntero no nulo. Revisar las tres condiciones negativas antes de atribuirles un destino.

## Accesores, árboles y respaldo de tarjeta · 20 JALR pendientes

35 → 20 pendientes, 13 con tablas candidatas. 586 sitios de partida, 10 históricos y 556 con evidencia aislada o condicional. 15 sitios y 23 pares origen/destino nuevos. Sin conducción ni cambios en ejecutable público o partidas. La validación no demuestra compatibilidad de campaña.

- Integración central, tests/pal_nested_tests.inc, pal_caller_tests.inc y tools/AuditPal.py. 10e0e8/10e248/111634 y 108970 desde el global 5818d4, dos accesores hasta retorno. 2cfd3c tras validación de búfer aislada, tres lectores de cuatro objetos del registro, solo hasta entrada. 2cb6a4 con ambos receptores globales, se corrigió la expectativa de tamaño del ensayo para 57fdd8. 2c78a0 desde 10f96c por el primer elemento de la lista +60, campo +18, puntero +4 y tabla +241cc. Retornos 0 y 1 en 205770 y 2a10e0.
- Agente obj35, tests/pal_obj35_tests.inc. 27c15c y 27c178 con tres constructores hasta retorno, 27e434 con dos variantes derivadas, 27a1e4 con selección y copia separadas y 255538 con proveedor nulo. Agente tree35, tests/pal_tree35_tests.inc. 35b5ec y 35b624 con árbol hermano +28 del mismo tipo en copia privada pues +24 está vacío. 54f8fc → 3bb848 sobre evento construido por 3c66a8, predicado 54ad28 positivo con listas y relación +60 suministradas. Se ejecuta al final de cada copia desechable por la referencia débil del evento.
- Agente card35, src/runtime/pal_card.hpp y tests/card.cpp 126–129. Validar longitud de directorio antes de publicar y respaldar. Una imagen completa con 8195 entradas retenidas superaba mount y fallaba después en available. Rechazo, respaldo y restauración en directorio temporal verificados.

Comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. Con vcvars64 la primera compilación falló al invocar un pwsh inexistente en la regla de core.inc. Regenerar con cmake -S . -B build y compilar con cmake --build build --target coretest card_test. ctest --test-dir build -R card_persistence --output-on-failure pasó 1/1. Incrementales posteriores solo coretest, aviso lld-link sobre DllMain de xinput.lib. Desde build con TT_TRACE_TRANSFERS=1 ejecutar ./coretest.exe --pal-caller. Logs swarm-g35.log y swarm-g35-check.log. Desde raíz con la traza histórica existente:

    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-4d397627-08a5-49ae-b421-27f492ddd488/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-g35-audit.log

Resultado 4/4, 1056 comparaciones de servicios sin diferencias y 168064 lecturas MCSERV. Próximo paso en build/pal-indirect-remaining.tsv. Rastrear s3 en 431a50 y 431f20 y el resultado en 431f44 desde 2fe818. Revisar referencias no directas a 2cbef8, los dos JAL conocidos pasan cero para 2cbf60. No forzar enlaces de 337b10 ni asumir que el handle de 32cac4 sigue poblado tras 32ca68.

## Despacho de objetos y recuperación de tarjeta · 35 JALR pendientes

60 → 35 pendientes, 25 con tablas candidatas. 586 sitios de partida, 10 históricos y 541 con evidencia aislada o condicional. 25 sitios y 27 pares origen/destino nuevos. Sin conducción, cambios de partidas ni sustitución del ejecutable público. No acredita campaña completa.

- Agente family60, tests/pal_family60_tests.inc y pal_free_tests.inc integrados en pal_caller_tests.inc. 20 sitios. Constructores 1b9f08/1c0fd0, tramos de 1a48e8, receptores desde 57fd34, RTTI 511288 y elemento +4840, lista privada de libres con dos etiquetas y caso vacío, constructor 2789e0. La lectura inválida en machine.hpp:269 se corrigió en el ensayo 1a5168 siguiendo la carga del padre de 1a513c. El sitio 1e566c solo se ejecutó en skin-ram por requerir un segundo elemento. Varios tramos terminan en la entrada del método o empiezan tras bloqueos.
- Integración central, tests/pal_nested_tests.inc, pal_family60_tests.inc y tools/AuditPal.py. 25d124/150 al retirar y reponer el receptor real de +e4c4. 310f50 con cuatro subobjetos de 8f3530. Inicio corregido de 3132c4 interior a 3132c0. 24f184 tras 31c118 índice 7 y vector unitario de prueba. 26b204 desde 26b1d0 hasta retorno con verificación de escritura y restauración en la copia.
- Agente card60, src/runtime/pal_card.hpp y tests/card.cpp. Se publica la tarjeta solo después de validar la imagen completa y crear el respaldo. Antes una imagen truncada dejaba entradas parciales que impedían reintentar. Integración central añadió reconstrucción de la ruta desde el nombre base para evitar prefijos relativos repetidos y amplió la prueba 121–125. Solo archivos privados temporales. Sin cambios de formato.

Verificar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. Con vcvars64 ejecutar cmake --build build --target coretest card_test. ctest --test-dir build -R card_persistence --output-on-failure pasó 1/1. Incrementales posteriores solo coretest, aviso lld-link sobre DllMain de xinput.lib. Desde build con TT_TRACE_TRANSFERS=1 ejecutar ./coretest.exe --pal-caller. Logs swarm-vec.log y swarm-vec-check.log. Desde raíz con la traza histórica anterior:

    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-4d397627-08a5-49ae-b421-27f492ddd488/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-vec-audit.log

Resultado 4/4, 1056 comparaciones de servicios sin diferencias y 168064 lecturas MCSERV. Próximo paso en build/pal-indirect-remaining.tsv. 2cbf60 usa s2 tomado de a1 en 2cbef8. En 2cb878 y 2cc694 los dos JAL directos llevan a1 cero. Buscar referencias indirectas antes de clasificarlo. 32cac4 requiere que el constructor repueble el handle tras 32ca68, 337b10 requiere igualdad de enlaces tras 337ab0. No forzar esas ramas con tablas arbitrarias. Continúan 35b5ec/35b624 y 54f8fc.

## Registro de serialización y flujo de 20 elementos · 60 JALR pendientes

68 → 60, 48 con tablas candidatas. 586 sitios, 10 históricos y 516 con evidencia aislada o condicional. Ocho sitios nuevos y 23 pares de PC y destino en tests/pal_nested_tests.inc y tools/AuditPal.py. Sin modificar el runtime, las partidas ni el ejecutable público. No hubo conducción. Sin aportaciones paralelas confirmadas en este lote.

- Registro 581080 en tres capturas, 2cfe58 con seis fábricas y cuatro objetos, dos resultados nulos. 2cfe98 y 2cfea8 comprueban la vuelta al registro y liberación. 19c61c hasta entrada de 2cfc80 con argumentos auxiliares. Cinco caminos desde retorno de reserva 196938/968/998/9c8/a10, bit 2 de +48 como entrada explícita para 1987f4. Tres variantes de 19c5c8 llaman a 19db58 o 19dbe0 y devuelven ReplayData o GhostData vía 2cfe38. No acredita la reproducción completa.
- 31d334 y 31d428, receptor 8f3530. Los recorridos 31d2f0, 31d368, 31d3e0 y 31d368 se ejecutan hasta retorno. Se corrigió el ensayo que se detenía dos veces en la misma llamada y el cálculo de tamaño, pues 311570 suma 24 a 40. 18 × 40 + 2 × 64 = 848 bytes. Coinciden los 848 bytes serializados tras leer y volver a escribir en otro búfer en cada captura. Centinelas y cursores comprobados. Esto mide consistencia interna, falta referencia independiente PS2.

Comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. Con vcvars64 ejecutar cmake --build build --target coretest. Desde build con TT_TRACE_TRANSFERS=1 ejecutar ./coretest.exe --pal-caller. Logs swarm-ser.log y swarm-ser-check.log. Auditoría desde raíz con la traza histórica existente.

    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-4d397627-08a5-49ae-b421-27f492ddd488/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-ser-audit.log

Resultado 4/4, 1056 comparaciones de servicios sin diferencias y 168064 lecturas MCSERV. Próximo paso en 310f50, rastrear argumentos de 3132d8, 3132f0, 313308 y 31331c hasta demostrar si usan esas tablas. No asumir el receptor por la posición +20. Siguen abiertos 35b5ec, 35b624 y 54f8fc.

## Despacho de colecciones, mensajes y objetos · 68 JALR pendientes

110 → 68 pendientes, 55 con hipótesis de tabla. De 586 hay 10 históricos y 508 con evidencia aislada o condicional. Se añadieron 42 sitios y 48 pares origen/destino. AuditPal exige los destinos y marcas de prueba en tres capturas. Cambios en pruebas y auditoría, sin cambios de ejecución del juego ni del escritorio público. Sin conducción.

- Integración central, 30 sitios. tests/pal_nested_tests.inc y pal_callback_tests.inc. 18 llamadas de 3f6cxx a 3f7e94 con arrays anidados privados construidos mediante 436a70/436ef8 y elementos de 1ff7078 y 1ff70fc. Se corrigió el inicio interior 3f6c78 a 3f6c34. Falta demostrar el origen en archivos y la secuencia completa. Dos comparadores 53e634/658 hasta retorno, filtros 577670/6b8 sobre 12 entradas, cuatro sitios 39e350/418/598 y 39faf0 con tablas 5c7658 y 5a8b90, dos destinos de 50ffe8 con getters 512260/5155f8 y dos despachos 38f29c/364 desde constructor parcial. 54f8ac → 54abb8/54ad28 por stores 36f418/371764 y paso del par por 373f10 y 38e0c8. Lista privada de un nodo. Tramos de bloqueo y callbacks probados por separado o hasta su entrada.
- Agente RPC, cinco llamadas 2f8b24..2f8ea0 → 53bd60 en pal_message_tests.inc. tests/card.cpp 119–120 comprueba escrituras DMA de 8191/8192/8193 y descriptor inválido tras un bloque. Agente de tarjeta, cuatro sitios 22a9c4/e0 y 22aa40/60 en pal_component_tests.inc. La ejecución detectó la predicción errónea 2a9de8. Se contrastaron CORE y RAM, tablas 5b7e48/5b7fa8, destinos 2a9be0/237960/237778/237980. Agente de kernel, tres sitios en pal_pool_tests.inc con pasos 0x70 y 0x260, corregida colisión con macro small de Windows.

Antes de compilar comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. Con vcvars64 ejecutar cmake --build build --target coretest card_test y ctest --test-dir build -R card_persistence --output-on-failure. Pasó. Último enlace incremental de coretest con aviso lld-link sobre DllMain importado de xinput.lib. Desde build con TT_TRACE_TRANSFERS=1 ejecutar ./coretest.exe --pal-caller. Logs swarm-nested-check.log y swarm-list-check.log. Desde raíz se reutilizó la traza anterior para el inventario histórico.

    & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-4d397627-08a5-49ae-b421-27f492ddd488/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-list-audit.log

Resultado 4/4, 1056 comparaciones de servicios sin diferencias y 168064 lecturas MCSERV. Próximo paso en build/pal-indirect-remaining.tsv. 54f8fc necesita predicado positivo y lista válida en +1c. Para 35b5ec y 35b624 rastrear el árbol de +24 desde 105e1c, nodo +14 y slots 4c/21c. No basta con tablas coincidentes. En 1a1c78 el fallo anterior de flow.hpp:1679 es una condición compuesta. Registrar r3, r4, current y workers.size() antes de atribuirlo a falta de hilo. 5117d8 y 53ef68 siguen sin puntero en las capturas.

## Receptores enlazados y espacio de subdirectorios · 110 JALR pendientes

125 → 110 pendientes, 94 con hipótesis de tabla. De 586 hay 10 históricos y 466 con evidencia aislada o condicional. tests/pal_backlink_tests.inc usa el global 57fd34, +84 y vuelta por +6c, tablas 5b8160 y 5bc600. Doce sitios con receptores de RAM y entradas auxiliares. Se corrigió la condición de MOVZ del ensayo 106b84. Tres sitios adicionales 1a157c/1a1e84/1a1edc con almacenamiento privado y fragmentos 1a1ccc, 1d17cc y 1a1cd8. AuditPal exige conjuntos de destinos y tres capturas. No se acredita el constructor completo. En build/swarm-pair2-check.log, al ejecutar 1a1c78 con sesión aislada falló la comprobación de hilo de WakeupThread en tests/flow.hpp:1679. Se mantiene la comprobación. Reintentar desde una sesión inicializada con workers y heap reales.

MCMAN 9344. pal_card.hpp cobra un clúster por cada dos entradas de subdirectorio, incluidos . y .., reserva crecimiento antes de crear y conserva capacidad al borrar y recargar. Pruebas 114–118. Sigue pendiente la raíz, sin longitud persistente en el formato actual. No modificar las tarjetas antiguas para añadirla. El agente de RPC añadió prueba 113 de prefijo de cinco bytes sin cuerpo DMA. El agente de tarjeta contrastó la reserva con MCMAN. Implementación e integración central.

Previamente verificar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. Con vcvars64, cmake --build build --target coretest card_test. ctest --test-dir build -R card_persistence --output-on-failure pasó. pwsh -NoProfile -File tools/Test-PalTransfers.ps1 con copia ES, límite 850, 727 campos, 128 IRQ, 725 informes por guion, 16892 pares, ninguna escritura al slot 124 y hash de copia intacto. Auditoría 4/4, 1056 comparaciones sin diferencias y 168064 lecturas.

```powershell
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-4d397627-08a5-49ae-b421-27f492ddd488/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-pair3-audit.log
```

Sin jugar ni actualizar ejecutables de escritorio. Los SHA-256 de raíz y PAL-Preview siguen iguales. Próximo lote 27a1e4 y cadena de fábrica desde 27a1a8 por 258e90, contrastar sesión de hilos en lugar de ampliar supuestos. No hay candidata completa.

## Despachos y ciclo de mapa SCES · 125 JALR pendientes

127 → 125, 106 con hipótesis de tabla. En tres RAM, 1a198c y 1a1eac despachan a 2742e8 con propietario de 274248 y enlaces auxiliares. Solo sufijos aislados, sin ejecutar liberación ni acreditar su procedencia en juego. MCSERV 5 prueba cabecera para lectura vacía y error con destino desalineado. SCES 102c588 prueba alta, sustitución y retirada doble de entrada 31. Primer esperado e003c000 erróneo, CORE 5a7cd8 confirma e0010000 + (30 << 13) = e004c000. Pendiente reloj Random.

Con vcvars64 y comprobación previa de procesos, cmake --build build --target coretest card_test. CTest pal_services y card_persistence correctos. Auditoría 4/4, 168064 lecturas.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-f20f06a7-6e05-4546-9ad3-aa2619ac5a14/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-wired3-audit.log

Solo pruebas y auditoría, sin cambios de ejecutable de escritorio. Próximo paso verificar contabilidad de clústeres al crecer directorios frente a MCMAN 9344, y enlaces desde 25955c a 27519c/275234/27527c. Sin jugar.

## Menús verificados en PAL-Preview · 127 JALR pendientes

Prueba más reciente del ejecutable de escritorio aislado. Usar PROBAR-PAL-LOCAL.cmd para la sesión manual. Solo para pruebas automáticas copiar el EXE de build/PAL-Preview a una carpeta nueva. Esta ejecución está en build/desktop-preview-menu-d986bfe5-74be-42b9-a92d-36bc5cfd8cde/PAL-Logs. Copia de build/PAL-test-first-save.ttmc como PAL-Logs/PAL-slot1.ttmc, con hash de la copia sin cambios al terminar. Variables TT_TEST_FLIPS=1931, TT_MENU_TAPS=680=2,740=4096,1520=4096,1660=4096,1800=4096, TT_RESUME_TEST=1, TT_LANGUAGE=es, TT_FIELD_LIST=675,900,1510,1650,1780,1930, TT_FIELD_PREFIX=career y TT_TRACE_CARD=1. Se ejecutó el EXE copiado con --career-test y la ruta absoluta de la ISO. Salida 0 hasta 1931, 1808 campos, 318 interrupciones y 1806 informes DS2U_D. En las capturas se comprobó el menú principal en español (675), la bienvenida del Modo Tourist Trophy (1510), las cuatro clases de Autoescuela (1780) y la ficha Novato Frenadas 1 (1930). Sin entrar en pista, sin errores de ejecución detectados en el registro. No se probó el mando físico ni se guardó progreso.

ResolvePalIndirect.py detecta además tablas con destino a bloques cortos terminados en JR RA que no figuran como inicios de función. El nuevo informe build/pal-indirect-leaves.tsv contiene hipótesis separadas. El SHA-256 de pal-indirect-resolution.tsv se mantuvo al regenerarlo. AuditPal cruza estos destinos con las aristas de llamadas aisladas. Coinciden 12 sitios antes ausentes de las hipótesis primarias, entre ellos 42c8a0 → 430d28. Los 12 ya estaban verificados y no se descuentan otra vez. Se mantienen los 127 sitios pendientes y las cuatro suites correctas. Comando de auditoría final tras comprobar que no hay coretest ni ninja activos.

```powershell
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-f20f06a7-6e05-4546-9ad3-aa2619ac5a14/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-leaves-audit.log
```

Siguiente paso. Priorizar los 19 sitios sin hipótesis primaria y cruzar las tablas de métodos cortos con los constructores y tipos reales. No considerar válida una coincidencia de desplazamiento por sí sola.

## Prueba de escritorio aislada · 127 JALR pendientes

Último resultado local. 259 → 127 sitios sin destino concreto, incluidos 108 con hipótesis de tabla. En los 586 de referencia hay 10 con traza histórica y 449 con evidencia aislada o condicional. Las 24.529 entradas indexadas y estos resultados no certifican equivalencia completa. AuditPal terminó 4/4 con 1.056 comparaciones de servicios sin diferencias, 168.064 lecturas MCSERV, 2.344 transferencias y 527 secuencias de captura.

pal_callback_tests.inc añadió cinco sitios sobre tres RAM. El constructor parcial 354628 instala 5c51a0 antes de entrar en 47b990 con enlace 354658. La primera llamada interna al mismo destino enlaza a 38dba4, de ahí que se compruebe el par PC y enlace. 38f138 verifica las modalidades 1, 2 y 3 con registros FPU y despachos en 38f250 y 38f318 a 3548f8. Para 2dcf28/48/68 se verifica el receptor +654 de 2dac00, la transmisión de argumentos desde 2daff0 y los tres sufijos por separado con índices 0–3. Destinos 2e8e18, 2e8e48 y 2e8e78. Se detiene antes de usar el descriptor sin poblar.

CMake añade play_pal_preview con salida build/PAL-Preview/Tourist Trophy.exe (61.382.144 bytes, SHA-256 534955D5E234C17974FF97653A72094AB0A48658063D81A9744E3140A4F06D44). Comparte los objetos recompilados. EXE de raíz intacto, SHA-256 B992E53ED39FD3C4EBFEF0DF7B3F119E5A7B361ACB3BFFF077F59409F6FA2F47. No ejecutar el objetivo play_pal ni una compilación global que lo incluya. Usuario puede abrir PROBAR-PAL-LOCAL.cmd con ISO contigua o arrastrarla al CMD. En sesión manual crea build/PAL-Preview/PAL-Saves. Nunca copiar la tarjeta personal a esa carpeta para pruebas automáticas.

```powershell
Get-Process coretest,ninja,clang*,cl,msbuild,'Tourist Trophy' -ErrorAction Ignore
# En entorno vcvars64
cmake --build build --target play_pal_preview coretest card_test indirect_test indirect_fuzz keyboard_test
ctest --test-dir build -R '^keyboard_input$' --output-on-failure
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-f20f06a7-6e05-4546-9ad3-aa2619ac5a14/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-preview-audit.log
./PROBAR-PAL-LOCAL.cmd --check
./PROBAR-PAL-LOCAL.cmd --mando
& './build/PAL-Preview/Tourist Trophy.exe' --boot-test (Join-Path $PWD 'Tourist Trophy TRRS.iso') | Out-Null
```

Prueba de teclado 1/1. Launcher --check devolvió 0. --mando devolvió 3, Sin mando XInput. El primer CMD no propagaba ese código y se corrigió. Desktop --boot-test devolvió 0 hasta 420, 297 campos y 53 IRQ. Segunda prueba del mismo EXE en build/desktop-preview-98c3cb09-4888-433d-9ab3-91ee6be0899b con PAL-Logs/PAL-slot1.ttmc copiado de build/PAL-slot1-es.ttmc, variables TT_TEST_FLIPS=850, TT_MENU_TAPS=849=0, TT_RESUME_TEST=1, TT_LANGUAGE=es y TT_TRACE_CARD=1. Ejecutado --career-test con ruta absoluta de ISO. Salida 0, límite 850, 727 campos, 128 interrupciones, 725 informes DS2U_D por guion y hash de copia intacto. No se condujo, ni se probó manualmente la ventana. No es candidata completa. La build nueva queda local sin publicación.

Siguiente lote. Revisar register y load:4 de build/pal-indirect-remaining.tsv, distinguir registros sin instalar de destinos aún desconocidos y buscar los constructores de los selectores de objetos 3f6cxx. No inferir rutas descartadas por las guardias. Mantener el ejecutable de prueba fuera de las pruebas automáticas que escriben tarjeta.

## Transferencias, tarjeta y vectores SCES · 132 pendientes

Lote local 259 → 171 → 161 → 147 → 132. Hay 127 sitios adicionales con al menos un destino concreto bajo condiciones comprobadas. Quedan 132 JALR en build/pal-indirect-remaining.tsv, 108 con hipótesis de tabla y 24 sin ellas. De los 586 sitios de referencia solo 10 tienen arista histórica en la traza empleada. Los otros 576 siguen sin esa evidencia. Las pruebas aisladas y los fragmentos condicionados no garantizan la ruta completa ni todos los destinos posibles. 24.529 entradas de función indexadas, 9/9 reubicadas con despacho, sin porcentaje de jugabilidad.

- PalStackReceivers.py comprueba seis tablas de las familias 2bed10 y 4664a0. 37 sitios, 36 nuevos, 351 pruebas. PalBoundedTables.py cubre los seis JR de tabla restantes en 24bf7c, 2f335c, 31c134, 31c1fc, 4fcde4 y 4ffbc4. 224 entradas por captura, 672 transferencias y 1.083 pruebas de límites. En 17 llamadas ligadas a 31c118 se verifican 2.737 casos sobre 51/55/55 estructuras de 20 elementos. Las continuaciones en 251f4c y 2524f0 son parciales.
- PalArrayPaths.py enlaza 436e98, 436d50 y 440810 para 12 sitios y 1.719 casos con valores capturados. Condicionado a la conservación del tipo tras 447cf8. GeneratePalIndirectTests.py añade 6 sitios con alias en registros y 180 pruebas paired totales. PalHeapTargets.py sigue argumentos de hasta dos llamadas directas, con 10 sitios nuevos, 89 en total y 527 secuencias de captura. Se prueban JAL, copias, carga de tabla, JALR y retardo, sin ejecutar cuerpos intermedios completos.
- coretest --pal-caller comprueba las 19 claves del registro en ambos sentidos y la búsqueda fallida, dos inserciones y los despachos de liberación antes del borrado. 11 sitios nuevos en pal_registry_tests.inc. Otros 14 en pal_handle_tests.inc con lista doble de siete hijos de skin-ram.bin, búsqueda y sufijos independientes. 15 más en pal_callback_tests.inc con descriptores, intercambio de bytes, stdio y primer callback de cierre sin ejecutar el cierre. La ruta 42bdf8 llega a 430d28 y 42c9c8 en el mismo sitio 42c8a0. El primer destino faltaba en las hipótesis. AuditPal exige ambos y solo descuenta aristas validadas. Corregidos inicio intermedio 1cbbb8 entrando por 1cbb90, indirección del flujo enlazado y solapamiento del búfer de claves con el propietario.
- Kernel. Dos alias SCES 1020a50 y 1020a60 de registro de vectores 13 y 14, coincidencia de 16 bytes con CORE y 14 casos de instalación, rechazo, retirada y EPC. Tarjeta. MCMAN 96d4–9734 aplica permisos al abrir directorios y mantiene longitud por ranuras tras borrados, con reversión y longitud privada oculta en GetDir. En tarjetas antiguas sin historial de huecos se parte de 2 más los hijos vivos. RPC. Las operaciones vacías MCSERV 5/6 sin prefijo evitan montaje, se conserva la respuesta de lectura de 192 bytes. Casos 100–108.

Verificación incremental con vcvars64, comprobando procesos antes de compilar. Último arranque técnico ES aislado tras los cambios de runtime mediante pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-f20f06a7-6e05-4546-9ad3-aa2619ac5a14. Límite 850, 727 campos, 128 interrupciones, 725 informes DS2U_D por guion y 16.892 pares. Sin escritura al slot 124 y copia de tarjeta con el mismo hash. Los cambios posteriores afectan a herramientas y pruebas.

```powershell
Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore
& ~/AppData/Local/Python/bin/python.exe -B tools/PalHeapTargets.py
& ~/AppData/Local/Python/bin/python.exe -B tools/GeneratePalIndirectTests.py
cmake --build build --target card_test coretest indirect_test indirect_fuzz
ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-f20f06a7-6e05-4546-9ad3-aa2619ac5a14/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-callbacks-audit.log
```

CTest 2/2. Auditoría 4/4 con 1.056 comparaciones de servicios sin diferencias, 168.064 lecturas MCSERV, 2.344 pruebas de transferencia y 18.213 casos de tabla. Avisos de compilador y de enlace de xinput.lib, sin error de enlace. Consultar build/pal-audit.json y build/swarm-callbacks-audit.log.

Próximos lotes. Seguir las cargas 2dcf28/48/68 y 38f250/318, y comprobar receptores anidados 3f6cxx–3f7exx. Las tres RAM no muestran arrays anidados válidos de la misma clase 5da308. No extrapolar los sufijos 5c/c a 32cac4, 33c390 o 337b10 sin comprobar las guardias. Siguen abiertos Random de TLBWR, excepciones fuera de los casos comprobados, SIF/IOP, VU y audio. Sin jugar, sin modificar la ISO, las partidas ni el ejecutable público. Sin candidata completa.

## Objetos en pila y tamaño por descriptor · 259 pendientes

273 a 259 sin destino concreto, 209 con hipótesis de tabla, 576 sin transferencia histórica. GeneratePalIndirectTests.py sigue 6 llamadas y 14 sitios adicionales con 42 pruebas sobre tres capturas (162 paired). Fragmentos de constructores, JAL, guardias seleccionadas y sufijos JALR con datos auxiliares. No se ejecutan cuerpos completos.

Tarjeta MCMAN corrige tamaño por descriptor, tests 85–87. Lector previo ve EOF en 5 tras ampliación a 10, al reabrir ve 10. Kernel SCES 102c508 llama a 102c4f8, seis pruebas de límites y estado.
python -B tools/GeneratePalIndirectTests.py
Con vcvars64, cmake --build build --target indirect_test coretest card_test indirect_fuzz (build/swarm-stackpaths.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure 2/2.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-stackpaths-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias, 168064 lecturas MCSERV.
pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-c3338d2e-6770-482d-8107-22d2d221ef3d. ES 850, 727 campos, 128 interrupciones, 725 DS2U_D, 16892 pares, ninguna escritura al slot 124 y hash de copia intacto. Siguiente lote member:20/c y member:1c/24. Sin jugar ni modificar build pública. Sin candidata completa.

## Continuación de receptores, TLB SCES y DMA de escritura · 273 pendientes

283 a 273 sin destino concreto, 212 con hipótesis de tabla y 576 sin transferencia histórica. GeneratePalIndirectTests.py añade 10 sitios con 30 casos sobre tres capturas (120 paired en total). Comprueba ramas de 10e5e8, nulo y no nulo para 10e784 y pasos por argumento y pila en 10e9c0, 10eda0, 10f0a0, 10f3a8 y 10f518. Solo fragmentos aislados con memoria auxiliar y conservación de objeto condicionada al camino, sin probar rutas completas.

MCMAN evita truncar con lector activo (-43), pruebas 83–84 y rollback. MCSERV 6 valida DMA tras escribir prefijo y por bloque, pruebas de error sin DMA, cero bytes y 5+8192+109. Kernel incorpora ocho envoltorios SCES restantes. Falló pal_services línea 120 al esperar escritura con segmento 6, y 125 al probar 5. Revisada rutina 80075038 en copia 5a7ae8. Prueba final mantiene rechazo de 6 sin consumir Random y verifica escritura con 3 para ±85. Muestras inyectadas, reloj real pendiente.

python -B tools/GeneratePalIndirectTests.py
Con vcvars64, cmake --build build --target card_test coretest indirect_test indirect_fuzz (build/swarm-continuation.log y swarm-sces-valid.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure tarjeta OK y pal_services OK tras repetir el afectado.
pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-1848aa58-ef4a-4d87-bc51-c87028f08c83. ES 850, 727 campos, 128 interrupciones, 725 DS2U_D, 16892 pares, ninguna escritura al slot 124 y hash de copia intacto.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-continuation-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias, 168064 lecturas MCSERV. Próximo lote rastrear s1 en 10b560, 10dc50, 10fdfc, 110410 y 1110f0. Sin jugar ni modificar build pública. Sin candidata completa.

## Dos receptores y DMA de lectura · 283 pendientes

313 a 283 sin destino concreto, 214 con hipótesis de tabla. 576 siguen sin transferencia histórica. GeneratePalIndirectTests.py, tests/indirect.cpp y AuditPal.py añaden 30 sitios y 90 pruebas en tres capturas. Receptores de 262e78 y 263e30 con tablas 5bb118 (+134) y 5bac10 (+64), copias s6 → s2 → s0 y paso a 26e748 y 10e938. Ensayo de fragmentos generados con reserva no nula preparada, llamadas directas, instalación, enlace y despacho. No prueba rutas completas ni conservación por el código intermedio. Etiquetas ausentes 10e134 y 10e28c resueltas incluyendo BEQ y delay slot por la rama no tomada.

RPC corrigió MCSERV 5 en flow.hpp y pal_card_rpc.hpp para validar tramos DMA realmente transferidos. Pruebas en tests/card.cpp verifican alineación, direcciones, longitudes y descriptor inválido sin DMA. Agentes de tarjeta y kernel alcanzaron límite de uso. Se verificaron cambios de tarjeta locales, sin atribuir cambios nuevos al kernel.

python -B tools/GeneratePalIndirectTests.py
Con vcvars64, cmake --build build --target indirect_test card_test coretest indirect_fuzz (build/swarm-paired.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure 2/2.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-paired-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias, 168064 lecturas MCSERV.
pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-b10bd634-5d4c-4a24-b752-44824c45632d. ES 850, 727 campos, 128 interrupciones, 725 DS2U_D, 16892 pares, ninguna escritura al slot 124 y hash de copia intacto. Siguiente paso 10e5e8 con ambas ramas, 10e784 con guardia y trazado de otros llamadores de 26e748. Sin jugar ni modificar build pública. Sin candidata completa.

## Paso de objetos entre funciones · 313 pendientes

323 a 313, 233 con hipótesis de tabla. 576 sin transferencia histórica. PalHeapTargets.py y GeneratePalIndirectTests.py rastrean el argumento de JAL desde la reserva y constructor hasta el registro s0 de la función llamada. Diez sitios member:64/2d4, ocho tablas, 30 pruebas adicionales en tres RAM (497 secuencias, 79 sitios heap). Se ejecutan fragmentos JAL, delay slot, copia del argumento y sufijo JALR. Evidencia condicionada a que se conserve el receptor y la tabla durante el código intermedio. Búsqueda de llamadores limitada a 100000..11ffff. Siguiente paso seguir copias entre registros como 10dfc4 y origen de s6 antes de 10e070. No extrapolar a 3f6878.

MCSERV GetDir con cero registros retorna antes de montar, leer ruta o DMA según b68..c44. MCMAN conserva bits 1800 en creación según 9bcc y 9c98. Pruebas 72–76 de tarjeta. Kernel 13/14 refleja vectores de excepción en RAM 15900+4*code y aplica marco EUR. Fallo inicial en pal_tlb_cases.inc línea 74, syscall 13 con Status 3 y EPC 511fa0 heredados de BREAK. Restaurar State solo no bastaba. pal_tlb_tests.inc aísla CP0 de Machine y restaura contexto de refill. Comprobación de EXL conservada.

python -B tools/PalHeapTargets.py y python -B tools/GeneratePalIndirectTests.py. Con vcvars64, cmake --build build --target indirect_test indirect_fuzz coretest card_test (build/swarm-forward.log, recompilación de coretest en swarm-cp0-isolated.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure tarjeta OK y pal_services OK tras repetir el afectado.
pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-e1103ebf-cfb3-4e0f-9f40-0db4e4c70247. ES 850, 727 campos, 128 interrupciones, 725 DS2U_D, 16892 pares, ninguna escritura al slot 124, hash de copia intacto.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-forward-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias, 168064 lecturas MCSERV. Pendientes entrega completa de excepciones y Random real entre otros. Sin jugar ni modificar la build pública. Sin candidata completa.

## Tablas por nombre, MCSERV 14 y TLB reubicado · 323 pendientes

334 a 323 sin destino concreto, 243 con hipótesis de tabla. Persisten 576 sin transferencia histórica. GeneratePalIndirectTests.py, tests/indirect.cpp y AuditPal.py identifican tablas por base, tamaño y cálculo del final en el buscador. Primer intento detectó también carga +8 en 332eec, ampliado a ambos campos +4/+8 de registros de 8/12 bytes. 11 sitios, 83 combinaciones por captura, 249 despachos y 33 ramas nulas en tres RAM. Se inyecta resultado de búsqueda en v0, sin demostrar la búsqueda ni la ejecución del destino.

MCSERV 14 en tests/flow.hpp y pal_card_rpc.hpp copia DMA de 64 bytes desde word(4) según mcserv-analysis.txt 2154..2178. MCMAN 16 normal en pal_card.hpp según 1d9c → 7a18 y 4d0. Pruebas 64–71 tests/card.cpp para fechas, atributos, máscara 180f de directorio, renombrado, errores y remontaje. Modo privilegiado pendiente. Kernel 102c4f8 en flow.hpp y pal_tlb_cases.inc usa tabla instalada y retorno EUR, pal_tlb_tests.inc comprueba 47/48 y EPC. Check-PalKernelContracts.py verifica SCES y CORE.

python -B tools/GeneratePalIndirectTests.py
Con vcvars64, cmake --build build --target card_test coretest indirect_test indirect_fuzz (build/swarm-lookup.log y swarm-lookup8.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure 2/2.
pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-b766d511-04af-4b7f-aab8-a6ed72ba6150. ES 850, 727 campos, 128 interrupciones, 725 DS2U_D, 16892 pares, ninguna escritura al slot 124, hash de copia intacto.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-lookup-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias, 168064 lecturas MCSERV. Próximo lote rastrear 436f90 y constructor 436a70, tabla 5da308 y campo 8c → 436e98. Verificar si 447cf8 sustituye el receptor antes de 3f6878 y siguientes. Sin jugar ni cambiar exe público. Sin candidata completa.

## Lote de objetos, MCSERV 15 y TLB · 334 pendientes

348 a 334, 243 con hipótesis de tabla. GeneratePalIndirectTests.py, tests/indirect.cpp y AuditPal.py comprueban 14 sitios 225548..2256b4 en tres capturas, 42/42. Orden de constructores de 224bd8 y matriz por fila de 1b4 revisados en CORE. Se ejecutan fragmentos de instalación de tabla y despacho con puntero preparado, no el ciclo de vida completo. Destinos condicionales 22c870, 22f120 y 22b858. Siguen 576 de 586 sin transferencia histórica.

MCSERV 15 en flow.hpp y pal_card_rpc.hpp, MCMAN 1ffc → ad40 → a5b0 en pal_card.hpp. tests/card.cpp 58–63 cubren borrado virtual, errores, listado, fallo de persistencia, espacio y remontaje. Restauración sin registros borrados sigue sin soporte. TLB positivo 85–89 con prólogo y retorno EUR 8000029c..328 en pal_tlb_cases.inc, blocks.cpp y pal_tlb_tests.inc. Check-PalKernelContracts.py verifica referencia. Pendientes 102c4f8 reubicado y reloj Random.

python -B tools/GeneratePalIndirectTests.py
Con vcvars64, cmake --build build --target indirect_test indirect_fuzz coretest card_test (build/swarm-object.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure 2/2.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-object-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias y 168064 lecturas MCSERV.
pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-7a342820-aea0-4607-bf2c-d95d51b68094. Arranque ES 850, 727 campos, 128 interrupciones, 725 DS2U_D, 16892 pares, ninguna escritura al slot 124, hash de copia intacto. Sin jugar ni cambiar exe público. Próximo lote member:4/8c y 4/6c, revisar MCSERV 14 y DMA. Sin candidata completa.

## Lote de formato PAL · 348 pendientes de destino concreto

De 364 a 348. GeneratePalIndirectTests.py, tests/indirect.cpp y AuditPal.py comprueban 16 JALR 5003b0..5007e8 con tres callbacks 500828, 500880 y 5008a8 en tres capturas. 144/144 secuencias aisladas con instrucciones de materialización, guardado de a0 en sp+44 en 4ffb4c, recarga, enlace y delay slot. Cinco llamadores constantes, 5008f4 reenvía argumento dinámico. No se ejecutó el formateador completo. Persisten 576 sin transferencia histórica y 257 de los 348 con hipótesis de tabla.

Tarjeta en pal_card.hpp y tests/card.cpp según MCMAN 9360..9388 y 7f7c. Creación implica escritura antes de comprobar conflictos, sin conceder lectura. Escritura vacía conserva posición sin extender. tests/pal_tlb_tests.inc añade 24 pruebas de ASID, G, PageMask 6000 y memoria en fallo. CTest 2/2. RPC pendiente en tests/flow.hpp para MCSERV 14 y 15, revisar build/mcserv-analysis.txt 616..623 y contrato MCMAN antes de implementar. Sin evidencia de uso en arranque.

python -B tools/GeneratePalIndirectTests.py
Con vcvars64, cmake --build build --target indirect_test indirect_fuzz coretest card_test (logs swarm-create y swarm-format, avisos de enlace). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-format-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias, 168064 lecturas MCSERV. Próximo análisis de procedencia en member:0/5c y member:4/8c. Sin jugar ni modificar la build pública. Aún sin candidata completa.

## 28/12/2026 · 364 saltos sin destino concreto tras la auditoría

De 427 a 364 por 63 destinos condicionales. De los 586 iniciales solo 10 tienen transferencia histórica, quedan 576 sin esa evidencia. 257 de los 364 tienen hipótesis de tabla. Las 24.529 funciones indexadas no acreditan equivalencia ni jugabilidad.

GeneratePalIndirectTests.py, AuditPal.py, tests/indirect.cpp y pal_caller_tests.inc verifican 53 sitios en tres capturas (159 casos, build/pal-chains.tsv). 14 encadenan 303690 y 304280, 23 usan 584180+30 → 5d9f40+14 → 42d250 y 16 dependen del objeto de 26e748 y su tabla intacta. Constructor 274248 ejecutado 3/3, tabla 5bd880 en +974 y destino 2742e8 con argumento 3. PalHeapTargets.py añade 10 load:4 hacia 1d6b70 con ambas ramas en cuatro sitios, 69 en total. 467 secuencias de captura, 2344 comprobaciones de transferencia y 18213 pruebas condicionales de tabla.

tests/flow.hpp instrumentado bajo TT_TRACE_TRANSFERS. pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en copia ES llegó a 850, 727 campos, 128 interrupciones y 725 DS2U_D. 16892 pares, sin slot 124, tarjeta copiada sin cambio de hash. 240 llamadas al lector desde otros cinco sitios, sin acreditar los 23.

Pruebas TLB -85 a -88 en tests/pal_tlb_cases.inc y pal_tlb_tests.inc con retorno ERET y estado CP0. python -B tools/Check-PalKernelContracts.py verificó EUR 4/4 y 39/39. Random inyectado, reloj real pendiente. src/runtime/pal_card.hpp invalida descriptor tras -3 de espacio agotado según FUN_0000170c en build/mcman-analysis.txt. tests/card.cpp comprueba -4 y conserva 8192 bytes tras reabrir.

Con vcvars64 y procesos libres, cmake --build build --target coretest card_test indirect_test indirect_fuzz. Ninja -n sin trabajo. ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure pasó 2/2. 1056 comparaciones de servicios sin diferencias y 168064 de lectura MCSERV. ./build/indirect_fuzz.exe -runs=250000 -max_len=6 -seed=53373 sin fallo, incluye entradas descartadas.

python -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac
Resultado en build/swarm-forks-audit.log, cuatro códigos cero. Conservar trace.log junto a edges. Próximo lote member:4/8c, member:4/6c, member:0/5c y load:44. Pendientes excepciones, SIF/RPC, VU y audio. Sin jugar ni sustituir el ejecutable público. Sin candidata completa.

## 28/12/2026 · Relevo posterior, flujo de registros, constructores y CP0

Comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. En vcvars64 cmake --build build --target coretest card_test indirect_test indirect_fuzz. Último ninja -C build -n coretest card_test indirect_test indirect_fuzz sin trabajo pendiente. Ver build/swarm-cp0.log, swarm-heap-loader.log y swarm-heap-tails.log. CTest pal_services y card_persistence 2/2. Servicios 85 a 89 redirigidos a sus rutinas PAL instaladas y arranque 102c4f8 al SetTLBEntry reubicado. Pruebas sobre 48 índices y CP0, índice inválido y muestra de TLBWR inyectada. Random real sigue pendiente. Tarjeta MCMAN corrige seek de 32 bits con saturación a cero y errores -4/-5 de descriptor y permiso. Test-PalTransfers.ps1 ES en copia llegó a 850 con 727 campos, 128 interrupciones y 725 informes DS2U_D. Sin jugar ni editar el exe público.

Auditoría vigente desde raíz con & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-ccb296aa-3d91-42ac-9e2f-3995d289a927/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac
Usar los flags completos para no perder grupos al regenerar. Sin --check genera los fixtures para recompilar indirect_test si cambian. Para renovar las diez pruebas de constructor usar pwsh -NoProfile -File tools/Test-PalHeap.ps1 y pasar la carpeta nueva a --heap-logs. No ejecutar dos coretest. Ver build/swarm-heap-audit.log y pal-audit.json. 4/4 suites correctas. 1056 comparaciones de servicios sin diferencias, 168064 de lectura, 2344 de transferencias, 425 secuencias aisladas y 18213 comprobaciones de tabla.

De los 528 anteriores se identificaron 9 sitios por ejecución desde constructores originales de pila en --pal-caller (incluidos 109914 y 10993c hacia 531c90), 33 destinos condicionales por PalGraphTargets.py (unión de registros por ramas, hipótesis de RAM estable y convenio de llamadas) y 59 condicionales por PalHeapTargets.py. Son 101 avances de distinta fuerza, no 101 rutas de juego demostradas. De los 586 de base, solo 10 se observaron en traza histórica adicional. 12 por llamador aislado en total, 30 de snapshots, 15 sufijos ABI, 33 de grafo y 59 de tabla de constructor. Quedan 427 sin destino concreto, 310 con hipótesis de tabla.

Errores del ensayo de constructores: las copias sin estado de hilos o SIF fallaron en 4fde94 y 4fe324. En el arranque 420 el primer límite de prueba de 100000 transiciones fue insuficiente durante la descompresión. Se amplió solo el ensayo sin modificar el watchdog de Session. TT_CHECK_HEAP en coretest sin tarjeta ejecuta un constructor al final de cada proceso de prueba con dirección de objeto y pila de ensayo. Verificados 10/10 retornos y tablas a +64 hex. Por separado se reprodujeron los 59 sufijos en tres RAM con esa tabla, incluidos siete delay slots con condición explícita de caída. No se ha demostrado continuidad del receptor desde la asignación hasta el salto. Sigue pendiente completar esa cadena. Siguiente agrupar load:4 (41), member:30/14 (23), member:0/44 (19), revisar posibles alias y continuaciones. Siguen abiertos Random, excepciones, IOP/SIF, VU y audio. Sin candidata completa ni publicación.

## 28/12/2026 · Relevo posterior, llamadores PAL reales en aislamiento, GetDir y vectores

Antes de compilar consultar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. En vcvars64 usar cmake --build build --target coretest card_test. Ver build/swarm-getdir.log y swarm-caller-batch.log. ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure dio 2/2. Servicios 13/14 ahora devuelven el puntero registrado o cero para código inválido según ROM EUR, 14 casos nuevos. MCSERV op13 GetDir modo de 16 bits, petición cero sin consumo, negativo sin DMA y validación por cada registro de 64 B, sin tope arbitrario 8192. Cinco pruebas nuevas. pwsh -NoProfile -File tools/Test-PalTransfers.ps1 dio límite 850, 727 campos, 128 interrupciones, 725 informes DS2U_D. Dos consultas GetDir y lecturas de 153344 y 64 bytes, hash de copia ES conservado. build/swarm-copy-7236f7ad-251a-4991-8cde-a4f8b7ce1c46/trace.log. Los dos --lesson-replay sobre novice5-local.bin y novice6-local.bin solo copiaron registros del cargador en 27 pasos, sin conducción.

En build ejecutar coretest.exe --pal-caller con TT_TRACE_TRANSFERS=1. La primera prueba de despacho puro se detuvo en GetThreadId 4fde54. Ahora usa Session::advance con hilo principal y copias privadas, sin omitir la sincronización. En tres RAM, 9/9 pruebas de entrada 1063e0, 106410 y 1064c8. Con entrada a0=0, 1060f8 y 106170 → 101c60. En 106294 → 101d40 si contador 1, con 0 vuelve sin llamar. No se ejecuta el destino final. Resultados de aislamiento, no de campaña.

Desde raíz & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-829c14fd-da00-4907-9b1a-56ef5b0ddb2e/trace.edges.tsv y después Python -B tools/PalCallerTargets.py. Usar --check para incorporar los llamadores, sin ello vuelve a la base de 531. Ver build/audit-callers.log, pal-audit.json, swarm-caller-audit.log y pal-caller-targets.tsv. 4/4 suites con código 0, 1056 comparaciones sin diferencias, 168064 de lectura, 2344 de transferencias y 18213 de tablas condicionales. De 586 hay 10 históricos, 30 de snapshots, 15 sufijos condicionales y 3 por llamador aislado. 528 sin destino concreto, 402 con hipótesis de tabla, 50 con candidatos de receptor del nuevo análisis. No confundir las 576 sin traza histórica con las 528 sin destino en pruebas. Siguiente propagar registros desde llamadores reales por ramas y llamadas, revisar 50 receptores sin imponerlos. Persisten Random, excepciones, SIF/RPC, VU y audio. Sin candidata ni modificación del ejecutable público.

## 28/12/2026 · Relevo posterior, compilación por partes y saltos aislados

Antes de compilar comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. En vcvars64 ejecutar cmake --build build --target coretest card_test. Se dividieron extra/live/menu en 3/3/6 unidades estables. InspectCore e IndexDispatch conservan fechas con contenido idéntico. Python -B tools/Check-PalParts.py --baseline verificó 97862 cuerpos idénticos a los originales de esta tanda. Reservar --baseline para esa comparación histórica. Ninja registró 74,804 s al cambiar la estructura y 12,663 s al cambiar después servicios, frente a 23,167 s en otro cambio de servicios anterior, cargas no idénticas. Sin cambios Ninja no tenía trabajo. No se ha enlazado el exe público. Ver build/swarm-split.log y swarm-refill.log.

Kernel implementa retorno -84 solo instalado hacia 50a100. Probados retorno de TLB por ERET con 29 GPR de 128 bits, HI/LO, SA y EPC y segunda entrega de BREAK en 50a318. No se ha implementado detección completa de fallos TLB ni reloj Random. MCSERV op6 escritura por bloques de 8192, prefijo y caso vacío. 168064 comparaciones op5, 1056 comparaciones de servicios sin diferencias. pwsh -NoProfile -File tools/Test-PalTransfers.ps1 hasta límite 850, 727 campos, 128 interrupciones, 725 informes DS2U_D. Copia temporal ES con hash conservado, 153344 y 64 bytes leídos. Las 16892 aristas coinciden byte a byte con la sesión anterior. Sin jugar ni mando físico.

Desde raíz usar & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --edges build/swarm-copy-829c14fd-da00-4907-9b1a-56ef5b0ddb2e/trace.edges.tsv para regenerar entradas locales, luego cmake --build build --target indirect_test indirect_fuzz con la comprobación previa. Repetir AuditPal.py con el mismo --edges y --check. Último resultado build/pal-audit.json y build/swarm-final-audit.log, tres pruebas con salida 0. En build ejecutar ./indirect_fuzz.exe -runs=250000 -max_len=6 -seed=53372. Ver swarm-fuzz-250k.log. Corregido enlace CRT MT de LibFuzzer en objetivo independiente. 250000 iteraciones sin fallo, incluye entradas cortas descartadas. No mide jugabilidad.

586 sitios pendientes de la traza base, 2344 comprobaciones aisladas de transferencia y delay slot correctas. Check-PalFieldEdges.py recupera 10 sitios históricos de ee-field-local.bin, quedan 576 sin ejecución observada. ResolvePalIndirect y FollowPalIndirect identifican 30 sitios con datos de tres copias RAM y 15 más si registros conservados y RAM sin cambios, en total 135 sufijos ejecutados. Estos últimos usan RAM de prueba para cargas laterales ajenas al destino. Quedan 531 sin destino concreto, 405 con candidatos estáticos. Dentro de estos, PalTableFixtures prueba 18213 combinaciones de receptor y tabla en 226 sitios, verificando destino, enlace y ajuste del receptor. La coincidencia de puntero en RAM no identifica el receptor real. No cerrar sitios por estas hipótesis. Ver build/pal-indirect-remaining.tsv, pal-indirect-follow.tsv, pal-table-fixtures.tsv.

Siguiente identificar receptor desde los llamadores y constructores, ampliar cobertura de excepciones, Random, IOP y VU. Mantener pruebas separadas de juego. Sin candidata 100 % ni publicación.

## 28/12/2026 · Relevo posterior, DECI2, BREAK, TLBWR y lectura RPC

Corrección de la hipótesis anterior sobre 124. En BIOS EUR 2.20 el vector 80000288 desvía a 800147f4 antes del fallback de tabla. Python -B tools/Check-PalKernelContracts.py verifica esa ruta y los cuatro protocolos iniciales. En dos arranques ES hasta 850 hubo 37 escrituras por ejecución en la tabla de servicios, ninguna para 124. Slot final a5a5a5a5 (relleno de RAM). Esto solo descarta sustitución en estas trazas. Implementado perfil DECI2 sin depurador. Los 12 wrappers PAL se ejecutaron en prueba aislada, -6 solo ruta de error. Pendientes transporte activo, envío alineado y colas de otros destinos. 167 wrappers, 82 sin caso, cero sin caso con JAL directo. No es equivalencia completa.

Comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. En vcvars64 cmake --build build --target coretest card_test (build/swarm-transfers.log y swarm-deci.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure 2/2. En la última compilación & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check salió 0, tarjeta y servicios OK, 1056 comparaciones sin diferencias más aserciones. BREAK registrado 4de090 → 50a200 → 50a2fc → 150000, comprobados contexto, EPC y Cause. TLBWR generado en 800750ac, prueba controlada de 17 ranuras con Wired 31, faltan muestras reales de CP0.Random, se mantiene error sin muestra. Sin huecos de emisión en las tres ventanas. MCSERV op 5 ahora usa DMA alineado y paquete de 192 bytes para extremos. Relleno no usado a cero.

Para repetir la prueba técnica sin jugar, desde raíz pwsh -NoProfile -File tools/Test-PalTransfers.ps1. Script empaqueta los comandos de las dos pruebas, usar proceso independiente. Último registro build/swarm-copy-450ed055-4526-4a03-9813-ca2024701ec7/trace.log y anterior build/swarm-copy-9bd83a86-0b1e-4d6b-9ca3-6530afc3fd22/trace.log. Python -B tools/Check-PalTransfers.py RUTA_LOG. TT_TRACE_TRANSFERS=1. TSV de aristas idénticos, 16892 pares, 1073 sitios CORE excluyendo retornos, 131 de 717 sin referencia calculada observados, 586 aún sin observar en ese conjunto. Sin destino pendiente en los observados fuera de retornos. Límite 850, 727 campos, 128 interrupciones, 725 informes DS2U_D. Sin Local step ni fallo. Tarjeta española temporal con hash idéntico tras leer 153344 y 64 bytes en flip 334. Guion de arranque, sin mando físico ni conducción.

Tercera ejecución con el script final, salida 0 y mismos recuentos en build/swarm-copy-5cf23c4e-652e-4b77-9fa9-fcceb438c705/trace.log. Sin instalación de 124.

Siguiente revisar reloj de EE y Random sin inventar contador, excepciones distintas de BREAK y retorno ERET, verificar destinos de 586 sitios por análisis de valores y callbacks SIF. Mantener el ejecutable público intacto. Aún sin candidata completa.

## 28/12/2026 · Relevo posterior, auditoría global y núcleo integrado

Compilados coretest y card_test, sin enlazar el ejecutable público. Sin campaña, partidas del usuario ni mando físico. REA FUNCTIONS.db ev_8e401815c98d5d2e1375f165b819438f1aa5c51da3c91b4fa0800a2b6f98f33c. Conservar cambios sin confirmar y archivos nuevos.

Antes de compilar comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. En vcvars64 ejecutar cmake --build build --target coretest card_test. Registros audit-integrated.log y audit-tlb.log en build. Aviso de enlace de xinput.lib sobre DllMain. Ejecutar desde raíz & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check (unos 6 segundos). build/pal-audit.json, pal-review.tsv, pal-indirect.tsv y pal-kernel-flow.tsv. Ambas pruebas terminaron con código 0, 1056 comparaciones sin diferencias más aserciones de servicios, ventanas y tarjeta. ./InspectCore.ps1 -TraceFile (Join-Path $PWD 'build/audit-tlb-boot.log') alcanzó límite 420, 297 campos, 53 interrupciones, 295 informes DS2U_D, sin Local step ni fault. Solo arranque.

EE conserva KSEG0 en ADDIU y resuelve destinos entre tramos separados por huecos. Pruebas ejecutadas de tabla, delay slot y salto 8007506c a 800750c0 con retorno. 100 directos y 133 ADDIU sin discrepancias estáticas. 47 dinámicos sin validar destino. TLBWR 800750ac sigue pendiente de Random. 9/9 funciones reubicadas con despacho, 24529 entradas de función en texto indexadas, 244061 PC, 1587 PC de archivo sin huecos. Grafo ampliado con 785 sitios indirectos, 706 JALR y 11 JR sin referencia calculada en la base. No equivalen a fallos en ejecución.

Kernel añade 115 señal de campo de un uso y CSR, 126 tipo retail EUR y 130 condicionado a tabla original. Ejecutar Python -B tools/Check-PalKernelContracts.py con referencia local EUR 2.20, 39/39 descriptores iguales al CORE. _InitTLB slots 1..47 OK en audit-services.log, el arranque 32 MiB evita 130. De 167 envoltorios detectados 83 sin caso explícito, solo 124 con JAL directo (12 sitios). ROM 80001564 indefinido, sin 124 en tablas copiadas. No inventar retorno. PalCard revierte cambios al fallar persistencia, corrige comodines MCMAN y GetDir negativo con cursor. Pruebas temporales en tests/card.cpp.

Próximo paso instrumentar registros dinámicos por 116 para comprobar sustituciones de 124 y destinos JALR sin referencia. Revisar 17 sequence_guard de pal-review.tsv, distinguir invariantes de arranque y restricciones de servicio (flushes, installed). No quitar controles sin contrato. Siguen pendientes entrega de excepciones, TLBWR, SIF/RPC, VU, audio y pruebas de escritorio. Sin candidata ni porcentaje de jugabilidad.

## 28/12/2026 · Núcleo PAL, reubicación y servicios verificados

Prioridad conversión funcional, las pruebas de campaña y premios las hará el usuario. Sin carreras ni publicación. Tourist Trophy.exe de la raíz intacto. Compilados coretest y ambos objetos de play_pal sin enlazar el ejecutable público. Antes de compilar comprobar Get-Process coretest,ninja -ErrorAction Ignore. Desde vcvars64 usar cmake --build build --target coretest. Ver build/kernel-next.log y kernel-desktop.log.

./build/coretest.exe --pal-services pasó con 1056 comparaciones y 0 diferencias, más aserciones de ventanas, hilos, excepciones, TLB, configuración y preparación del relevo de programa. ./InspectCore.ps1 -TraceFile (Join-Path $PWD 'build/kernel-boot.log') llegó al límite 420, 297 campos de vídeo, 53 interrupciones y 295 informes DS2U_D. Sin Local step ni fallo. No mide FPS, mando físico ni jugabilidad.

Ejecutar Python local con -B sobre tools/Check-PalKernelCopies.py, tools/AuditPalRoutes.py y tools/RankPalServices.py. 3/3 copias SCES/CORE idénticas. lift genera despacho para 9/9 funciones internas antes ausentes y las entradas de tabla dentro de las copias. 80075330 cae fuera. Ver build/pal-kernel-copies.tsv. Se conserva KSEG0 en los saltos y el enlace. Estos recuentos no certifican cada ruta interna. TLBWR 800750ac sigue pendiente de Random real y hay accesos de hardware por validar.

De 12 servicios con JAL sin caso quedan 4 (15 sitios). Añadidos 13/14 registro de vectores, 43/55/-56 hilos, 86 SetTLBEntry, 111 configuración extendida por manejador instalado y 7 ExecPS2 limitado al mismo CORE PAL con dos argumentos. También 57/-58 y 110. Se verifican el relevo hasta la entrada y el registro, no una segunda partida ni todas las excepciones. En la prueba OSD registrar 110/111 con 116 antes de invocar. Auditoría incluye tests/pal_tlb_cases.inc. 1571 PC históricos cubiertos. REA local FUNCTIONS.db ev_42e01126f4488defe85843bd03a0b58bd44df927313315f1dccbbe145706784b.

Pendientes 124 Deci2Call (12 sitios de diagnóstico), 115 SetVSyncFlag, 126 MachineType y 130 _InitTLB. La prueba original 509d70 con 32 MiB llega a 509db0 y evita 130. No inventar retornos. Siguiente contrastar el contrato de diagnóstico 509310 y la señal de vídeo 4fe480 con evidencias originales y comprobar la entrega de excepciones tras registro. Siguen parciales servicios IOP, VU y audio. Sin certificar 100 % ni actualizar GitHub.

## 28/12/2026 · Prioridad nueva, conversión funcional sin campaña exhaustiva

El usuario se encargará de probar la campaña y trofeos. No volver a conducir para contar medallas. Foco en código, servicios y pruebas técnicas por subsistema. No actualizar el exe público ni GitHub. N5 previo al cambio de prioridad, automatizado en copia menu-es-6fd8efdc-c3b5-420f-8518-e2b2cb615118, 11 variantes con reintentos, captura step-11010 a 20,620 s, fracaso. Sin medalla ni traza final de cierre disponible. 4/10 histórico. Invoke-PalRaceSteps y N6-N9-candidates.csv solo preparados en seco.

Corregido PalCard::open según build/mcman-analysis.txt FUN_00009344, límite de 3 descriptores antes de crear, exclusión de escritores y recreación con 0x200 sin cola antigua. Tras comprobar coretest y ninja inactivos, compilar con vcvars64 y cmake --build build --target card_test coretest. ctest --test-dir build -R '^(card_persistence|pal_services)$' --output-on-failure dio 2/2. Sin prueba de campaña. Registro build/pc-functional-build.log.

Ejecutar Python local con -B sobre tools/InventoryPal.py sin --seed, tools/AuditPalWords.py, tools/AuditPalRoutes.py y tools/RankPalServices.py en orden. 244061 PC indexados, 24529 funciones en texto cubiertas, cero destinos conocidos pendientes en JAL/JR/tablas/ramas y 1571 PC históricos con despacho o caso. 86 palabras no marcadas son ordinales de importación. Nueve funciones externas son candidatas a reubicación en build/catalog-relocations.tsv. No implica semántica verificada.

Siguiente revisar build/pal-service-paths.tsv y build/pal-syscalls.tsv. 12 servicios con 32 JAL sin caso explícito. 9 sitios con camino directo posible desde 100008 agrupados en 4 servicios. Revisar 509cd4, 4fe3d4 y 4fe394, distinguir rutas de depuración y kernel instalado. 4fe274 pasa por el caso 4df2b8 del port para OSD por defecto. Los otros 23 sitios no quedan descartados. Comprobar destinos reubicados, servicios IOP, VU y audio antes de declarar versión completa.

## 28/12/2026 · N5 y sesiones largas ES

./tools/Invoke-PalMedalBatch.ps1 -ResumeVerified -Plan tools/N5-right.csv -Execute en copia N4. menu-es-2f43af6e-0301-4226-9f01-fd03b20f4d34, campo 3050 a 13,040 s por la derecha de la línea, fracaso en 3250, nuevo inicio y cierre 4331. Read-PalOutcome confirma retire, 0 escrituras, tarjeta intacta. No repetir esa variante. Step-PalRetries -Audit ahora reconoce 3250 tanto aquí como en menu-es-32419498-6a9e-4de8-9b41-79a07f17094b. Los diarios nuevos de Invoke-PalMedalBatch guardan la clave de fracasos para omitir duplicados. La ejecución anterior arrancó antes de ese cambio. Recarga encadenada entre lecciones consecutivas pendiente de verificar con nuevas medallas.

./tools/Test-PalMatrix.ps1 9,85 s, 362 trazas, 66 sesiones de carrera, sin señales concluyentes de vueltas o premios. 11 objetivos pendientes, Novato 4/10. Siguiente cambiar la vuelta hacia la izquierda antes del campo 3050 y usar reintentos sobre la misma sesión. Para Desafío usar ./tools/Test-PalCareer.ps1 -Route Challenge -Step -BeforeTurn -StepLimit 30000 -StaticOnly (pausa 2900). Para Copa usar -Route Cup -Step -StepLimit 30000 -StaticOnly (2951). Planes comprobados con -PlanOnly, también Test-PalTimeTrial -Step. Pasar el mismo StepLimit a Invoke-N5Trials o Step-PalRetries en sesiones largas. Sin cambios en exe público ni GitHub.

## 28/12/2026 · Matriz ES ampliada por lotes

Ejecutar ./tools/Test-PalMatrix.ps1 sin -Current para revisar evidencias sin arrancar el juego. Última ejecución 9,78 s, 361 registros con señales, 0 reindexados en caché de menús (-Refresh fuerza relectura), 43 capturas en cuatro auditorías. 97 recursos ES históricos, 50 con contexto en 15 secciones y 47 genéricos. No equivalen a menús distintos.

build/pal-matrix.json y build/pal-pendientes.csv con 11 objetivos agrupados. 66 sesiones limpias de un solo modo (49 Arcade, 12 Contrarreloj, 3 Desafío, 1 Carreras, 1 Recorrido libre). Sin señales de resultado o premio en esas trazas. Novato 4/10 tras recarga, N5 a N10 pendientes. No hay acceso positivo a N10 ni moto concedida y recargada acreditada. El detector de recursos orienta la revisión, no demuestra victoria ni cobertura total.

Siguiente paso enlazar clasificación de la Copa Street Machine etapa 1 con el cambio de etapa y en Desafío comparar garaje tras guardar y recargar. Para Novato partir de N5. Reutilizar sesiones y revisar señales antes de repetir. Sin cambios del ejecutable ni publicación.

## 28/12/2026 · Matriz global ES, Novato 4/10

Prioridad del usuario avanzar todo el port, evitar dedicar sesiones a una sola prueba. Ejecutar ./tools/Test-PalMatrix.ps1 -Current sin coretest/ninja activo. Probada en 15,47 s con acceso local a build (la lectura restringida denegó analysis-local). 14/14 CTest y core_entry mediante InspectCore.ps1 porque CTest apunta a un PowerShell obsoleto. Incluye Test-PalFast, 4 copias de lección, historial de 3 recargas, 361 logs con señales, 97 rutas de recursos Root ES con al menos un cierre limpio y 4 auditorías con 43 archivos de captura. build/pal-matrix.json contiene Repeat y NeedsReview. Las 1587 agrupaciones históricas incluyen Local step, no son fallos activos. Las rutas pueden ser alias. No se acredita acceso a todos los menús ni finalización.

Dos referencias antiguas fallaron la auditoría. Reejecutadas ./tools/Test-PalMenuRoutes.ps1 -Route Options y -Route World, logs build/matrix-Options.log y build/matrix-World.log. Ahora cierre limpio en 3751 y 3761, 16+7 recursos y 20+13 capturas. SplitRace y SplitDrive son históricos. Lote N5 con Invoke-N5Trials.ps1 -Run menu-es-2c254f71-e3dd-4f08-900f-cc9b762ffef8 -Field 3690 -Elapsed 485 -Plan tools/N5-series.csv. Tres variantes, fracaso sin medalla, cierre 7105. No repetir. Siguiente ampliar la matriz a final de Copa, resultados, premios y persistencia y validar transiciones pendientes en lote. Mantener tarjeta de N4, sin actualizar exe ni GitHub. No quedan pruebas en marcha.

## 28/12/2026 · Novato 4/10, lote continuo N2–N4 y fracaso controlado N5

Prioridad del usuario juego completo ES por lotes sin conducción tramo a tramo. Revisar y entregar versión solo si se considera completable. No hay tal evidencia todavía. No tocar el exe habitual ni GitHub. Sin proceso abierto. Verificar coretest y ninja antes de compilar.

Nuevas ejecuciones desde ISO con coretest estático, sin pausas ni mando físico. N2Save desde N1 y continuación con Test-PalContinuous.ps1 -Runs y -Execute -VerifyLast. Herramienta nueva con tools/novice-continuous.json (180 entradas en 3 planes). N2 plata 18,459 s, N3 plata 41,174 s, N4 bronce 38,468 s. Tres tarjetas idénticas a referencias por SHA256 y recargadas entre sesiones. BMP de N2 en 3540 difiere visualmente del desktop, N3 y N4 coinciden con la versión por pasos. La recarga final muestra cuatro medallas en 1580. Para auditar sin ejecutar otra vez usar ./tools/Test-PalContinuous.ps1 -Through 4 -Runs menu-es-a0a803ac-1eee-4b22-a963-65537d0591b3,menu-es-4634fc1c-125f-49fa-86b5-8c0dc7856cef,menu-es-1cf87208-e4ef-4657-90a1-5f6ec8371f4a -ReloadRun menu-es-032dcf7a-916c-49bb-989d-0b1fa54a1315. Test-PalFast.ps1 también comprueba esta cadena histórica. Para regenerar solo si cambia el núcleo usar ./tools/Test-PalContinuous.ps1 -Execute -VerifyLast.

./tools/Invoke-PalMedalBatch.ps1 -ResumeVerified -Plan tools/N5-batch.csv -Execute, sesión menu-es-32419498-6a9e-4de8-9b41-79a07f17094b, fin 4331. Se derriba un cono y el guion arranca otro intento, cero escrituras y tarjeta sin cambios. Read-PalOutcome.ps1 -Run menu-es-32419498-6a9e-4de8-9b41-79a07f17094b distingue retire del siguiente license_start, comprobado también en los tres éxitos. -ResumeVerified parte de la última tarjeta verificada, omite N3/N4 y cuenta su progreso para el examen. No repetir sin cambiar el plan. Próximo trabajo automatizar variantes de N5 en lote, ampliar a N6–9, comprobar N10 y finalización de Copa. Faltan 6 pruebas de Novato. Última tarjeta acreditada ./build/menu-es-867a37d9-0347-4a19-831b-a9185a6725b2-card/PAL-slot1.ttmc. No certificar el 100 % a partir de cargas ni de esta regresión parcial.

## 28/12/2026 · Prioridad nueva, comprobar el port sin conducir tramo a tramo

Ejecutar ./tools/Test-PalFast.ps1. Verificado en 2,63 s sin arrancar ISO, build/pal-fast.json. Cuatro copias actuales de N5/N6 en dos despachos, seis informes .gaps vacíos, comprobación OSD 8/8 (Test-PalRelocation.ps1, el sondeo evita la copia 80074000). Evidencia histórica de recursos de seis modos y 45 pares Arcade, 31 circuitos y 26 motos. No son carreras nuevas. Novato 4/10. Solo N10 sin cierre registrado en el índice de lecciones. -Offline omite pruebas del núcleo si hay sesión activa. Test-PalSaveChain con -ReloadField permite confirmar el guardado anterior durante la siguiente sesión con una escritura posterior. Probado N3→N4 con 1580 y rechazo 7700. Export-PalRetry.ps1 -Lesson 4 comprobado con 57 entradas.

N5 desde copia de N4, sesión menu-es-dd6e721e-7221-4915-a78a-7b5509e980ef, build/n5-cones.log, Step-PalRetries, Measure-PalCones.ps1. En pista a 12,32 s en 7295, fracaso posterior y nuevo inicio en 7950, Stop normal, sin medalla. Última tarjeta intacta ./build/menu-es-867a37d9-0347-4a19-831b-a9185a6725b2-card/PAL-slot1.ttmc. Próximo paso priorizar comprobación por lotes de resultados, Copa, premios y guardado mediante secuencias completas y trazas. No invertir tiempo en ajustes manuales curva a curva. Mantener contador x/10. No cambiar exe ni publicar. Sin sesión activa.

## 28/12/2026 · Novato 4/10. Bronce N4 persistido. Faltan N5–N9 y examen N10

Prioridad del usuario juego completo ES antes de gráficos, optimización, instalador y GitHub. Mantener el ejecutable habitual y GitHub intactos. Antes de compilar comprobar coretest y ninja. Última tarjeta ./build/menu-es-867a37d9-0347-4a19-831b-a9185a6725b2-card/PAL-slot1.ttmc. Usar copias. N4 guion desde ISO con Test-PalMenus, entradas de arranque en build/n4-arc.log. Reintento de Step-PalRetries en 4440 con build/n4-4440.csv y continuación por pasos en build/menu-es-867a37d9-0347-4a19-831b-a9185a6725b2.log. Bronce 38,468 s (7000), escritura de 153344 en 7684, Stop 7780. tools/N4-bronze.csv reúne las 57 entradas del intento ganador para futuras pruebas, sin repetirlas. Recarga independiente menu-es-7ebae494-5823-46be-a39f-69dc9f75c6a7 en 1580 muestra 3 platas y bronce. N5 Eslalon 1 en 1730 Yamaha TMAX 05 Fuji. ./tools/Test-PalProgression.ps1 -ReplayLessons pasó, contador 4/10 por capturas y cadena de tarjetas, incluye Measure-PalModesES. Sin sesión abierta.

Siguiente ./tools/Test-PalNovice.ps1 -Lessons 5 -Step -SavedCard ./build/menu-es-867a37d9-0347-4a19-831b-a9185a6725b2-card/PAL-slot1.ttmc. Mantener x/10. En paralelo revisar final de Copa. Inventario de seis modos ES con acceso a recursos, finales sin acreditar. Auditoría histórica Arcade con 18/18 destinos antes bajo demanda ya estáticos, seis .gaps vacíos. Sin fallo vigente demostrado en las rutas revisadas. Verificar si se alcanza la reubicación 507440 a 80074000 antes de cambiar nada. Nunca deducir finalización del juego por recuento estático.

## 28/12/2026 · Novato 3/10, plata N3 confirmada, faltan N4–N9 y examen N10

Nuevo guardado de referencia ./build/menu-es-8a029e38-cd1f-4fa5-8072-eeb3ce297797-card/PAL-slot1.ttmc. Usar copias. N3 completada en español desde ISO por guion de mando en coretest. build/n3-arc.log contiene las entradas iniciales, build/menu-es-8a029e38-cd1f-4fa5-8072-eeb3ce297797.log conserva los pasos. Tras un fracaso, reintento sobre el mismo proceso. T1 16,823 s, T2 28,900 s, final 41,174 s plata (captura 5640), escritura de 153344 en 6134 y Stop 6230. Recarga independiente menu-es-9b7ac7af-40e8-4dda-ad7a-a3b99ae297a9 en 1440 muestra las tres platas y 1580 muestra N4. ./tools/Test-PalProgression.ps1 -ReplayLessons pasó y lee tools/novice-medals.csv. tools/N3-silver.csv conserva el guion ganador relativo a 2770, aún no reproducido de una sola vez. Measure-N3Line.ps1 mide el marcador rojo solo como ayuda. No actualizar exe habitual ni GitHub. Enseñar x/10. Prioridad siguiente N4, mismo círculo con XJR1300. No repetir N3.

## 28/12/2026 · Novato 2/10, faltan N3–N9 y examen N10

Reintentos automáticos verificados desde ISO en una sesión ES menu-es-249b4022-c3c8-4602-8de9-8ecdbfc318f7. ./tools/Test-PalCareer.ps1 -Route N3 -Step -StaticOnly -Steer 19000 -SavedCard ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc. Step-Pal 2411→2490 con 2411=4096:79:31500 y 2490→2590 sin entradas. ./tools/Step-PalRetries.ps1 -Run <prefijo> -Field 2590 -Plan tools/N3-retries.csv envió dos reintentos, después N3-curve.csv en 4890, build/n3-max.csv en 6000 y tools/N3-coast.csv en 7180. Registro en build/<prefijo>-retries.csv. Admite gas, soltar y freno. Traza con seis inicios y seis fracasos, cinco reintentos sin reiniciar. Stop normal en 8510. Ningún premio nuevo. Test-PalProgression.ps1 -ReplayLessons pasó e incluye contador de referencias acreditadas. Mostrar siempre x/10 al usuario.

Mejor avance de la tanda en 8450, 15,820 s de vuelta 1/3 a 50 km/h. Salida interior en 8510. tools/N3-long.csv agrupa el quinto intento hasta 8450 en una sola orden relativa, pendiente verificar si coincide sin pausas. Próximo paso usarlo en 2590 en vez de N3-retries, corregir antes de entrar al césped reduciendo giro antes del campo relativo 1270. No repetir los cinco fallos. N10 sigue bloqueado. Sin procesos de prueba abiertos. Mantener exe habitual y GitHub intactos.

## 28/12/2026 · Lotes de progresión ES y reintentos N3

Prioridad jugabilidad ES. Mantener el ejecutable habitual y GitHub intactos. Solo N1 y N2 con platas verificadas. No hay medallas nuevas ni evidencia de premio de moto. No cambiar la tarjeta original. Antes de compilar comprobar coretest y ninja. La corrección de N6 sigue vigente.

./tools/Test-PalProgression.ps1 -ReplayLessons incluye ahora Test-PalSaveChain (N1Save → N2Save campo 3654 → lectura en la sesión de N6, también probado con recarga N3 y rechazo al atribuir N2 a N3). ./tools/Invoke-PalMedalBatch.ps1 sin parámetros usa el índice incremental y genera build/novice-results.csv. Los sonidos son indicios, no resultados certificados. Write solo enlaza la escritura inmediata sin recarga intermedia de recurso, por lo que puede omitir guardados como N1. Las capturas y recargas verificadas siguen prevaleciendo.

./tools/Invoke-PalMedalBatch.ps1 -Plan ruta.csv -CheckExam prepara rutas. CSV con Lesson,Drive,Exit, por ejemplo 3,"0=4096:300,300=4096:230:22100",3300 (solo sintaxis). Se probaron en seco siete rutas y el plan de examen. Añadir -Execute solo con entradas calibradas. El lote intenta la salida de N2, exige señal de medalla y escritura antes de recargar en otra sesión y encadenar la tarjeta. Registra build/batch-*.jsonl. -CheckExam con lote exige siete candidatos persistidos, o usar solo -CheckExam -Card ruta -Execute para una tarjeta ya preparada. No probado aún el flujo positivo en vivo. Revisar capturas, señales de oro y bronce y premios. N10 denegado en la referencia con dos platas.

N3 desde ISO con ./tools/Test-PalMenus.ps1 -Languages es -ResumeCard -StaticOnly -CardCopy ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc y entradas en build/n3-batch1.log. Sesión menu-es-3b822c33-dee0-4ccc-90f8-960c9f4c3535, en pista 2410, fuera entre conos 2580, fracaso 2700. Evitar repetir la espera de la repetición. Próximo intento con ./tools/Test-PalCareer.ps1 -Route N3 -Step -StaticOnly -Steer 19000 -SavedCard (ruta anterior), avanzar de 2411 a 2590 con Step-Pal. Si coincide FRACASO y REINTENTAR, ./tools/Step-PalRetries.ps1 -Run <prefijo> -Field 2590 -Plan ./tools/N3-retries.csv. El CSV es experimental. -Audit con BMP reales reconoció 2590 de la sesión 81ec2e48 y 2700/2900 de 3b822c33, rechazó 2410/2580. El envío en vivo sigue pendiente. Si cambia la pantalla, inspeccionar la pausa y continuar o cerrar con Step-Pal -Stop.

Cierre normal en 4401, índice detectó retire sin escritura. Test-PalProgression -ReplayLessons pasó tras incorporar la sesión.

## 28/12/2026 · Novato 6 y pruebas de progresión ES

Prioridad del usuario. Juego completo en español, después gráficos y finalmente rendimiento. No actualizar Tourist Trophy.exe habitual ni GitHub. Revisar procesos coretest y ninja antes de compilar. Último cambio de jugabilidad en src/runtime/ee_division.hpp y machine.hpp. DIV.S usa 25 dígitos de cociente con signo y conserva el resto en dos partes. Corrección general de precisión sin cambiar datos de lecciones ni límites de copia. Casos comprobables en ps2autotests cpu/ee_fpu/muldiv.expected y resultados de consola de https://github.com/PCSX2/pcsx2/issues/14794 (1/3 = 3eaaaaab). Referencia de aritmética aislada PR 12001. Revisar también regresiones VU porque comparte eeDivide.

./dev.ps1 core-only, ./build/coretest.exe --pal-services, 1056 comparaciones sin diferencias. ./tools/Test-LessonReplay.ps1 -Lessons 5,6 -CompareDispatch completó las cuatro copias en 27 pasos cada una. N6 antes se detenía en 4f9bec a los 4787 pasos. Historial de fallos conservado.

Nuevo ./tools/Test-PalProgression.ps1 ejecuta Measure-PalProgress, Test-PalMedals y Test-PalUnlocks. -ReplayLessons añade pruebas con el coretest compilado y su hash. build/progression-es.json distingue pruebas históricas de reproducciones actuales. N1 plata 27,919 s, N2 plata 18,459 s, comprobación por capturas y cadena de guardado y lectura en sesiones diferentes. N8/N9 acceso a pista y N10 denegado con dos platas. Se rechazaron controles negativos. Ninguno de estos históricos certifica victoria, premios nuevos ni finalización en esta compilación.

Verificación posterior que sustituye el bloqueo N6 descrito más abajo. ./tools/Test-PalNovice.ps1 -Lessons 6 -TraceLicense desde ISO y copia de tarjeta ES, sesión menu-es-e2c8ec00-1fda-4c01-b677-c5138bf33d7f. Detalle N6 en 1680, pista en 2190 (132 km/h, A TODO GAS), FRACASO de Carné N6 en 2375, fin previsto 2451 sin fallo del núcleo. Entrada automatizada, sin medalla ni prueba de mando físico. En career-es-evidence.csv N6 tiene un cierre limpio entre cinco sesiones históricas. CTest 5/5 pal_blocks, pal_services, core_entry, catalog_ops, graphics_dma (build/lesson-div-ctest.log).

Ejecutar ./tools/Test-PalProgression.ps1 -ReplayLessons para comprobar en segundos las referencias anteriores incluida N6 por defecto. Probado, sin fallos de auditoría. -Novice6Run acepta otro prefijo menu-es del mismo guion. Solo atribuir fracaso si coinciden ambas capturas revisadas. No confundir las referencias con nuevas ejecuciones desde ISO. Próximo paso desde la tarjeta N2Save del apartado anterior de N3 (más abajo). Automatizar tandas N3–N9 por resultados y escritura de tarjeta, comprobar recarga y acceso positivo a N10 con requisitos cumplidos. Faltan estas medallas, examen y premios de otros modos. No certificar el 100 % por cobertura de recursos.

## 28/12/2026 · Relevo principal · jugabilidad ES primero

Última petición del usuario. Acelerar la comprobación de que el juego se puede completar al 100 % sin ensayar cada movimiento o nivel manualmente. Reservar gráficos y rendimiento para después. No hay certificación de finalización. No publicar ni actualizar el ejecutable habitual. No repetir secuencias manuales para aumentar cobertura.

Empezar con ./tools/Measure-PalProgress.ps1. Creado y probado con -Refresh sobre 98 trazas locales, segunda pasada 0 nuevas. Genera build/career-es-index.json y build/career-es-evidence.csv. Comprueba recursos, paradas, fin de guion y cambio de tarjeta con lectura posterior del mismo archivo por hash en otra sesión. -RequireNoviceSaves exige evidencia por lección, no certifica el juego. N1 y N2 con cadena de guardado y lectura, platas vistas previamente. N6 falla en cuatro trazas en 4f9bec y también en reproducción corta tras corregir MUL.S. N10 bloqueado por las lecciones previas. Los fallos históricos de otras lecciones pueden ser anteriores a arreglos posteriores. ./tools/Measure-ArcadeCoverage.ps1 recontó 45 pares cargados, 31 pistas y 26 motos. Los CSV antiguos de resumen son parciales, no usarlos para el total.

Último guion real de N3 terminado normalmente con Step-Pal -Stop en 5550. menu-es-81ec2e48-70b4-4dfb-80f9-ef95ffd1324e, build/n3-19000.log. Comando ./tools/Test-PalCareer.ps1 -Route N3 -Step -StaticOnly -Steer 19000 -SavedCard ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc. Varios reintentos originales. Última salida 4640=4096,4830=4096:300,5130=4096:230:22100,5360=4096:90:27500,5450=4096:30:32000,5480=4096:70:32767. Captura -step-5550.png en pista, vuelta 1/3 sin medalla ni guardado. No quedó sesión de juego abierta.

Siguiente objetivo técnico de progresión. Automatizar rutas completas con hitos de resultado, premio, desbloqueo, escritura y lectura en otra sesión. Usar partida ES de dos platas en copia, conservar las originales. Para N6 buscar referencia independiente de la ejecución original y mantener límites de memoria. No alterar resultados ni saltar controles. Usar las secciones de gráficos inferiores solo para contexto hasta completar jugabilidad.

## 28/12/2026 · Prioridad vigente del usuario, completar el juego en español

Primero progresión real de principio a fin, después gráficos y por último rendimiento. Mantener el ejecutable habitual y GitHub intactos. Solo N1 y N2 con plata guardada y recargada. N3–5 y N7–9 vistas en pista, N6 bloqueada y N10 exige completar las nueve. No confundir entrar en pista con medalla, vuelta o premio. Usar copias de la tarjeta y guiones con Step-Pal. Verificar que no hay coretest ni ninja antes de compilar.

N6. py tools/Check-LessonRead.py confirmó 7800 y 7480 bytes de N5 y N6 idénticos a la ISO. Se añadió el acarreo del multiplicador escalar R5900 en src/runtime/ee_product.hpp y machine.hpp con dos pruebas asimétricas en tests/pal_services.hpp. Referencias aisladas de aritmética, ps2autotests cpu/ee_fpu/muldiv.expected y estudio de hardware PCSX2 PR 12001. ./dev.ps1 core-only, ./build/coretest.exe --pal-services pasó 1056 comparaciones y ambas aserciones. ./tools/Test-LessonReplay.ps1 -Lessons 5,6 -CompareDispatch dio N5 OK en 27 pasos y N6 sigue detenida en 4787 pasos en ambos despachos, PC 4f9bec RA 1f18c8. No repetir sin evidencia nueva. No recortar copias, forzar contadores ni falsear medallas. Falta referencia independiente de ejecución de la lección.

Antes del cambio de prioridad, ./tools/Test-PalTimeTrial.ps1 -Short con TT_TRACE_WINDOW, TT_PRESENT, TT_NATIVE_PRESENT, TT_TRACE_CADENCE y TT_TRACE_SPU_KEYS a 1. build/contra-scene60-timing.log campos 2400–2650 en 22,640 s, 11,042 campos/s, 41860654 pasos y ocho BMP idénticos al control ac2f6235. Guion con Spyro activo. Sin vuelta ni mando físico. La GPU experimental corrigió diferencias de profundidad en la comparación por lotes de 14 capturas. Persisten divergencias antiguas de cuadro completo. TT_DRAW_THREAD opcional se quedó pendiente al cerrar frame_replay con verificación GPU, se detuvo solo esa prueba y se cambió la vida del hilo. Falta validar el cierre combinado. Mantener desactivado. No retomar rendimiento antes de la progresión.

## Contrarreloj · procesamiento de geometría, escenas GPU y borrado por páginas

Compilar después de comprobar coretest y ninja inactivos con cmake --build build --target frame_replay graphics_test en MSVC x64. La vía de CPU agrupa los paquetes STQ/RGBA/XYZF2, especializa los UNPACK más frecuentes y procesa las franjas completas de 64×32 por páginas GS. Conserva la ruta anterior en solapes o formatos incompatibles. ./tools/Compare-PalReplay.ps1 -Baseline build/pre-clear60.exe -Pairs 4 -Samples 5 midió el cambio de borrado por separado en 20 muestras por circuito. Tsukuba 77,32 → 64,65 ms y Motegi 53,92 → 42,63 ms. Comparación previa del cambio VIF y de límites de textura frente a pre-scene-gpu.exe, 1,49 % y 1,44 % de ahorro, insuficiente para concluir por sí sola. TT_RENDER_COST=1 mide llamadas de rasterizado por estado (tiempos anidados, no sumar).

GPU experimental con TT_GPU, TT_GPU_ROADS, TT_GPU_REGION_ROADS, TT_GPU_SCENE, TT_GPU_PARTIAL_TRANSFERS, TT_GPU_CHAIN y TT_VERIFY_ROADS a 1. ./build/frame_replay.exe build/contra-baseline.bin build/road-contra-baseline.bmp 1 y equivalente motegi3300. Incluye modos de textura por eje, umbrales alpha, niebla, mezcla y máscaras, conserva trabajos compatibles a través de IRQ dentro de la misma cadena VIF. Se vacía antes de descargas, presentación y accesos incompatibles. Verificar cada lote contra la CPU con TT_VERIFY_ROADS, quitar la variable para medir D3D11 real. En Tsukuba 823 → 6099 de 24128 triángulos. La agrupación redujo 21 pases a 18. Motegi 231 → 2181 de 8029 con 13 pases. No activar por defecto mientras se tarde más en transferir y sincronizar que lo que ahorra el dibujo.

## Contrarreloj · sombreado, profundidad y texturas

Pruebas locales. Tras descartar coretest y ninja activos, compilar con cmake --build build --target frame_replay en entorno MSVC x64. ./tools/Compare-PalReplay.ps1 -Baseline build/pre-strips60.exe -Pairs 4 -Samples 5 alterna AB/BA y valida incluso calentamiento. Se descartó repartir todas las franjas en paralelo (Tsukuba +8,84 % de tiempo). En src/triangle.cpp se procesan superficies completas de sombreado y profundidad por SSE2, con reserva escalar para lotes incompletos. Con TT_GPU=1, TT_GPU_ROADS=1 y TT_GPU_REGION_ROADS=1, Tsukuba pasa de 8 a 6 pases D3D11 conservando 823 triángulos GPU. En 10 muestras por variante la ruta GPU experimental mejoró en Tsukuba pero empeoró en Motegi, sigue desactivada.

Ruta normal, 20 muestras por binario y captura. Comparación pre-strips60.exe → simd60.exe, Tsukuba 78,91 → 75,46 ms, Motegi 55,12 → 51,48 ms. Comparación independiente simd60.exe → frame_replay.exe con cálculo de texturas PSMT4 por ejes y truncamiento después de limitar coordenadas, Tsukuba 80,12 → 75,68 ms y Motegi 55,58 → 51,51 ms. No sumar porcentajes. Comprobación en compilación de 16384 posiciones de página. Spyro activo durante las mediciones. RGB y VRAM iguales a la referencia en contra-baseline, motegi3300, hd-source-1180, hd-opening905 y split-2820. En fuji-gas, fuji-d3d11, route-2-2 y tsu-d3d11 persisten discrepancias con las referencias antiguas, BMP idénticos entre ambas versiones. gs-bike1658 no se pudo reproducir en ninguna.

Comparación directa final pre-strips60.exe → frame_replay.exe con 20 muestras por binario. Tsukuba 82,56 → 77,23 ms y Motegi 50,35 → 48,13 ms. Se descartó ejecutar en serie los lotes diminutos por beneficio incierto. En ventana con TT_TRACE_WINDOW, TT_PRESENT, TT_NATIVE_PRESENT, TT_TRACE_CADENCE y TT_TRACE_SPU_KEYS a 1, ./tools/Test-PalTimeTrial.ps1 -Short. Medir con ./tools/Measure-PalFields.ps1 -Log build/contra-simd60-timing.log -From 2400 -To 2650. Tsukuba ttya0008 ES por guion 26,250 s, 9,524 campos/s, 41.860.654 pasos iguales y ocho BMP idénticos al control 95226801. Spyro activo, no se puede atribuir la caída desde 12,412 al cambio. No se verificó vuelta. Captura build/menu-es-ac2f6235-0e25-479a-902b-eb3577d8b9d1-2679.png. build/contra-simd60-gs.log registra 19.879 ms en VIF incluidas tareas gráficas sobre 26.250 ms. Siguiente paso separar tiempo de procesamiento vectorial, rasterizado y esperas por lote, ampliar lotes compatibles en GPU sin lectura de vuelta entre ellos y repetir sin carga externa. Sin actualizar ejecutable de usuario.

## Transferencias parciales de GPU · Contrarreloj

Tras verificar que no hay coretest ni ninja activos, cmake --build build --target frame_replay. Con TT_GPU, TT_GPU_ROADS, TT_GPU_REGION_ROADS, TT_GPU_PROFILE y TT_GPU_PARTIAL_TRANSFERS a 1 ejecutar ./build/frame_replay.exe build/contra-baseline.bin build/tsu60gpu.bmp 2 y repetir con build/motegi3300.bin. Tsukuba envía 429/2048 páginas y lee 185/640 por superficie en los cuatro pases de carretera. Comparación alternada con build/pre-page60.exe, cuatro tandas de seis descartando la primera muestra de cada tanda. Medianas de 20 muestras por variante, Tsukuba 97,21 → 100,57 ms, Motegi 78,74 → 75,99 ms. RGB y VRAM iguales. Nuevo selector experimental apagado por defecto y verificado tras recompilar. Otro juego abierto al revisar procesos, repetir con GPU libre antes de concluir. Sigue vigente 12,412 campos/s en pista, sin medición nueva de conducción. Próximo paso identificar las esperas de Map evitables entre pases consecutivos sin lecturas intermedias de CPU.

## Contrarreloj · GPU en Tsukuba

Tras comprobar coretest y ninja, cmake --build build --target frame_replay en MSVC x64. Ejecutar ./build/frame_replay.exe build/contra-baseline.bin build/tsu60gpu.bmp 3 con TT_GPU=1, TT_GPU_ROADS=1 y TT_GPU_REGION_ROADS=1. Ruta experimental para wrap 10. RTX 3060, cuadro 2520 de 24128 triángulos, 0 → 823 en GPU y 4 → 8 pases. RGB y VRAM idénticos en tres repeticiones. Tras inicialización 63,33 y 62,17 ms frente a 55,75–61,72 ms sin la nueva opción. Mantenerla apagada. Revertido ensayo de 64 bandas frente a 12 (57,09 vs 57,26 ms, 32 muestras por variante). Sigue vigente 12,412 campos/s en ventana. Próximo paso medir transferencias y sincronización de VRAM por pase y agrupar lotes compatibles.

## 28/12/2026 · Cadencia PAL, sonido e intro

Versión local separada preparada con `./tools/Build-PalLocal.ps1 -Destination build/TT-PAL-Cadencia -Jobs 4`. Ejecutable en build/TT-PAL-Cadencia/src-local. Con la ISO local, --check y --boot-test devolvieron 0. Lanzador PROBAR-PAL-CADENCIA.cmd.

La salida usa los campos de vídeo originales en vez de esperar siempre 40 ms. Un campo PAL dura 20 ms. El trazado registra un campo por presentación durante los tramos medidos. Se reutiliza el tinte de paleta del selector mientras coincidan los datos. En Arcade 30,32 → 30,37 campos/s con cuatro BMP idénticos, sin ganancia concluyente. En PowerShell con TT_TRACE_WINDOW, TT_PRESENT, TT_NATIVE_PRESENT y TT_TRACE_CADENCE a 1, `./tools/Test-PalMenus.ps1 -Languages es -StaticOnly -Taps '1250=2,1340=1,1440=2,1540=1,1640=2,1740=1' -Shots 1199,1389,1590,1799 -Limit 1801` dio 40,09 campos/s en el menú principal ES con XAudio2 activo, sin interpolar (build/main-real-timing.log, 1250–1800 en 13,719 s).

Se corrigieron bucles y solapamientos de voces. Falta escuchar la mezcla completa y comprobar sincronía. Se acotó el filtrado de color de vídeo al compactar líneas duplicadas. Con TT_REPLAY_HD=1, `./build/frame_replay.exe build/hd-opening905.bin build/intro-chroma-905.bmp` y equivalentes 1030 y 1340 conservaron RGB y VRAM. Los tres BMP HD quedaron idénticos al control. Sigue pendiente aislar una escena que revele el defecto. `ctest --test-dir build -R '^(graphics_dma|pss_audio|selector_mixer|pal_video)$' --output-on-failure` pasó 4/4.

`./tools/Test-PalTimeTrialBatch.ps1 -Courses 5 -Classes 0 -Bikes 2` llegó a 3055 en Motegi Este con ttya0004 y 280 inicios de voz registrados. Seis circuitos con cobertura parcial, sin vuelta completa acreditada. Se retiró una optimización del canal rojo tras 24 pares de repeticiones del cuadro 2520 de build/contra-baseline.bin, mediana 62,45 → 62,88 ms.

Última prueba con las cuatro variables anteriores y TT_TRACE_SPU_KEYS=1, `./tools/Test-PalTimeTrial.ps1 -Short` en ventana, Tsukuba ttya0008 por guion con 210 inicios de voz. `./tools/Measure-PalFields.ps1 -Log build/contra-cadencia-timing.log -From 2400 -To 2650` midió 250 campos en 20,141 s (12,412 campos/s). Presentaciones finales entre 11,39 y 12,95/s. Captura build/menu-es-95226801-6581-4070-b3a8-63bfe3ece45f-2679.png con HUD en español, fuera del asfalto y sin vuelta verificada. No comparar directamente con mediciones sin ventana. Falta perfilar el renderizado de pista y medir de nuevo con la misma ruta. La señal de 50 campos/s requiere desacoplar presentación y simulación para obtener 60 imágenes distintas por segundo sin acelerar el juego. Siguiente lote desde el índice 6.

## Contrarreloj ES · rendimiento, intro y memoria de sonido

`./tools/Test-PalTimeTrialBatch.ps1 -Courses 3,4 -Classes 3,4 -Bikes 1,1` guardó Fuji de los 80 con Kawasaki GPZ900R hasta 3025. Se interrumpió al abrirse el juego y reanudó solo Motegi Oeste con Triumph Speed Triple RacingModify hasta 3115. Tsukuba y tres variantes de Fuji más Motegi Oeste ya cubren cinco grupos con cinco motos, sin acreditar vueltas completas. En Contrarreloj se ven 77 motos. Registro incremental build/time-trial-es.csv. Siguiente lote desde índice 5.

`./tools/Measure-PalFields.ps1 -Log build/contra-before-times.log` y contra-after-times.log en Tsukuba 2400–2750 sin ventana. 56,109 frente a 50,359 s, 6,238 y 6,950 campos/s, 57.409.368 pasos idénticos y mismos BMP 1389, 2440, 2600 y 2730. La primera pasada además grabó un campo con TT_RECORD_FRAME=2520. No medir como FPS de presentación. 16 pares alternados de replay-pre-fog.exe y frame_replay.exe con build/contra-baseline.bin, mediana 101,75 vs 96,11 ms, RGB y VRAM idénticos. Especialización para dos combinaciones de niebla. Motegi3300 coincide. tsu-throttle, tsu-coast y tsu-compact divergen de referencias antiguas en página 160 byte 7788 con ambos binarios. BMP anterior y nuevo iguales. Descartada tabla PSMT4 tras 24 pares sin mejora. El escritorio aplica 40 ms por presentación, revisar antes de plantear 60 FPS sin alterar reloj PAL.

Replays hd-opening905, 1030 y 1340 con TT_REPLAY_HD=1 coinciden en RGB y VRAM. Solo cambia el BMP HD de 905 frente a los HD anteriores. El escalonado de 1340 sigue pendiente. Se compactan filas duplicadas solo si todas coinciden. Intro con TT_TEST_PSS_OUTPUT=1 TT_KEEP_OPENING=1 TT_PAD_SEQUENCE=1 TT_MENU_TAPS=1900=2 TT_TEST_FLIPS=1342 y ./InspectCore.ps1 -Build (Get-Item build).FullName -TraceFile (Join-Path $PWD 'build/intro-fifo.log'). Primer flujo privado A1 01, ADPCM estéreo 48 kHz. De 519680 tramas, antes se descartaban 388864. Con cola, 510720 enviadas, 8960 pendientes al corte y 0 descartadas. Falta validar sincronización y duración completa.

`$env:TT_TEST_TRACK_OUTPUT='1'; $env:TT_TRACE_SPU_KEYS='1'; ./tools/Test-PalTimeTrial.ps1 -CourseSteps 2 -ClassSteps 2 -BikeSteps 1 -Short` llegó a 2935 en tt_fisco con ttya0031. 283 inicios de voz XAudio2 antes y después de sustituir la lista de transferencias por RAM SPU de 2 MiB. Capturas 2695 y 2934 idénticas. Sin verificación auditiva. `ctest --test-dir build -R '^(graphics_dma|pss_audio|selector_mixer|pal_video)$' --output-on-failure` 4/4. Pruebas con guion, no mando físico. Sin GitHub. Novato 6 sigue pendiente.

`./tools/Build-PalLocal.ps1 -Destination build/TT-Contrarreloj-SPU -Jobs 4` terminó 46/46, --check y --boot-test devolvieron 0. PROBAR-CONTRARRELOJ-SPU.cmd arranca esa copia independiente. Conservar TT-Contrarreloj-Audio y su tarjeta.

## Contrarreloj ES en pista y tres motos de Arcade

`./tools/Test-PalBikeClassBatch.ps1 -ClassSteps 2,3,4 -BikeSteps 2 -Count 3` código 0, Yamaha TMAX, Aprilia RSV1000R Factory y Suzuki GSX1100S Katana Final Edition. Campos 2830, 2875 y 2920. `./tools/Show-ArcadeCoverage.ps1` reúne 45 pares, 31 circuitos y 26 motos en pruebas parciales. `./tools/Plan-PalRemainingBikes.ps1` propone el siguiente lote con -ClassSteps 1,2,3,4 -BikeSteps 3 -Count 4.

`./tools/Test-PalTimeTrial.ps1 -Step` y Step-Pal hasta 3920 en menu-es-e8e5271c-390d-4c7f-8b6b-668cad30ca04.log. Selector de 77 motos. Yamaha TZ125 del 03 ttya0008 en tt_tsukuba, salida 2440, caída y recuperación, cronómetro 2,130 en 3600 y 3,430 en pausa 3710. Salir devuelve a TimeTrialRoot en 3920. Sin récord, vuelta completa ni mando físico. Cierre 0 sin fallo ni paso local. El guion sin -Step contiene las mismas entradas comprobadas con -PlanOnly contra la traza. Falta ejecutar la versión continua. Mantener el recuento separado del selector de 54 motos.

Novato 6 bloqueado en 4f9bec en cuatro trazas. La referencia local aislada solo cubre el arranque. Falta una referencia fiable de la lección. Sin publicar cambios nuevos ni modificar el ejecutable principal.

## Prueba pública y avances posteriores en español

Publicado v0.2.0-preview.1 desde 38b929b. Instalador de fuentes, descarga pública HTTP 200 y SHA-256 329B6C9FC9FFDAB674290F296E7C9D99888C291AFAFA5DC6ACBCE973F2EE3ACC. El ejecutable de juego generado se queda en local.

`./tools/Test-PalGarageMenus.ps1 -Pilotaje` abrió Forma de pilotaje hasta 1871. `./tools/Test-ArcadeRoutes.ps1 -Courses 1 -Bikes 8` confirma tt_new_fisco hasta 3236. `./tools/Test-PalBikeClassBatch.ps1 -ClassSteps 2,3,4 -BikeSteps 1 -Count 3` código 0, Yamaha RZV500R, Kawasaki GPZ900R y Zephyr 1100 en Tsukuba hasta 2755, 2800 y 2845. `./tools/Show-ArcadeCoverage.ps1` reúne 42 combinaciones, 31 pistas y 23 motos. Guiones sin vueltas ni mando físico. Siguiente lote con -BikeSteps 2. Novato 6 pendiente según el apartado siguiente.

## Instalador local y Arcade ES 30–32

`./tools/Test-PalArcadeBatch.ps1 -Courses (30..32) -Bikes (5..7) -Count 3` terminó con código 0. Las tres rutas cargan tt_newyork hasta 4316, 4436 y 4556. 38 pares, 30 circuitos distintos y 20 motos. No continuar a ciegas con 33. Verificar posición 1 y Forma de pilotaje. Novato 6 sigue bloqueado. En ambos perfiles la lectura empieza en 01fde89c y su fin exclusivo 0274d55c excede la RAM. Conservar límites y buscar referencia de ejecución válida.

`./tools/Package-PalSetup.ps1` produce el instalador de fuentes. Probado con `--plan` y la ISO PAL. Rechaza un archivo pequeño con código 2. La primera compilación nueva falló porque InspectCore intentaba iniciar probe antes de construirse. CMake ahora declara la dependencia explícita. Repetición con las fuentes del paquete y `./tools/Build-PalLocal.ps1 -Iso <ruta> -Destination <destino nuevo> -Jobs 4` completó 46/46. Ejecutable local aislado con `--check` y `--boot-test` código 0. No se verificó la instalación de herramientas en Windows limpio. Publicar solo instalador y fuentes, sin juego ni capturas.

## Arcade ES 27–29, Estado y Novato 6 con otra tarjeta

`./tools/Test-PalArcadeBatch.ps1 -Courses (27..29) -Bikes (2..4) -Count 3` código 0, Route 5, Seúl y Hong Kong hasta 3956, 4076 y 4196. build/arcade-27-29.png muestra Hong Kong aún en salida.

`./tools/Test-PalNovice.ps1 -Lessons 6 -SavedCard ./build/desktop-N1Save-303d27f2-08b0-463f-a7d9-1b334e03844e/PAL-Logs/PAL-slot1.ttmc -TraceLicense` devuelve 1. Copia de partida con una plata, recurso presente, mismo fallo al comprobar los límites de memoria 4f9bec, ra 1f18c8, 522003197 pasos. build/menu-es-6ac1f1e3-77b1-4aa0-9cd0-0c2255c6bf04.log. El fallo no es exclusivo de la tarjeta con dos platas. Pendiente referencia válida de ejecución.

`./tools/Test-PalGarageMenus.ps1 -Estado` abre Estado en español, una plata y una moto en build/estado-check.png. `./tools/Test-PalBikeClassBatch.ps1 -ClassSteps 1 -BikeSteps 1,2 -Count 2` carga ttho0015 y ttsu0001 en Tsukuba hasta 2710 y 2785. -PlanOnly ya omite las dos. Registro build/pal-bike-class-races.csv. 32 pares, 29 pistas y 17 motos, pruebas parciales con guion sin vuelta acreditada ni mando físico.

`./tools/Test-ArcadeRoutes.ps1 -Courses 29 -Bikes 4 -Extended` hasta 4546. Hong Kong en marcha, impacto contra barrera, cronómetro 10,760 s en build/hong-check.png. `./tools/Test-PalGarageMenus.ps1 -Estado -Pages 6` solo dos vistas distintas. `./tools/Test-PalClassList.ps1` confirmó cinco grupos, índices 5–8 repiten el cuarto índice (última categoría). Lotes limitados a 0–4.

`./tools/Test-PalBikeClassBatch.ps1 -ClassSteps 2,3,4` código 0, Suzuki RG500 Gamma, Honda VFR y Triumph Speed Triple hasta 2680, 2725 y 2770. Sin dirección en el guion, dos salen de pista. Total actualizado 35 pares, 29 circuitos, 20 motos. `./tools/Show-ArcadeCoverage.ps1` genera build/arcade-coverage.png. SHA256 de Tourist Trophy.exe intacto. Sin GitHub. Próximos lotes -ClassSteps 2,3,4 -BikeSteps 1,2 -Count 6 y circuitos desde 30. Pendiente Novato 6 y vueltas completas.

## Arcade ES 24–26, cilindradas y garaje

`./tools/Test-PalArcadeBatch.ps1 -Courses (24..26) -Bikes (1..3) -Count 3` terminó con código 0. Grand Valley, Akasaka y Route 5 Club con ttya0004 frente a ttho0008 hasta 3746, 3791 y 3836. En build/arcade-24-26.png se ven 116, 115 y 110 km/h. Measure-ArcadeCoverage registra 26 pares, 25 pistas y 14 motos antes de probar la segunda cilindrada. Plan-PalArcade alterna motos en empates. Próximo lote desde 27.

`./tools/Test-PalBikeClass.ps1 -ClassSteps 1 -Count 3` confirma 251–400 cc y tres motos en build/class-check.png. Perfil sin tarjeta de 54 motos y 10 fabricantes.

`./tools/Test-PalBikeClass.ps1 -ClassSteps 1 -Count 1 -Race` llegó a 2635 en Tsukuba con Honda NS400R '85 ttho0036 frente a ttya0031. Sale de pista sin dirección programada. build/class-race-check.png. Read-Route sobre build/menu-es-c2cdf805-3701-42ef-8b73-d956b0518d72.log confirmó SelectedLoaded, sin fallos ni pasos locales. CSV generado por separado al terminar. El guion ya incluye la exportación para próximas carreras. Measure-ArcadeCoverage da 27 pares, 26 identificadores de circuito y 15 motos. Pruebas parciales automatizadas, sin vueltas completas ni mando físico.

`./tools/Test-PalGarageMenus.ps1` hasta 1991, nueve iconos seleccionados en build/garage-check.png. Faltan acciones internas. Novato 6 sigue bloqueado en 4f9bec. Revisión paralela de N5/N6 sin diferencias en código, datos de solo lectura ni estado inicial COP1 (0x20). Pendiente referencia independiente de ejecución. Siguiente prueba de 251–400 cc con -Count 2 -Race y lote desde 27. Sin tocar Tourist Trophy.exe ni GitHub.

## Trial Mountain corregido · Arcade ES 21–23

./tools/Test-PalArcadeBatch.ps1 -Courses (21..23) -Bikes (0..2) -Count 3. Guion eligió 21/0, 22/0 y 23/0. Fallo en Trial Mountain, 4d3e80 VU1 material 20, ruta c758c4e1. Continuó y validó Deep Forest y Grand Valley Este hasta 3581 y 3626. Salida de lote con error por el fallo inicial. Revisado build/vu1-local.bin. Entradas 12h y 14h llaman a 332h y 347h y regresan a 16h. src/triangle.cpp usa las rutinas existentes sin iluminación adicional. Solo 14h verificada directamente. Compilado core-only. ./tools/Test-ArcadeRoutes.ps1 -Courses 21 -Bikes 0 supera el bloqueo, captura build/route-21-0-fcb45d80-ab4c-4d39-b997-9244100b80be-3535.png. Cierre 3536 sin fallo ni paso local. 23 pares, 22 circuitos, 14 motos en Measure-ArcadeCoverage. Pruebas automatizadas parciales, sin vueltas ni mandos físicos. SHA256 de Tourist Trophy.exe intacto. Siguiente lote desde 24 y revisar selector de categorías. Pendiente Novato 6 según apartado siguiente. Sin GitHub.

## Novato 6 y lote Arcade ES 18–20 · solo pruebas locales

Sin actualizar Tourist Trophy.exe ni GitHub. ./dev.ps1 core-only, ./build/coretest.exe --pal-services, 1056 comparaciones sin diferencias. ./build/coretest.exe --lesson-replay build/novice6-local.bin reproduce 4f9bec. En 1081c4, 275490, 284dd8 y 1f1f48 el contador ya es 2139062143, frente a cero para N5. python tools/Check-LessonRead.py contrasta descompresión DEFLATE directa de los sectores 373327 y 373328 con memoria EE anterior a 1081bc. N5 7800 bytes y N6 7480 bytes idénticos. Pendiente comprobar la ejecución original entre 1081bc y 1081c4 con referencia independiente.

./tools/Test-PalArcadeBatch.ps1 -Courses (18..21) -Bikes (15..18) -Count 3 terminó 4526/4646/4766. Apricot Hill, Autumn Ring Mini y Autumn Ring. Tres carreras parciales, guion sin mandos físicos ni vueltas completas. En Mini chocó contra la barrera. ./tools/Measure-PalBikeSelector.ps1 separa consultas de menú y modelos de carrera. Índices 14 y 15 sin nueva consulta, misma Honda ttho0009 que con 13. ./tools/Measure-ArcadeCoverage.ps1 da 20 parejas, 19 pistas y 13 motos distintas. Próximo lote 21 a 23 con posiciones 0 a 2.

## Novato 6 y Midfield ES · solo coretest

./dev.ps1 core-only y ./build/coretest.exe --pal-services tras verificar ausencia de coretest y ninja. 1056 comparaciones sin diferencias. ./build/coretest.exe --lesson-replay build/novice5-local.bin copia en 27 pasos. Repetir con novice6-local.bin reproduce 4f9bec en 4787 pasos. Diagnóstico de tests/probe.cpp en 1081c4, 275490, 284dd8 y 1f1f48: N5 contador 0, N6 contador 2139062143 desde el primer punto y sin cambios. En N6 solo quedan 664 bytes y no cabe ningún registro fijo de 18836. No se corrige forzando el contador ni recortando copias. Pendiente aislar la divergencia anterior a 1081c4 con referencia válida de lectura y aritmética EE.

./tools/Test-ArcadeRoutes.ps1 -Courses 17 -Bikes 14 terminó 4406 sin fallo ni recompilación local. build/route-17-14-d1a39691-b2a6-4eee-be0f-6d3f940a1686.log, captura 4405 PNG, Midfield tt_midfield, Honda ttho0009 contra ttya0014, 142 km/h, segunda posición, vuelta 1/2. Guion sin mando físico, sin vuelta completa. ./tools/Measure-ArcadeCoverage.ps1 registra 17 pares, 16 circuitos y 13 motos. Nuevo ./tools/Test-PalArcadeBatch.ps1 -Courses (18..21) -Bikes (15..18) -Count 3 -PlanOnly comprobado en planificación. Próximo lote sin -PlanOnly. No se ha probado aún la recuperación automática de un fallo de lote. Sin GitHub ni actualización del ejecutable principal.

## 27/12/2026 · Novato ES por lotes, solo coretest

No compilar play_pal ni actualizar Tourist Trophy.exe hasta nueva instrucción. SHA256 B992E53ED39FD3C4EBFEF0DF7B3F119E5A7B361ACB3BFFF077F59409F6FA2F47. Usar ./dev.ps1 core-only, nunca build global. Test-PalMenus y Test-Tsukuba ya invocan core-only. Sin GitHub. Automatización con copias del perfil ES de dos platas. Sin conducción física.

- ./tools/Test-PalCareer.ps1 -Route Novice -Lesson 10 -SavedCard ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc -StaticOnly -Step. menu-es-d820449a-7eb1-4438-a4aa-5aae46005e9d, fichas 1 a 10. Intento de examen 2311=4096, aviso original en 2540 exige las lecciones previas. Regreso N3 y pista 3960. Timeout del guion después de la captura, no es fallo de traducción.
- menu-es-3d44e852-4934-40fd-a262-fe2d05d579eb, N4 en Círculo, pausa 2150, Salir 2210, menú de prueba 2290, ficha N5 2540. N5 eslalon en Fuji, pausa 3240. Entrada en N6 detiene la copia 4f9bec desde 1f18c8 en 3713. Arranque aislado de N6 menu-es-32982e0d-58ec-4e34-a661-c9502759ffca reproduce en 1833 con uklt10006, tt_motegi.ad y ttya0012.pat. No eliminar los límites de memoria.
- ./tools/Test-PalNovice.ps1 -Lessons 7 -Step -TraceLicense -AuditRun menu-es-bb41a446-a44d-4433-932a-e7739b50efd0. Quitar -AuditRun para ejecutar. N7 Laguna Seca, Triumph, salida 2310 y fracaso 2570. Step-Pal 2570 a 2900 con '2570=2,2600=4096,2710=32768,2850=8'. De 2900 a 3640 con '2950=4096,3210=4096,3390=4096:30,3430=16'. N8 El Capitán Honda, pausa 3640 a 80 km/h. ./tools/Step-PalNovice.ps1 -Run menu-es-bb41a446-a44d-4433-932a-e7739b50efd0 -Field 3640 -Lesson 8 -Reference ./build/menu-es-3d44e852-4934-40fd-a262-fe2d05d579eb-step-2150.bmp -StopAtEnd verificó la pausa y pasó automáticamente a N9 High Speed Ring Suzuki, pausa 4730 y cierre limpio. Usar -Audit para revisar sin enviar órdenes. 8/9 lecciones previas vistas en pista incluyendo N1 y N2 anteriores, solo esas dos con medalla. Aún no se ha abierto el examen en pista.
- ./tools/Plan-PalArcade.ps1 -Courses (17..21) -Bikes (14..18) -Count 5 prioriza índices sin evidencia. ./tools/Measure-ArcadeCoverage.ps1 confirma 16 parejas cargadas, 15 circuitos y 13 motos distintas. No equivale a carreras terminadas.
- ./build/coretest.exe --pal-services, 1056 comparaciones sin diferencias y comprobaciones adicionales de EndOfHeap, GetMemorySize, iEnableIntc IPU e iEnableDmac/iDisableDmac para canales registrados, más iSifSetDma para los mismos descriptores de buzón que SifSetDma. REA y FUNCTIONS.db locales. AuditPalRoutes.py da 70/167 con caso explícito, 12 sin caso con 32 llamadas directas frente a 18/38. No implica que se hayan ejecutado durante la partida.

Reproducción rápida local del bloqueo. Nuevos estados de coretest tras la lectura, solo para el mismo formato de prueba, sin publicarlos. Para regenerarlos, usar $env:TT_LESSON_SNAPSHOT='novice5-local.bin' y ./tools/Test-PalNovice.ps1 -Lessons 5 -TraceLicense (menu-es-4cb388bf-48c2-49a2-a507-a74fa66add79). Para N6 cambiar nombre y número a 6 (menu-es-10c868b0-2397-4fa2-adb3-5abedf3ec17a). Quitar TT_LESSON_SNAPSHOT al acabar. Sin variable no se guarda ningún estado.

./tools/Test-LessonReplay.ps1 -Lessons 5,6 -CompareDispatch. N5 copia en 27 pasos (52/54 ms). N6 se detiene en 4787 pasos (64/74 ms) con ambos despachos frente a 522204518 desde arranque. Error explícito esperado mientras siga fallando. El primer registro fuera de rango aparece en 1f2030, fuente 1aff0e8, final 1aff380. Quedan 664 bytes, el registro fijo requiere 18836. El fallo posterior de 4f9bec es consecuencia. No recortar ni inventar contenido. Próximo paso contrastar el estado de la estructura de la lección en 1081bc, 1081c4, 275490 y 1f1f48 con una referencia válida para determinar la primera divergencia. Repetir N6 completa solo tras corregirlo. ctest --test-dir build -R '^(pal_services|core_entry|pal_blocks)$' --output-on-failure 3/3. Sin examen ni premios nuevos.

## 27/12/2026 · Arcade ES, pantalla dividida y controles independientes

Tourist Trophy.exe SHA256 B992E53ED39FD3C4EBFEF0DF7B3F119E5A7B361ACB3BFFF077F59409F6FA2F47. ./dev.ps1 build tras comprobar coretest y ninja. ctest --test-dir build -R 'graphics_dma|pal_video' --output-on-failure 2/2. Perfil ES copiado, guion estático en coretest sin mando físico.

La ejecución menu-es-39e9a973-6730-4d94-9f26-6cf7c293de6d llegó a 3351 con audio solicitado y menú residual. DISPFB2 11400/114a0 selecciona PSMCT16, FBW 10, SMODE2 1. GraphicsBus::scanoutPixels lee las páginas 0 y 160 en VRAM con byte16 y expande RGB5 solo para la presentación, capturas y replay. No se toca el estado simulado. Evitar la composición HD de menús en este modo.

./tools/Test-PalMenuRoutes.ps1 -Route SplitRace -AuditRun menu-es-bb47a5d0-0515-4413-b101-f6bb9c2fd1e3 confirma eventos diferenciados en los dos búferes DS2 y salida 2971. Captura antes del cambio de presentación con TT_SCANOUT_TRACE=1, TT_RECORD_FRAME=2820 y TT_FRAME_PATH=split-2820.bin. Con la corrección, $env:TT_REPLAY_HD='1' y ./build/frame_replay.exe build/split-2820.bin build/hd-split-2820.bmp muestra ambas motos en parrilla en Tsukuba. 186 paquetes y 17033 triángulos, rgb_equal 1 vram_equal 1. Test-PalMenus.ps1 admite -TapsP2 independiente. Los comandos con -AuditRun solo comprueban registros y archivos.

./tools/Test-PalMenuRoutes.ps1 -Route SplitDrive -AuditRun menu-es-e2b204eb-458e-488e-b92f-bccb8f3902fc confirma entrada independiente y cierre en 3631 sin Local step, fault ni untranslated. Quitar -AuditRun para ejecutar desde cero. Partida real automatizada con la corrección. Capturas build/menu-es-e2b204eb-458e-488e-b92f-bccb8f3902fc-CAMPO.png. Parrilla 2820, aceleración escalonada 3100 y 3300 (117 y 90 km/h), salida de pista de J1 en 3500 y regreso en 3575. Freno de J2 en 3520, baja de 82 a 52 km/h entre 3500 y 3575. START J1 en 3580, pausa ES en 3630 con Continuar, Reintentar y Salir. No se completó una vuelta ni se verificaron mandos físicos.

Siguiente paso: usar la secuencia SplitDrive por pasos desde 3630 para comprobar las tres acciones de pausa. Retomar progresión de Autoescuela N3 y carrera completa. Conservar tarjeta original. Todo local.

## 27/12/2026 · Muestreo 3D experimental y vídeo PAL

./dev.ps1 build y ./build/video_test.exe correctos. PROBAR-HD-EXPERIMENTAL.cmd activa TT_SCENE_HD=1 solo para el proceso. Prueba en PowerShell con $env:TT_SCENE_HD='1' y $env:TT_REPLAY_HD='1', luego ./build/frame_replay.exe build/tsu-throttle.bin build/hd-scene-tsu-throttle.bmp y ./build/frame_replay.exe build/fuji-pad-final.bin build/hd-scene-fuji-pad-final.bmp. Se muestrean geometría de página 240 y HUD indexado en 3×5 posiciones sobre copias del GS, rejilla 1920×1280 y salida 1440×1080 en 1920×1080. Centro RGB y VRAM verificado contra ejecución actual. Código 2 de las grabaciones antiguas por HUD, diferencia página 160 byte 7788. BMP base idénticos por SHA256 a hud-first y hud-fuji-test. 2157 y 1896 ms por campo respectivamente, sin incluir toda la presentación. No activarlo por defecto. Capturas por replay, sin prueba interactiva ni mando.

Introducción con TT_KEEP_OPENING=1 TT_PAD_SEQUENCE=1 TT_MENU_TAPS=1900=2 TT_TEST_FLIPS=1342 TT_RECORD_FRAME=1340 TT_FRAME_PATH=hd-opening1340.bin y ./InspectCore.ps1 -Build (Get-Item build).FullName -TraceFile (Join-Path (Get-Item build).FullName 'hd-late.log'). Replay TT_REPLAY_HD=1 en hd-opening1030, hd-opening1340 y hd-source-1180 con direct 1 rgb_equal 1 vram_equal 1. Filtrado cromático para vídeo 640×256 y 640×512 en presentación. No recupera detalle ausente. Quedan artefactos en 1340.

Siguiente paso: trasladar el muestreo a una sola pasada de rasterización con profundidad HD, comprobar capturas actuales en vivo, revisar decodificación MPEG y continuar progresión ES. Sin cambios en GitHub.

## 27/12/2026 · Presentación 1080p y Opciones ES

./dev.ps1 build y ./build/video_test.exe correctos. Salida 1920×1080 con 1440×1080 activos 4:3. Opciones ES admite fondo PSMT8 modulado y tolerancia UV de 0,001 (640,999939). Composición HD directa. Filtro bicúbico, reconstrucción direccional de campos y realce limitado solo para presentación.

Captura ES con TT_RECORD_FRAME=1180, TT_FRAME_PATH=hd-source-1180.bin y ./tools/Test-PalMenus.ps1 -ResumeCard -Languages es -CardCopy ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc -StaticOnly -Taps '700=32768,755=4096,940=2,980=2,1020=2,1070=4096' -Shots 170,675,1180 -Limit 1230. Introducción con TT_PAD_SEQUENCE=1 TT_TEST_FLIPS=912 TT_RECORD_FRAME=905 TT_FRAME_PATH=hd-opening905.bin y ./InspectCore.ps1 -Build (Get-Item build).FullName.
PowerShell $env:TT_REPLAY_HD='1' seguido de ./build/frame_replay.exe build/hd-source-1180.bin build/hd-hd-source-1180.bmp (direct 1) y repetir con hd-opening905 (direct 0). Ambos rgb_equal 1 vram_equal 1. tsu-throttle y fuji-pad-final difieren de grabaciones anteriores al HUD pero sus BMP PAL coinciden por SHA256 con hud-first y hud-fuji-test. Guion y capturas, sin mando físico.

Pendiente rastrear reducción previa de la textura 640×256 en 905 y render 3D interno HD. Pista aún escalada. Retomar menús ES y progresión tras verificar. Sin publicación.

## 27/12/2026 · Menús ES y selección de dos jugadores, solo local

Prioridad actual de acceso a menús. Tourist Trophy.exe SHA256 2B38B85F2482FB980F92972005E31F82C26E143B9725D1F83C36CFACA31C85BC. No publicar. Tras comprobar coretest y ninja, ./dev.ps1 build y ctest --test-dir build -R graphics_dma --output-on-failure 1/1. src/triangle.cpp incorpora materiales VU1 B6, F1 y 12C con matrices difusa y especular separadas según build/vu1-local.bin. Verificado en ejecución el bloqueo de 12C (300 decimal), no las otras dos variantes por separado.

Auditorías de recursos y capturas reales en build. Para repetir cada ruta con la copia ES de dos platas, quitar -AuditRun y su identificador. Los guiones continuos se derivan de las pruebas por pasos. No se repitieron desde cero. El auditor comprueba archivos y búsquedas, no interpreta imágenes.

    ./tools/Test-PalMenuRoutes.ps1 -Route World -AuditRun menu-es-4fd7704a-d175-491d-8432-5ef0d358024e
    ./tools/Test-PalMenuRoutes.ps1 -Route Options -AuditRun menu-es-80c29046-f896-457d-bf35-a5b7e2dd13ae
    ./tools/Test-PalMenuRoutes.ps1 -Route Split -AuditRun menu-es-69c0c558-5571-45e5-84a7-da61e0961f44

World 13 capturas, fotografía, laboratorio, sesión de fotos 37 circuitos, carga de repetición, opciones de tarjeta, recorrido libre, equipo Carrera A y Calle A, Zona Rep. con 10 demos y lista, biblioteca. La pausa 3760 caducó. Options 20 capturas, abiertos los 14 apartados de Opciones cancelando, Guardar sin escribir, Licencias 1/3 y Sala de música con biblioteca, carrera y diapositivas. Después falló VU1 material 300 al confirmar J1 en Arcade. Split tras la corrección, 11 capturas, J1 confirmado 1910, J2 2050, ambas motos e Iniciar 2410. Vuelta a selección y acceso a circuitos desde Contrarreloj, Carrera y 1 contra 1. Salida limpia 3350 sin Local step, fault ni untranslated. Solo coretest estático con guion, sin partida física a dos ni carrera iniciada. No se alteró la tarjeta fuente.

Siguiente paso revisar los submenús del garaje, ajustes de pilotaje y menús de pausa y resultados en español. Separar contenido vacío, bloqueado por progreso y fallo técnico. No confundir el acceso a un menú con que todas sus operaciones estén verificadas.

## 27/12/2026 · HUD de pista y servicios compartidos, solo local

Tourist Trophy.exe SHA256 93BCBA6E016F8458B5B92982A98BB9DC96BC3DC9D9BDCA58D4D338A14B561CC5. Tras comprobar coretest y ninja se ejecutaron ./dev.ps1 replay -Capture build/tsu-throttle.bin y ./dev.ps1 build. Los sprites PSMT4 con mezcla o prueba alfa usan ahora la ruta completa de fragmentos. build/frame_replay.exe build/tsu-throttle.bin build/hud-first.bmp y build/frame_replay.exe build/fuji-pad-final.bin build/hud-fuji-test.bmp. Ambos retornan 2 por cambio esperado frente a RGB y VRAM antiguos. Repeticiones de comandos gráficos capturados, sin modificar imágenes a mano. Tsukuba campo 2550, 7722 píxeles RGB distintos respecto a build/hud-before.bmp, cero dentro de 180<x<465 y 90<y<510. Fuji campo 2480. Prueba específica de transparencia, mezcla y conservación de VRAM en tests/graphics.cpp. Sin verificación de una partida completa con el nuevo HUD.

11 entradas adicionales para servicios -47, 60, 61, 90, 91 y 116 en tests/flow.hpp. Se verifican instalación y despacho a direcciones registradas, no la ejecución íntegra de los destinos del kernel. build/coretest.exe --pal-services y ctest --test-dir build -R 'pal_services|core_entry|graphics_dma|pal_blocks|catalog_ops' --output-on-failure 5/5 en 11,07 s, build/phase1-wrappers-tests.log. python tools/AuditPalRoutes.py cruza trazas archivadas, sesiones y casos emitidos. 1570 direcciones de paradas anteriores tienen entrada o caso actual, sin garantía de semántica. 167 envoltorios SYSCALL, 64 con caso explícito y 18 sin caso con 38 llamadas directas. Revisar build/pal-syscalls.tsv, primero 4fe394, 509cd4 y 4fdc14. Separar llamadas de diagnóstico de las necesarias para la partida.

Fin de la prueba N3 de caché anterior al cambio de HUD. Salida por el exterior con eje 15500, fracaso y reintento sin reiniciar. Cierre solicitado por guion en el campo 3030, sin fallo de traducción ni medalla nueva. No repetir secuencias de giro para medir cobertura.

    ./tools/Step-Pal.ps1 -Run menu-es-523d35ab-d7c3-4927-acc5-baa9d4e61b1b -Field 2411 -Next 2640 -Taps '2411=0'
    ./tools/Step-Pal.ps1 -Run menu-es-523d35ab-d7c3-4927-acc5-baa9d4e61b1b -Field 2640 -Next 3030 -Taps '2640=4096:390'
    ./tools/Step-Pal.ps1 -Run menu-es-523d35ab-d7c3-4927-acc5-baa9d4e61b1b -Field 3030 -Stop

## 27/12/2026 · Caché indexada y excepciones PAL, solo local

Tourist Trophy.exe SHA256 622B5E1106C230114896E0DA3586CA4524A4A95F5CB1FC5263C6A55EAA3B9E7A. GitHub sin cambios. Tras comprobar coretest y ninja, ./dev.ps1 build generó 244061 entradas. Se retiraron los atajos de sesión para 4fe7b0 y 4fe8f0. El catálogo ejecuta ambos bucles EE con DXLTG, DXWBIN, DXIN, MFC0 TagLo y SYNC. El mapeo nativo mantiene una única RAM coherente con DMA y etiquetas indexadas sin simular latencia ni asignar líneas privadas en cada acceso. No se ha demostrado paridad completa con la caché física de PS2.

BREAK preserva EPC y BD al anidar EXL, actualiza Cause y detiene la ejecución ante una excepción sin enlace. Los stubs admiten un salto J si el enlazador ha escrito el destino y conserva la ranura ADDIU original. Pruebas sintéticas de enlace, ordinal alterado, BREAK y barridos con límites inclusivos. El primer pal_services falló al buscar 4de090 solo en el catálogo, ya estaba en core_live. Corregida la prueba para usar todas las unidades. ctest --test-dir build -R 'pal_services|catalog_ops|pal_blocks|core_entry' --output-on-failure 4/4 en 10,11 s (build/phase1-cache-final.log) y build/coretest.exe --pal-services 1056 comparaciones sin diferencias.

python tools/InventoryPal.py, python tools/IndexPAL.py --image core, python tools/AuditPalWords.py. Cero entradas en core_catalog.inc.gaps. Las 86 palabras no marcadas pertenecen a los ordinales de los cuatro descriptores ErXsTuB. sysmem 12, loadcore 39, modload 23 y EPSPDRV 12. Se registran 94 llamadas JAL a estos stubs, no necesariamente ejecutadas. Otros tres BREAK no corresponden a importaciones. build/catalog-imports.tsv y build/catalog-traps.tsv. Las nueve funciones fuera de texto proceden de tres regiones destinadas a 80074000, 80075000 y 80076000 según las instrucciones de copia. Revisar build/catalog-relocations.tsv antes de traducir desde las direcciones reubicadas. La clasificación no demuestra jugabilidad completa ni que las 86 importaciones estén resueltas en ejecución.

    ./tools/Test-PalCareer.ps1 -Route N3 -Step -StaticOnly -Steer 15500 -SavedCard ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc

Ejecución menu-es-523d35ab-d7c3-4927-acc5-baa9d4e61b1b con copia de la partida. El BMP 1200 coincide con la referencia de las dos platas. Guion, no mando físico.

## 27/12/2026 · Lotes de excepciones, servicios y recarga de Novato 3

Tourist Trophy.exe local SHA256 F74E91C4B73BE1718AA3781E1ADFCFFB345A83865FCC89C1875A5D9316B1BCE3. Antes de compilar se comprobó coretest. Comandos usados en los lotes

    python tools/InventoryPal.py --seed
    ./dev.ps1 build
    ctest --test-dir build -R 'pal_services|catalog_ops|pal_blocks|core_entry' --output-on-failure
    python tools/InventoryPal.py
    python tools/IndexPAL.py --image core
    python tools/AuditPalWords.py
    ./tools/Test-PalCareer.ps1 -Route N3 -Desktop -SavedCard ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc

4/4 en 10,07 s, build/phase1-services-tests.log. Las 1056 comparaciones directas de búsqueda, longitud, copia y relleno dieron cero diferencias. 244047 entradas. De 952 palabras sin etiqueta quedan 144 en build/pal-unmarked.tsv. 86 parecen identificadores tras BREAK y 58 corresponden a dos barridos de caché. Los siete servicios restantes tienen copias recompiladas en el catálogo, con prioridad de los manejadores existentes. Cuatro puntos interiores de caché y nueve direcciones fuera del texto siguen pendientes. Se tradujeron las rutas de registros COP0 y ERET. Los 89 puntos BREAK de build/catalog-traps.tsv siguen deteniendo la ejecución con diagnóstico. 43 reciben 95 llamadas JAL verificadas estáticamente.

EXE N3 OK 2411 en build/desktop-N3-212cfc13-6b69-4a56-8e68-a969983ef02d/PAL-Logs. Guion con copia de tarjeta de dos platas. Captura 1200 idéntica a la referencia de 18,459 s. 12/15 BMP iguales a desktop-N3-8e2422eb-1065-42c4-80d8-a0473f712ea6. Difieren 2200, 2300 y 2410 tras el giro. Última imagen 33 km/h, vuelta 1/3 sin medalla nueva. No se verificó mando físico. Siguiente paso contrastar el guion de dirección y la primera divergencia, comprobar enlaces de las tablas 4de090, 4de150 y 4de088 y sus llamadas reales antes de implementar reanudación. Los nombres de carpetas corresponden a la máquina de prueba. Usar copias propias en otro equipo.

## Lote PAL ES · MADD1 y destinos indirectos

CORE original 1a7a04 MADD1 y 1a7a98 PMFHL.LH contrastados con eecore.sinc y build/core-local.bin local (REA sin documento abierto). Añadidos MADD1, MADDU, MADDU1 y PMFHL.LH con pruebas de acumuladores y orden de medias palabras. tools/InventoryPal.py --seed incorpora 95 destinos referenciados tras saltos sin caída secuencial. Antes de cada ./dev.ps1 build se comprobó coretest y ninja. ctest --test-dir build -R 'catalog_ops|pal_blocks|core_entry' --output-on-failure 3/3 en los tres lotes, último 10,40 s en build/phase1-arms-tests.log.
tools/InventoryPal.py, tools/IndexPAL.py --image core y build/inspect-static.py dan 243820 entradas (+310), 952 palabras no nulas sin marcar (antes 2320). SHA256 Tourist Trophy.exe B1F0289D860D2E1DB64E85C3E36273A3EF0F7F74EF341841CF77F1763B48EF7C. Sin unsupported en catalog-issues.tsv, quedan 45 BREAK, 9 servicios, 4 interiores de caché y 9 fuera de texto. Revisar 509fc0, 4e0308 y 42ac58 y separar excepciones de código alcanzable antes de generar más entradas. Pendiente progresión ES N3 y Copa, sin conducción nueva ni mando verificado en este lote.

## 27/12/2026 · Lote de funciones hoja y MTLO1

tools/InventoryPal.py --seed con la imagen local, ./dev.ps1 build tras comprobar coretest, corrección MTLO1 y nueva compilación de 28,14 s. ctest --test-dir build -R 'catalog_ops|pal_blocks|core_entry' --output-on-failure 3/3 en 10,55 s (build/phase1-mtlo1-tests.log). tools/InventoryPal.py, tools/IndexPAL.py --image core y build/inspect-static.py. 243510 entradas, 2320 palabras no nulas sin marcar entre 1120713, antes 24716. Posibles datos. EXE SHA256 DEEF9F79A98E65EFABC6C3054E6F524395AC2D86B403C2055FDE94B9C5DE2310.
Siguiente paso comprobar 70c42020 en 1a7a04 contra el original y seguir sus sucesores. Quedan también 45 BREAK, 9 servicios, 4 interiores de caché y 9 fuera de texto por clasificar. Sin nueva prueba de conducción ni progresión ES. La cobertura estática no mide jugabilidad.

## 27/12/2026 · Prioridad ES, ampliación estática sin repetir carreras

EXE 2CF28A9939B59787D6D2B974DD825250E65C966D92CB54D07D28C1A9E104F992. tools/InventoryPal.py --seed con la imagen verificada, ./dev.ps1 build sin coretest previo, tools/InventoryPal.py y tools/IndexPAL.py --image core. Se buscan marcos de pila alineados con guardado de RA y llamadas JAL corroboradas por punteros de datos. 560 candidatos adicionales, 829 bloques nuevos, 237656 entradas en FUNCTIONS.db. CTest catalog_ops, pal_blocks y core_entry 3/3 en 9,68 s, build/phase1-frames-tests.log. Sin nueva partida completa. No equivale al 100 %. Persisten excepciones, servicios y huecos. build/inspect-static.py detecta 24716 palabras no nulas sin etiqueta ni ranura contabilizada, incluidas posibles zonas de datos. Siguiente paso clasificar por referencias y retornos los huecos grandes desde 4d472c, 320640 y 5399f8, agrupando funciones antes de compilar. Priorizar código y pruebas breves, aplazar gráficos y rendimiento.

Antes de este lote, N2Save del EXE cerró en 3751 y coincidieron tarjeta y cuatro BMP con la prueba de plata. N3 -Step con copia de dos platas en menu-es-9d44a88c-edd8-4628-9443-30b41e48a8a0 cerró en 5450, reintento a 44 km/h, vuelta 1/3 sin superar. Guion, no mando físico. No prolongar ajustes del guion como condición para recompilar.

## 27/12/2026 · Novato 2, plata y recarga en español

En la primera ejecución del EXE 10458D46 se detuvo el campo 2727 con PC 272f58 desde 1b2b74. Verificado el destino en 5bccdc de la segunda sección de CORE. tools/InventoryPal.py ya comprueba tablas de métodos con ajuste cero y dos referencias conocidas. La incorporación de 1577 destinos antes ausentes generó 2023 bloques. Con EXE 3EEE840EADC9D23460F094C47987334E48404E63B2DF1510EBB79F2529AB34BE, ./tools/Test-PalCareer.ps1 -Route N2 -Desktop -BrakeAt 2605 -SavedCard ./build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443-card/PAL-slot1.ttmc cerró en 3051. Coinciden ocho BMP hasta 2700. Esta frenada tardía dio FRACASO, no es la prueba de plata.

./tools/Test-PalCareer.ps1 -Route N2 -Step -BrakeAt 2556 -SavedCard ./build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443-card/PAL-slot1.ttmc. Pausa en 3051, luego 3160, 3320, 3540 y 3750. Comandos integrados en -Route N2Save. Sin Local step, Honda CBR600RR (JP) '05, 18,459 s, plata visible en build/menu-es-011033a1-4fbf-47bb-a740-9be6d87896bc-step-3540.png. Volver mediante Triángulo, escritura MCSERV de 153344 bytes en 3654, cierre correcto en 3750. Tarjeta privada ./build/menu-es-011033a1-4fbf-47bb-a740-9be6d87896bc-card/PAL-slot1.ttmc con dos platas. ./tools/Test-PalCareer.ps1 -Route Novice -Lesson 3 -Desktop -SavedCard ./build/menu-es-011033a1-4fbf-47bb-a740-9be6d87896bc-card/PAL-slot1.ttmc terminó en 1471 y conservó ambas en build/desktop-Novice-57bed08f-403a-4a24-b374-7828eceb8ad4/PAL-Logs/career-1200.png. Selector de Pilotaje 1 en 1470. Todos los mandos de estas pruebas son de guion.

Última build EDAA95CACD292C71A7E2D29A040994B538643A8DC38FC22597EA659C7AA111A1. Se añadieron destinos de ramas comprobados con Ghidra y las instrucciones originales, y fin de bloque ERET sin delay slot. ./dev.ps1 build, tools/InventoryPal.py, tools/IndexPAL.py --image core, ctest --test-dir build -R "catalog_ops|pal_blocks|core_entry" --output-on-failure 3/3. 236827 entradas indexadas, 100735 del catálogo. 63380 de 63384 destinos de rama del análisis, los cuatro restantes pertenecen al interior de dos servicios de caché. Permanecen los 43 BREAK, 9 servicios y 9 candidatos fuera del texto. No cubre todas las posibles llamadas indirectas ni demuestra el 100 % jugable.

## 27/12/2026 · Lote estático de CORE y Garaje ES

./dev.ps1 build con coretest cerrado. EXE 10458D46EBD6DEA3CFEE5320CE46869392EAF8F69E88C71639D92314586BB12E. En build/phase1-ops3-build.log y phase1-ops4-build.log. Las pruebas pal_blocks y core_entry pasaron. catalog_ops falló inicialmente por la dirección LD inválida del caso sintético, corregida a 0x100 y CTest catalog_ops pasó. Prueba independiente de MTLO, LD a cero, PCPYH, PSLLW, PXOR, PCEQB, PPAC5 y JR con escritura en el registro del salto durante la ranura de retardo. REA confirmó dependencias de Visual C++ y XInput 1.4. No validado en otro PC.

Python local en python.exe (entorno local). tools/InventoryPal.py --seed solo para renovar src/recompiler/core_catalog.txt desde FUNCTIONS.db y la imagen CORE de igual SHA256. ./dev.ps1 build compila en 12 unidades y conserva primero los servicios existentes. Después ejecutar tools/InventoryPal.py sin argumentos y tools/IndexPAL.py --image core. Backup build/FUNCTIONS-before-catalog-2f927479-eea1-425c-9a1a-a6251b099f08.db. 136092 entradas previas al catálogo + 97968 nuevas = 234060 distintas, 24477 de 24529 inicios de función en texto y 2503 destinos JR de Ghidra cubiertos. build/catalog-issues.tsv separa 43 BREAK sin traducir, 9 servicios del host y 9 candidatos fuera del texto. No mide todos los destinos dinámicos, ni cobertura del juego.

Con la tarjeta de plata, ./tools/Test-PalCareer.ps1 -Route GarageN2 -Desktop -SavedCard ./build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443-card/PAL-slot1.ttmc. La ejecución por pasos anterior menu-es-2bf4856f-c466-4b6e-9b8c-ff34fe7519a5 se interrumpió en la pausa 2830. Incorporadas 14 raíces y 1274 bloques tras el primer fallo en 14c0b8. EXE de prueba 1E084E6BFFFF17D1272045F70CC0F8627F606089C5F7B8D906DBAD9E9074A9A7 cerró en 2831, build/phase1-ES-catalog-garage.log. Coinciden los cinco BMP en 1931,2010,2110,2350 y 2830. Tus motos, ordenación, aviso de moto ya seleccionada, regreso al mundo, selección de Frenadas 2. El EXE anterior BDE3E127 completó N1Save en 7171, misma tarjeta B2CA1039 y cinco capturas idénticas tras la reutilización PDISTR. Sin cambios en la partida del usuario.

## 27/12/2026 · Novato 1 ES, persistencia comprobada

Tras plata, Y (Triángulo, tecla T) sale del selector y de Autoescuela. B confirma. La ruta larga de regresión N1Save pasa por pausa y repite entradas a N1. El primer intento menu-es-fc0f0dd3-d178-4fb3-9689-79c790c3dd9f cayó en 6031 al abrir el archivo 257. tests/flow.hpp reutiliza únicamente posiciones PDISTR cerradas, conserva metadatos de los primeros diez archivos para la prueba final y habilita el máximo ya existente del diagnóstico al leer una partida de 153344 bytes. No cambia el reloj. 20 raíces nuevas al explorar pausa y 4 al regresar al mundo, 387 bloques en total.

En build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443.log se reutilizó la posición 0 en 6031 y MCSERV escribió en 6954. Esta compilación aún falló la comprobación al cerrar en 7170 porque se habían reutilizado los primeros descriptores. La copia privada de tarjeta quedó en build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443-card/PAL-slot1.ttmc, SHA256 B2CA1039378FB0DD56E292DF8518FEFD088EC8730AEA8766900572D70C4E9253.

./tools/Test-PalCareer.ps1 -Route N1Reload -Desktop -SavedCard ./build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443-card/PAL-slot1.ttmc. EXE 9D6B36976A269AB84EDF8E502874831E1A1E1050B766826D41DA93DA1E5324D6 cerró con éxito en 1231. build/desktop-N1Reload-36f0d862-5306-4f88-9c9c-3f251ec07e6e/PAL-Logs/career-1110.png muestra plata y 27,919 s. Check-PalN1.ps1 compara la referencia. Guion sin mando físico. La reanudación entra directamente al mundo TT sobre Garaje. Ruta GarageES descubrió 14bac8 y luego 14c0b8. Pendiente completar selector y Novato 2. Mantener el español como única prioridad.

## 27/12/2026 · Prioridad vigente, completar el 100 % en español

Primero terminar la progresión en español, todos los modos, pruebas, premios, desbloqueos, motos, circuitos y persistencia. Aplazar demás idiomas, fidelidad y rendimiento. Se cerraron las copias de prueba extranjeras. Antes del cambio de prioridad, fallos 4b4570, 4b42a0 y 4b42b0 llevaron a integrar los destinos restantes de las tablas 615ca0 y 615bf0 del CORE. Último EXE C6963912357924A777269FA499F9D62CEA69C5C01EAD42A1569D7EF8C43DE72F, 15856 bloques en core_race.inc. Idiomas adicionales sin validar. En marcha ./tools/Test-PalCareer.ps1 -Route N1 -Step, build/menu-es-fc0f0dd3-d178-4fb3-9689-79c790c3dd9f, copia privada para comprobar el guardado de plata y su recuperación.

## 27/12/2026 · Carreras, Copa Street Machine etapa 1

./tools/Test-PalCareer.ps1 -Route Cup -Desktop -Language es. Descubrimiento en build/menu-es-09b0a2e6-e67a-4917-84e0-69f2cdfa4427.log hasta 2950 con tarjeta española inicial duplicada. 29 raíces añadidas a src/recompiler/core_race.txt, 450 direcciones distintas en build/trace-25680-5643109 comprobadas en core_race.inc. Tras cerrar coretest, ./dev.ps1 build, EXE C88E45943177B95D440C4A3A0CA753AE20978BBF460342544031023ADAF0C579. build/phase1-cup-es.log, límite 2951, 857778445 pasos a 2950. Coinciden los siete BMP del EXE estático en 1820,1940,2050,2180,2320,2600,2950 con las pausas originales.

Grand Valley Este, Yamaha Grand Majesty 250 '05 contra Yamaha TZR250SPR '95. Guion, segunda posición, vuelta 1/3, 2 s y 98 km/h. Ninguna vuelta completa. Pendiente conducir la primera curva y terminar la copa. Para el siguiente paso usar -Route Cup -Step y continuar desde 2951. Comprobar idiomas en build/phase1-cup-*.log. Prioridad funcional antes de gráficos y rendimiento.

## 27/12/2026 · Cesión a XInput en pista

Sin coretest activo, vcvars64.bat y cmake --build build --target play_pal. Tourist Trophy.exe SHA256 56585B999DA7BAC9ED695BEFC95A2F17CDA9873BA16DB5F668E7FA42BC0D74C6. ./tools/Test-PalCareer.ps1 -Route Challenge -ProbePad, ISO local y copia de tarjeta española, sin ventana. Primera lectura tardía en 2651 (desktop-Challenge-f45c331e-b55d-4e92-a0c3-6756a658bb56). Tras iniciar el muestreo durante los menús y consumir los flancos previos, primer informe en 2650 sin aceleración programada. Límite 2711. Coinciden los 51 controles de pasos hasta 2650 y BMP 2080 y 2570 con la ruta anterior. Tarjeta de referencia intacta.

./tools/Check-PalHandoff.ps1 -Logs build/desktop-Challenge-f1720d9e-3e8c-4d02-b19d-2272c71f2ee3/PAL-Logs -RequireImmediate pasó. XInput 0 en reposo, botones 255 255, LX 2294 convertido a 136. career-2710.png muestra 108 km/h por la salida lanzada. Sin pulsaciones ni giro comprobados. El valor LX separado del centro merece revisión antes de atribuirle dirección. Sin cambios de física ni de zona muerta.

Siguiente paso ./tools/Test-PalCareer.ps1 -Route Challenge -Live con piloto presente. Variante con ventana pendiente. Revisar prueba-visual.log con Check-PalHandoff y contrastar A, X y LX con el HUD. En paralelo de desarrollo queda ajustar la primera curva con Challenge -Step, verificar victoria, regreso y persistencia.

## 27/12/2026 · Modo desafío en el ejecutable

./tools/Test-PalCareer.ps1 -Route Challenge -Desktop. Ejecutable 714005571B0E1929DFB13E2206D65ED08364D8AE58AE312113E34AA3C9ECFB6C con ISO externa, partida duplicada bajo build/desktop-Challenge-4b76c857-091d-4b5e-88cf-a879da129ff3/PAL-Logs, sin ventana ni compilación dinámica. Límite 3381 y nueve BMP idénticos por SHA256 a menu-es-dadfe01a-fc4d-4224-8210-0bd68d0fe492. Se incorporaron 76 entradas nuevas al grafo de carrera. Selector de 10 fabricantes y 93 motos, Honda FTR 05 tricolor, Autumn Ring Mini contra Yamaha TW225E. Salida de pista, fracaso en 3100 y reintento, 113 km/h en 3230 y frenada hasta 28 en 3380 fuera de pista. Sin victoria. 700 campos en 87,829 s con reintento. Imágenes career-2080.png y career-3310.png en PAL-Logs de la copia. No confundir con partida del usuario.

Se conservan los flancos breves de LT/RT hasta el siguiente informe DS2, pruebas de umbral, liberación y desconexión. CTest 12/12. --mando lee diez segundos sin ISO. El diagnóstico detectó XInput 0 en reposo, sin acciones físicas verificadas. La conducción en la prueba es por guion.

Siguiente paso ./tools/Test-PalCareer.ps1 -Route Challenge -Step, reintentar y ajustar la primera curva. Comprobar salida al selector, Carreras y guardado. Para probar con el mando real iniciar el EXE normal y revisar PAL-Logs/prueba-visual.log. Pendiente completar modos, motos, circuitos e idiomas, gráficos y 60 FPS.

## 26/12/2026 · Inicio de vuelta cronometrada en Tsukuba

./tools/Compare-PalDispatch.ps1 comparó el mismo binario y partida ES entre 150 y 1500. Menús y arranque, 100000 ms con TT_LEGACY_DISPATCH=1 (menu-es-6f687696), 79984 ms con índice de 118394 entradas estables (menu-es-ddefc15c), 28 muestras de pasos y 2 BMP idénticos. Mejora observada del 20,02 % en tiempo, una pareja de medidas. El grafo de carrera conserva su índice independiente para recompilar más rápido. Menú y pista tienen cargas distintas.

menu-es-e8364642 concluyó en 10000, escritura de 153344 bytes a GAMEDATA en 2514. ./tools/Test-PalCareer.ps1 -Route Tsukuba -Steer 18000 -From 3470 -Duration 145 -Step con Step-Pal hasta 4960 y -Stop (menu-es-3fb4ffb2-7d45-4788-b582-8bbe6628262c). Dos caídas y reposición original. Giro derecho con LX 11300, 21500 y 18200, corrección izquierda y aceleración. 49 km/h inclinado en 4550, 75 en 4790, 89 con reloj 0:00.964 en 4960. Incorporados 2a07b0, 2a0aa0 y 205778. No se midió el mando físico en esta sesión.

./dev.ps1 build, CTest 12/12. Tourist Trophy.exe SHA256 A5C7E04A3E6A759A4C9E7A0ADE7638245447FF77C564D8FEB3FFAEBB34AF2E8C, --boot-test en build/exe-test-6a625488-d1e2-4dd2-a0af-efcd419776cc con solo el binario e ISO externa, código 0. ./tools/Test-PalCareer.ps1 -Route Line -StaticOnly llegó a 4961 en coretest sin traducción dinámica, menu-es-6f38a034-e0ec-44d0-ab1d-3a0bf8ab269f. BMP idénticos en 3781,4100,4330,4550,4650,4790,4960. Campos 3500 a 4950 en 194266 ms, 7,46 campos/s sin ventana. Falta completar la vuelta, catálogo, modos, persistencia de licencias, mando físico en pista, gráficos y 60 FPS.

Próximo paso ./tools/Test-PalCareer.ps1 -Route Line -Step, reanudar en 4961 con Step-Pal para la primera frenada y curva. Revisar la lectura de la tarjeta al volver al garaje y medir mando físico manual. Capturas build/menu-es-3fb4ffb2-7d45-4788-b582-8bbe6628262c-step-4550.png y -step-4960.png.

## 26/12/2026 · Plata en N1 y Recorrido libre

Superada la parada VU1 de 2441. MSCAL 361 procesa ocho grupos con sus colores. La detección de ciclos DMA admite cadenas válidas por encima de 4096 etiquetas. Tras el ajuste FPU, con partida ES, acelerar desde 2250 y frenar en 3640 dejó la Yamaha corta. Frenando en 3685 se detuvo dentro de la zona en 27,919 s. Plata visible en build/menu-es-9af0b79d-f78d-4b30-8d98-bc496f17baa9-5230.png. Repetición menu-es-c0013b96 hasta 6301. Segunda prueba cargada en menu-es-02bb98f9, campo 5900. Persistencia de la medalla al reiniciar pendiente. Texto duplicado en resultado y trofeo oscuro. Perfiles de prueba creados para cinco idiomas, build/menus-card-five.log. No equivale a completar el juego.

Repetir con ./tools/Test-PalCareer.ps1 -Route N1 o -Route Tsukuba. Los guiones parten de copias privadas de build/PAL-test-first-save.ttmc. Referencia anterior por pasos menu-es-e8364642, Recorrido libre, 1710 con 507639381 pasos, garaje 2100, selector 2850, Yamaha a 72 km/h sobre hierba en 3670 y 84 en grava en 3780 tras pulsar derecha. La tarjeta de desarrollo cambió en esta sesión. Guardar la referencia inicial. Mando por guion, sin vuelta completa.

Con -Step, usar ./tools/Step-Pal.ps1 -Run menu-es-UUID -Field 3781 -Next 3850 -Taps '3781=4096:69:12000' o -Stop en la pausa actual. El último número es el eje LX de XInput. El reloj invitado queda quieto esperando órdenes. No contar las pausas al medir rendimiento.

## 26/12/2026 · Tarjeta, idiomas y Autoescuela

./tools/Test-ArcadeRoutes.ps1 -Extended -Courses 14,15,16 -Bikes 1,2,3. Antes del cambio FPU, 14/1 tt_20r60r ttya0004 caída, 15/2 tt_kashiwa ttya0014 grava a 29, 16/3 tt_highspeedring ttsu0016 a 189. Tras 2e4aa0 y 2e4a70, 16/3 coincidió en pasos y seis capturas. build/routes1416.log. CSV histórico 16 parejas cargadas, 15 circuitos. No certifica vueltas ni mando. Registro de LX en ventanas y pruebas sintéticas de stick y desconexión.

./tools/Test-PalMenus.ps1 sin tarjeta llegó al TopRoot de GB, FR, DE, IT y ES. Ver build/menus-five.log. Inglés 1499 muestra el aviso de tarjeta al entrar en TT. No se verificó completar ningún idioma. Analizados MCSERV y MCMAN en build/ghidra/MCService mediante tools/InspectMcService.java. Resultados locales build/mcserv-analysis.txt y mcman-analysis.txt. Puente de tarjeta por RPC parcial, contenedor propio en PAL-Saves/PAL-slot1.ttmc para arranque manual de escritorio. Las pruebas usan build/PAL-slot1.ttmc. No mezclar. Sin formateo ni borrado de tarjetas del usuario.

Con tarjeta de prueba vacía se ejecutó ./tools/Test-PalMenus.ps1 -Card -Languages es -Taps '800=8,820=4096,870=4,910=4096,1050=4096,1200=4096,1530=4096,1680=4096,1830=4096,1980=4096,2130=4096,2350=4096,2500=4096,2650=4096,2850=4096' -Shots 2130,2300,2450,2700,3100 -Limit 3101. Éxito al guardar en menu-es-4145472d a 2130. Se conservó build/PAL-test-first-save.ttmc. Corregido tamaño GetDir +16 tras fallo en 520ca8. Reinicio leyó 153344 bytes y 64 del garaje. Primera bienvenida TT menu-es-458e516d y repetición menu-es-91c55836 idénticas a 1499 antes de FPU. Watchdog anfitrión por campo para cargas largas, sin cambiar reloj invitado.

./tools/Test-PalMenus.ps1 -ResumeCard -Languages es -Taps '680=2,740=4096,1520=4096,1660=4096,1800=4096,1940=4096,2080=4096' -Shots 1499,1780,1920,2060,2300 -Limit 2301. Autoescuela Novato 1. Parada 4f9bec desde 1f18c8 a 605450272 transiciones. Revisado CORE con AnalyzePAL.ps1 y FUNCTIONS.db. MUL.S y DIV.S escalares con truncado, referencia local FPU.Roundmode=3. Alcanzado 2301 sin saltar rutinas, menu-es-7f6a767b. Cambian los pasos desde este ajuste. Revalidar rutas anteriores con -Repeat, no usar caché para atribuir rendimiento.

Prueba de conducción en Autoescuela con tarjeta de desarrollo existente. ./tools/Test-PalMenus.ps1 -ResumeCard -Languages es -Taps '680=2,740=4096,1520=4096,1660=4096,1800=4096,1940=4096,2080=4096,2250=4096:1390,3640=16384:360' -Shots 2300,2500,2700,3000,3300,3500,3600,3700,3800,3900,4000,4200 -Limit 4201. Parada VU1 en 2441, build/license-vu361.bin con TT_TRACE_LICENSE=1, NREG 3, 64 vértices y ocho grupos de ocho. Se amplió runStrip en graphics_bus.hpp.

## 26/12/2026 · Port PC y rutas 11–13

Tourist Trophy.exe enlaza pal_core y pal_raster en Windows x64. Abre ISO por arrastre, --iso, TT_DISC o nombre local, valida SHA-256 PAL, lee ISO9660 y descomprime el aviso y el flujo de CORE en memoria. Ensayo en build/pc-clean con solo el EXE y la ISO externa. Sin CMD, coretest ni caché de compilación en ejecución. --boot-test pasó. --check rechazó un archivo ajeno. Manual en PORT-PC.md. CTest 11/11, incluye mapeo de teclado sintético. Sigue siendo experimental.

./tools/Test-ArcadeRoutes.ps1 -Extended -Courses 11,12,13 -Bikes 11,12,13 y ./tools/Measure-ArcadeCoverage.ps1 | Export-Csv -LiteralPath build/arcade-coverage.csv -NoTypeInformation. Ver build/routes1113.log. Total del CSV 13 parejas en 12 circuitos. Laguna ttya0019 154 km/h fuera, Infineon ttya0010 46 y Valencia ttho0009 55 km/h. 6,88 / 6,98 / 6,99 flips/s de carrera sin ventana. Laguna e Infineon repitieron pasos y seis capturas idénticas tras 210e30,2e3da8 y 22bf30,257ec8,1ad000 respectivamente. Valencia sin bloques nuevos.

Prueba adicional desde carpeta limpia fuera del CSV. Variables TT_TEST_COURSE_STEPS=0, TT_TEST_BIKE_STEPS=11, TT_TEST_FLIPS=3766, TT_TEST_THROTTLE=1, TT_TEST_BRAKE=1, TT_TEST_STEER=16000, TT_TEST_STEER_AT=2796, TT_FIELD_PREFIX=cross-0-11, TT_FIELD_LIST=2575,3229,3320,3520,3595,3660,3765. Ejecutar Tourist Trophy.exe --route-test "ruta absoluta ISO". Primer intento interrumpido en 283868 desde 283a28 con falso éxito, ver build/cross-before-283868.log. Confirmado inicio por FUNCTIONS.db de Ghidra (283868–28391f). Incorporado a core_race.txt y corregido fallo silencioso en TT_DESKTOP. Repetición alcanzó 3766 sin fallo. Ver build/pc-clean/PAL-Logs/cross-0-11.csv y desktop-boot.log. Tsukuba ttya0019 frenó de 121 a 64, acabó a 57 km/h. 7,89 flips/s entre 3050 y 3750. Guion, no vuelta manual.

Escritorio interactivo con Tourist Trophy.exe --ruta 0 0. Ventana respondió y cerró con 0. PAL-Logs/prueba-visual.log muestra XInput slot 0 directions 0 flip 1940, último control de tiempo 2000. Aislado 1167 en todos los puertos, escritorio 60 muestras de puerto 0 en reposo. No prueba giro físico. Bloqueo de validación manual por falta de pulsaciones observadas. Próximo paso, registrar aceleración, freno, dirección y vuelta manual, ampliar cruces y recompilar cualquier PC nuevo. Pendientes gráficos y 60 FPS reales sin modificar la simulación. Sin publicación.

## Última comprobación vigente · Suzuka 8/8 a 10/10

Completado ./tools/Test-ArcadeRoutes.ps1 -Extended -Courses 8,9,10 -Bikes 8,9,10 y repetido el mismo comando tras incorporar 210390. Ver build/routes810.log y build/recheck810.log. Se reutilizaron 8 y 10. En 9 coincidieron los pasos de carrera y las seis capturas. 10/10 CTest. El lote acabó y no hay prueba pendiente en segundo plano.

Siguiente lote tras comprobar Get-Process coretest -ErrorAction Ignore

    ./tools/Test-ArcadeRoutes.ps1 -Extended -Courses 11,12,13 -Bikes 11,12,13
    ./tools/Measure-ArcadeCoverage.ps1 | Export-Csv -LiteralPath build/arcade-coverage.csv -NoTypeInformation

Comprobar IDs por si el menú vuelve al inicio. Probar también combinaciones cruzadas. Para revisar el giro usar BMP 2770, 2835 y 2940 más 45*c + 75*b. Pendientes XInput al salir del guion de menús, frenada y vuelta controlada. Las rutas de Suzuka acaban fuera del asfalto. Rendimiento sin ventana 5,75 a 8,17 flips/s. No inferir 60 FPS ni cobertura total.

## Acceso por ruta

Consultar build/routes810.log y comprobar Get-Process coretest -ErrorAction Ignore antes de ejecutar nada. 8/8 completada en build/route-8-8-f06658f4-a4d6-48bc-accf-7c19c39c2d38.log. Las pruebas 9/9 y 10/10 usan el motor recompilado con el nuevo acceso opcional. Para listar sin jugar usar ./tools/Start-ArcadeRoute.ps1 -ListOnly. Verificar físicamente la transición a XInput de PROBAR-RUTA.cmd. La matriz sin ventana solo comprueba el guion.

## Prioridad de conducción y cobertura

Última traza 7/7 completada, tt_oval con ttya0013 hasta 3781. El informe se genera con ./tools/Measure-ArcadeCoverage.ps1 y registra evidencia de entradas y pantalla visible. Para avanzar comprobar primero Get-Process coretest y ejecutar

    ./tools/Test-ArcadeRoutes.ps1 -Extended -Courses 8,9,10 -Bikes 8,9,10

Mantener los tiempos originales. Inspeccionar las imágenes de antes y después del giro. En los circuitos lentos la ejecución completa llegó a tardar varios minutos. La tabla de rutas no acredita vueltas ni compara calidad con el original.

Últimos cruces route-4-2-9b383992-f79c-4b07-b400-0f427fb811a6 y route-2-4-bee144ed-33a3-40d4-b4c0-d37d2de3755d completados, ambas con respuesta al giro y sin nuevas PC. Comprobar Get-Process coretest y continuar por los índices 7 y siguientes. Los números son pulsaciones en el selector, no identificadores fijos. El núcleo build/coretest.exe ya incorpora 238c60 y 210388. Los tres trazados de Motegi se han visto con entradas simuladas, no certificar compatibilidad universal.

Última referencia de East 5/5, route-5-5-2af252ee-e81b-4e57-acdc-23c5e107674a. Pasó sin PC nuevas y el guion Extended la reutiliza. Al comparar dos ejecuciones, Measure-Flip sobre 2800 a 3500 y huellas de BMP en 2350, 3190, 3295, 3370, 3435 y 3540.

    ./tools/Test-ArcadeRoutes.ps1 -Extended -Courses 5,6 -Bikes 5,6

Extended añade capturas hasta el flip de guion 2940 y sitúa el giro en 2796. Confirmar con imagen y log que los pasos han cambiado de circuito y modelo, especialmente al cambiar de categoría. El script reutiliza las pruebas terminadas sin compilación local con las mismas entradas y capturas. No contabilizar como validada una pareja por alcanzar el límite.

**Motegi 4/4 resuelto en la prueba de 3421 flips** con el comando siguiente, traza d62cc39d-f71b-4fb7-8006-2aa909c52ab7. Capturas 3070, 3250, 3315 y 3420. Dirección simulada a la izquierda en la curva a derechas, termina en grava. TT_TRACE_DOWNLOAD=1 para comprobar las lecturas GS. No usar la antigua traza negra como referencia jugable. PROBAR-MOTEGI.cmd selecciona por menú y entrega el control antes del inicio. Validación física pendiente.

    ./tools/Test-Tsukuba.ps1 -Flips 2941 -CourseSteps 4 -BikeSteps 4 -ExpectedCourse tt_motegi_west -ExpectedBike ttsu0009 -Throttle -SteerAt 2796 -Steer -16000 -Screenshots 2590,2695,2770,2835,2940

Para Motegi el desplazamiento del guion es 480. Verificar imágenes reales y registro de entradas nuevas en src/recompiler/core_race.txt. Si se añaden con LocalStep, recompilar con el juego cerrado y repetir. Las trazas anteriores se detuvieron primero en 4cf5c8 y después en DMA en 3000.

    ./tools/Test-ArcadeRoutes.ps1 -Courses 3,4 -Bikes 3,4

Por defecto empareja posiciones y reutiliza trazas con 5 capturas e inputs coincidentes sin PC pendientes. -Repeat fuerza ejecución. -CrossProduct recorre las combinaciones. Un CSV de traza registra recursos e inputs, no demuestra giro por sí solo. Buscar las capturas de 2495, 2535 y 2590 más el desplazamiento. Suzuki ttsu0016, tt_fisco_old, giro derecho comprobado con mando simulado.

    ./tools/Read-Route.ps1 build/tsukuba-e6885469-f55d-4f25-9151-c67f6641b715.log
    ./tools/Test-Tsukuba.ps1 -CourseSteps 2 -BikeSteps 2 -Flips 2551 -Throttle -Brake -ExpectedCourse tt_fisco -ExpectedBike ttya0014 -Screenshots 1750,2400,2480,2550

La primera traza se llama tsukuba por el guion antiguo, corresponde a Fisco. Los números de captura en el comando son del guion, a los archivos se añaden 45 flips por paso de circuito y 75 por paso de moto. No compilar con coretest en marcha. El lanzador manual no utiliza el guion. Separar selección, carga, respuesta de la moto y vuelta completa en el registro.

## Prototipo de triángulos

    $env:TT_GPU='1'
    $env:TT_GPU_ROADS='1'
    ./build/frame_replay.exe build/fuji-gas.bin build/roadtest.bmp 9

460 triángulos GPU, coincidencia RGB y VRAM. Para la referencia quitar TT_GPU_ROADS. TT_VERIFY_ROADS=1 compara lote a lote y conserva la salida de CPU, solo para diagnóstico. No usarlo para medir. La prueba GPU de triángulos retrocede de 82,53 a 96,96 ms. Mantenerla opcional. Medir bytes y esperas por lote, agrupar accesos y mantener páginas residentes con invalidación cuando lea o escriba CPU. En paralelo de planificación, priorizar rutas de conducción que bloqueen el uso real, con matriz de motos y circuitos y registro de PC pendientes. No extrapolar los replays a FPS en pista.

## Direct3D 11 en RTX 3060

Última traza tras fusionar campos, build/tsukuba-a1138bde-215b-4e2b-a338-cc684bd1034f-times.log, 10,44 FPS. Repetir con TT_GPU=1 y ./tools/Test-Tsukuba.ps1 -Flips 2551 -CircuitBaseline build/tsukuba-90e93b94-52bb-4845-b416-f963b7745aae-times.log. Verificar TT_REQUIRE_GPU=1 con frame_replay.exe sobre tsu-d3d11.bin y fuji-d3d11.bin. Siguiente paso, medir el paquete 7 y separar transformación VU de rasterización antes de trasladar geometría.

Ya existe el prototipo en src/gs_compute.cpp y src/triangle.cpp. No repetir el arranque desde cero. El lote completo se ejecuta en GPU con TT_GPU=1 y se devuelve a memoria de CPU antes del siguiente consumidor. Solo dentro de VIF1, sin TT_DRAW_PROFILE. TT_GPU_PROFILE=1 registra tiempo total por envío con las transferencias. PROBAR-GPU.cmd es la prueba manual. Antes de compilar, comprobar Get-Process coretest.

    ./tools/Test-Gpu.ps1 -Runs 4
    $env:TT_GPU='1'
    ./tools/Test-Tsukuba.ps1 -Flips 2501 -Fuji -Throttle -Brake -CircuitBaseline build/fuji-183da066-cf7e-4223-80ea-e64dc7ccc204-times.log

Primera carrera GPU build/fuji-8c2f522a-7ee8-4483-999b-af32f064f4ca-times.log, 11,57 FPS antes de fusionar campos. Próximo cuello de botella, triángulos texturados y lecturas CPU de VRAM. El cronómetro inclusivo de VIF se corrigió tras las primeras carreras GPU para incluir el drenaje de PacketBands. Mantener comparación con RGB y VRAM completos y pasos, no extrapolar FPS de frame_replay.

## Prioridad de PC a 60 FPS

Último cambio integrado, mezclador del selector en src/selector_audio.hpp y tests/flow.hpp. Get-Process coretest antes de ./dev.ps1 build, luego ctest --test-dir build --output-on-failure. Pasan 10/10 incluido selector_mixer. Pendiente comprobar eventos y latencia reales en menú. El resto del sonido requiere seguir los bancos y comandos originales.

Siguiente paso gráfico, prototipo de cómputo Direct3D para un lote GS en frame_replay con comparación RGB y VRAM contra CPU. Medir también sincronización y transferencias antes de activarlo. Equipo local RTX 3060. Mantener el camino CPU como referencia. El objetivo es 16,67 ms por imagen nueva. VIF solo ya supera ese presupuesto y también hay trabajo fuera de VIF. Medir CORE en paralelo al análisis gráfico. Separar el reloj de simulación de la frecuencia de dibujo. En modo interactivo pal_window.hpp desactiva la mezcla del presentador y aplica cadencia PAL. No quitar el límite para acelerar el tiempo de juego.

## Rendimiento del GS

Tsukuba sin gas comprobado hasta 2551, 10,09 FPS en 2200–2550. Ocho pasos coincidentes, RGB y VRAM idénticos a tsu-coast.bin en 2550. Nueva traza build/tsukuba-90e93b94-52bb-4845-b416-f963b7745aae-times.log. En los últimos 50 flips VIF consume 3254 ms, de ellos 1984 ms en triángulos. No sumar los contadores inclusivos.

    ./tools/Test-Tsukuba.ps1 -Flips 2551 -CircuitBaseline build/tsukuba-5ea92b3c-4a74-47d7-bebf-ed6a5314c87d-times.log

Compilación en build/coretest.exe, lanzador manual Tourist Trophy.exe. Fuji verificado a 11,14 FPS con guion y sin ventana. CTest 9/9. build/compact.bmp-check.png y build/fuji-compact.bin en 2480. Repetir con TT_RECORD_FRAME=2480 y TT_FRAME_PATH distinto. Antes de compilar comprobar Get-Process coretest.

    ./tools/Test-Tsukuba.ps1 -Flips 2501 -Fuji -Throttle -Brake -CircuitBaseline build/fuji-183da066-cf7e-4223-80ea-e64dc7ccc204-times.log
    ./tools/fliptrace/Measure-Flip.ps1 build/fuji-183da066-cf7e-4223-80ea-e64dc7ccc204-times.log 2200 2500 -Baseline build/fuji-d126e811-34a8-472e-a167-a007e0871dc0-times.log

Pendiente reducir los 89,79 ms a 40 ms. Perfilar por separado el coste de VU1 y el rasterizado del paquete 7 de fuji-gas.bin con TT_REPLAY_TIMINGS=1. Comparar siempre los cinco replays y la traza de simulación. No confundir la media de cada intervalo con el peor fotograma individual.

Primera referencia optimizada, 9,82 FPS en Fuji. Comando de comparación

    ./tools/fliptrace/Measure-Flip.ps1 build/fuji-74a9fdd2-0376-4ee8-b722-59285164816d-times.log 2200 2500 -Baseline build/fuji-d126e811-34a8-472e-a167-a007e0871dc0-times.log

Captura build/fuji-rect.bin, fotograma 2480. Usar build/frame_replay.exe con las referencias previas a los cambios para comprobar también la profundidad. El tiempo de replay incluye lectura de paquetes, no es una medición de FPS en carrera.

## Sesión física

Último binario integrado con especialización de estados GS. Fuji 7,77 FPS sin ventana, 300 flips en 38,609 s. CTest 9/9. Captura build/final-brake.bmp-check.png y datos build/fuji-pad-final.bin. Comando comprobado para comparar las dos pruebas de frenada

    ./tools/fliptrace/Measure-Flip.ps1 build/fuji-d126e811-34a8-472e-a167-a007e0871dc0-times.log 2200 2500 -Baseline build/fuji-ed8f5282-6050-4e0c-9887-49ee3bbe6519-times.log

Para el próximo cambio, usar la traza d126e811 como referencia. El tramo de 2400 a 2450 consume 4924 ms en VIF de 6266 ms totales. El presupuesto total es 2000 ms. Medir aparte el coste de las copias con UV fija y las barreras de las bandas. No usar la tasa de presentación como FPS de simulación. El selector de motos sigue oscuro en build/live-controller.png.

La traza de la ventana real se guardó en build/live-physical-301300.log. Con 389b08 y 301300 ya traducidas, la prueba simulada alcanzó el límite 2501 en Fuji. Para comparar, usar la referencia de frenada y verificar igualdad de pasos tras 2200 por separado.

    ./tools/Test-Tsukuba.ps1 -Flips 2501 -Fuji -Throttle -Brake -Baseline build/fuji-ed8f5282-6050-4e0c-9887-49ee3bbe6519-times.log
    ./build/frame_replay.exe build/fuji-pad-brake.bin build/brake-check.bmp

El EXE abre el juego desde el inicio. La selección automática es optativa en los CMD específicos. El mando XInput 0 navegó hasta Fuji con Yamaha en la ventana real. El programa encontró 301300 después de recibir X en 3556. Antes de abrir otra sesión conservar build/prueba-visual.log si se necesita la traza. Integrados 389b08 y 301300. Para reproducir la combinación simulada, usar en pwsh 7 tras verificar que no hay coretest activo

    ./tools/Test-Tsukuba.ps1 -Flips 2501 -Fuji -Throttle -Brake

El guion pulsa X desde 2404 hasta 2495 y mantiene A antes y después. Los tiempos absolutos difieren de la sesión física. No mezclar estos datos con las referencias sin frenada. Ver build/pad-brake-result.log.

## Última prueba de rendimiento

    Get-Process coretest -ErrorAction Ignore
    ./dev.ps1 build
    ./tools/Test-Tsukuba.ps1 -Flips 2300 -Baseline build/tsukuba-ec5287a7-bab0-47f0-a7fd-010ffbcbc43d-times.log
    ./tools/fliptrace/Measure-Flip.ps1 build/tsukuba-ec5287a7-bab0-47f0-a7fd-010ffbcbc43d-times.log 2200 2300 -Baseline build/tsukuba-5ea92b3c-4a74-47d7-bebf-ed6a5314c87d-times.log

Resultado de 6,83 FPS en 100 flips. Capturas build/bands.png y build/fast.png. El ejecutable de raíz Tourist Trophy.exe usa PROBAR-ARCADE.cmd. Mantenerlo junto al proyecto. --check valida archivos. Las cinco capturas siguen idénticas. TT_DRAW_PROFILE y TT_SERIAL_GS desactivan las bandas. Con bandas, el contador tri mide preparación y el trabajo diferido está dentro de VIF. En 2200 VIF consume 6069 ms por 50 flips frente a 2000 ms disponibles para todo. Perfilar de nuevo con TT_REPLAY_TIMINGS, priorizar el muestreo indexado y la interpolación de Z. No extender el lote de escena directamente a los pases de posprocesado, empeoró los tiempos. Falta validar sesión física y estabilidad en los demás circuitos.

**Último avance verificable.** Tras recompilar, las dos rutas llegaron a 2551 sin Local step. Tsukuba sin gas dio 60 km/h en 5,040 s y 6,47 flips/s entre 2200 y 2550. La prueba anterior con gas dio 110 km/h al mismo tiempo de juego. Fuji con gas dio 113 km/h en 3,700 s y 6,98 flips/s. CTest 9/9. Las capturas son de replay local con coincidencia de RGB y VRAM. La entrada es simulada. PROBAR-FUJI.cmd usa --auto-fuji para entregar el control a XInput en 1940, sin cambiar el diagnóstico --fuji.

    ./tools/Test-Tsukuba.ps1 -Flips 2551 -Baseline build/tsukuba-5ea92b3c-4a74-47d7-bebf-ed6a5314c87d-times.log
    ./tools/Test-Tsukuba.ps1 -Fuji -Throttle -Flips 2551 -Baseline build/fuji-70042a53-1f97-48d9-8cb7-5b32a3db956d-times.log
    ./build/frame_replay.exe build/tsu-coast.bin build/check-libre.bmp
    ./build/frame_replay.exe build/fuji-gas.bin build/check-gas-fuji.bmp

**Bloqueo y próximo paso.** No hay un PC pendiente en estos tramos. El límite es el rasterizador CPU. En Tsukuba, de 2200 a 2250 se midieron 5577 ms de triángulos dentro de 6774 ms de VIF, sobre 8000 ms totales. Perfilar 3c con PSMT4 y el paquete 85 de 2250 (8960 triángulos). Mantener orden de lectura y escritura si textura y destino comparten páginas. Comparar las cinco capturas en modo normal y TT_SERIAL_GS antes de repetir una carrera. Probar dirección y frenada, otras cilindradas, más pistas y mando físico. Pendientes el aliasing de cables y carteles, la fidelidad del filtrado, la cobertura de carreras y 25 FPS.

Antes de compilar, comprueba que no hay coretest activo. Las pruebas siguientes usan PowerShell 7 desde la raíz y entrada DS2U_D simulada. Los binarios y las capturas se quedan en build.

    Get-Process coretest -ErrorAction Ignore
    ./dev.ps1 capture
    ./tools/Test-Tsukuba.ps1 -Flips 2251 -Fuji
    ./tools/Test-Tsukuba.ps1 -Flips 2551 -Throttle

Para registrar otro flip N, define TT_RECORD_FRAME=N y TT_FRAME_PATH con un nombre .bin nuevo antes de Test-Tsukuba, con al menos N+1 flips. Para perfilar el trabajo de GS sin arrancar CORE, usa TT_REPLAY_TIMINGS=1 y el ejecutable de replay. Los campos del .times son paquete, microsegundos, triángulos y bytes. TT_REPLAY_PAGE=240 genera PPM por etapa y altera los tiempos. TT_TRACE_EE_FIELD=2250 escribe en build/ee-field-local.bin filas de 64 palabras de 32 bits con PC, GPR 1..31 bajos y FP 0..31. No activar en medidas.

    ./build/frame_replay.exe build/tsu2250-33b6c98e-e4e6-4fdc-960a-6cc7a6ea977c.bin build/check-tsu.bmp
    ./build/frame_replay.exe build/fuji-hh.bin build/check-fuji.bmp
    ./build/frame_replay.exe build/tsu-throttle.bin build/check-gas.bmp

La corrección de COP1 en 282c40 recuperó la pista. Honda FTR y Tsukuba alcanzaron 2251, Yamaha TW225E y Fuji Speedway 2005 también. El rechazo inicial de la comparación contra la traza anterior en 2000 fue correcto porque ha cambiado la simulación. Para comparar rendimiento usa -Baseline solo con la misma ruta, entradas y bloques. El guion ya mide aparte desde 2200. Los PPM de los paquetes 7 y 9 distinguen el cielo de los cables entre torres. Evitar ocultar geometría.

El guion con acelerador desde 2150 llegó a 2551 en build/tsu-throttle.log. Se registraron nueve Local step adicionales en core_menu.txt. En build/tsu-gas-2550.png se ven 110 km/h y 5,040 s. Las tres reproducciones con las optimizaciones GS dieron rgb_equal 1 y vram_equal 1. Para el mando físico, PROBAR-TSUKUBA.cmd entrega el control en 1940 y PROBAR-ARCADE.cmd en 1400. PROBAR-CONDUCCION.cmd es un diagnóstico antiguo limitado a 2110.

## Historial del menú principal

**Menú principal PAL · última verificación** — PROBAR-MENU.cmd interactivo alcanzó 1300 y cerró normalmente. 300 flips en 12 s de 1000 a 1300, seis intervalos a 25 FPS, presentación interpolada a ~60 Hz. Ver build/menu-live-fixed.log. El fondo avanza una imagen por dos flips en este tramo. No se verificó velocidad de reproducción de un bucle completo, mando físico ni equivalencia total PS2. Con guion y capturas hasta 1200, abajo en 1150 y arriba en 1175, 24,66 FPS entre 1000 y 1200. Ver build/menu-trace-fixed.log, build/fix-1149.png y build/fix-1174.png.

**Líneas resueltas en las muestras** — SETIQ leía desde el comienzo de la FIFO en vez de ipuBit=96, introduciendo la cabecera MPEG en la matriz inter. Ahora consume desde el bit correcto. Referencia independiente de start_game.pss con FFmpeg local, 129 imágenes de luminancia alineadas antes de CSC, error medio absoluto 0,0165/255, máximo 3. La caché HD conserva los texeles filtrados y aplica tinte y opacidad en cada dibujo. BMP 1149 y 1174 idénticos antes y después de optimizar. Pasan pal_video, graphics_dma e ipu_setup.

**Historial del selector de motos** — Corregida lectura posterior de superficies PSMCT24, paleta PSMT8 de TEX2 para PSMT4 y fase vertical. Guion TT_BIKE_SWEEP=1 hasta 2485 mostró 12 modelos de calle, no todo el catálogo. Se anuló el recorrido ampliado al cambiar la prioridad. Persisten materiales oscuros. El recorte 4b8/5fc experimental previo permanece fuera del port.

Antes de compilar comprobar Get-Process coretest. CMake local TT_FAST_TRACE y TT_OPT_MENU activos. Prueba interactiva .\PROBAR-MENU.cmd. Para repetir capturas desde PowerShell nuevo sin TT_BIKE_SWEEP ni TT_AUTO_MENU:

    $env:TT_CAPTURE_PAL='1'
    $env:TT_TRACE_WINDOW='1'
    $env:TT_TEST_FLIPS='1200'
    $env:TT_LOCAL_STEPS='180'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TIMINGS='1'
    $env:TT_PRESENT='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd
    rg 'CORE capture limit|fault |Test pad 1150 |Test pad 1175 ' build/trace.log

    pwsh -NoProfile -File tools/CompararVideoMenu.ps1

Usar build/menu-y.raw ya generado con FFmpeg (extractplanes=y, 150 imágenes de 640×512). La referencia solo interviene en la prueba. No distribuir. Para medir sin captura usar .\PROBAR-MENU.cmd con entorno limpio. Próximo paso si se amplía el objetivo: verificar bucle y tiempo del vídeo respecto a campos PAL, sin acelerar simulación. No hay fallo de ejecución observado hasta 1300.

# Historial · rendimiento PAL

**Prioridad anterior** — Antes de conducción, 25 FPS reales y gráficos correctos. Enviar capturas al avanzar. Entregar lanzador cuando sea jugable. Última prueba con ventana y guion terminó en 2110, antes de Inicio. De 1650 a 2100 pasó de 6,89 a 11,89 FPS (84,10 ms). Parrilla 2000–2100 a 10,11. Comparados los pasos cada 50 y seis BMP idénticos a build/fps-base. La geometría sigue deformada. graphics_dma pasó. La prueba de recorte 4b8/5fc produjo fondo negro, retirada y guardada en build/clip-trial.cpp y build/clip-trial-test.cpp. No usar sus FPS. Pendientes audio de carrera, física y mando en pista.

**Avance posterior a Inicio** — VU1 7AA superado. Captura build/tt-2156.png. Último fallo en 4d3c30 paso 494370156, PRIM 15e TEX0 7fc0629b28000, formato 27 (PSMT8H), sin implementar. No se repitió esta rama desde el cambio de prioridad. DMA PATH3 aún completa al encolar. El despacho MSCALF comprueba pending global.

Comprobar Get-Process coretest antes de compilar. La caché CMake actual usa TT_FAST_TRACE=ON y TT_OPT_MENU=ON. Para reproducir la medición local:

    $env:TT_DRAW_PROFILE='1'
    $env:TT_CAPTURE_PAL='1'
    $env:TT_TRACE_WINDOW='1'
    $env:TT_TEST_FLIPS='2110'
    $env:TT_LOCAL_STEPS='180'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TIMINGS='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd
    pwsh -NoProfile -File tools/MedirSelector.ps1

Siguiente paso: aislar y comparar la matriz VF28–31 y los vértices antes de proyectar en 0x460 con la referencia local. Revisar Z y CLIP antes de volver a activar recorte. Para rendimiento, analizar en build/draw-profile.log las pasadas 15e con máscara completa y 7c con PSMT4 en 2100. TT_SERIAL_GS=1 desactiva paralelismo de filas. build/gs-times.log incluye VIF con dibujo, no sumar ambos. Los tiempos se miden por flips, sin contar imágenes interpoladas. No sobrescribir build/fps-base.

# Historial · VU1 7AA

**Última ejecución · 2155** — Implementados PSMCT24, cola MSKPATH3 y despacho MSCALF. graphics_dma pasó. Guion detenido en 4d3e80, paso 494094138, MSCALF 0x7AA ITOP 0x2DF TOP 0. Recuperar microprograma VU1 cargado por MPG y traducirlo. Sin conducción ni FPS de pista verificados. DMA finaliza al encolar PATH3 y MSCALF comprueba pending global.

Traza build/race-7aa.log y datos build/vu-7aa.log. Comprobar Get-Process coretest antes de compilar.

    $env:TT_TEST_FLIPS='2350'
    $env:TT_LOCAL_STEPS='180'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TIMINGS='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd
    rg 'fault |untranslated PC|CORE capture limit|CORE thread .*fields|Test pad 212[04]' build/trace.log | Select-Object -Last 8

# Tourist Trophy PAL · Relevo local

## Relevo anterior · tras Inicio, fotograma 2155

Leer AGENTS.md y PROGRESS.md. Última traza preservada en build/race-2155-gs24.log. Se superó el bloqueo MMI de 4c1a44 dentro de FUN_004c19d0. La traza añadió 1ae1e8, 1b50d8 y 1bbfc8 al manifiesto. El fallo actual en el hilo 4, PC 4d3e80, paso 494094138, es «GS upload format 1 size 16x16 bytes 768». GS pending 0x300, BITBLTBUF 0x1013ee000000000, TRXPOS 0, TRXREG 0x1000000010, TRXDIR 0.

    $env:TT_TEST_FLIPS='2350'
    $env:TT_LOCAL_STEPS='180'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TIMINGS='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd
    rg 'fault |untranslated PC|CORE capture limit|CORE thread .*fields|Test pad 212[04]' build/trace.log | Select-Object -Last 8

Ejecutar en una sesión nueva sin TT_TRACE_WINDOW, TT_VU_TRACE ni TT_TEST_ALTERNATE. Primero añadir prueba en tests/graphics.cpp y resolver fmt 1 en src/triangle.cpp respetando el cuarto byte y el orden de VRAM. Diferenciarlo de la copia PSMZ24 ya implementada. Para inspección visual activar TT_TRACE_WINDOW y TT_CAPTURE_PAL. PROBAR-CONDUCCION.cmd termina voluntariamente en 2110, antes de pulsar Inicio. No repetir los análisis previos.

## Historial anterior · hasta 2110

Primero comprobar Get-Process coretest y las últimas trazas. No duplicar una prueba ni recompilar sobre una sesión abierta. Mantener todos los cambios locales, sin distribuir nada.

Verificado en ventana con .\REANUDAR-TT.cmd y TT_TRACE_WINDOW=1, TT_CAPTURE_PAL=1 más las variables de la prueba rápida. Se leyó «Circuito de Tsukuba», «HONDA FTR ’05» y equipo Arai / Kushitani. Captura build/pal-tsukuba-loading.bmp. Es carga. No se verificó la conducción.

* Superado 4d60c0 (VCALLMS 92, reducción angular). PBGM op 2 envía evento 7 según PDISTR.IRX e04. En flip 2009 se solicitó quick-arcade/ES/ArcadeRoot.gpb y en 2010 tt_quick1.adm y .ads. Superado 4c3e60 con VCLIPw. Se alcanzó flip 2011 y el material 2df en 3bb. Ver build/vu-2df-local.log. Se añadió escala de color y opacidad de capa y se corrigió la conversión duplicada de prep 6. Repetir pruebas tras los cambios. Leer también "stopped at" y "Module RPC" si no hay fault. REANUDAR puede devolver éxito aun deteniéndose antes del límite.

Últimos avances de carrera

* DIV.S superada. Solicitudes de gt4race2.ins, sombras, LOD del piloto y tt/ES/display.gpb. Se implementaron VOPMULA y VOPMSUB en 4bbde8 y CVT.W.S saturada en 465d5c. Revisar más adelante el origen del ángulo extremo en F12. Ver build/race-cross-local.log y build/race-cvt-local.log.
* Ya se supera el flip 1997. Se añadieron superficies PSMCT24 y PSMCT16 locales, Z24, borrado de alfa, prueba de alfa de destino y conversión VU1 XITOP 10h con posiciones enteras y ST/4096. En 2000 el paquete 361 tenía q196.w=1 y q199.w=0. DIV toma VF03.w en paralelo a MINI hacia VF06 (3de), también en 4fd antes de 4fe. Corregido el divisor en ambos caminos. Ver build/race-divw-local.log. No confundir solicitudes de recursos con modelos o audio validados.

Prueba rápida sin ventana desde PowerShell, con un único coretest y sin TT_VU_TRACE, TT_TRACE_WINDOW ni TT_TEST_ALTERNATE.

    $env:TT_TEST_FLIPS='2110'
    $env:TT_LOCAL_STEPS='150'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TIMINGS='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd
    Select-String -LiteralPath build/trace.log -Pattern 'fault |untranslated PC|capture limit|CORE lookup' | Select-Object -Last 10

* Tras FLUSHA se llegó a RACES/00000023000010D7. Se recompiló VRINIT en 4d630c y se añadió VRNEXT. La prueba siguiente solicitó tt_tsukuba, tt_tsukuba.ad, ttho0008 y ttya0004. Véase build/race-div-local.log. El flip 1997 falló en DIV.S de 282c3c, bloque 282c34. Se añadió eeDivide para exponentes extremos y ceros con signo. CTest 9/9, incluido barrido de 384 triángulos. La equivalencia completa de FPU y VU sigue pendiente.
* Ventana PAL a 1080p. En los flips 1600–1800 de la Honda el tiempo bajó de 33,078 a 25,641 s (6,05 a 7,80 FPS). El dibujado de triángulos aún domina. Se usa recorte por línea, prueba Z antes de textura, transferencias agrupadas y -march=native solo en triangle.cpp con TT_FAST_TRACE. Mantener el binario local.
* Manual .\PROBAR-ARCADE.cmd. build/prueba-visual.log sí registró cruceta, A y liberaciones con XInput 0 hasta 1831. El fallo 166df8 ya está incorporado.
* Automático .\PROBAR-CONDUCCION.cmd recompila y reproduce Tsukuba con Honda. A en 1840 confirma equipo. Captura build/pal-1920.bmp comprobada en ventana de 1920×1080 con Opciones conducción y Aceptar. A en 1930 y liberación en 1934. CORE pidió jp_race.kf y falló en flip 1996, PC 4d3e80, comando VIF1 13000000. Ver build/race-flusha-local.log. Implementada FLUSHA con GIF síncrono y comprobación de IMAGE pendiente.
* Medir con build/pal-timing.log y build/gs-times.log por grupos de 50. VIF incluye triángulos. La presentación interpolada y los pasos de la simulación tienen tiempos distintos. Evitar TT_VU_TRACE en mediciones porque escribe cada paquete VIF0 en disco.

## Historial de selectores
* .\PROBAR-ARCADE.cmd usa TT_AUTO_ARCADE en vivo hasta 1400 y después entrega el selector de circuito a XInput. No simula la elección de pista ni moto. .\PROBAR-AVANCE.cmd permite controlar desde el arranque.
* .\PROBAR-AVANCE.cmd --fuji terminó con rc 0, límite voluntario 1830. Capturas verificadas en la ventana 1920x1080 con entrada simulada por DBCMAN y DS2U_D. Derecha a 1390 cambia Tsukuba a Fuji Speedway 2005, A 1430, Menos de 250cc A 1570, derecha a 1620 cambia Honda a Yamaha TW225E '05, A 1660, Blue Metallic C A 1760, aparece Combinación de equipamiento 1. Guardados build/fuji-yamaha-1830.log y build/pal-fuji-yamaha-1830.bmp. DS2U_D 1705 informes.
* Sin TT_TEST_ALTERNATE, mismo recorrido con Tsukuba y Honda FTR '05, Tricolore, comprobado hasta equipamiento mediante .\REANUDAR-TT.cmd y build/pal-tsukuba-honda-1830.bmp. .\PROBAR-AVANCE.cmd --test usa ese guion. CTest 9/9. Las capturas son de diagnóstico, nunca se usan para dibujar.
* Límites: la vista previa 3D es oscura y defectuosa, va lenta. Hay aproximaciones en VU1, VU0, profundidad y vídeo. El audio sigue incompleto. No se ha comprobado una carrera con mando físico. No afirmar que funciona el catálogo entero.
* Paso ya completado en tests/flow.hpp, extender TT_PAD_SEQUENCE con A en 1840..1843 y liberación, en tests/probe.cpp capturar después. Subir TT_TEST_FLIPS a 2020, seguir solo el siguiente fallo tras equipamiento. Recompilar estáticamente si aparecen Local step. Mantener el código original sin saltos, ni launcher ni pulido hasta poder correr.

    $env:TT_LOCAL_STEPS='125'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TEST_FLIPS='1830'
    $env:TT_VU_TRACE='1'
    $env:TT_TRACE_WINDOW='1'
    $env:TT_CAPTURE_PAL='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd

TT_TEST_ALTERNATE=1 para Fuji y Yamaha. Omitir TT_TRACE_WINDOW y TT_CAPTURE_PAL para traza rápida sin ventana. Consultar build/trace.log y comprobar el límite incluso con exit 0. No confundir build/vu-packet.log antiguo con un fallo nuevo.

## Historial de Arcade 1 contra 1

Prueba manual nueva con .\PROBAR-ARCADE.cmd. TT_AUTO_ARCADE reproduce las pulsaciones normales sin guardar hasta el selector de circuito, a partir de 1400 usa XInput. Sin prueba física por ahora. .\PROBAR-AVANCE.cmd conserva el arranque manual. Dejar launcher y pulido para después.

    $env:TT_LOCAL_STEPS='125'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TEST_FLIPS='1830'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd

Para ver la ventana en esa misma traza, activar TT_CAPTURE_PAL y TT_TRACE_WINDOW a 1. No duplicar procesos. La ejecución hasta 1570 confirmó visualmente en 1429 Seleccionar circuito (Tsukuba), A en 1430 y Selección de moto por cilindrada (Menos de 250cc). El vídeo tiene artefactos. El guion añade A en 1570, 1660 y 1760. Recompilar tras Local step antes de probar en vivo. Cambios en VIF1 3bb/2c1 para la geometría del selector, abanicos de triángulos, VDEC, RSQRT.S y operaciones VU0. No se ha comprobado una carrera.

## Historial · 1290 · submenú Arcade original

Prioridad del usuario: partida jugable antes de launcher y pulido. Todo local. Comandos PowerShell verificados

    $env:TT_LOCAL_STEPS='60'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TEST_FLIPS='1290'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd

Tras incorporar los bloques al ejecutable estático, con TT_LOCAL_STEPS desactivado y TT_CAPTURE_PAL, TT_TIMINGS, TT_PRESENT a 1, .\PROBAR-TT.cmd --test alcanzó 1290. .\PROBAR-AVANCE.cmd --test actualizado para reproducirlo. Sin argumento usa mando físico, pulsar START en Polyphony Digital. Capturas locales pal-1149, 1174, 1199 y last muestran Modo Arcade, abajo Modo Tourist Trophy, arriba Arcade, A abre iconos de Arcade en 1 contra 1. Entrada simulada 1150,1175,1200 durante 4 flips con liberación, DS2U_D 1165 informes. Sin prueba física nueva. 1920x1080 a 60 Hz de presentación, simulación PAL. Artefactos de vídeo y audio incompleto. CTest 9/9. Corregidos relleno GIF, CLUT, mezcla, texturas pequeñas y reanudación BDEC al recargar DMA. LocalStep usa PCH por traza (TT_NO_PCH=1 desactiva). Medición de compilación y enlace 370358.cpp 1705 ms frente a 374 ms tras preparar 1569 ms una vez.

Último límite voluntario 1290 sin fallo. Siguiente paso añadir A en 1300 y liberar 1304 en tests/flow.hpp, elevar TT_TEST_FLIPS, observar selección de moto/circuito y resolver primer fallo. No hay carrera verificada. Las notas siguientes son históricas.

## Historial · 946

PowerShell local, sin otra instancia activa

    $env:TT_TEST_FLIPS='1100'
    $env:TT_LOCAL_STEPS='20'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd

Español, aceptar sin guardar, Iniciar y START en 910 por mando simulado. opening.pss reproduce parcialmente, sin audio de vídeo y con artefactos. Sin START sigue pendiente la recarga BDEC cerca de 938. Se supera IDEC en 943 con salida dividida entre DMA, alarma limitada al caso síncrono ya terminado, apertura de start_game.pss (13993984 bytes) y DeleteSema con retorno negativo provisional -1 a quienes esperaban. Se alcanzan 946 flips, hilo 4, fallo 0x4d40f8 RA 0x4d40a8, paquete gráfico línea 154. Revisar src/triangle.cpp, registrar stride, formato, w, h y tamaño real para comprobar relleno o transferencia parcial. Recompilar los nuevos bloques Local step. Verificar captura en ventana antes de afirmar que TopRoot es menú interactivo. Pendiente repetir pruebas, navegación, sonido y tiempos. PROBAR-AVANCE.cmd --test sigue limitado a 840. En manual pulsar START al ver Polyphony Digital.

## Objetivo vigente · menú principal original

El usuario ya autorizó salir del selector. Mantener C++20 x64, presentación HD 1920×1080 a 60 Hz y simulación PAL. A confirma, cruceta navega. Probar con .\PROBAR-AVANCE.cmd y Esc para salir. El argumento --test automatiza Español, aceptación sin guardar y Derecha + A en Iniciar, hasta 840, sin escritura en tarjeta. No duplicar procesos. Para continuar en PowerShell activar $env:TT_LOCAL_STEPS="100" y $env:TT_PAD_SEQUENCE="1" antes de .\REANUDAR-TT.cmd. TT_AUDIO_TEST debe estar desactivado salvo para repetir los 24 sonidos del selector. No publicar. A futuro ampliar el launcher local con gráficos y resolución al estilo de Tourist Trophy, cuando el port esté más avanzado.

Se han habilitado botones XInput, reutilización de búferes del presentador y actualización sin mezcla al pulsar. PDISTR.IRX MPG1 abre opening.pss, 220432384 bytes, 4 transferencias iniciales de 8 paquetes E0. La reproducción de vídeo es parcial. No confundir 840/855 con menú. Rigen las instrucciones de este apartado por encima del historial anterior.

## Historial del selector

Mantener el selector sin avanzar. Comprobar si .\PROBAR-TT.cmd sigue abierto antes de lanzar o enlazar. En PowerShell activar las variables de entorno TT_PRESENT, TT_AUDIO_TEST, TT_TIMINGS, TT_PAD_SEQUENCE, TT_CAPTURE_PAL y TT_TEST_DBC a 1 y TT_TEST_FLIPS a 710 para .\PROBAR-TT.cmd --test. En vivo basta .\PROBAR-TT.cmd, sin secuencia. Esc sale.

Verificado en ventana el fotograma 170 Sony Computer Entertainment Europe Presents y la web. El sprite usa las 448 líneas y la paleta PSMT8 de TEX2 con la sección de 16 colores indicada por TEX0. Desde el flip 127, src/pal_presenter.hpp presenta por GDI con interpolación temporal independiente, ~60 Hz en build/pal-present.log. CORE conserva 25 Hz en build/pal-timing.log. No se modificó física ni se probó carrera. Sonido del selector antes agotado tras 12 eventos. ENDX y ENVX de las voces de navegación actualizados en tests/flow.hpp según duración ADPCM con envolvente simplificada. Incorporado bloque 488ab8. En build/selector-sony-60-24.log hay 24 eventos con 1554 muestras, pico 4900 y waveOut 0 para 24 movimientos, CTest 8/8. No se ha comprobado la salida acústica. Próximo paso limitado al selector, revisar con el usuario si oye el sonido y si percibe estelas por interpolación. No continuar a otros menús.
## Límite vigente del usuario · solo selector de idioma

No avanzar ni confirmar idioma. El ejecutable interactivo .\PROBAR-TT.cmd usa XInput real, limitado a Arriba y Abajo, con Esc para salir. Comprobar si sigue abierto antes de recompilar. No duplicar. Para pruebas en PowerShell activar TT_PAD_SEQUENCE=1, TT_CAPTURE_PAL=1, TT_TIMINGS=1, TT_TEST_DBC=1 como variables de entorno y usar .\PROBAR-TT.cmd --test. Final en 520. La secuencia ahora solo baja cuatro veces y sube una. Sin ventana .\REANUDAR-TT.cmd. No publicar ni distribuir.

Salida 1920×1080 con 1440×1080 activos 4:3. src/selector_hd.hpp usa geometría y texturas GS del selector, filtra y compensa desfase de 8 subpíxeles en campos alternos. src/pal_hd.hpp interpola el arranque. HD comprobado en capturas 419,420,489. El único cambio RGB 419-420 corresponde al resaltado. 25 fps entre 400-500. XInput 0 conectado, DBCMAN y DS2U_D. Cinco sonidos originales del banco gt4sys en eventos PDISPU2, ADPCM, 1554 muestras estéreo por evento, pico 4900, waveOut devolvió 0. No es SPU2 completo. Ver build/selector-1080-verificado.log, build/pal-timing.log y build/prueba-visual.log. CTest 8/8 en 7,01 s. En vivo, mando físico XInput 0 Abajo 406 y soltar 408, Arriba 423 y soltar 427, ambos con evento de audio y waveOut 0. 25 fps de 550 a 800. Pendiente comprobar escucha en equipo del usuario y revisar cualquier defecto del selector. No asumir nitidez de texturas HD originales. Ignorar instrucciones antiguas de pasar al menú.

## Historial anterior al límite del selector

El usuario pidió optimizar antes de continuar. En PowerShell $env:TT_TIMINGS="1" y $env:TT_PAD_SEQUENCE="1" antes de .\REANUDAR-TT.cmd. Sin TT_TEST_FLIPS el límite de esta secuencia es 1000. Último resultado en build/trace.log tras seleccionar Iniciar y buscar opening.pss, flip 855, hilo 19, fault 0x4fdc54 RA 0x46e15c a0=8, tests/flow.hpp AddIntcHandler. Ya pasó 0x4fdcb4 DisableIntc. Siguiente paso: analizar registro y habilitación del canal 8 IPU y su handler para el vídeo sin omitir rutinas. No hay menú principal probado.

Prueba visual .\PROBAR-TT.cmd --test con TT_TIMINGS=1 TT_TEST_FLIPS=840 TT_PAD_SEQUENCE=1 TT_CAPTURE_PAL=1 TT_TEST_DBC=1. A en 620 acepta seguir sin guardar, Derecha en 800 mueve de Reintentar a Iniciar (captura 819), A en 820, liberación 824. Entrada simulada. Mando físico pendiente. El modo TT exige guardar. Texto aún pixelado. Quitar TT_TEST_FLIPS para seguir. Para traza y ventana juntas se añadió TT_TRACE_WINDOW=1 en --stream, pendiente validar combinación con TT_LOCAL_STEPS.

Pruebas Release 8/8 en 6,81 s frente a 73,77 s con igual número de transiciones a flip 400. Tabla directa en paths.cpp evita 14.105 comparaciones lineales de Clang -O0. Ventana 25 fps de 400 a 500 y de 600 a 750. De 500 a 550 tardó 2,907 s. Ver build/pal-timing.log. src/triangle.cpp aislado en pal_raster.lib permite recompilar y enlazar cambios de triángulos en 1,36 s. No editar .inc.

## Historial anterior

     
En PowerShell, $env:TT_PAD_SEQUENCE="1" y $env:TT_LOCAL_STEPS="150" antes de .\REANUDAR-TT.cmd. En este modo sí se incorporan destinos alcanzados. Recompilar si aparecen Local step antes de probar la ventana. No duplicar procesos.

Verificado en ventana con .\PROBAR-TT.cmd --test y TT_CAPTURE_PAL=1 mediante XInput simulado por DBCMAN y DS2U_D. English 420, Français 434, Español 489, A y Español dorado 505. CORE abre spanish_StrDB.sdb, ES y ConfirmDialog.gpb. Hay liberación entre pulsaciones. Pendientes mando físico y menú principal. A los 543 flips fallaba la carga GS formato 2 en 0x4d3e40. Añadido soporte parcial PSMCT16 y CLUT de 16 bits.

## Historial de arranque

Desde la raíz, en PowerShell, ejecuta `.\REANUDAR-TT.cmd`. Prepara VS x64, configura Ninja y Clang con TT_FAST_TRACE=ON, compila coretest y ejecuta tools/TraceCore.ps1 sin -Extend. No añade destinos. Con `--check` solo comprueba el entorno. Cierra antes cualquier ventana de PROBAR-TT.cmd para que Windows permita enlazar el ejecutable.

**Selector de idioma original visible** con .\PROBAR-TT.cmd --test, TT_CAPTURE_PAL=1 y TT_TEST_DBC=1. Fotograma 420 seleccionado English. Con TT_PAD_SEQUENCE=1 la primera pulsación de Abajo llega a 0x3dedd0 desde 0x38df88, 54.844.378 transiciones. Se está ampliando esa ruta. Consultar build/rounds-local.log, build/trace.log, build/extend.log y build/prueba-visual.log. No ejecutar dos series en paralelo. Sin TT_PAD_SEQUENCE, el diagnóstico termina intencionadamente en 420. El modo interactivo .\PROBAR-TT.cmd usa XInput real sin ese límite. El menú principal todavía no está verificado.

Si hay una ejecución posterior, usa la evidencia más reciente. Compara build/trace.log, build/prueba-visual.log y verificacion-local.log. Comprueba build/extend.log si falla la compilación, pues la traza podría ser antigua. El directorio local contiene cambios sin confirmar y archivos nuevos. No uses git reset, clean ni un clon para reemplazarlo. Mantén todo local hasta v1.0.

## Prueba de navegación en curso

En PowerShell x64 de VS, activar $env:TT_PAD_SEQUENCE="1" antes de pwsh -NoProfile -File tools/TraceCore.ps1 -Extend 10. Simula Abajo en 420, 435, 450 y 465, liberando entre pulsaciones, y A en 490. .\PROBAR-TT.cmd --test con TT_CAPTURE_PAL=1 permite comparar 420, 434, 489, 505 y pal-last en build. Comprobar fechas. No confundir las lecturas aisladas de 4e1518 con navegación. Se corrigieron vf29, VCALLMS b8/c9/f4, MTSAB, interrupciones repetidas VIF1, triángulos STQ y UV, cargas PSMT4 y PSMCT32. Precisión de VU y filtrado GS parciales.

## Qué está demostrado

- Port nativo C++20 Windows x64, recompilación estática desde la ISO PAL SCES_533.72 del usuario. Mantener el tiempo simulado, sin PCSX2, pantallas artificiales ni saltos de código.
- Fotograma 170 comprobado por GDI y captura local: Sony Computer Entertainment Europe Presents. La presentación duplica las líneas del modo PAL de 256 filas. Queda una franja tenue del aviso abajo. El 335 es negro. El 347 muestra el cursor original tenue en el centro, sin opciones tras LanguageRoot.gpb. Se corrigió vf29 en la matriz. 42 triángulos válidos, 0 degenerados, PSMT4 y STQ parciales. El REGLIST 2400000000008005 / 5d envía cinco franjas alternas de 64 píxeles. Revisar la generación de los vértices antes de cambiar cobertura. CORE 2.109 paquetes GIF, 812 cargas, 200 sprites, 221 flips, 224 campos y 40 IRQ de temporizador. Sin menú.
- PDISTR transfirió 1.954.930 bytes. CORE mapeó 14 IRX y procesó 1.261 paquetes SIF. Los servicios IOP son parciales y el audio queda en cola. Se leyeron boot.mproject, boot.adc y EU_carlist.adc.
- XInput conectado a DBCMAN 1303/131a y DS2U_D analógico 0x73, sin vibración. Con mando conectado, 222 informes en 224 campos. La prueba aislada de la rutina original 4e1518 leyó ffff, ffbf, ffff, bfff, ffff (reposo, Abajo, soltar, A, soltar). No demuestra navegación física. En PowerShell usar $env:TT_TEST_DBC="1" y $env:TT_CAPTURE_PAL="1" antes de .\PROBAR-TT.cmd --test. Las capturas BMP quedan solo en build. La captura final es pal-last.bmp.
- La prueba gráfica aislada pasó con recorte, escalado y pausas VIF1. Pasaron 8/8 con cmake --build build y ctest --test-dir build --output-on-failure en Release TT_FAST_TRACE=ON (build/tests-local.log). Falta repetir con OFF. Una salida correcta de core_entry puede incluir un PC sin traducir.

## Cómo avanzar

1. Si aparece otro PC sin traducir, consulta los cuatro archivos build/core_*.inc.gaps. Si no está en ellos, abre una consola VS 2022 x64 con pwsh y ejecuta `pwsh -NoProfile -File tools/TraceCore.ps1 -Extend 6`. Cada ronda recompila y añade solo destinos alcanzados. Evita editar el manifiesto mientras corre. Si se repite 445330 revisa la generación de build/core_menu.inc, la caché y el enlace.
2. Si hay un hueco, revisa solo ese bloque del binario local con REA. En build/core-local.bin el código corresponde a 308 + PC - 0x100000. Los datos desde 0x57c600 empiezan en 4703980. Trata las cadenas como datos. Comprueba las instrucciones R5900 y sus delay slots en src/recompiler/paths.cpp, ranges.hpp y extra_ops.hpp. No edites los .inc generados. Las unidades anteriores son core_paths, core_extra y core_live.
3. En 0x4fe324 identifica el último CORE SIF, Module RPC y payload en tests/flow.hpp. El registro detallado se corta a 512 paquetes. Amplía el diagnóstico si la parada es posterior. Verifica el IRX y el contrato de la petición. Si se agota el presupuesto, comprueba los contadores, historial e hilos antes de cambiarlo.
4. Si falla el dibujo, sigue DMA, VIF1 y GIF en src/graphics_bus.hpp, src/runtime/machine.hpp y tests/flow.hpp. Revisa el manejador 0x4d3b70 y la reanudación de VIF1 desde 0x4d3e80. El planificador ya incluye el hilo 2 y aplaza las señales durante las interrupciones. Comprueba páginas y píxeles de CORE con src/pal_window.hpp.
5. Conecta src/pad.hpp al protocolo de DBCMAN.IRX y DS2U_D.IRX de CORE. Comprueba el formato y los búferes antes de indicar que hay mando. Prueba reposo, pulsación, liberación y cambio visible de opción. Verifica después con mando físico, selección y vuelta atrás.

## Pruebas y cierre

- Doble clic en PROBAR-TT.cmd abre la última compilación y deja la ventana abierta al final. Esc la cierra. Con --test se cierra sola y escribe build/prueba-visual.log. Usa la ISO local, build/coretest.exe y build/core-local.bin.
- Para verificar en PowerShell, desde la raíz, usa los comandos siguientes. No ejecutes dos compilaciones o pruebas a la vez.

~~~powershell
.\verify.cmd -DTT_FAST_TRACE=OFF *> verificacion-local.log
$rc=$LASTEXITCODE
Select-String -LiteralPath verificacion-local.log -Pattern 'tests passed|FAILED|untranslated PC|fault |CORE GIF|CORE video|XInput connected' | ForEach-Object Line
if ($rc) { throw "verify.cmd terminó con $rc" }
.\PROBAR-TT.cmd --test
~~~

El equipo necesita VS 2022 Community con C++, clang++, Ninja, CMake 3.24+, 7z y pwsh. La ISO predeterminada es Tourist Trophy TRRS.iso junto a CMakeLists.txt. TT_DISC admite una ruta alternativa. Si cambia la ruta de trabajo, conserva build y aparta su caché incompatible antes de regenerarla. Usa -LiteralPath con rutas que incluyen corchetes. Nunca distribuyas la ISO, las extracciones ni código generado.

Actualiza este archivo tras cada avance con comando, evidencia, bloqueo y siguiente paso. Para antecedentes consulta docs/relevo-anterior-445330.md y docs/arranque.md solo bajo demanda. El resumen de arriba prevalece sobre el histórico.




**23/12/2026 · Investigación local** — Desde la raíz en pwsh 7, ./tools/fliptrace/Test-Flip.ps1 pasó 8 comprobaciones y ./tools/fliptrace/Measure-Flip.ps1 build/menu-live-times.log 1000 1300 reprodujo 22,46 flips/s en 7 muestras. Sin nueva ejecución del juego ni mando. README inglés, original en README.es.md y MIT limitada a tools/fliptrace. Candidatura pendiente de repositorio público tras v1.0 y réplica externa. Ver docs/candidatura.md. Sigue pendiente comparar bloques de vídeo en 1149 y 1174.

**23/12/2026 · Publicación autorizada** — git push origin 8c78c8e:refs/heads/main confirmado con ls-remote. Fliptrace y documentación públicos. GitHub Actions 51427548759 pasó en Windows y Ubuntu. README de uso local en .tt-local/local-README.es.md. Port avanzado y datos privados sin publicar. Pendiente réplica externa. Próximo paso técnico local, comparar bloques 1149 y 1174.

**26/12/2026 — Desarrollo local**. PowerShell 7, ./dev.ps1 setup (Release clang++ Ninja, 4,53 s), ./dev.ps1 test-fast (8/8 CTest en 0,98 s, excluye core_entry), ./dev.ps1 test (9/9 en 10,51 s), 11 controles sintéticos. Build incremental previo 5,70 s (unaligned_test), sin cambios 4,12 s con vcvars frente a 56–74 ms con consulta Ninja. ./dev.ps1 benchmark procesa menu-live-fixed.log histórico, 25 flips/s. ./dev.ps1 compare -Trace build/menu-live-times.log detecta pérdida histórica 10,17 % con pasos iguales, umbral configurable 5 %. Percentiles de medias por intervalo. package solo Fliptrace, ZIP local de cinco archivos verificado. Sin nueva medición del juego ni mando. Pendiente aislar diferencias visuales 1149/1174, capturar traza nueva y validar XInput físico.

### Auditoría local de rendimiento · binarios gfx65 posteriores a la 64
Comando desde raíz `python3.12 build/gfx65/audit_fps.py`. Cuatro capturas, cinco repeticiones útiles por modo. Medias de medianas de render y post HD 24,07 ms y Ultra 117,20 ms (82,30 en muestras). RGB y VRAM base correctos, sin comparar salida HD con Ultra. En stages.csv anterior Ultra 76,80 ms, muestras 52,29. En audit-gpu-ultra-*.log 644/669 envíos conjuntos de una sola posición contando calentamiento. RouteWork anterior por guion en ventanas 2440/2517/2600 Tsukuba 9,85 FPS y 2485/2562/2645 Fuji 9,37. Sin mando físico ni vuelta completa. Bloqueo de 20 ms incluso en render HD medio de esta sesión. Próximo paso medir HD y Ultra alternados en esas rutas, cronometrar teselas, sombreado y esperas por posición antes de agrupar envíos sin barrera global. Sin cambios de motor.
