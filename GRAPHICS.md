# Gráficos PAL

## 72b · estado de la rama

La 72b guarda Wide en Graphics.ini. El filtro bicúbico de Ultra rendimiento amplía la señal anamórfica de 640×512 a 1920×1080. F10 permite volver a 4:3. La proyección de la cámara sigue dependiendo del juego. [Resultados y tareas pendientes](docs/72b.md).

## Build 64 · Ultra DX12

[Abrir Ultra64](build/gfx64/Ultra64/Jugar.exe). Se mantienen Renderer=12, Geometry=Auto, GpuGrid=GPU y UltraSelector=1. Se comparte la preparación de triángulos entre las posiciones de muestreo. Las pruebas de equivalencia con y sin plan están en build/gfx64/raw.py. Las 134 comparaciones por variante contra la 63 coinciden, incluidas 48 imágenes consecutivas y 15 de menús por modo. Esto comprueba regresiones en las escenas ensayadas. No se ha verificado todo el juego.

En Tsukuba el ensayo con TT_SAMPLE_GEOMETRY=1 y TT_GPU_LANES=6 dio 9,94 FPS frente a 9,85 en automático. Se mantiene la configuración automática porque no hay una ventaja estable demostrada en otros circuitos o hardware.

## Build 63 · Ultra DX12

[Abrir Ultra63](build/gfx63/Ultra63/Jugar.exe). El paquete final usa release3 y compat3. Se conservan las nueve posiciones, UltraSelector=1, GpuGrid=GPU, Renderer=12 y Geometry=Auto. Auto compara las muestras en CPU y dos repartos de geometría con cuatro o seis posiciones privadas en GPU.

En el primer prototipo la extensión del dibujo de capas de pantalla afectó al vídeo en la captura 1176 y a Arcade en 1280. La segunda revisión corrigió las imágenes, pero alargó el tiempo de las opciones de conducción y de confirmación. La versión final recupera el dibujo de capas y HUD de la 62 y comparte la decodificación de paquetes entre las quince posiciones del selector. Las 134 comparaciones por variante contra la 62 coinciden en los datos sin procesar y en las imágenes base y 1080p. Incluyen 48 capturas consecutivas y 15 de menús en HD y nuevamente en Ultra. Esto controla regresiones frente a la 62, sin descartar errores heredados.

## Build 62 · Ultra DX12

[Abrir Ultra62](build/gfx62/Ultra62/Jugar.exe). Se mantienen las nueve posiciones, UltraSelector=1, GpuGrid=GPU, Renderer=12 y Geometry=Auto. El ajuste automático compara seis grupos por modo tras el arranque. En el recorrido de prueba eligió geometría mixta para Tsukuba y CPU para Fuji. La composición permaneció en GPU en ambos. Geometry=GPU sigue disponible para diagnóstico y puede ser más lento.

La cola de las muestras privadas mantiene color y profundidad entre lotes compatibles y aplica los borrados enmascarados antes del siguiente uso. Las doce capturas de circuito y las 134 pruebas de la versión AVX2 coinciden con la 61. La comparación detecta regresiones frente a esa referencia. Pueden persistir defectos heredados.

## Build 61 · Ultra y selección automática

[Abrir Ultra61](build/gfx61/Ultra61/Jugar.exe). El paquete usa Renderer=12, Geometry=Auto, GpuGrid=GPU y UltraSelector=1. Auto mide el coste de las muestras privadas con CPU y con hasta cuatro en GPU. La opción GPU permite usar todos los lotes compatibles y puede ser más lenta por las lecturas de memoria. El primer envío de nueve trabajadores admite hasta 500 µs de espera. Con menos trabajadores se envía lo disponible al llegar a una dependencia.

Las 134 pruebas de cada variante coinciden con las imágenes de la 60b, incluidas 48 capturas consecutivas por modo y 15 de menús por modo. Esto detecta cambios frente a la 60b. Puede haber defectos heredados de esa versión.

## Build 60 · rasterización conjunta

El paquete definitivo es [Ultra60b](build/gfx60/Ultra60b/Jugar.exe) con Ultra, Renderer=12, Geometry=GPU, GpuGrid=GPU y UltraSelector=1. Se conserva la imagen de referencia de la 59 y el trabajo anterior de menús e intro. Cuando el centro ya lo aporta la simulación se agrupan los paquetes disponibles sin introducir una pausa para reunir los ocho restantes. Cuando hay nueve pases privados se concede hasta 1500 microsegundos al primer grupo. Las dependencias de memoria y el número de trabajadores pueden dar lugar a envíos parciales. No se reducen las posiciones de muestreo.

## Build 59 · menú e introducción

