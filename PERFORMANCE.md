# Rendimiento local de Tourist Trophy PAL

## 72b · estado de la rama

La comparación 70B–72 mide conducción por guion sin ventana. Tsukuba bajó de 25,95 a 25,03 FPS y Fuji pasó de 21,23 a 21,51 FPS entre la 71 y la 72. [CSV](docs/performance-72.csv). El filtro de la 72b se midió aparte. [Resultados y tareas pendientes](docs/72b.md).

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

[Recorridos](build/gfx57/comparison.csv) · [Comparación alternada](build/gfx57/paired.txt) · [Etapas](build/gfx57/stages.csv) · [Principal](build/gfx57/verified/results.csv) · [Compatible](build/gfx57/portable/results.csv)

En 2517 la lista comparte 19785 triángulos y 119 transferencias de imagen, en 2600 comparte 19176 y 123. Al alternar la ruta anterior y la compartida dentro de la 57, las medianas de doce repeticiones por modo excluyendo calentamiento y lectura de captura pasaron de 93,56 a 92,26 ms y de 92,14 a 89,62 ms. La mejora fue del 1,4 % y 2,7 %. En la escapatoria y la barrera se midió un ahorro de 1,7 % y 0,2 %. En la prueba por etapas, el procesado de paquetes en las dos rectas tarda 19,56 y 19,64 ms antes de las muestras privadas. Los recorridos comparan 27 intervalos de trabajo en pista en Tsukuba y 36 en Fuji, con 618567808 y 642691250 pasos en 2750. Las ejecuciones por separado pueden variar con la carga del equipo.

Antes de compilar comprobar que no haya coretest activo. Desde build con LLVM y Ninja x64 ejecutar `python3.12 gfx57/full.py nueva play_pal_preview graphics_test ipu_test video_test pss_audio_test`. Para la variante compatible elegir una carpeta nueva con prefijo compat. Desde la raíz ejecutar `python3.12 build/gfx57/verify.py release otra_carpeta` y `python3.12 build/gfx57/verify.py compat otra_carpeta_compatible`. Rutas como en la 56 con copias separadas de Ultra57 y partidas de Ultra56.

## Build 56 · sincronización de memoria gráfica

[Principal AVX2](build/gfx56/Ultra56/Tourist%20Trophy.exe) · [Compatible SSE4.1](build/gfx56/Ultra56/Tourist%20Trophy%20Compatible.exe) · [Mediciones](PERFORMANCE.md) · [Diseño](ARCHITECTURE.md).

Se aplaza la lectura de páginas modificadas por la GPU hasta que la CPU las necesita o se completa la muestra. Se optimizaron también escrituras de color, interpolación y carga PSMT4. Se conserva el reloj PAL y la cuadrícula Ultra. En dos escenas de recta la espera en Map baja de 4,15 a 2,89 y de 2,95 a 2,29 ms. El coste dominante sigue en las muestras privadas, 61–65 ms de 88–92 ms gráficos. Los tiempos se solapan.

Ambas variantes pasan --check, CTest 4/4 y 134/134 comparaciones con la 55 cada una. En la principal, las ráfagas con acelerador por guion dan 8,92 FPS en Tsukuba y 8,87 en Fuji frente a 8,57 y 9,17 en la 55. Coinciden los doce BMP y los pasos en 2750. Ninguno de los 108 intervalos cumple 20 ms. No hubo mando físico, vuelta completa ni equipo de gama baja real.

Desde la raíz, `python3.12 build/gfx56/compare.py`, `python3.12 build/gfx56/sync.py release` y `python3.12 build/gfx56/stages.py`. Próximo paso, compartir la decodificación de comandos GIF y preparar las primitivas una sola vez para todas las posiciones de la cuadrícula con color y Z privados. Validar primero 2517, 2600 y la ventana 2745 de Fuji, donde el trabajo medido aumentó.

[Recorridos](build/gfx56/comparison.csv) · [Sincronización](build/gfx56/sync.txt) · [Etapas](build/gfx56/stages.csv) · [Gráficos 55 y 56](build/gfx56/bench.txt) · [Control principal](build/gfx56/verified/results.csv) · [Control compatible](build/gfx56/portable/results.csv)

En sync.py se alternan TT_SYNC_EACH=1 y lecturas diferidas en la 56. Se descarta el calentamiento y se conservan doce mediciones por modo. Columnas del registro en orden, captura, envíos, lecturas y páginas para cada modo, ambas esperas en Map, ambos tiempos gráficos con filtro sin lectura de captura y porcentaje ahorrado. En 2517 el coste gráfico cambia de 94,34 a 93,43 ms. En 2600 hay cuatro envíos y tres lecturas frente a tres y tres en el control. Se envía un lote adicional pequeño al tener páginas ya pendientes y el coste pasa de 90,13 a 88,89 ms. En 2700 empeora un 1,8 % y en 2750 mejora un 6,2 %. Esta comparación aísla la estrategia de sincronización dentro de la misma versión. La comparación entre versiones alternadas está en bench.txt.

Los FPS se calculan con 1000 dividido por la media de RouteWork en 27 intervalos de Tsukuba y 36 de Fuji. Los demás intervalos incluyen parrilla o salida de pista. Los contadores en 2750 fueron 618567808 y 642691250 pasos. Las condiciones de carga pueden variar entre ejecuciones. La variante compatible se probó con dos hilos de renderizado y GPU desactivada en el mismo PC.

Antes de compilar comprobar que no haya coretest activo. En el entorno x64 de LLVM y Ninja desde build, ejecutar `python3.12 gfx56/full.py nueva play_pal_preview graphics_test ipu_test video_test pss_audio_test`. Para la compatible elegir un nombre de carpeta nuevo que comience por compat. Desde la raíz, `python3.12 build/gfx56/verify.py release otra_carpeta` y `python3.12 build/gfx56/verify.py compat otra_carpeta_compatible`. Rutas como en la 55, con copias separadas de Ultra56 y partidas de Ultra55.

## Build 55 · geometría por GPU en Ultra

[Principal AVX2](build/gfx55/Ultra55/Tourist%20Trophy.exe) · [Compatible SSE4.1](build/gfx55/Ultra55/Tourist%20Trophy%20Compatible.exe) · [Mediciones](PERFORMANCE.md) · [Diseño](ARCHITECTURE.md).

Direct3D 11 procesa lotes compatibles de geometría, texturas, niebla y profundidad de una muestra privada. GpuGrid=Auto y Geometry=Auto. No se reducen las muestras ni se altera la simulación. La mayor parte de la geometría sigue en CPU. Ambas variantes pasan 4/4 CTest, --check y 134/134 comparaciones con la 54 cada una. La compatible se probó en el mismo PC con dos hilos de rasterización y sin GPU para las capturas. No hay validación en otro ordenador.

En la principal, las ráfagas con acelerador por guion dan 8,57 FPS en pista en Tsukuba y 9,17 en Fuji frente a 8,55 y 8,82 en la 54. Sin vuelta completa ni mando físico. Ninguno de los 108 intervalos alcanzó 20 ms. Los doce BMP y los pasos del flip 2750 coinciden con la 54. Repetir con `python3.12 build/gfx55/compare.py` y `python3.12 build/gfx55/geometry.py release`. Bloqueo actual, sincronización entre lotes y rasterización repetida en CPU. Próximo paso, registrar lectores y escritores de páginas del GS para mantener color y Z en GPU hasta la primera lectura real de CPU.

[Comparación de recorridos](build/gfx55/comparison.csv) · [Prueba alternada](build/gfx55/geometry.txt) · [Principal](build/gfx55/verified/results.csv) · [Compatible](build/gfx55/portable/results.csv)

