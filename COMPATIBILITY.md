# Tourist Trophy PAL · Windows x64

## 72b · estado de la rama

Los dos ejecutables locales y el lanzador pasaron las comprobaciones de inicio. Quedan abiertas la campaña completa, la fidelidad audiovisual y la conducción prolongada con mando físico. [Resultados y tareas pendientes](docs/72b.md).

## Build 60

Se compiló DXIL para Shader Model 6.0. Si falla la preparación de geometría DX12 se intenta DX11. El uso de CPU sigue disponible. CTest 4/4 en ambos ejecutables, --check correcto en las dos variantes y el lanzador. REA confirmó PE x64 en ambos juegos. Las pruebas del campo 2517 con DX11 y cuatro hilos y DX12 con uno, dos y doce hilos conservaron la captura 1080p en la misma máquina. No acreditan rendimiento en otras GPU.

## Build 59

REA identifica ambos PE nativos x64. --check correcto en principal, compatible y lanzador. CTest 4/4 por ejecutable. Las candidatas AVX2 y SSE4.1 conservaron la salida RGB y VRAM original en 134 pruebas cada una. Frente a la 58 hay 48 cambios de presentación por variante en idioma, menú y selección. Tras separar la clave de caché del HUD se repitieron 70 casos por variante incluidos los 48 afectados. Todos coincidieron con su candidata. El perfil compatible se verificó en la misma máquina con dos hilos y composición CPU. No hay medición de otro PC.

## Build 58

REA identificó los dos ejecutables nativos x64 y el lanzador administrado. Los ejecutables pasaron --check y CTest 4/4 por variante. La prueba SSE4.1 usó dos hilos y composición CPU en el mismo equipo que la AVX2. Las dos variantes igualaron cada una 134 capturas HD y Ultra de la 57. No se ha medido un PC de gama baja. Se requiere d3d12.dll al cargar el ejecutable incluso si se selecciona DX11.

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

## Menús 48

[Informe](GRAPHICS.md). CTest 4/4. Guion ES hasta 2112 sin prueba física del mando. En 2100 se mantienen 491149150 pasos. 114/114 estados crudos y BMP GS idénticos al control 47, salida 1080p distinta en 48 casos de menús. Las 27 capturas de escritorio coinciden antes y después de la caché y 15/15 coinciden con la reproducción aislada. En parejas consecutivas son idénticas las zonas medidas de idioma, cilindrada, cabecera y nombre de la moto. Hay variaciones en los bordes de las miniaturas del circuito entre 1400 y 1401. 1440 y 2010 siguen por la vía básica en transición. Pendiente comprobar otros recorridos y separar animación de vibración residual.

## Gráficos 47

[Informe y pruebas](GRAPHICS.md). Se mantienen las 18 imágenes del escritorio frente a 46. Ultra sigue por encima del presupuesto de 20 ms.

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


## Diagnóstico posterior al lote 42 · sin cambios del juego

Sigue vigente build/perf42/Lote42/Tourist Trophy.exe. No hay sesión de carrera del 42 en PAL-Logs. En la última manual del 41, de 2300 a 4150, hubo 44,93 ms/flip y 31,62 ms de VIF inclusivo. En la ventana de 1550 a 1600 hubo 68,74 ms/flip y solo 7,40 ms de VIF. En capturas del 42 el principal coste sostenido fue el dibujo por bandas y el selector mostró 9,91 ms en 48 dibujos de 8 bits sin caché. Diagnóstico local en build/perf42/diagnostico. Ver PERFORMANCE.md. No se modificaron fuentes de producción ni el ejecutable, no se midieron FPS interactivos nuevos.

## Lote 42 · AVX2, superficies GS y vídeo HD

Ejecutable local build/perf42/Lote42/Tourist Trophy.exe. SHA-256 B7E87C83F88A1A5B73798EA237FB42B666AE162965A6E9214436419CFC2A5E4C. El lote 41 y las variantes intermedias se conservan. Se mantiene la temporización PAL, salida 1920×1080, audio y ruta CPU. El último registro manual del 41 llega al flip 4150, con 22,49 y 23,43 imágenes cambiadas/s y cero descartes en las dos últimas ventanas. No hay medición interactiva del 42.

ABBA final en build/perf42/abba42, 24 muestras calientes por versión y escena. Tiempo de paquetes sin lectura TFR1 ni post HD. Contra 26,00 a 20,43 ms, Motegi 16,98 a 12,50, split 23,56 a 17,93, selector 26,78 a 23,91, apertura 905 de 2,59 a 1,28. Son costes parciales. 27/27 BMP y volcados gráficos idénticos entre versiones, siete referencias completas y veinte fallos históricos. 4096 triángulos de prueba coinciden. CTest 4/4, --check y --boot-test correctos, 297 campos, 53 IRQ y 295 informes. Estado del flip 400 idéntico al control 41 repetido. Sin prueba de conducción, progresión, guardado ni latencia física en la nueva build.