El menú interpola los colores de las texturas indexadas ponderando su opacidad. Las entradas transparentes de la paleta ya no contaminan el contorno del texto. La clave de caché distingue el HUD separado. Los fondos de 480 líneas y las imágenes IPU limitan el exceso de contraste del escalado cúbico a los valores vecinos en ambos ejes. Se conserva el tratamiento de crominancia y el ritmo del juego. tests/video.cpp comprueba el límite en un escalón de luminancia y la invalidación de caché.

Se inspeccionaron capturas de idioma, menú, iconos, circuitos e inicio de vídeo. La ruta de intro usa TT_KEEP_OPENING=1 y TT_MENU_TAPS=1150=0:10000 durante --route-test. Se alcanzó el campo 2900, incluidas capturas consecutivas 1000–1002 y 1499–1501. No se validó la película entera ni el audio de oído. [Diferencias de presentación](build/gfx59/visual.csv).

## Build 58 · lanzador local

[Jugar.exe](build/gfx58/Ultra58/Jugar.exe) lee Graphics.ini y guarda Mode, Renderer, Geometry, GpuGrid, UltraSelector y Compatible. El modo inicial es Ultra, DX12 y dispositivos automáticos. HD y Legacy desactivan los controles de cálculo Ultra. Renderer=11 permite volver a la ruta anterior. El lanzador utiliza el disco local o deja que el programa abra su selector. No incluye el disco. Funciona con Windows Forms de .NET Framework. Se comprobó en directorio temporal que HD, DX11 y Compatible persisten al reabrir el formulario.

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

### Rendimiento de menús y carrera

[Tabla de intervalos](build/gfx50/timings.csv) · [Resumen](build/gfx50/comparison.txt) · [Dibujo aislado](build/gfx50/bench.txt). Para verificar los registros, ejecutar `python3.12 build/gfx50/route.py`. Se midieron 219 intervalos por versión con TT_DESKTOP_BURST=10 en modo --route-test. Baseline49 enlaza el rasterizador y lanzador de la 49 con el mismo probe.cpp de medición que la 50. Las 42 capturas son idénticas. El tiempo incluye trabajo del juego, dibujo y composición hasta 1080p. Excluye la espera PAL, el volcado del BMP y la entrega al monitor. Cada fila resume los nueve intervalos siguientes al inicio indicado. Las medianas de una sola ejecución no garantizan la misma mejora en otra sesión.

| Pantalla e inicio | 49 ms | 50 ms | Reducción | Máximo 50 ms | Dentro de 20 ms |
|---|---:|---:|---:|---:|---:|
| Idioma 417 | 23.7 | 19.59 | 17.3 % | 53.93 | 5/9 |
| Título 1176 | 46.24 | 39.99 | 13.5 % | 42.65 | 1/9 |
| Arcade 1280 | 33.75 | 32.42 | 3.9 % | 43.81 | 0/9 |
| Circuitos 1400 | 58.0 | 53.64 | 7.5 % | 57.03 | 0/9 |
| Cambio de circuito 1440 | 25.8 | 25.56 | 0.9 % | 289.9 | 4/9 |
| Cilindrada 1480 | 30.1 | 28.26 | 6.1 % | 29.58 | 0/9 |
| Cilindrada 1520 | 31.25 | 30.33 | 2.9 % | 42.86 | 0/9 |
| Cilindrada 1560 | 28.78 | 27.12 | 5.8 % | 28.6 | 0/9 |
| Selector 1655 | 116.65 | 105.31 | 9.7 % | 114.41 | 0/9 |
| Selector 1710 | 105.33 | 97.9 | 7.1 % | 100.28 | 0/9 |
| Color 1760 | 126.75 | 118.44 | 6.6 % | 287.19 | 0/9 |
| Equipamiento 1810 | 142.11 | 135.0 | 5.0 % | 160.25 | 0/9 |
| Conducción 1860 | 146.2 | 134.01 | 8.3 % | 137.39 | 0/9 |
| Conducción 1910 | 140.73 | 129.66 | 7.9 % | 133.64 | 0/9 |
| Confirmación 1960 | 152.19 | 134.16 | 11.9 % | 138.91 | 0/9 |
| Carga y parrilla 2010 | 187.35 | 156.28 | 16.6 % | 176.1 | 0/9 |
| Parrilla 2060 | 171.66 | 143.95 | 16.1 % | 155.87 | 0/9 |
| Parrilla 2110 | 170.59 | 141.13 | 17.3 % | 149.04 | 0/9 |
| Tsukuba 2248 | 188.89 | 176.8 | 6.4 % | 188.8 | 0/9 |


No se alcanzan 50 FPS estables. El selector, las opciones y la parrilla siguen muy por encima de 20 ms. Los picos en 1441 y el cambio de color cerca de 1760 requieren aislar tiempos de carga y ejecución del juego. Priorizar la separación del coste de preparar geometría, copiar VRAM y repetir las muestras. La presentación PAL sigue a 50 Hz. Un presupuesto de 1,25 ms para 800 FPS está fuera del rendimiento medido.