En la 55 se alternó TT_SAMPLE_GEOMETRY=0 y 1 con la composición GPU activa. Medianas de 12 repeticiones por modo excluyendo calentamiento y lectura de la captura. En las dos imágenes de recta, 2517 pasa de 97,04 a 99,56 ms y 2600 de 93,96 a 92,13 ms. En 2700 y 2750, ya fuera de pista, pasan de 78,25 a 77,66 y de 85,20 a 82,55 ms. No se demuestra una aceleración uniforme. TT_VERIFY_ROADS confirmó 27/27 comparaciones de memoria GS en tres repeticiones de las cuatro muestras de conducción. Fueron 3566, 2950, 1590 y 1782 triángulos por imagen en la muestra elegida. Los recorridos por guion conservaron los 618567808 y 642691250 pasos de Tsukuba y Fuji respectivamente.

Comprobar que no hay coretest antes de compilar. Desde build con el entorno LLVM y Ninja x64 ejecutar `python3.12 gfx55/full.py nueva play_pal_preview graphics_test ipu_test video_test pss_audio_test`. Para la variante compatible usar un directorio nuevo cuyo nombre comience por compat. Desde la raíz ejecutar `python3.12 build/gfx55/verify.py release otra_carpeta` y `python3.12 build/gfx55/verify.py compat otra_carpeta_compatible`. Rutas como en la 54, con copias separadas de Ultra55 y la misma partida de Ultra54.

## Build 54 · carrera en Ultra con composición D3D11

[Principal AVX2](build/gfx54/Ultra54/Tourist%20Trophy.exe) · [Compatible SSE4.1](build/gfx54/Ultra54/Tourist%20Trophy%20Compatible.exe) · [Pruebas](PERFORMANCE.md) · [Arquitectura](ARCHITECTURE.md).

Las dos variantes comparten Graphics.ini en Ultra, GpuGrid=Auto, UltraSelector=1 y copia de PAL-Saves de Ultra53. Se trasladaron a D3D11 la reconstrucción de filas PAL, la combinación de nueve muestras y el contraste final de carrera. La geometría continúa en CPU. Se mantiene la cadencia PAL. CTest 4/4 por variante y dos series de 134/134 comparaciones exactas con la 53 en HD y Ultra. La compatible se probó también con dos hilos de renderizado y sin GPU en el mismo PC. Falta una máquina antigua real.

Con acelerador por guion y sin mando físico, la 54 llega a 8,55 FPS de trabajo en pista en Tsukuba y 8,82 en Fuji. La 52 histórica daba 8,98 y 7,26. No se midió conducción en vivo de la 53. Las doce capturas y los pasos de la simulación coinciden con la 52. Ningún intervalo de los 108 registrados cumple los 20 ms. No se completó una vuelta ni se alcanzaron 50 FPS.

Ejecutar `python3.12 build/gfx54/compare.py` para comprobar recorridos y `python3.12 build/gfx54/paired.py release` para aislar CPU y GPU. La RTX 3060 reduce el tiempo gráfico de las dos escenas de recta entre un 4,8 % y un 4,9 % en esta última prueba. El cuello de botella sigue en rasterizar las primitivas de cada muestra. El siguiente paso es mantener color y profundidad privados en GPU y agrupar dibujos compatibles antes de sincronizar con la CPU.

### Verificación local de la 54

Los dos ejecutables PE x86_64 devuelven 0 en --check. El principal usa AVX2 y perfil LLVM de 19 escenas. La variante compatible se compila con -march=x86-64 -msse4.1 en los módulos que antes usaban -march=native. La inspección del mapa del enlace situó instrucciones AVX en msvcprt:vector_algorithms.obj. Se comprobó una bifurcación por capacidad del procesador en __std_min_element_4. Esta revisión no equivale a probar otro equipo.

[Control principal](build/gfx54/verified/results.csv) · [Control compatible](build/gfx54/portable/results.csv) · [Recorridos](build/gfx54/comparison.csv) · [Prueba alternada](build/gfx54/paired.txt) · [Dos hilos y CPU](build/gfx54/low.txt)

Cada serie compara 30 casos de menús, 96 de secuencias y 8 de carrera en HD y Ultra con la 53. Coinciden estado crudo, BMP GS y salida de 1080p. En el control compatible se usó TT_POOL=2 con TT_GRID_GPU=0. En las dos escenas de recta tardó 456,84 y 415,82 ms en reproducir los gráficos. La prueba limita los hilos del rasterizador en el mismo Ryzen 5 5600XT. No representa una GPU integrada ni otra CPU.

| Captura | CPU 54 ms | RTX 3060 y CPU 54 ms | Ahorro |
| --- | ---: | ---: | ---: |
| 2517 | 101,28 | 96,40 | 4,8 % |
| 2600 | 96,94 | 92,21 | 4,9 % |
| 2700 | 84,43 | 80,83 | 4,3 % |
| 2750 | 90,36 | 81,60 | 9,7 % |

Medianas de 12 repeticiones por modo, alternando CPU y GPU dentro de la 54. Se excluyen el calentamiento de cada proceso y la lectura de la captura. Las dos últimas imágenes ya son de la escapatoria y la barrera. Los resultados fluctúan con la carga. En la serie corta [por etapas](build/gfx54/stages.csv) la GPU tardó más en 2517 y menos en 2600. En la [comparación alternada con la 53](build/gfx54/bench.txt) la 54 redujo el tiempo entre 8,3 % y 18 % en las dos escenas de recta y aumentó un 9,7 % en la barrera. No extrapolar estos cambios a FPS de conducción.

Los FPS de ruta son 1000 dividido por la media de RouteWork en milisegundos. La auditoría renderiza ráfagas de diez imágenes y mide los nueve intervalos de trabajo. Se agregan 27 intervalos de la recta de Tsukuba y 36 de Fuji. Se verificaron 618567808 y 642691250 pasos respectivamente en 2750. La presentación continua, los tirones de inicialización y la latencia física quedan sin medir.

Para repetir desde la raíz, usar `python3.12 build/gfx54/verify.py release otra_carpeta`, `python3.12 build/gfx54/verify.py compat otra_carpeta_compatible`, `python3.12 build/gfx54/low.py` y `python3.12 build/gfx54/stages.py`. Para compilar desde build en el entorno de LLVM y Ninja x64, comprobar que no haya coretest activo y ejecutar `python3.12 gfx54/full.py nueva play_pal_preview graphics_test ipu_test video_test pss_audio_test`. Para la variante compatible elegir un nombre de carpeta nuevo que comience por compat. Las rutas por guion son las de la 52 con copias separadas de Ultra54. No sobrescribir los registros de control.

## Build 53 · revisión del renderizado de Ultra

[Ejecutable local](build/gfx53/Ultra53/Tourist%20Trophy.exe) · [Auditoría](ARCHITECTURE.md) · [Mediciones por fase](build/gfx53/stages.csv) · [Comparación con la 52](build/gfx53/verified/results.csv)

La 53 es una build de investigación. Mantiene el reloj PAL y todas las muestras. La salida por defecto usa CPU. Se corrige el uso de Direct3D experimental en Ultra, que antes eliminaba el paralelismo de las muestras y deshabilitaba cálculos PAL. Las muestras privadas ahora se ejecutan en paralelo en CPU. Solo se puede enviar a GPU geometría compatible del estado principal. Se enmascaran también las lecturas inactivas de PSMT4. REA confirma PE x86_64 con SHA-256 E7EF6C2FFFC23234F1B6CF5BFC4483AA6974243A8909DBC58825923775F3E4B2.

Se añadieron medidas opcionales TT_GRID_TIMINGS. La columna render_post_ms suma paquetes, resolución de la escena y filtro final. Excluye la preparación de la captura en frame_replay, que añade unos 16 ms en la recta. No incluye toda la ejecución EE, audio, entrada ni entrega de la ventana. Este ensayo usa las capturas guardadas de conducción de Tsukuba. Se detuvo el nuevo control en vivo de Fuji a petición del usuario antes de alcanzar la pista. No se asignan FPS de conducción a la 53.

| Flip | Paquetes CPU ms | Muestras adicionales ms | CPU con filtro ms | GPU con lotes y filtro ms | Lotes GPU |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2517 | 20,51 | 70,76 | 98,12 | 111,77 | 6 |
| 2600 | 20,14 | 66,49 | 92,87 | 110,77 | 23 |
| 2700 | 16,66 | 55,61 | 77,79 | 96,01 | 19 |
| 2750 | 17,38 | 64,09 | 88,46 | 113,58 | 19 |