## Lote 41 · rendimiento y coherencia de memoria

Prueba local en build/perf41/Prueba-PAL/Tourist Trophy.exe, SHA-256 44566AD28E086902C8F9D304B93BB48C09CCF82923EC379A9B3FD92DDE3D9A70. Se conserva el lote 40. Pool persistente para GS y HD, lotes adicionales con comprobación de páginas y separación de Z. D3D11 por páginas residentes y encadenamiento EE opcionales, desactivados de serie. Sin cambio de reloj, contenido, audio o resolución.

En build/perf41/session/summary.csv, ABBA de replay y post HD, 24 muestras calientes por versión. Bajo carga externa estimada del 70 al 97 % en el conjunto de tandas, contra 228,41 a 88,19 ms, Motegi 86,57 a 42,92 y split 288,73 a 106,37. La carga fue variable. No son FPS jugables ni una réplica de carrera. 27/27 BMP de campo y HD iguales al control del lote 40, 27/27 estados iguales al control instrumentado. Solo 7/27 coinciden con RGB y VRAM grabados. Siguen las 20 divergencias históricas. 4/4 CTest, --check y --boot-test correctos, 297 campos, 53 IRQ de temporizador, 295 informes de mando. Sin conducción ni prueba física. Ver PERFORMANCE.md.

## Lote 40 · coste de carrera y prueba independiente

Carpeta build/perf40-d0276301df0e477dad8927552b976c9c/prueba40/Tourist Trophy.exe. SHA-256 518A476942A0238146A8DE40C05CEC2031172C9370BEE1A84B82A91008DE2B20. Se conserva el EXE raíz y las pruebas previas. En pal-present.log del lote 39 hubo 11,18 y 11,44 imágenes cambiadas/s con cero descartes al final. Los flips 2900 a 2950 tardaron 3875 ms. El productor tardó más que la presentación en esos intervalos.

Cambios en código local. VU1 460 transforma dos componentes por vez y reutiliza la matriz. Rasterización con AVX2 para tres estados de niebla, índices de paleta precalculados y pases completos de franjas independientes en paralelo en CPU. TT_SERIAL_STRIPS=1 conserva el camino anterior para esas franjas. Se descartó la variante de 64 colas por resultados mixtos. Historial circular EE y control de presupuesto conservan el umbral. Presentación directa evita copia de escena y detección innecesaria de líneas duplicadas. Sin cambios de reloj PAL.

En ab4.log antes de añadir la medición VIF de escritorio, ABBA, 24 muestras calientes por binario, mediana de replay_ms + hd_post_ms sin EE ni pantalla. Contra 55,58 a 53,36 ms, Motegi 34,52 a 32,46, split 81,70 a 78,10, apertura 4,89 a 5,16. Las primeras tandas variaron según carga. No acredita tiempo real. En final-matrix/summary.csv los BMP de campo y 1080p coinciden entre versiones en 27/27 capturas. Solo 7/27 coinciden con RGB y VRAM de referencia. Persisten 20 fallos de ambas versiones. CTest 4/4 y --check y --boot-test con ISO devuelven 0, 297 campos, 53 interrupciones y 295 informes de mando. Sin conducir. El arranque generó pal-vif.log. Falta medir la nueva versión durante carrera.

## Lote 39 · rasterización y órdenes SPU2

Prueba separada en build/perf39-d0276301df0e477dad8927552b976c9c/prueba/Tourist Trophy.exe. SHA-256 0ECE7801A8DB523EBF68D302E34FFD431CF33006D91469E62EE592D913D3B570. Ejecutable de raíz intacto. CTest 4/4, --check y --boot-test con ISO devuelven 0. Arranque de 297 campos, 53 interrupciones y 295 informes de mando. Sin conducir. El arranque con TT_TEST_TRACK_OUTPUT=1 y TT_TRACE_SPU_KEYS=1 no registró KON en desktop-boot.log. Audio audible pendiente.

SSE2 en pesos e interpolación de triángulos. Seis imágenes HD idénticas entre versiones. Cuatro coincidencias de RGB y VRAM con referencia. Persisten divergencias previas en fuji-gas y tsu-throttle (2). En ab2.log, muestra 11 de 20 ordenadas tras descartar primera de cada serie ABBA, suma replay_ms + hd_post_ms sin EE ni presentación. Contra 52,46 a 51,17 ms, Motegi 34,27 a 31,68, partida dividida 80,12 a 78,56, apertura 4,83 a 4,84. Variabilidad alta, Motegi empeoró en ab.log. No acredita 60 FPS. Salida escalada 1920×1080, F10 anamórfico, sin ampliar cámara.