## Menús 49 · Ultra49

[Ejecutable local](build/gfx49/Ultra49/Tourist%20Trophy.exe) con Mode=Ultra, UltraSelector=1 y copia de la partida de PAL48. Usar Ultra49. PAL49 es el control previo a optimizar las transiciones. Se mantienen los 15 puntos de muestreo del selector y los 9 de carrera. Al repetir un fotograma se reinicia la capa de interfaz para impedir acumulaciones. La presentación de las transiciones reutiliza el fondo del GS y conserva el recorte, la posición y el canal alfa. Se aceleran copias, sombras, reflejos, gradación del fondo y mezclas del selector. La caché comprueba las capas, los colores y el fondo de cada tramo. Sin cambios en la simulación.

Desde la raíz, `python3.12 build/gfx49/desktop.py` compara las capturas guardadas. `python3.12 build/gfx49/verify.py release otra_matriz` requiere una carpeta nueva. [Matriz HD y Ultra](build/gfx49/verified/results.csv). [Transición del circuito](build/gfx49/Ultra49/PAL-Logs/desktop-1440.bmp) · [Cilindrada](build/gfx49/Ultra49/PAL-Logs/desktop-1480.bmp) · [Ficha de moto](build/gfx49/Ultra49/PAL-Logs/desktop-1655.bmp) · [Carga](build/gfx49/Ultra49/PAL-Logs/desktop-2010.bmp).

CTest 4/4. Guion ES hasta 2261 sin mando físico. En 2250 se mantienen 520829968 pasos. 42 capturas de escritorio directas, 33/33 iguales a la reproducción independiente. Frente a la 48 solo cambian 1440 y 2010 entre las capturas comunes del ejecutable. En las 126 reproducciones se conservan estado crudo e imagen GS. Solo cambian las transiciones 1439–1441 y 2010–2011 en las imágenes HD y Ultra. Sigue habiendo variación local en las miniaturas del circuito entre 1400 y 1401. El HUD de las secuencias de carrera permanece idéntico.

Medianas gráficas en ms. [Primera pasada](build/gfx49/release-cold.txt) con python3.12 build/gfx49/benchmark.py y [repeticiones](build/gfx49/release-warm.txt) con python3.12 build/gfx49/warm_release.py. Columnas de captura, tiempo 48, tiempo 49, reducción porcentual y tiempo 49 con caché. Orden 48/49/49/48. Usar solo estos informes de release, bench49.txt y warm49.txt corresponden a la intermedia. En 3D se compara la primera pasada porque el reproductor 48 acumulaba la interfaz en repeticiones del mismo flip. No incluyen EE ni presentación completa.

| Pantalla | 48 | 49 | Prueba |
|---|---:|---:|---|
| Título | 10,92 | 9,51 | Repetida |
| Circuito | 36,55 | 29,51 | Repetida |
| Cilindrada | 25,95 | 20,62 | Repetida |
| Moto | 268,81 | 162,89 | Primera |
| Opciones | 379,03 | 272,35 | Primera |
| Parrilla | 209,94 | 221,21 | Primera |
| Transición circuito | 4,10 | 5,95 | Repetida |
| Transición carga | 5,76 | 11,16 | Repetida |

Pendiente llegar a 20 ms de ciclo completo. Hay regresión en transiciones, primera entrada a cilindrada (71,15 a 80,13 ms) y parrilla. Próximo paso, perfilar por separado la geometría de la parrilla y las pasadas repetidas del selector, validar menús fuera del guion y medir intervalos interactivos.

## Menús 48 · PAL48

[Ejecutable independiente](build/gfx48/PAL48/Tourist%20Trophy.exe) con Ultra, UltraSelector=1 y copia de la partida de Prueba47. Usar PAL48, las carpetas Prueba48 y Menus48 contienen pruebas intermedias. Se respeta el recorte de la vista previa sobre el fondo del circuito. La selección por cilindrada usa composición a resolución de salida y caché de miniaturas. La ficha de la moto, los iconos y las opciones de conducción se dibujan sobre la escena una vez. Se recuperaron degradados y mezcla aditiva de la interfaz. El GS principal sigue ejecutando todos los dibujos.

Desde la raíz, `python3.12 build/gfx48/check_menus.py` compara la salida de escritorio guardada. `python3.12 build/gfx48/verify.py menus nueva_revision` necesita una carpeta de resultados nueva. [Matriz HD y Ultra](build/gfx48/tested/results.csv). [Circuito 47](build/gfx48/base/PAL-Logs/desktop-1400.bmp) · [Circuito 48](build/gfx48/PAL48/PAL-Logs/desktop-1400.bmp) · [Cilindrada](build/gfx48/PAL48/PAL-Logs/desktop-1480.bmp) · [Moto](build/gfx48/PAL48/PAL-Logs/desktop-1655.bmp).