Medianas de cinco ejecuciones después de una de calentamiento. Las dos últimas imágenes son de la escapatoria y la barrera. Las salidas de las dos configuraciones experimentales coinciden con la de CPU en las cuatro capturas. TT_GPU por sí solo envió cero o un lote según el fotograma. La columna GPU corresponde a chain-ultra con lotes, regiones y transferencias dispersas activados. En la 52 fallaba la comparación de 2517 y las dos primeras repeticiones gráficas con GPU incluyendo la lectura y el filtro tardaban 286,27 y 337,96 ms de mediana. En la 53 son 130,68 y 127,87 ms con ese mismo criterio. Las sesiones no se alternaron entre versiones. La GPU continúa por detrás de la CPU en las dos imágenes de recta.

Desde la raíz, `python3.12 build/gfx53/stages.py`, `python3.12 build/gfx53/verify.py release otra_carpeta_nueva` y `ctest --test-dir build/gfx53/release --output-on-failure`. Desde build con LLVM y Ninja x64, sin coretest activo, `python3.12 gfx53/full.py otra_build play_pal_preview graphics_test ipu_test video_test pss_audio_test`. No usar la 53 como prueba de jugabilidad. El bloqueo sigue siendo el trabajo de las muestras privadas y la sincronización de memoria de GS. El siguiente paso se detalla en ARCHITECTURE.md.

CTest 4/4, --check devuelve 0 y 134/134 casos HD y Ultra idénticos a la 52. En [comparación alternada CPU](build/gfx53/bench.txt) con `python3.12 build/gfx53/bench.py release`, la 53 tarda entre 0,1 % y 1,8 % más que la 52. No se demuestra una mejora del modo predeterminado.

## Build 52 · rendimiento de carrera en Ultra

[Ejecutable](build/gfx52/Ultra52/Tourist%20Trophy.exe) · [Mediciones](build/gfx52/comparison.csv) · [Control visual](build/gfx52/verified/results.csv) · [Desglose gráfico](build/gfx52/split.csv)

La versión independiente conserva la configuración y una copia de PAL-Saves de Ultra51. Se ejecuta en Windows x64, Ryzen 5 5600XT y RTX 3060. Mode=Ultra, UltraSelector=1, sin cambios de cadencia PAL ni reducción de las nueve muestras de carrera. REA confirmó PE x86_64 y SHA-256 B91AA10029C576CDD1C21D4E3D1FA1F03F601BE4E8E25FDB025676A0D6AA3C1F.

### Cambios y comprobación

El perfil de una muestra privada en 2517 identificó trabajo repetido en las pasadas GS de niebla, transparencia y texturas pequeñas. En src/triangle.cpp se especializan la mezcla de blanco por alfa de destino y las copias UV fijas de 32 bits y PSMT4 con modulación neutra. Se conserva el orden de lectura y escritura. En src/gs_fog_span.inc se vectorizan los finales de fila con máscara de cobertura y los índices de paleta de cuatro bits. Los cuatro píxeles RGBA usan 16 palabras para niebla y mezcla con desplazamiento aritmético. Siguen las divisiones originales en doble precisión para las coordenadas. LLVM PGO entrenado sobre 19 escenas.

CTest 4/4. Comparación de la 51 con la 52 en HD y Ultra, 134/134 exactas en estado crudo, BMP GS y salida de 1080p. Incluye 30 casos de menús, 96 de secuencias y 8 de carrera. Se comprueba equivalencia, por lo que un defecto previo idéntico en ambas versiones no se detectaría.

### Rendimiento medido

La repetición gráfica alternada 51/52/52/51 descarta la primera ejecución de cada tanda y mide la mediana de las seis restantes por versión. En 2517 pasa de 155,16 a 129,88 ms y en 2600 de 139,88 a 124,69 ms. En la escapatoria y la barrera, 2700 y 2750, el ahorro es del 5,0 % y 9,2 %. Esta prueba aislada lee una captura y no mide la conducción completa.

En cada ruta se toman seis ventanas de nueve intervalos de trabajo. Los FPS equivalentes son 1000 dividido por la media de RouteWork en milisegundos. Para conducción en pista se agregan los 27 intervalos de 2440, 2517 y 2600 en Tsukuba y los 36 de 2485, 2562, 2645 y 2745 en Fuji Speedway 2005. Se usa aceleración por guion, sin mando físico ni vuelta completa. Las ejecuciones por separado están sujetas a variaciones de carga y temperatura.

La 52 alcanza 8,98 FPS en Tsukuba frente a 7,48 en la 51 y 7,26 en Fuji frente a 8,62. Se conservan las doce capturas exactas y los contadores de pasos en el flip 2750. Ninguno de los 108 intervalos llega a 20 ms. La caída en Fuji queda sin diagnóstico concluyente. Se detuvo el control adicional en Control51 antes de llegar al circuito. No utilizar ese directorio como referencia completa.

### Repetición local

Desde la raíz se pueden ejecutar `python3.12 build/gfx52/compare.py`, `python3.12 build/gfx52/bench.py release`, `python3.12 build/gfx52/split.py` y `python3.12 build/gfx52/verify.py release otra_carpeta_nueva`. Para recompilar en el entorno x64 con Ninja y LLVM desde build, comprobar antes que no hay coretest activo y ejecutar `python3.12 gfx52/full.py otra_build play_pal_preview graphics_test ipu_test video_test pss_audio_test`. Se reutilizan los objetos del núcleo de gfx46 y el perfil local gfx52/scene.profdata.

Para repetir la prueba por guion desde la raíz, usar una copia independiente de Ultra52 en build/gfx52/CopiaUltra52. El siguiente comando de PowerShell ejecuta Tsukuba.

```powershell
$env:TT_TEST_THROTTLE='1'
$env:TT_DESKTOP_BURST='10'
$env:TT_DISC=(Get-Item -LiteralPath 'Tourist Trophy TRRS.iso').FullName
$env:TT_TEST_FLIPS='2765'
$env:TT_DESKTOP_FRAMES='2250,2440,2517,2600,2700,2750'
$env:TT_LANGUAGE='es'
$env:TT_TEST_COURSE_STEPS='0'
$env:TT_TEST_BIKE_STEPS='0'
$env:TT_TEST_STEER_AT='2496'
$d=(Get-Item -LiteralPath build/gfx52/CopiaUltra52).FullName
$p=Start-Process -FilePath "$d/Tourist Trophy.exe" -ArgumentList '--route-test' -WindowStyle Hidden -Wait -PassThru
 $p.ExitCode
Get-Content -LiteralPath "$d/PAL-Logs/desktop-boot.log" -Last 3
```

Para Fuji usar TT_TEST_COURSE_STEPS=1, TT_TEST_FLIPS=2756 y TT_DESKTOP_FRAMES=2110,2295,2485,2562,2645,2745 en otra copia. Hay que conservar los registros y BMP de ambas pruebas para compare.py.

## Build 51 · conducción en Ultra

[Ejecutable local](build/gfx51/Ultra51/Tourist%20Trophy.exe) · [HD por sesión](build/gfx51/Ultra51/Jugar%20HD.cmd) · [Comparaciones](build/gfx51/verified/results.csv). Directorio independiente con PAL-Saves de Ultra50, Mode=Ultra y UltraSelector=1. Ryzen 5 5600XT. Sigue sin alcanzar los 20 ms por imagen que exige PAL a 50 FPS.

Se vectorizaron más combinaciones de niebla con paleta PSMT8, profundidad y composición de 24 bits. Hay rutas específicas para el HUD PSMT4 y para iluminación con páginas de textura disjuntas. Cada hilo de las muestras privadas procesa sus filas directamente. Se mantienen los cálculos del juego, el reloj PAL y la cuadrícula de muestras. Perfil LLVM scene3.profdata de 19 capturas. CTest 4/4. Comparación HD y Ultra con la 50 idéntica en datos crudos, BMP GS y salida 1080p en 134/134 casos (30 de menú, 96 de secuencias y 8 de conducción). Esto no descarta defectos visuales ya presentes en la 50.