PDISPU2.IRX op 4 en 0x11b8 y 0x161c combina flags de los dos núcleos separados por 0x1d0. KOFF 0x1000 toma +1b8 y KON 0x800 toma +1b4. Worker 0xfec excluye KON de KOFF. +4 selecciona escrituras parciales (0x1328). Mezclador anfitrión de 48 voces, conserva registros y reinicia al recibir KON. Pruebas sintéticas de la voz 47. ENDX invitado sin cambios. Pendientes envolventes, efectos, música y comprobación con muestras reales de carrera.

## Verificación local del 30/12/2026

La prueba HD del lote 38 está separada del ejecutable principal. Salida 1920×1080, imagen 4:3 por defecto y F10 para fuentes anamórficas. Reloj PAL a 50 Hz. Cuatro capturas coinciden en RGB y VRAM. Hay divergencias en fuji-gas y tsu-throttle. El audio PSS pasó pruebas sintéticas. Quedan sin verificar la mezcla audible en carrera, 60 FPS y panorámico nativo.

| Evidencia | Resultado | Alcance |
|---|---:|---|
| Entradas CORE con definición y símbolo enlazado | 24.529/24.529 | Ejecutable privado pal_diff |
| Entradas con al menos un retorno comparado | 17.459/24.529 | 90.687 vectores, cero diferencias observadas |
| Entradas adicionales con solo prefijo | 5.897/24.529 | 1.320 solo hasta la primera llamada y 4.577 hasta la segunda, incluido el delay slot |
| Sin retorno ni prefijo comparado | 1.173/24.529 | Ver build/pal-pending-stops.tsv |
| SYSCALL 119 | 644 envíos, 227 entradas | Descriptores y mensaje hasta el buzón |
| Respuestas RPC del arranque | 23 BIND y 1.775 CALL | Campos definidos y rearme SIF. Reproducción de 1.432 rutas directas y 366 callbacks en contexto controlado, cambio de privilegios pendiente |
| Arranque técnico de escritorio | Mediana 8,89 s frente a 11,10 s | Tres ejecuciones por versión en el equipo local, sin medir carreras |
| CACHE y alias RAM | 6 barridos y 3 copias | Tags limpios sin DMA concurrente |
| CreateSema (64) | 30 casos y 9 exclusiones | Altas consecutivas sin borrado |
| SYSCALL 41, 50, 66, 68 y 69 | 12 casos directos | Sin bloqueo ni cambio de hilo, colas sintéticas |
| GetThreadId (47) | 9 casos, 21 llamadas | Tres escenarios de planificación. 215 retornos coincidentes en la repetición histórica |
| VIF1 UNPACK | 96 casos de salto entre destinos | CL > WL. Relleno con 0 < CL < WL limitado a ROW y protección |
| Predicados de licencias | 1.280 casos | Cinco enlaces a cuatro predicados, sin validar progresión completa |
| STRB | 13/93 secuencias distintas en pruebas de raíz e hijo | 12 de raíz y una de hijo capturado, sin reproducir la escena entera |
| VIF0 y VIF1 con IRQ | Pruebas DMA superadas | Interrupción después de los datos. Cinco órdenes VIF1 encadenadas con acuse |
| ADD.S y SUB.S con exponentes altos | 2.372/2.372 | Casos exactos de dos rutinas, redondeo general pendiente |
| Secuencias EE/MMI | 4.096/4.096 | Prueba independiente de instrucciones seleccionadas |
| MCSERV | 14/20 | Ramas identificadas, selectores 12 y 18 parciales para directorios |
| Saltos sin destino concreto | 8/586 | Tres excepcionales y cinco desconocidos |

Los lotes ampliados combinan datos capturados con argumentos y pila sintéticos y memoria rápida inicialmente a cero. Incluyen 150 prefijos condicionales con destino virtual y 51 con descriptor de método cotejados con trazas. Otros 205 prefijos son condicionales por firma y receptor sintético. Quedan 7.070 entradas sin retorno comparado. Una ruta coincidente no demuestra equivalencia de toda la función.

El arranque anterior con tarjeta temporal conservó su hash y llegó al límite 850 con mando por guion. Los selectores 16, 17, 20, 22, 27 y 51 carecen de rama implementada. El 12 solo admite el puerto 0 y la ranura 0. El 18 no cubre la raíz ni ficheros. Sin certificación de campaña, mando físico, premios o multijugador. Ejecutable local de prueba actualizado en la raíz, validación de ISO y arranque sin tarjeta correctos. La campaña sigue sin certificar.

[Español](README.es.md) · [English](README.md) · [Build guide](BUILD.md)

## Resultados de desarrollo