CTest 4/4. Guion ES hasta 2112 sin prueba física del mando. En 2100 se mantienen 491149150 pasos. 114/114 estados crudos y BMP GS idénticos al control 47, salida 1080p distinta en 48 casos de menús. Las 27 capturas de escritorio coinciden antes y después de la caché y 15/15 coinciden con la reproducción aislada. En parejas consecutivas son idénticas las zonas medidas de idioma, cilindrada, cabecera y nombre de la moto. Hay variaciones en los bordes de las miniaturas del circuito entre 1400 y 1401. 1440 y 2010 siguen por la vía básica en transición. Pendiente comprobar otros recorridos y separar animación de vibración residual.

[Medianas gráficas](build/gfx48/menus-ms.txt) en ms con python3.12 build/gfx48/benchmark.py, orden 47/48/48/47. Título 10,78 a 11,09. Circuito 36,62 a 37,38. Cilindrada 13,34 a 24,36 por el nuevo dibujo HD. Selector 234,25 a 231,70. Opciones 367,11 a 285,54. No hay 50 FPS estables. Próximo paso, reutilizar la composición de las capas estáticas de cilindrada y perfilar los pases 3D del selector.

## Gráficos 47 · Ultra en Windows x64

[Prueba47](build/gfx47/Prueba47/Tourist%20Trophy.exe) · [Mediciones](build/gfx47/ABBA.txt) · [Comparación](build/gfx47/compare/results.csv). Mode=Ultra y UltraSelector=1. Partida copiada desde Prueba46. El ejecutable registró 1280 líneas de muestras en el selector y 1536 en Tsukuba. CTest 4/4. Guion ES hasta 2261 sin acelerador ni prueba física del mando. En 2250 se mantienen 520829968 pasos. Coinciden con 46 las 18 capturas de escritorio y 150/150 reproducciones HD y Ultra, incluidas 48 consecutivas por modo en cinco tramos. Siguen discrepando 20 referencias históricas por modo respecto a su estado original.

Desde la raíz, `python3.12 build/gfx47/desktop.py` comprueba la salida guardada. `python3.12 build/gfx47/verify.py final control2` requiere un directorio de salida nuevo. `python3.12 build/gfx47/time.py` compara las dos versiones. El selector baja de 249,59 a 158,81 ms y Tsukuba queda en 134–158 ms gráficos. Sigue pendiente alcanzar 20 ms de ciclo completo. Próximo paso, perfilar por separado la geometría y los pases de color en cada muestra de carrera. Mantener los lotes de filas en los trabajadores, pues quitarlos cambió la captura 2248 y empeoró los tiempos.

El escalado reutiliza filas horizontales idénticas tras comparar los 640 píxeles y procesa dos píxeles verticalmente con AVX2. Se reutiliza el almacenamiento de la copia GS y se procesa una vez el prefijo GIF anterior al primer dibujo sensible a la posición. El selector usa SSE2 en copias y mezclas con alineación y estados concretos. Se mantienen los 15 pases del selector y las 9 posiciones de carrera. Sin cambios en simulación. El enlace local de gfx47/full.py usa los objetos vigentes de gfx46/core. Recompilar esos objetos si cambia la disposición de GraphicsBus.

Medianas en ms de reproducción más posprocesado, orden 46/47/47/46 con cuatro medidas por ejecución después del calentamiento. No incluyen el ciclo EE completo, los tiempos de carga ni la presentación real a 50 Hz.

| Captura Ultra | 46 | 47 | Reducción |
|---|---:|---:|---:|
| Idioma 417 | 14,40 | 12,55 | 12,9 % |
| Título 1176 | 9,83 | 7,77 | 20,9 % |
| Selector 1655 | 249,59 | 158,81 | 36,4 % |
| Tsukuba 2248 | 158,96 | 153,89 | 3,2 % |
| Tsukuba 2249 | 165,70 | 158,47 | 4,4 % |
| Tsukuba 2517 | 149,84 | 134,31 | 10,4 % |

## Prueba 46

[Ultra](build/gfx46/Prueba46/Tourist%20Trophy.exe) · [Modo HD para una sesión](build/gfx46/Prueba46/Jugar%20HD.cmd) · [Configuración](build/gfx46/Prueba46/Graphics.ini)