### Tsukuba con acelerador por guion

Seis BMP de escritorio idénticos entre BASE (50) y Ultra51, con 618567808 pasos en el flip 2750. Nueve intervalos RouteWork por tramo. Los FPS son 1000 dividido por la media del trabajo registrado en milisegundos, sin medir la pantalla física.

| Flip de partida | FPS 50 | FPS 51 | Mediana 51 en ms | Máximo 51 en ms |
| --- | ---: | ---: | ---: | ---: |
| 2250 | 5,91 | 6,89 | 146,25 | 151,54 |
| 2440 | 5,01 | 7,88 | 126,48 | 130,68 |
| 2517 | 6,12 | 7,02 | 137,13 | 201,25 |
| 2600 | 6,22 | 7,60 | 131,45 | 141,95 |
| 2700 | 6,32 | 9,16 | 108,36 | 113,55 |
| 2750 | 4,23 | 8,49 | 116,68 | 129,66 |

El velocímetro pasa de 100 a 113 km/h entre 2440 y 2600. En 2700 ya va por la escapatoria y en 2750 llega a la barrera. Ninguno de los 54 intervalos cumple 20 ms. Los recorridos se ejecutaron por separado y pueden variar con la carga del equipo. En la repetición gráfica alternada 50/51/51/50 con calentamiento, la mediana de 2517 pasa de 139,15 a 127,64 ms y la de 2600 de 133,53 a 119,70 ms. Fuera de pista pasan de 114,21 a 95,67 y de 138,32 a 96,75 ms. No extrapolar esos últimos ahorros a la recta.

### Fuji Speedway 2005

Fuji51 usa el mismo ejecutable y un paso en el selector de pista. El guion pasa de 104 a 121 km/h entre 2485 y 2745. Las cuatro ráfagas desde 2485, 2562, 2645 y 2745 dan 8,51, 8,48, 8,76 y 8,75 FPS respectivamente. Ningún intervalo de los 54 medidos, incluidos menú de parrilla y salida, cabe en 20 ms. No hubo control físico ni vuelta completa en ninguna de las dos pruebas.

### Reproducción y bloqueo

Desde la raíz, `python3.12 build/gfx51/route.py` analiza los registros guardados. `python3.12 build/gfx51/bench.py release` mide las cuatro escenas y `python3.12 build/gfx51/verify.py release otra_carpeta_nueva` repite las comparaciones. Para compilar desde build con el entorno x64 y sin coretest activo usar `python3.12 gfx51/full.py otra_build play_pal_preview graphics_test ipu_test video_test pss_audio_test`. Para la ruta de Tsukuba se usó este comando desde la raíz, con una copia separada de la carpeta para evitar sobrescribir las pruebas originales.

```powershell
$env:TT_TEST_THROTTLE='1';
$env:TT_DESKTOP_BURST='10';
$env:TT_DISC=(Get-Item -LiteralPath 'Tourist Trophy TRRS.iso').FullName;
$env:TT_TEST_FLIPS='2765';
$env:TT_DESKTOP_FRAMES='2250,2440,2517,2600,2700,2750';
$env:TT_LANGUAGE='es';
$env:TT_TEST_COURSE_STEPS='0';
$env:TT_TEST_BIKE_STEPS='0';
$env:TT_TEST_STEER_AT='2496';
$d=(Get-Item -LiteralPath build/gfx51/CopiaUltra51).FullName;
$p=Start-Process -FilePath "$d/Tourist Trophy.exe" -ArgumentList '--route-test' -WindowStyle Hidden -Wait -PassThru;
 $p.ExitCode;
Get-Content -LiteralPath "$d/PAL-Logs/desktop-boot.log" -Last 3
```

Para Fuji usar TT_TEST_COURSE_STEPS=1, TT_TEST_FLIPS=2756 y TT_DESKTOP_FRAMES=2110,2295,2485,2562,2645,2745. El coste gráfico aislado en Tsukuba supera por sí solo el presupuesto completo. Próximo paso antes de ampliar el port, medir el trabajo común de las nueve muestras de carrera en frame_capture.cpp y compartir la preparación de comandos GS sin compartir profundidad ni mezclas entre muestras. Exigir equivalencia cruda y de salida en los mismos fotogramas.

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

## Menús 48

[Informe](GRAPHICS.md). [Medianas gráficas](build/gfx48/menus-ms.txt) en ms con python3.12 build/gfx48/benchmark.py, orden 47/48/48/47. Título 10,78 a 11,09. Circuito 36,62 a 37,38. Cilindrada 13,34 a 24,36 por el nuevo dibujo HD. Selector 234,25 a 231,70. Opciones 367,11 a 285,54. No hay 50 FPS estables. Próximo paso, reutilizar la composición de las capas estáticas de cilindrada y perfilar los pases 3D del selector.

## Ultra 47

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

## Lote 43 · validación local

Ejecutable final en `build/perf43/Prueba43/Tourist Trophy.exe`, SHA-256 C55D8B68FD6288F895E8778FB7F93A7BBE59E218C86BD63948AECC3A5774F355. La carpeta Lote43 contiene una prueba intermedia. El 42 sigue intacto. ABBA de paquetes en ms del 42 al 43, selector 25,79 → 13,56, contrarreloj 22,68 → 20,38, Motegi 14,20 → 11,91, dividida 18,84 → 17,63. Apertura 905 sube 0,016 ms. La primera imagen del selector baja de 40,76 a 35,95 ms. Sin medida interactiva del 43 ni prueba de 50 Hz sostenidos.

Pasaron 4/4 CTest, 4096 dibujos sintéticos, --check y --boot-test. En el flip 400 coincide el estado volcado de 40 425 777 bytes con el control 42. Las 27 capturas coinciden entre versiones en BMP y datos crudos, 7/27 cumplen la referencia RGB y VRAM. Persisten 20 fallos históricos. GPU experimental desactivada por defecto. No se probaron conducción, guardado ni latencia física. Detalle en PERFORMANCE.md.

En la última manual del 42 hubo 40,725 ms/flip de 4650 a 5900. El pico 3800–3850 alcanzó 67,18 ms/flip y 1,483 millones de pasos por flip. No atribuir todo el tiempo fuera del VIF al EE. El 43 deja muestras de PC en pal-pc.log por ventana de 50 flips. Son frecuencias de paso. TT_NO_PC_SAMPLES=1 las desactiva y TT_TRACE_RPC=1 recupera el detalle de argumentos. Próximo paso, cruzar muestras y tiempos de la siguiente ejecución en la misma escena antes de elegir unidades de recompilación. El arranque por sí solo no acredita una ruta de carrera.

Comandos desde la raíz con un directorio de resultados nuevo

    python3.12 -B tools/PalWindows43.py build/perf43/Prueba43/PAL-Logs build/perf43/manual43.csv
    python3.12 -B tools/BenchPal41.py build/perf43/frame_replay.exe build/frame_replay.exe build/perf43/repeticion build/contra-baseline.bin build/motegi3300.bin build/split-2820.bin build/hd-source-1180.bin build/hd-opening905.bin build/hd-opening1030.bin build/hd-opening1340.bin --warmup 2 --samples 18
    python3.12 -B tools/ComparePalFrames.py build/perf43/frame_replay.exe build/frame_replay.exe build build/perf43/repeticion-raw --raw

El primer comando necesita la sesión interactiva. El último devuelve 2 por fallos de referencia y 1 ante divergencias entre versiones. Se reutilizaron los objetos generados con build/perf43/relink.py desde build. Cambiar el directorio release al repetir el enlace.

### Medición y decisiones del 43