La recompilación estática genera C++20 en el equipo del usuario a partir de su propia ISO PAL SCES-533.72 v1.00. Este repositorio contiene el recompilador, el entorno de ejecución y las pruebas. Las capturas de RAM, la BIOS, el código generado y las partidas se mantienen en local.

| Prueba | Resultado | Alcance |
|---|---:|---|
| Funciones del inventario estático | 24.529 indexadas | La presencia de una entrada no garantiza equivalencia |
| Saltos indirectos del inventario de partida | 586 | 10 con traza histórica, 568 con evidencia aislada o condicional, 8 sin destino concreto |
| Sitios pendientes con tablas candidatas | 3 de 8 | Falta demostrar qué objeto recibe la llamada |
| Transferencias de control | 2.344 comprobaciones | Incluye enlace y ejecución de la instrucción de retardo |
| Pruebas sobre capturas | 527 secuencias | Usan estados privados de desarrollo |
| Servicios | 1.056 comparaciones sin diferencias | Limitadas a las entradas de la batería |
| Lecturas de tarjeta | 168.064 comparaciones | Incluyen alineación, lecturas cortas y posición de archivo |
| Arranque en español | Límite 850 | 727 campos de vídeo, 128 interrupciones de temporizador y 725 informes de mando con guion |
| Menús en la prueba de escritorio | Límite 1931 | Menú principal, bienvenida, Autoescuela y ficha de Frenadas 1 en español. Se usó un perfil de prueba y no se condujo |

La rutina original reubicó 67 recursos de la ISO (47 distintos). Se conservaron los bytes de 1.459 entradas de programa (93 secuencias distintas). Ninguna de las 564 referencias de estado de botón apuntó a un descriptor con acciones. La reubicación no demuestra la ejecución de esas secuencias.

Los ocho sitios pendientes tienen 1.356 observaciones de sus condiciones en pruebas aisladas. Durante el arranque técnico se observó dos veces el argumento nulo de 2cbf60. Se verificaron cinco destinos adicionales en tres sitios ya contabilizados. En copias independientes se ejecutaron 33 acciones originales de dos recursos STRB y se comprobó la creación de 15 objetos hijos. Ninguna de las 90 referencias de estado de botón examinadas contenía acciones. La tarjeta virtual rechaza entradas con clave, nombre o terminador incoherentes. Pasaron 336 comparaciones de límites de excepciones y 84 de reanudación, además de las pruebas de fallo al crear y sustituir el respaldo de tarjeta. Las pruebas anteriores cubren la recuperación de una tarjeta truncada y la serialización de 848 bytes en tres capturas. Incluye colecciones construidas para la prueba, fragmentos de constructores y llamadas comprobadas hasta la entrada del método. La ejecución completa con hilos, bloqueos y datos de archivos sigue pendiente. La batería incluye seis tablas de salto, 224 entradas por captura y 1.083 pruebas de límites.

El objetivo de CMake `play_pal_preview` genera una copia de escritorio en `build/PAL-Preview`. La prueba técnica comprobó la ISO y el arranque en español sobre una copia de tarjeta sin cambios de contenido. La sesión manual usa su propia carpeta `PAL-Saves`. El diagnóstico de esta sesión no detectó un mando XInput conectado.

Las pruebas anteriores cargaron 45 combinaciones de 31 circuitos y 26 motos. Se conservaron medallas de Novato 1 a 4 tras recargar. Falta validar campeonatos, premios, desbloqueos, progresión completa, multijugador y mando físico. Siguen abiertos el reloj de CP0.Random, rutas de excepción y servicios IOP, SIF/RPC y VU. El arranque no mide FPS ni acredita una carrera completa.

## Reproducción local

Tras configurar el proyecto según [BUILD.md](BUILD.md), estas pruebas técnicas pueden ejecutarse desde el entorno de compilación x64 sin conducir.

```powershell
cmake --build build --target coretest card_test
ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure
```

La auditoría ampliada de [AuditPal.py](tools/AuditPal.py) requiere artefactos locales de análisis. Consulte sus opciones con `python -B tools/AuditPal.py --help`. Un clon limpio carece de las capturas privadas necesarias para repetir toda la matriz. [PROGRESS.md](PROGRESS.md) conserva el historial, con los resultados más recientes al principio.

## English summary

This experimental source branch targets Windows x64 and a user-supplied PAL disc image. The Spanish boot test reached its capture limit. Of 586 indirect sites in the original review set, 10 have historical traces, 568 have isolated or conditional evidence and 8 still lack a concrete target. These counts do not measure gameplay completion. The current checks cover stack-based dispatch, TLB index validation and virtual memory card behavior. Full progression, rewards, physical controls and multiplayer remain unverified. No new installer accompanies this source update.