La prueba de escritorio 45 del usuario tenía Mode=Ultra y el registro pal-scanout.log marcó direct 0 en las ventanas de 2150 a 4550. Al probar los objetos antiguos con TT_VERIFY_GIF=1, el ejecutable rechazó las seis muestras 3D del selector y Tsukuba. El reproductor aislado sí reconocía los comandos. La caché anterior contenía unidades que incluían la implementación de GIF previa al observador de comandos. Se recompilaron las 32 unidades CORE y catálogo con las mismas cabeceras que el rasterizador y el escritorio. Sin cambios de simulación. No se aisló un único objeto responsable.

### Qué probar

F9 activa o desactiva un indicador de la ruta que realmente presenta el fotograma. Ultra 3D indica la cuadrícula de muestras de las primitivas compatibles, 1920×1280 en el selector y 1920×1536 en Tsukuba. La salida sigue a 1920×1080 con 1440×1080 activos en 4:3. PAL 2D / Video HD es normal en el título y el idioma. PAL base identifica el retorno a la presentación convencional. El registro prueba-visual.log guarda las transiciones Scanout. Se ajustó la interpolación de texturas indexadas de menús, conservando el centro de los texeles y sin leer fuera del atlas. No se certifican todos los menús, cámaras ni escenas.

Se conserva UltraSelector=1. Cambiarlo a 0 acelera el selector en Ultra. Para priorizar la fluidez de carrera abrir Jugar HD.cmd. La copia de PAL-slot1.ttmc en la carpeta nueva coincidió por SHA-256 con la original tras la prueba. Las partidas se mantienen separadas. REA confirmó PE x64 y SHA-256 6CEC1486AF12DE89223EEA36804CE0781ED51EADA6FE04AC40910977AF00968A.

### Validación

El nuevo TT_DESKTOP_FRAMES llama a la composición real de showPal con el guion de --route-test y guarda el BMP antes de presentar a Windows. Se omiten la ventana y el dibujo de los fotogramas intermedios en esta prueba. No prueba la cadencia del monitor, F9 físico ni la latencia. La comparación de escritorio con el reproductor dio 10/10 BMP iguales con verificación central y 18/18 sin TT_VERIFY_GIF, incluidos 2248–2259 consecutivos. Ambos guiones alcanzaron el mismo paso 520829968 en 2250. Sin aceleración ni mando físico. CTest 4/4. El enlazador conserva el aviso conocido de xinput.lib.

[Selector antes y después](build/gfx46/crop305.png) · [Carrera antes y después](build/gfx46/crop460.png) · [Idioma](build/gfx46/crop340.png) · [Título](build/gfx46/crop640.png). La izquierda reproduce el fallo con los objetos antiguos y la validación central habilitada. La derecha corresponde al ejecutable recompilado.

[Resultados](build/gfx46/compare/results.csv) de 48 capturas de secuencias y 27 históricas por modo. Estado crudo y BMP GS iguales en 150/150 frente al control 45. Persisten las 20 referencias históricas discrepantes, independientes de este cambio. Las 16 imágenes nuevas de idioma y título cambian en cada modo. El resto de la serie nueva coincide con el reproductor 45.

[Medianas](build/gfx46/time.txt) de seis reproducciones calientes sumando replay_ms y hd_post_ms. En HD, idioma 13,55 ms, título 7,20 ms, selector 32,11 ms y carrera 46,55–47,51 ms. En Ultra, 15,73 ms, 10,64 ms, 259,67 ms y 155,58–162,88 ms respectivamente. El sobremuestreo sigue siendo demasiado costoso para tiempo real. Prioridad siguiente, reducir rasterización repetida de las pasadas del selector y medir la presentación interactiva.

### Reproducción y limpieza

Con el entorno de VS y Ninja y sin coretest ni compilación activa, ejecutar desde build los scripts gfx46/rebuild.py y gfx46/fresh.py en una carpeta nueva cambiando las referencias gfx46/core de ambos para evitar sobrescribir los objetos. Comando de enlace usado, python3.12 gfx46/fresh.py clean play_pal_preview graphics_test ipu_test video_test pss_audio_test. Desde la raíz, ctest --test-dir build/gfx46/clean --output-on-failure y python3.12 -B build/gfx46/desktop.py. Para nuevos resultados de paquetes, python3.12 -B build/gfx46/verify.py clean otra-serie. Utiliza un único fichero temporal por tipo y conserva los fotogramas de control.

Para repetir la prueba en una copia limpia del ejecutable con Graphics.ini, definir TT_DISC, TT_LANGUAGE=es, TT_TEST_COURSE_STEPS=0, TT_TEST_BIKE_STEPS=0, TT_TEST_FLIPS=2261 y TT_DESKTOP_FRAMES=417,418,1176,1177,1655,1656,2248,2249,2250,2251,2252,2253,2254,2255,2256,2257,2258,2259 y ejecutar --route-test. No usar PAL-Logs de una sesión anterior para capturas nuevas.