Resultados de build/perf43/abrelease. Dos procesos por versión, orden ABBA, dos calentamientos por proceso y 36 muestras útiles por versión y escena. Tiempo de pared en packet_ms, sin lecturas del fichero, salida BMP ni post HD. Los percentiles son de repeticiones de una captura. La carga externa es una estimación por proceso. Los tiempos de CPU acumulados incluyen los hilos y las operaciones de fichero de todo el proceso.

| Captura | Mediana A → B ms | p95 A → B ms | p99 A → B ms | Carga externa A → B % |
|---|---:|---:|---:|---:|
| Selector | 25,79 → 13,56 | 26,32 → 14,34 | 27,22 → 14,46 | 15,4 → 15,3 |
| Contrarreloj | 22,68 → 20,38 | 23,84 → 21,99 | 27,71 → 22,11 | 18,4 → 18,9 |
| Motegi | 14,20 → 11,91 | 15,33 → 13,12 | 15,46 → 14,52 | 21,8 → 17,1 |
| Dividida | 18,84 → 17,63 | 19,72 → 18,57 | 26,14 → 18,73 | 18,6 → 14,5 |
| Apertura 905 | 1,711 → 1,727 | 1,99 → 1,95 | 2,19 → 2,07 | 15,8 → 14,9 |
| Apertura 1030 | 1,770 → 1,710 | 1,97 → 1,97 | 1,98 → 2,04 | 17,8 → 17,2 |
| Apertura 1340 | 1,723 → 1,702 | 1,91 → 1,93 | 1,94 → 1,94 | 24,2 → 25,8 |

Hay menos carga externa en B en Motegi y dividida. El uso de CPU del proceso subió en ambas, de 1898 a 2211 y de 2656 a 2797 ms respectivamente. En selector bajó de 2508 a 1281 ms y el pico de memoria pasó de 82,5 a 102,8 MiB. Véanse runs.csv, summary.csv y samples.csv para valores individuales, mínimos, máximos, desviaciones y postprocesado. En cold/samples.csv, seis ABBA y 12 procesos nuevos por versión, mediana de la iteración 0 de apertura 905 de 6,721 a 6,772 ms. La mejora del selector con caché fría fue del 11,8 %. Las secuencias animadas pueden reutilizar menos datos.

- Selector HD con recorte por semiplanos enteros y caché de dos vías por tamaño. Guarda intervalos cubiertos, mantiene tinte y mezcla por dibujo, valida bytes de textura y CLUT. Comparte traslaciones enteras solo en rectángulos interiores. La primera variante no admitía 222 × 204. miss.log reveló 28 dibujos de ese tamaño por repetición. Se retiró el ensayo de escalado vertical AVX2 de vertical6.hpp por las distintas opciones de compilación entre unidades.
- Bandas de ocho líneas independientes, ordenadas por número de tareas con las largas primero en el pool. Respeta el orden dentro de cada banda. En ab2 hubo picos bajo carga. En ab4 se aisló la copia UV AVX2 con dos divisiones en doble, lecturas y escrituras secuenciales incluso con solapamiento. Vídeo por pares de filas en la textura y de píxeles en copias opacas. Se mantienen reloj, escala, audio, rutinas y controles de error.
- D3D11 disperso mantiene como entrada las páginas Z de solo lectura y evita su retorno. En la última repetición de contrarreloj de gframe_replay.log y guv.log los 16 pases de carreteras bajaron de 758 a 696 páginas descargadas y de 112 a 105 regiones. Map acumuló 8,80 → 8,32 ms incluyendo trabajo GPU. Shaders 6,06 → 5,58 ms, tiempos solapados. El prototipo aún dio 29,23 ms de paquetes en esa repetición. En gpu-matrix/gpu.csv, 483 pases sobre 23 de 27 capturas sin fallos y 27 resultados idénticos a CPU. Mantener experimental.
- En manual42 hubo 8206 líneas Module RPC. El escritorio conserva los primeros envíos y deja el resto del detalle bajo demanda. Perfil de PC con intervalo variable medio de 4096 transiciones. En arranque se repiten 47c964, 47c8e8, 460530 y 4605d8. No se cambió la optimización del catálogo basándose en esa muestra. Control y prueba final llegaron a 54 870 059 pasos, 672 991 aciertos de catálogo, 297 campos de vídeo reportados por el test, 53 IRQ y 295 informes de mando. SHA-256 de pal-profile-state.bin 69899FAFCD5E26E4FB8A0FB8079F7FBB9003C616A8F6641CD837FA532F758524.
- manual42.csv alinea ventanas aproximadas. 2300–2750 tuvo 28,54 ms/flip y 21,60 de VIF inclusivo. 3800–3850 tuvo 2,94 de VIF y 6,12 de pacing y bombeo. 4400–4450 tuvo 68,44 ms/flip y 25,26 de VIF. De 4650 a 5900, VIF 26,86, composición 1,72 y filtro 0,68 ms/flip. El último intervalo de presentación registró 29,59 imágenes cambiadas/s y cero descartes. Falta instrumentar el coste exclusivo del EE, VU, servicios y esperas durante una sesión equivalente. No sumar hijos a tiempos inclusivos.


## Diagnóstico posterior al lote 42 · sin cambios del juego

Sigue vigente build/perf42/Lote42/Tourist Trophy.exe. No hay sesión de carrera del 42 en PAL-Logs. En la última manual del 41, de 2300 a 4150, hubo 44,93 ms/flip y 31,62 ms de VIF inclusivo. En la ventana de 1550 a 1600 hubo 68,74 ms/flip y solo 7,40 ms de VIF. En capturas del 42 el principal coste sostenido fue el dibujo por bandas y el selector mostró 9,91 ms en 48 dibujos de 8 bits sin caché. Diagnóstico local en build/perf42/diagnostico. Ver PERFORMANCE.md. No se modificaron fuentes de producción ni el ejecutable, no se midieron FPS interactivos nuevos.

### Dónde hay más margen

**Sesión interactiva del 41.** Se tomó la última serie por flip de manual41, separando el arranque viejo. manual.csv cruza cambios de pal-timing con la fila de pal-scanout del final y el grupo de pal-vif etiquetado por el inicio. La correspondencia por ventanas es aproximada. El tramo 2300–4150 cubre 37 ventanas de 50 flips, 83,125 s en total. Las medias de ventana oscilan entre 41,56 y 49,08 ms/flip. No equivalen a percentiles de fotogramas individuales.

| Componente | Media ms/flip |
|---|---:|
| VIF inclusivo, incluye dibujo y puede incluir subidas | 31,62 |
| Resto del tiempo fuera de la presentación | 11,01 |
| Composición y filtro HD | 2,21 |
| Ritmo y bombeo de eventos | 0,10 |
| Entrega al presentador | 0,006 |

No hay descartes en las 40 últimas muestras del presentador. La entrega mide el productor, no todo el trabajo de GDI, monitor o GPU. Con el resto constante, reducir a la mitad el VIF inclusivo del 41 dejaría 29,12 ms por flip. Para llegar a 20 ms solo por esa vía tendría que bajar a unos 6,68 ms. Es una cuenta de sensibilidad del 41, sin predicción para el 42 ni equivalencia asumida entre flip y campo PAL.

**Tirones.** En 1550–1600 hubo 1,39 millones de pasos por flip, 68,74 ms totales y 55,98 ms fuera de presentación y VIF. En 2200–2300 hubo 0,99 millones y 57,81 ms totales. En 2300–4150 la media fue 176.598 pasos/flip. La correlación de Pearson entre pasos y tiempo exterior descontado VIF es 0,93 en las 37 ventanas. Entre VIF y tiempo total es 0,94. Pueden covariar por complejidad de escena. Medir EE, kernel, DMA, RPC y disco sin solaparlos antes de atribuir todo el residuo al recompilador. No hay evidencia para recompilar masivamente el catálogo a O3.

**Capturas del 42.** Pruebas independientes en diagnóstico, con dos calentamientos y doce muestras por captura, sin conducción. Se verificó rgb_equal y vram_equal en las 14 iteraciones de cada escena. Los perfiles con temporizadores por vértice y triángulo tienen sobrecoste. Se usó coarse.exe sin esos dos temporizadores para fases y detail.exe para subdividir el selector. Medianas de tiempo de pared del productor. Los costes propios restan ámbitos hijos. No sumar medianas inclusivas a componentes ni a las cifras del 41.

| Captura | Paquetes | Bandas | Dibujo inmediato | VU1 MSCAL propio | VIF1 propio | Post HD |
|---|---:|---:|---:|---:|---:|---:|
| Contra | 21,79 | 9,50 | 4,25 | 1,76 | 0,57 | 2,66 |
| Motegi | 12,98 | 7,03 | 2,64 | 1,23 | 0,38 | 2,50 |
| Split | 17,73 | 10,60 | <0,18 | 2,13 | 0,71 | 3,23 |

**Prioridades de investigación**

1. Carrera. Bandas y dibujo inmediato juntos son el mayor coste. Reducir ambos a la mitad supondría aproximadamente 6,9 ms en contra y 4,8 ms en Motegi, manteniendo fijas las demás fases. Analizar antes los estados dominantes y la cola más larga. Las 43, 33 y 89 barreras por captura ocupan con su trabajo 9,49, 7,02 y 10,58 ms. La suma de la duración máxima por lote es 7,33, 5,46 y 8,27 ms. La suma de las medias por lote es 4,91, 4,01 y 5,07 ms. La diferencia sugiere desequilibrio y arranque escalonado. No es tiempo de espera puro ni ahorro garantizado. En split hay 40 lotes de hasta 16 trabajos con 3,42 ms incluyendo el dibujo. No repetir sin más la variante de 64 colas.
2. Selector. En detail.exe, 19,36 de 26,13 ms de paquetes son del selector HD. 48 dibujos PSMT8 sin entrada en la ruta de caché consumen 9,91 ms. La caché actual requiere uMax >= 256 para ese formato, además de límites superiores. Otros 44 dibujos fuera de caché consumen 3,04 ms, dos planos 2,10 ms. El registro uncached4 agrupa todo formato distinto de 19, no demuestra que todos sean PSMT4. Priorizar reutilización validada de texturas, geometría y paleta y evitar barrer píxeles exteriores al triángulo. Confirmar con varias imágenes distintas. El fondo solo costó 0,50 ms aquí.
3. Tirones de transición. Muestrear PC y tiempo de servicios en las ventanas indicadas, discriminar pasos de espera y CPU de juego. Aislar antes de PGO.
4. GPU. La vía experimental del lote 41 aún consumía 10,90 ms de Map en contra y 10,69 en Motegi. Solo merece otro ensayo si reduce sincronizaciones con residencia entre pases y lectura diferida hasta consumidor real. Son medidas antiguas y no directamente comparables con el 42. No hay prueba de saturación de GPU.
5. Presentación y vídeo. El post y la entrega no explican el déficit global. En split el replay incluye unos 22 ms ajenos a la región de paquetes, entre ellos la lectura TFR1. No atribuirlos al juego.

Datos en diagnostico/manual.csv, fases.csv, detalle.csv y registros *-low.log y *-detail.log. Las líneas lanes contienen número de lotes, tiempo transcurrido, suma de medias, suma de máximos, número y coste de lotes pequeños y coste de la clave 0x6f0. Tiempos de esas líneas en ns. Las copias instrumentadas están aisladas en el directorio de diagnóstico. No se altera la build entregada.
## Lote 42 · AVX2, superficies GS y vídeo HD

Ejecutable local build/perf42/Lote42/Tourist Trophy.exe. SHA-256 B7E87C83F88A1A5B73798EA237FB42B666AE162965A6E9214436419CFC2A5E4C. El lote 41 y las variantes intermedias se conservan. Se mantiene la temporización PAL, salida 1920×1080, audio y ruta CPU. El último registro manual del 41 llega al flip 4150, con 22,49 y 23,43 imágenes cambiadas/s y cero descartes en las dos últimas ventanas. No hay medición interactiva del 42.

ABBA final en build/perf42/abba42, 24 muestras calientes por versión y escena. Tiempo de paquetes sin lectura TFR1 ni post HD. Contra 26,00 a 20,43 ms, Motegi 16,98 a 12,50, split 23,56 a 17,93, selector 26,78 a 23,91, apertura 905 de 2,59 a 1,28. Son costes parciales. 27/27 BMP y volcados gráficos idénticos entre versiones, siete referencias completas y veinte fallos históricos. 4096 triángulos de prueba coinciden. CTest 4/4, --check y --boot-test correctos, 297 campos, 53 IRQ y 295 informes. Estado del flip 400 idéntico al control 41 repetido. Sin prueba de conducción, progresión, guardado ni latencia física en la nueva build.

### Mediciones del lote 42

En manual41 se guardó una copia de la sesión del usuario. Entre los flips 2900 y 2950 transcurrieron 2375 ms. Entre 4100 y 4150, 2125 ms para 50 flips con 1554 ms inclusivos de VIF, 36 ms de subidas que pueden solaparse con VIF, 1,61 ms de composición por flip y 0,56 ms de filtro. Hubo actividad XInput. No se infiere velocidad de simulación de las imágenes cambiadas.

En el replay de control se recompiló el rasterizador guardado al inicio con el mismo lector instrumentado del lote 42. Cada proceso ejecutó dos calentamientos y doce muestras. A es el control 41 y B el 42. Medianas y p95 en ms. La columna paquetes incluye validación del sufijo IRQ y ejecución hasta la barrera. Excluye la lectura de la captura y el post. La columna total reproduce replay_ms + hd_post_ms y sí incluye lectura TFR1 durante el replay. Ambas excluyen escritura BMP. No sumar las columnas. La carga externa es una estimación a partir de tiempos de proceso y sistema. Las tasas de aceleración del lote 41 con CPU saturada no son directamente comparables.

| Captura | Paquetes A | B | A/B | p95 A | p95 B | Total A | B | CPU externa |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| contra-baseline | 26,00 | 20,43 | 1,27 | 27,71 | 22,28 | 39,58 | 33,75 | 12.2–23.9 % |
| motegi3300 | 16,98 | 12,50 | 1,36 | 17,94 | 14,37 | 25,20 | 20,94 | 12.5–13.3 % |
| split-2820 | 23,56 | 17,93 | 1,31 | 24,99 | 19,73 | 48,97 | 43,74 | 8.2–18.6 % |
| hd-source-1180 | 26,78 | 23,91 | 1,12 | 27,15 | 24,62 | 29,26 | 26,29 | 10.7–13.3 % |
| hd-opening905 | 2,59 | 1,28 | 2,03 | 2,94 | 1,74 | 4,67 | 2,71 | 9.1–19.2 % |
| hd-opening1030 | 2,51 | 1,29 | 1,94 | 2,95 | 1,85 | 4,64 | 2,77 | 6.7–9.7 % |
| hd-opening1340 | 2,69 | 1,57 | 1,72 | 3,07 | 1,85 | 4,93 | 3,04 | 9.3–16.1 % |

### Cambios y experimentos

- src/gs_fog_span.inc procesa cuatro fragmentos vecinos con AVX2 y divisiones en doble precisión en lotes sin alias de escritura. Se conservan las pruebas de Z24, la mezcla y el orden de los dibujos. TT_SCALAR_SPANS=1 permite contrastar la ruta anterior. tools/TestPalFog42.cpp compara 4096 dibujos de niebla con coordenadas, colores, máscaras, Z y texturas variadas. Registro fogcheck.log.
- src/triangle.cpp especializa copias con UV, relleno de 16 bits, mezcla con factor fijo y capas indexadas. TT_GENERIC_SPANS=1 permite desactivarlas. En index/summary.csv la especialización de capas bajó el selector de 29,61 a 26,25 ms.
- src/selector_hd.hpp mantiene el resultado de vídeo por página y solo materializa la superficie de 1440 columnas si hay superposición. El filtro recibe el búfer 1080p sin dos copias. Cambiar entre imágenes idénticas en replay puede beneficiar a la caché. Un vídeo en movimiento requiere volver a filtrar los fotogramas distintos.
- Se descartaron seis participantes, espera activa breve y el consumidor asíncrono con su propio planificador. El último empeoró split de 45,65 a 64,55 ms. No se activó GPU experimental.
- matrixFinal/summary.csv compara los BMP, RGB, VRAM completa con profundidad y texturas, registros GS y memorias vu0 y vu1. Los volcados antiguos del flip 400 variaron en pocos bytes de RAM con XInput conectado. En la repetición control41hd y Lote42 los 40.425.777 bytes coinciden, SHA-256 9C0EBD9BDBA45C8B09A93B891DFFAC90C5ACB26A9F61F381CACD8DB348A2C22B. Comprobar ctestFinal.log y Lote42/boot.txt.