Se retiraron 3966 archivos de resultados técnicos BMP, RAW y PCH por 21928756024 bytes. Inventarios en build/gfx46/cleanup.csv, cleanup-pch.csv y cleanup-bench.csv. El proyecto pasó de 50,85 GB a aproximadamente 29,7 GB. Se conservaron ISO, partidas, herramientas, código, ejecutables, registros, paquetes originales y controles principales. Algunos enlaces antiguos a imágenes temporales ya no estarán disponibles.

## Archivo de la prueba 45

[Ejecutable](build/gfx45/Prueba45/Tourist%20Trophy.exe) · [Ajustes](build/gfx45/Prueba45/Graphics.ini) · [Tiempos](build/gfx45/times45/stats.csv) · [Validación](build/gfx45/validation.txt) · [Mediciones temporales](build/gfx45/results.txt)

Abrir el ejecutable y seleccionar la ISO original. HD es el perfil inicial. Para la máxima calidad disponible cambiar Mode=HD por Mode=Ultra con el programa cerrado. UltraSelector=1 incluye el modelo del selector a 1920×1280. UltraSelector=0 mantiene el selector en HD y las carreras en Ultra. Legacy conserva la presentación anterior a la recuperación de líneas. La carpeta nueva tiene registros y guardados independientes. REA confirmó PE x64 y SHA-256 B8CAB12E2A50DF64E758CE5758F04550607FB13261F3F30159CF36AEC5D531B1.

### Qué causaba el temblequeo

La segunda fase usaba una profundidad en página 0, origen 0x700c y mezcla de salida 0x780a. La primera usaba página 80, 0x7004 y 0x7806. La 44 solo recuperaba la primera. En Tsukuba alternaban detalle completo y reconstrucción de 256 líneas. La 45 reconoce ambas por registros, comprueba los pares 2y y 2y+1 o 2y+1 y 2y+2 con límite de textura, y conserva las 512 filas de escena. HD centra la fase en el filtro vertical con ±0,25 de línea y protege el HUD en tramos de ocho píxeles. Ultra alinea las muestras 3D de la segunda fase en copias del GS. No mezcla imágenes de instantes distintos. Sin cambios de cámara, física ni tiempo de simulación.

El selector usa dos vistas de la moto sobre la página 352. HD escala sus 256 filas directamente con filtrado cúbico. Ultra conserva los desfases relativos entre vistas y centra su fase común con 15 muestras espaciales. La carrera usa nueve muestras de 640×512 para una cuadrícula de 1920×1536 en la geometría reconocida. Salida de 1920×1080 con 1440×1080 activos, F10 anamórfico. No se amplió el FOV. Las pantallas de idioma y título conservan la presentación de la 44. El título tiene fondo animado, desplazamiento de texto y tres cambios locales detectados en la zona superior que requieren más observación.

### Pruebas y límites

Guion ES sin aceleración ni mando físico, límite 2530. La captura por intervalos guarda paquetes TFR1 y estado final. Los cinco intervalos fueron 417–424, 1176–1183, 1655–1662, 2248–2259 y 2517–2528. Cada captura se reprodujo individualmente desde su estado original. PalJitter compara luminancia por regiones con desplazamientos enteros. Cada celda cuenta pares con desplazamiento vertical estimado antes y después.

| Región de Tsukuba | HD 44 → 45 | Ultra 44 → 45 |
|---|---:|---:|
| Área activa | 21 → 1 | 22 → 0 |
| HUD superior | 22 → 0 | 22 → 0 |
| Centro | 22 → 4 | 22 → 0 |
| Inferior | 22 → 0 | 22 → 0 |

En 2517–2528 la variación media absoluta de luminancia superior bajó de 5,57 a 0,22 en HD y de 7,21 a 0,08 en Ultra. El movimiento de la escena también afecta a la medida. No acredita ausencia universal de parpadeos, estabilidad subpíxel, conducción ni cadencia de la ventana del usuario.

[Comparativa de carrera](build/gfx45/crop356.png) y [selector](build/gfx45/crop307.png) con Ultra 44, HD 45 y Ultra 45 de izquierda a derecha. Las 96 salidas de la versión paralela coinciden con la comprobación secuencial de la 45. Los estados de las 96 coinciden con la 44 y con la referencia nueva. Las 27 referencias históricas siguen en 7/27 frente a sus datos adjuntos. HD cambia 21 imágenes, Ultra conserva las 27 a nivel de píxel respecto a Ultra 44. Sin prueba independiente de hardware. El enlazador avisó del símbolo DllMain importado de xinput.lib. CTest 4/4, --check y --boot-test con ambos segmentos verificados hasta 420.

### Rendimiento