El informe PERFORMANCE.md separa tiempos de paquetes, lectura y postprocesado. Se reutilizaron los objetos de CORE y catálogo. Compilación con entorno VS x64 y Ninja tras descartar otros procesos. build/perf42/linkHD.py y linkFinal.py registran las rutas independientes usadas y requieren destinos nuevos. No reutilizar las carpetas con datos. Desde la raíz para repetir con la caché actual y respaldos previos.

    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw "ocupado"}
    cmake --build build --target video_test pss_audio_test graphics_test ipu_test frame_replay play_pal_preview coretest
    ctest --test-dir build -R 'graphics_dma|ipu_setup|pal_video|pss_audio' --output-on-failure
    python3.12 -B tools/ComparePalFrames.py build/perf42/frame_replay.exe build/frame_replay.exe build build/perf42/nueva-matriz --raw
    python3.12 -B tools/BenchPal41.py build/perf42/control.exe build/frame_replay.exe build/perf42/nueva-abba build/contra-baseline.bin build/motegi3300.bin build/split-2820.bin build/hd-source-1180.bin build/hd-opening905.bin build/hd-opening1030.bin build/hd-opening1340.bin --warmup 2 --samples 12

El 2 de ComparePalFrames indica fallos históricos, el 1 indica divergencia. Bloqueo actual, falta la traza de uso real del lote 42. Siguiente paso, comparar las ventanas 2900–2950 y 4100–4150 con manual41 solo si coinciden escena y carga. Cruzar pal-timing, pal-scanout, pal-vif y pal-present. El VIF inclusivo contiene trabajo GS. No duplicar el coste. Continuar con el coste de las capas del selector y las bandas de escena.

## Archivo del lote 41

## Entorno y límites

Ryzen 5 5600XT, 6 núcleos y 12 hilos, lectura CIM 3701 MHz, SSE2 y AVX2. RAM física visible 17.101.811.712 bytes. RTX 3060 con 12.288 MiB según nvidia-smi, adaptador D3D11 a nivel solicitado 11_0 y soporte FP64. NVIDIA indicaba 8 % de uso al inicio. CIM llegó al 100 % de CPU con ttpf a 1082 puntos de 1200. Se dejaron todos los procesos y ajustes intactos. Las tandas con carga cambiante no son comparables con los tiempos del relevo. WPR, WPA y llvm-profdata presentes. Medición local con steady_clock, tiempos de proceso de Windows y consultas timestamp/disjoint D3D11. Sin sesión ETW global.

El lote 40 original sigue en build/perf40-d0276301df0e477dad8927552b976c9c/prueba40. REA confirmó PE x64 y SHA-256 518A476942A0238146A8DE40C05CEC2031172C9370BEE1A84B82A91008DE2B20. Solo hay arranque hasta flip 400 en esa carpeta. Las 11,18 y 11,44 imágenes cambiadas/s son del lote anterior. En esta sesión no se midieron mando físico, latencia, presentaciones, descarte, pacing, conducción, progresión ni persistencia en partida. La referencia temporal sigue siendo PAL de 50 Hz. No se modificaron el reloj, las físicas, el audio ni la salida 1920×1080.

## Perfil de diagnóstico

En build/perf41/phase/results.csv se guardaron medianas de ocho muestras tras una de calentamiento. tools/ProfilePal41.py genera una copia local instrumentada para replay. Los tiempos incluyen la espera del productor, no suman el uso de CPU de los trabajadores. Cada ámbito resta sus hijos directos. El coste de instrumentar vértices y triángulos afecta al perfil. Se midió después del pool y antes de ampliar lotes. La mediana de la suma puede diferir de la suma de las medianas.

| Contrarreloj | Inclusivo ms | Propio ms |
|---|---:|---:|
| Paquetes | 64,6 | 1,3 |
| VIF1 | 61,1 | 0,9 |
| VU1 MSCAL | 24,9 | 3,4 |
| GIF | 49,9 | 2,0 |
| Vértice | 47,2 | 6,1 |
| Triángulo | 28,8 | 2,7 |
| Dibujo en bandas | 19,9 | 19,9 |
| Dibujo inmediato | 24,8 | 24,8 |
| Subidas | 1,6 | 1,6 |
| Post HD | 3,8 | 3,8 |

En split-2820 hubo 6787 dibujos inmediatos con 77,03 ms propios, frente a 14,24 ms en bandas. Motegi tuvo 1546 y 15,87 ms. En hd-source-1180 la ruta del selector ocupó 31,2 ms. RGB y VRAM se verifican después de la región medida. El replay incluye lectura de paquetes TFR1 y termina antes de escribir BMP. El post incluye la reconstrucción o presentación directa en memoria y el acabado HD. No desglosa texturas, Z y mezcla dentro de cada píxel, ni mide CPU de juego completa, kernel, IOP, SIF/RPC, DMA, sonido o disco de la ISO de forma exclusiva.

## Intervenciones

- Trabajadores persistentes por SceneWindow con asignación dinámica, participación del productor y barrera de tareas terminadas. Los hilos ociosos no bloquean la salida. Se usan en bandas, franjas, triángulos independientes y post HD. TT_STD_PAR=1 recupera el planificador previo. TT_POOL=6 limita a seis participantes y dio resultados mixtos. El hilo experimental TT_DRAW_THREAD empeoró contrarreloj de 197,29 a 211,27 ms bajo saturación.
- Los nuevos lotes de superficies locales validan la disposición de color y Z, el ancho de fila y los intervalos de textura y CLUT contra toda la superficie. Conservan orden por fila. Se excluyen solapamientos, formatos no demostrados y repeticiones de región. TT_LEGACY_BANDS=1 desactiva la ampliación. En extra/summary.csv comparando solo esta ampliación, split pasó de 144,05 a 87,52 ms, Motegi de 51,72 a 46,64 y contra de 85,60 a 71,48. Carga externa estimada del 77 al 89 %.
- D3D11 experimental con TT_GPU_SPARSE=1 y TT_GPU_PARTIAL_TRANSFERS=1. Agrupa páginas de 8192 bytes de tiles tocados, compara la copia residente byte a byte e invalida tras kernels con otra distribución. Mantiene la CPU al día en cada pase. TT_GPU_PROFILE=1 mide tiempo GPU y Map por separado. La espera de Map puede incluir ejecución GPU y transferencia. No sumar ambos tiempos. En results-gpu.txt las columnas son pases de geometría, páginas subidas y bajadas, llamadas de subida y bajada, microsegundos de Map y de shader. Medianas de tres repeticiones calientes. En contra bajaron las páginas de 1418/1178 a 610/758, Motegi de 1198/1032 a 395/494 y split de 639/516 a 228/280. Map bajó de 11,44 a 10,90 ms, 12,55 a 10,69 y 9,73 a 6,69 respectivamente. La fragmentación aumentó el número de llamadas. Solo cubrió 6099/24128, 2181/8029 y 3527/17033 triángulos. Los tres pares de volcados coincidieron. Se mantiene la CPU por defecto. Antes de plantear D3D12 queda diferir descargas hasta el primer consumidor real con barreras por dependencia.
- Ninja confirma TT_FAST_TRACE y TT_OPT_MENU activos, catálogo O0, menú y carrera O1, core y despacho O3, raster O3 local sin contracción FP. Se reutilizaron los objetos generados. Los scripts locales link.py, link2.py y link3.py aíslan compilación y enlace en perf41. TT_PROFILE_DISPATCH=1 contó 672991 aciertos de catálogo y cero del fallback executeRace en 54870059 pasos hasta el flip 400. La muestra corresponde a arranque. TT_CHAIN_EE=1 encadena bloques indexados solo en el bucle principal, con comprobación en cada transición. Cuatro arranques ABBA en chain/ab.log dieron 13437, 16436, 13229 y 16007 ms. Sin ventaja estable, queda opcional. Se pospone PGO de las unidades grandes hasta tener una distribución de carrera.
## Pruebas y recuperación