El port conserva una sola ejecución de VIF y VU y repite los comandos GIF generados en copias aisladas del GS. Los hilos tienen memorias y paletas propias y escriben en planos independientes. El centro se reutiliza cuando ya está alineado. TT_VERIFY_GIF=1 vuelve a rasterizar la muestra central para comprobarla. TT_SERIAL_SAMPLES=1 permite comparar con el recorrido secuencial. Se descartó quitar las colas de dibujo internas porque empeoró los tiempos. La GPU experimental permanece desactivada.

Medianas ABBA de seis repeticiones calientes por versión y captura, suma de replay_ms y hd_post_ms. Media de esas medianas en las cuatro capturas de carrera, HD 56,48 → 49,39 ms y Ultra 215,92 → 188,82 ms. Ultra reduce los dos casos de igual calidad un 42,0 % y un 49,7 %. Los otros dos son más costosos porque antes perdían el sobremuestreo. Selector HD 37,34 → 34,88 ms. Selector Ultra 48,90 → 350,28 ms. UltraSelector=0 dio el mismo BMP que HD en 1655. Idioma HD 13,50 → 13,77 ms. No se garantiza rendimiento constante ni tiempo real. Sin medición de pantalla dividida en movimiento.

### Reproducción local

Con vcvars64, Ninja y Clang 23 disponibles, comprobar antes que no haya coretest ni compilaciones activas. Conservar los objetos originales en build. Elegir carpetas de destino nuevas.

    Push-Location build
    python3.12 gfx45/full.py nueva video_test pss_audio_test graphics_test ipu_test play_pal_preview
    Pop-Location
    ctest --test-dir build/gfx45/final --output-on-failure
    python3.12 -B build/gfx45/verify.py nueva-serie build/gfx45/nueva/frame_replay.exe
    python3.12 -B build/gfx45/check.py nueva-serie

Para capturar de nuevo, InspectCore.ps1 con --stream implícito sobre coretest instrumentado y directorio aislado, TT_RECORD_RANGES=417-424,1176-1183,1655-1662,2248-2259,2517-2528 y TT_FRAME_PATH=seq- en carpeta vacía. TT_LOCAL_STEPS=180, TT_PAD_SEQUENCE=1, TT_TEST_COURSE_STEPS=0, TT_TEST_BIKE_STEPS=0, TT_LANGUAGE=es, TT_TEST_FLIPS=2530, TT_TIMINGS=1 y TT_DISC apuntando al disco local. No usar la antigua captura de un único flip simultáneamente. Scripts validate.py y time45.py en build/gfx45 requieren cambiar sus salidas matrix y times45 antes de repetir. La serie verificada se conserva en matrix y las medidas en verified.

## Archivo de la prueba 44

## Cómo probar

Abrir [Tourist Trophy.exe](build/gfx44/Prueba44/Tourist%20Trophy.exe) y elegir la ISO PAL. Carpeta independiente con sus propios registros y partidas. No se copiaron partidas. Cerrar el juego antes de cambiar Mode en [Graphics.ini](build/gfx44/Prueba44/Graphics.ini).

- HD predeterminado recupera las dos líneas de la escena y mantiene la composición progresiva.
- Ultra añade muestreo espacial 3×3 en las escenas compatibles. Su coste actual lo hace útil para inspección.
- Legacy recupera la presentación del lote 43. No constituye una referencia de hardware.
- F10 sigue siendo expansión anamórfica. La cámara y el FOV siguen intactos. Se mantienen 4:3 activos de 1440×1080 en una salida de 1920×1080.

## Causa y corrección

El GS CPU dibuja la escena en las páginas 240–399 a 640×512, aplica iluminación y compone 640×256 en dos pasadas. La presentación previa interpolaba las líneas ausentes tras perder el detalle. Ahora se guarda una copia de la superficie antes de su reutilización y las tablas de color de los tres canales. Se reproduce la media entera y la conversión de paleta. Solo si coinciden los 24 bits de color con el resultado compuesto se usan ambas muestras originales con la paleta. En el resto, incluido el HUD, se interpola alrededor del centro del campo. Se exige coincidencia en al menos media imagen. Hubo entre 148893 y 154073 coincidencias de 163840 en 21 capturas. Una coincidencia de color accidental todavía es posible. El cambio conserva VRAM, RGB del juego y tiempo simulado. No se usan campos de instantes distintos.

Ultra repite paquetes en copias del GS y comprueba RGB y VRAM del centro contra la ejecución actual. Para las primitivas 3D reconocidas reúne 1920×1536 muestras y reduce con filtrado bilineal. No todos los efectos ni las texturas tienen esa resolución. La ruta anterior 1920×1280 sigue disponible cuando no hay superficie compatible. El HUD se desplazaba verticalmente dos veces en el primer prototipo. Se separó su fase de la geometría y se comprobó el texto de Posición y el mapa. Sin nuevos filtros anisotrópicos, cambios de sombras, física, modelos, vídeos ni cámara. GPU D3D11 experimental desactivada. No se verificó equivalencia GPU. El modo dividido usa PSMCT16 y conserva su ruta. La captura Motegi 3300 es oscura y no prueba conducción.