El ejecutable de prueba está en build/perf41/Prueba-PAL/Tourist Trophy.exe. SHA-256 44566AD28E086902C8F9D304B93BB48C09CCF82923EC379A9B3FD92DDE3D9A70. Es autónomo con selector de ISO y directorio propio. No se copiaron partidas. Ver tests-final.log, Prueba-PAL/boot.txt y Prueba-PAL/PAL-Logs. Pasaron 4/4 CTest, --check y --boot-test, con 297 campos de vídeo, 53 IRQ de temporizador, 295 informes de mando y verificación de VIF0 y VIF1. XInput conectado no acredita entrada física.

TT_PROFILE_STATE=1 guarda para diagnóstico el estado del flip 400 en PAL-Logs/pal-profile-state.bin. El SHA-256 fue 68A9DF50466304F8B5CBF93D93CCD2FBC23E589A0DDD4C1617A95DB8D9875486 en las cuatro pruebas de encadenamiento y en la prueba final. Incluye PC, registros EE seleccionados, VF, VI, scratchpad, RAM, VU0, VU1, vuData, GS, VRAM y RGB. Este volcado se incorporó en el lote 41. No existe un volcado equivalente del lote 40. Los pasos de arranque hasta flip 400 coinciden con el registro del lote 40. En la última ejecución los flips 300 a 350 tardaron 2812 ms, de ellos 284 ms de VIF inclusivo. Se ejecutaba otra validación de capturas a la vez. Arranque sin pantalla y sin mando manual, fuera del benchmark.

En extramatrix/summary.csv los 27 BMP de campo y los 27 de 1080p coincidieron con el replay conservado al inicio. En extraraw/summary.csv se comparan además RGB completo, VRAM completa (incluidos Z y texturas), registros GS y memorias vu0 y vu1 frente a la variante con exportación y planificador anterior. Las 27 parejas fueron iguales. Solo siete capturas coinciden con RGB y VRAM grabados. Persisten las otras veinte. No es una prueba de todos los estados intermedios ni del orden interno de cada fragmento.

## Repetición local

Desde la raíz, PowerShell 7 con VC x64. Los directorios de resultados deben ser nuevos. Conservar binarios, cachés y registros. Los archivos de diagnóstico quedan locales. No usar simultáneamente pruebas de tiempo y compilación.

    if(Get-Process *coretest*,ninja,clang*,cl,msbuild,cmake -ErrorAction Ignore){throw "ocupado"}
    cmake --build build --target frame_replay video_test graphics_test ipu_test pss_audio_test
    ctest --test-dir build -R 'graphics_dma|ipu_setup|pal_video|pss_audio' --output-on-failure
    python3.12 -B tools/ComparePalFrames.py build/perf41/base.exe build/frame_replay.exe build build/perf41/nueva-matriz
    python3.12 -B tools/ComparePalFrames.py build/perf41/pool.exe build/frame_replay.exe build build/perf41/nueva-raw --raw
    python3.12 -B tools/BenchPal41.py build/perf41/base.exe build/frame_replay.exe build/perf41/nueva-abba build/contra-baseline.bin build/motegi3300.bin build/split-2820.bin build/hd-source-1180.bin build/hd-opening905.bin build/hd-opening1030.bin build/hd-opening1340.bin --warmup 2 --samples 12
    python3.12 -B tools/ProfilePal41.py build/perf41/nuevo-perfil
    $env:TT_REPLAY_HD=1
    ./build/perf41/nuevo-perfil/profile.exe build/split-2820.bin build/perf41/nuevo-perfil/split.bmp 9

En ComparePalFrames y BenchPal41 el código 2 conserva discrepancias de referencia. El 1 señala cambios o fallos. El perfil expresa tiempos inclusivos y propios en nanosegundos por fase. Para repetir D3D11 usar TT_GPU, TT_GPU_ROADS, TT_GPU_SCENE, TT_GPU_REGION_ROADS, TT_GPU_CHAIN, TT_GPU_PARTIAL_TRANSFERS, TT_REPLAY_HD y TT_GPU_PROFILE a 1 y comparar con TT_GPU_SPARSE ausente o a 1 en procesos distintos. No confundir los tiempos del shader con los de toda la GPU.

## ABBA del lote 41

El control A es build/perf41/base.exe, copia de build/frame_replay.exe al empezar. B es build/frame_replay.exe tras los cambios. La carpeta release-abba conserva la primera medición. En esa tanda se creaba el pool en cada iteración del replay, a diferencia de la sesión de escritorio. Las aperturas 1030 y 1340 pasaron de 13,26 a 19,45 y de 21,89 a 22,67 ms respectivamente. En open-retry la 1030 volvió a empeorar. La herramienta se corrigió para mantener los trabajadores durante todo el proceso de replay CPU. Cada iteración vuelve a cargar la captura. La prueba interactiva ya usaba una sola SceneWindow.

### Resultado con la vida del pool corregida

En session/summary.csv se incluyen 24 muestras por variante y captura, ABBA con dos calentamientos por proceso, sumando replay_ms y hd_post_ms. Los percentiles usan rango más próximo. Los valores extremos, desviación típica y p99 están en el CSV. La estimación externa es el porcentaje de tiempo de CPU ocupado ajeno al proceso sobre el total del sistema en cada tanda. Hay saturación y cambios de carga, especialmente en Motegi. El cociente observado incluye diferencias de planificación y competencia por CPU. No extrapolar al equipo en reposo ni a FPS globales.

| Captura | A ms | B ms | A/B | p95 A | p95 B | CPU externa mín–máx |
|---|---:|---:|---:|---:|---:|---:|
| hd-opening1030 | 23,46 | 6,91 | 3,39× | 53,57 | 21,59 | 92–95 % |
| hd-opening905 | 15,48 | 6,83 | 2,27× | 30,07 | 21,58 | 90–95 % |
| hd-opening1340 | 19,25 | 8,36 | 2,30× | 64,15 | 22,07 | 87–96 % |
| split-2820 | 288,73 | 106,37 | 2,71× | 414,58 | 147,98 | 87–96 % |
| contra-baseline | 228,41 | 88,19 | 2,59× | 272,13 | 106,99 | 86–96 % |
| motegi3300 | 86,57 | 42,92 | 2,02× | 172,13 | 63,08 | 70–94 % |
| hd-source-1180 | 215,06 | 64,32 | 3,34× | 258,89 | 92,89 | 89–95 % |

CPU acumulada del proceso, pico de memoria observado, carga y hashes en session/runs.csv. Incluyen la escritura BMP y el arranque, excluidos de la tabla. session/samples.csv conserva las muestras individuales. El post está medido aparte en cada línea. En session-state/summary.csv coinciden 27/27 campos, salidas HD y estados binarios frente al control con exportación. Se ejecutaron tres iteraciones para las siete capturas válidas y una para las veinte que detienen el replay con código 2.

Próxima comprobación útil con carga externa reducida, repetir la misma tanda y obtener un intervalo de carrera con pal-timing, pal-present, pal-scanout y pal-vif de la misma sesión. El coste de los lotes que quedan seriales requiere separar dependencias reales de simples intersecciones conservadoras. El selector HD sigue teniendo coste propio. El objetivo de 20 ms por campo y el posible renderizado a 60 Hz siguen abiertos.