[Recortes de la moto](build/gfx44/crop473.png) y [HUD](build/gfx44/crop37.png) en orden 43, HD y Ultra. Capturas completas en build/gfx44/bench6. Comparación de presentación sin retocar la imagen.

## Evidencia local

Control REA PE x64 del 43 con SHA-256 C55D8B68FD6288F895E8778FB7F93A7BBE59E218C86BD63948AECC3A5774F355. Prueba44 A36D6B89E5EC3A65CB4AF931443598FF47CA41FEBA9A5B28D971A22C72D2AFB0. Compilación con Clang 23 y comandos Ninja aislados, objetos CORE y catálogo reutilizados. Sin coretest concurrente. El enlazador avisó del símbolo DllMain importado de xinput.lib. Pasaron pal_video, pss_audio, graphics_dma, ipu_setup, validación de ISO y arranque hasta flip 420. Sin mando físico, partida ni prueba de 50 Hz.

Mediana en ms de replay_ms más hd_post_ms, misma máquina, omitiendo la primera ejecución. Seis muestras por control y HD, tres por Ultra. Incluye trabajo de reproducción y preparación, sin ventana ni simulación EE. No convertir en FPS de juego.

| Captura | 43 | HD | Ultra |
|---|---:|---:|---:|
| Contrarreloj | 38,94 | 41,98 | 256,62 |
| Tsukuba | 46,52 | 45,01 | 289,43 |
| Fuji | 49,22 | 51,90 | 311,28 |
| Dividida sin sobremuestreo | 46,45 | 45,35 | 56,61 |

Los tres modos conservan BMP GS y datos crudos de 27/27 frente al 43. Legacy coincide también en los 27 BMP HD. HD cambia 21 y conserva 6. Ultra verificó el centro a 1920×1536 en 21. Las referencias TFR1 son estados finales grabados por el propio port, sin garantía de misma versión ni contraste independiente de PS2. Persisten 20 discrepancias. [Informe](build/gfx44/report6/report.csv) y [zonas RGB](build/gfx44/report6/diff.csv).

- 15 comienzan en página 160 byte 7788. Cambios RGB acotados a x 43–599 e y 24–241 de la segunda superficie. En tsu-coast el paquete 89 deja 0 y el 91 escribe 55. Compatible con diferencias del HUD. Faltan estados intermedios de referencia para asignar la causa.
- Cinco empiezan en página 80. En tres se observa el último cambio en paquete 21 y en dos no cambia el byte entre finales de paquetes. Revisar profundidad y estado inicial. TT_WATCH_BYTE toma dirección absoluta y registra cambios al final de paquetes numerados desde cero.
- Desactivar la compensación de fase previa redujo las coincidencias de siete a cinco. Se descartó. Leer la página 240 al final del flip tampoco recuperaba la escena. La captura previa a la reutilización y la paleta resultaron necesarias.

Las series históricas pal-1145 a 1149 y 1655 a 1659 dieron desplazamiento entero global 0,0 en ocho pares. En 1148 la zona superior dio +2,+2 con poca variación de luminancia. No basta para confirmar temblor. El detector muestrea regiones y busca desplazamientos de ±3 en X y ±4 en Y. No mide fase fraccional ni distingue por sí solo animación y cámara. Pendiente aplicar a secuencias consecutivas nuevas de HD y Ultra y comprobar parpadeos, líneas finas y reflejos en movimiento.

## Reproducción en PowerShell

Con los procesos de compilación y coretest cerrados, usar nombres de salida nuevos. El script local de enlace necesita el entorno vcvars64 y los objetos existentes del proyecto.

    Push-Location build
    python3.12 gfx44/make6.py nueva video_test pss_audio_test graphics_test ipu_test play_pal_preview
    Pop-Location
    ctest --test-dir build/gfx44/v6 --output-on-failure
    python3.12 -B tools/AuditPalRows.py build/gfx44/v6/frame_replay.exe build/perf43/final-matrix build/gfx44/otra-auditoria
    python3.12 -B tools/DiffPalRows.py build/gfx44/otra-auditoria
    python3.12 -B tools/PalJitter.py build/pal-1145.bmp build/pal-1146.bmp build/pal-1147.bmp build/pal-1148.bmp build/pal-1149.bmp

build/gfx44/bench.py y modes.py conservan los ensayos. Elegir otras carpetas de salida antes de repetir. La prioridad siguiente es comprobar la estabilidad temporal con las mismas entradas y perfilar las nueve pasadas de Ultra.
