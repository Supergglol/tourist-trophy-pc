# Arquitectura

## 72b · estado de la rama

En Ultra rendimiento, la cola GS de la 71 procesa comandos en paralelo. La 72 transfiere los paquetes PATH3 completos sin enmascarar mediante intercambio de búferes. Las voces comparan hasta 64 KiB de ADPCM antes de reutilizar PCM. En la 72b el hilo de presentación aplica el filtro panorámico sin cambiar el reloj PAL. [Resultados y tareas pendientes](docs/72b.md).

## Build 67 · iluminación de escena y lecturas parciales

Se identificó una lectura en el sprite 0x15e de iluminación y otra en la copia de Z 0x11e. Las tiras compatibles de luz y sombreado pueden consumir directamente la imagen de 640×512 en la cola DX12 privada. Se validan estado, continuidad, textura externa, campo y ancho de tira. La textura de 64×64 ocupa 64 bloques GS, con hasta tres páginas si el origen no está alineado. El shader mantiene los desplazamientos PAL y las divisiones enteras. Las tiras incompletas se procesan en CPU tras sincronizar. TT_CPU_LIGHT=1 fuerza el camino anterior de iluminación privada. La CPU procesa pares de píxeles contiguos para columnas pares.

Para superficies auxiliares de color en páginas ≥400 con escritura Z desactivada, se verifica que textura y paleta estén fuera de la escena. Si hay prueba Z de 24/32 bits, se sincroniza el intervalo de profundidad del ancho de la superficie hasta 512 filas si termina antes de la página 240. El resto de páginas modificadas sigue vigente en GPU. La descarga mantiene propietario y estado pendiente hasta resolver la última página. DX11 sigue sincronizando la superficie completa. Los trabajos de composición y simulación permanecen iguales.

## Build 66 · interpolación DX12 y filas compartidas

Los comandos de triángulo DX12 contienen 34 palabras. Las dos adicionales guardan 1/área en binario64. La arista cubierta y el área son enteros de 31 bits positivos o cero, con área estrictamente positiva. Para cada peso q se calcula el producto por el inverso y se corrige con fma(fma(−q,área,arista),inverso,q). El residuo se redondea una vez y el error anterior al redondeo final es del orden de 2⁻⁵² ulp. Para un cociente no diádico la distancia al punto medio es al menos 1/(2·área) ulp. Los diádicos son representables. La división de coordenadas de textura sigue su camino anterior. DX11 conserva 32 palabras y la división original.

La lista de filas compartida usa 512 entradas por grupo. Solo para triángulos de diez filas de teselas o más. Se normalizan los seis componentes XY por la posición de muestra y se ensancha el máximo de cada arista por cinco unidades GS en ambos ejes. Una coincidencia completa con filas disponibles permite reutilizar el intervalo conservador. El shader comprueba cobertura y recorte exactos. Colisión, escritor ocupado o fila ausente conservan el recorte local. Publicación release/acquire sin esperas. TT_LOCAL_TILES=1 desactiva la caché.

TT_ROAD_TIMES=1 mide preparación y subida en CPU, categorías del plan GIF y duración de los despachos mediante consultas de tiempo DX12 leídas después de la valla existente. Las categorías pueden incluir esperas y no deben sumarse con las consultas. TT_EARLY_ROADS=1000 recupera el adelanto de la 65. Por defecto se acumulan pasos hasta dependencia o límite del búfer. La calibración Auto alterna CPU y 4/6/8 posiciones DX12 en orden inverso entre bloques, seis observaciones por opción tras calentar. En un margen del 2 % se prefiere la menor ocupación GPU.

## Build 65 · filas de teselas y sombreado

gs_compute.cpp recorta cada fila de teselas de 8×8 contra tres semiplanos con los sesgos GS. El máximo de cada arista en la tesela es lineal en la columna. Si ambos extremos quedan fuera de una misma arista se descarta la fila restante. Si uno queda fuera se corta con división entera, redondeando hacia dentro. Los intervalos se cuentan y dispersan en una lista contigua por tesela en orden de emisión. La lista de teselas activas evita recorrer 5120 vectores por lote. Los límites de las superficies, páginas modificadas y colas de lectura se mantienen. `python3.12 build/gfx65/tiles.py` compara con el predicado anterior en 50000 filas sintéticas.

En AVX2, si el color es constante se modulan cuatro texeles RGBA con productos enteros de 16 bits, saturación y recuperación del alfa calculado por separado. El color neutro 128 evita el producto. En DX12 se evita el cálculo de niebla y mezcla RGB en las escrituras exclusivas de alfa sin prueba alfa ni escritura Z. Si el alfa no procede de la textura tampoco se lee el texel. Se conserva la prueba Z y el orden de mezcla. La prueba alfa con descarte puede terminar antes de calcular la niebla. Se mantiene la evaluación por posición cuando varían profundidad, textura o cobertura.

## Build 64 · preparación geométrica compartida

GifPlan::Tri normaliza la orientación al emitir cada triángulo, sin reordenar la tira de vértices de origen. GraphicsBus::Setup guarda el área orientada en un entero de 64 bits tras normalizar el orden, los cuatro extremos en coordenadas GS sin desplazar y los coeficientes X, Y y sesgo de las tres aristas. La traslación común a los vértices conserva esos datos. Cada trabajador obtiene los límites trasladados a partir de la primera posición real, incluida la corrección del campo PAL. El recorte de filas conserva las divisiones enteras y la regla de borde originales.

El GS principal sigue llamando a triangle sin preparación previa. La vía compartida se aplica a los triángulos del plan, no a los sprites que generan triángulos durante la ejecución. Las posiciones conservan su propio recorte, cobertura, listas de teselas DX12, profundidad, texturas y mezcla. Las operaciones de dibujo terminan antes de reutilizar la lista. Comparar con el recorrido sin plan mediante `python3.12 build/gfx64/raw.py`.

## Build 63 · doble búfer y trabajo anticipado

Cada posición DX12 tiene dos pares de asignador y lista de comandos. Al reunir al menos 1000 triángulos en un lote, startEarly envía la secuencia acumulada en la primera lista y mantiene en GPU los resultados. El trabajador sigue registrando comandos y versiones de texturas en porciones libres de las mismas dos zonas de 4 MiB. La segunda lista conserva el orden de la cola y la última señal de finalización cubre ambas. No se pisan subidas en curso ni se duplica la memoria de las superficies. Si falta espacio se espera antes de reciclarlo. TT_EARLY_ROADS=0 permite medir sin envío anticipado. La verificación inmediata por lote también evita ese envío.

El shader propone un índice entero de textura y comprueba los dos límites del intervalo en doble precisión. Para un candidato k entre −32768 y 32768 exige divisor positivo y resto n−k·d separado de ambos bordes por más de d·10⁻⁷. En caso de duda mantiene la división corregida. Los límites de región y la repetición se aplican después. No cambia la interpolación de Z.

En AVX2 se descartan grupos ocultos solo si todas las profundidades cubiertas superan estrictamente la mayor de los vértices. Se agrupan las direcciones PSMCT32. Las operaciones que solo escriben alfa omiten la niebla y el cálculo RGB cuando la profundidad es de solo lectura. Se retiraron los cambios experimentales en el HUD y las copias de capas por regresiones de imagen y rendimiento. El selector Ultra ahora decodifica una sola vez los paquetes GIF comunes a sus quince muestras. Cada copia conserva la cobertura individual y la ejecución sin bandas anidadas. TT_RAW_GIF permite contrastar los dos recorridos.

Geometry=Auto descarta el arranque y cronometra seis grupos de cada configuración de geometría, CPU, cuatro o seis muestras privadas en GPU. Invierte cada terna para equilibrar los campos PAL. Decide por mediana del grupo completo. La composición sigue usando las nueve posiciones de Ultra. TT_GPU_LANES limita las posiciones candidatas.

## Build 62 · memoria de las muestras privadas

La cola DX12 conserva color y Z entre lotes. Cada muestra guarda por orden los comandos y las versiones de las texturas que necesita. Se reutilizan 4 MiB de instrucciones y 4 MiB de subidas por posición. Si se llenan, se ejecutan los lotes pendientes antes de reutilizar el espacio, sin descargar el resultado. Cada ronda de pal_joint.inc reúne los trabajos disponibles. Las transiciones entre escritura de cómputo y copia ordenan los accesos. Al llegar a un consumidor CPU se agrupan las páginas modificadas consecutivas y se descarga su última versión. Tras descartar una muestra se invalida la copia de referencia para evitar reutilizar datos que nunca se enviaron.

Los borrados de páginas completas que ya están modificadas en GPU acumulan sus máscaras en orden. Los comandos especiales con ancho cero aplican esas máscaras o actualizan Z24 a partir de alfa en una superficie de 640×512. Se conserva el byte alto. Los dibujos auxiliares que demuestran que solo acceden a páginas 400–511 sin usar profundidad pueden continuar en CPU mientras la escena queda pendiente. Los demás accesos usan las barreras conservadoras. Siguen en CPU el GS principal y parte del procesado de las franjas PAL.

TT_VERIFY_PRIVATE=1 repite las muestras privadas aceleradas en CPU y compara VRAM completa, RGB y los bytes de la imagen antes de la composición. Es independiente de TT_VERIFY_ROADS, que compara cada lote con lectura inmediata y por ello no prueba la ejecución diferida. Los contadores Sync submits cuentan lotes de triángulos, no envíos de la cola DX12. Las páginas y lecturas corresponden a la devolución real a CPU de la geometría privada.

## Build 61 · cobertura de las muestras privadas

En DX12, triangle.cpp y gs_road.hlsl.inc amplían el formato de comandos para lotes compatibles con texturas PSMT8, PSMCT32 y PSMCT16, TEXA, niebla, mezclas por alfa, DATE y descarte por alfa. Se comprueba la profundidad antes de interpolaciones costosas cuando se puede descartar el píxel. Los lotes privados sobreviven al fin del paquete GIF. Un cambio de destino, una subida que pisa texturas o una operación dependiente fuerzan el envío. El seguimiento de páginas incluye las lecturas de paleta y distingue la prueba Z de la escritura Z. El primer grupo espera como máximo 500 µs por defecto.

En lotes privados grandes se evita conservar una segunda lista completa de funciones CPU. Si falla el envío, RetrySample reconstruye la muestra desde su estado inicial. El GS principal se mantiene en CPU. Sigue habiendo operaciones fuera del shader. En automático, DX12 descarta el arranque y alterna seis mediciones de CPU y seis mixtas, con hasta cuatro muestras privadas en GPU. Compara las medianas de tiempo del grupo. La composición Ultra conserva las nueve posiciones independientemente del resultado. Geometry=GPU permite enviar todos los lotes compatibles de las muestras privadas. TT_GPU_LANES permite limitar la prueba de 1 a 9.

## Build 60 · grupos de muestras en DX12

src/pal_joint.inc reúne paquetes listos en una sola cola. El eje X recorre las teselas de 8×8 y Z las muestras de ese envío. Los comandos se empaquetan por posición Z y la cabecera indica la zona privada de 4 MiB en VRAM. El shader descarta teselas de relleno y respeta el orden de cada lista. Cada muestra conserva su sombra de páginas y la lectura de su región. Se reutiliza el asignador de la primera muestra del grupo únicamente tras retirarse su envío anterior. La espera de una lectura se hace sin retener el bloqueo de la cola.

Con nueve posiciones privadas pueden coincidir nueve trabajos. Cuando el campo central ya es válido se reutiliza el GS original y quedan ocho. El primer envío admite una espera limitada. Después se agrupa lo que está listo cuando una dependencia obliga a enviar. TT_JOINT_US permite ensayar otro plazo. No se fuerza una barrera de nueve trabajadores en equipos con menos hilos. Se eliminó la copia intermedia de las nueve superficies finales en DX12. La CPU mantiene el GS principal y rasteriza operaciones no admitidas. La preparación de teselas aún se hace por muestra.

Se descartó el primer shader agrupado FXC por divergencias con la profundidad de referencia. El shader final DXIL con DXC, cs_6_0, -Gis y -O3 coincidió en 152 lotes. La ruta DX11 sigue compilando la misma fuente sin GRID12.

## Build 59 · muestras privadas en DX12

El índice de trabajo asigna un entorno DX12 a cada muestra de la cuadrícula 3×3. Comparten dispositivo, cola, firma y shader. Cada muestra conserva sus buffers de comandos, VRAM, páginas sucias, sombra de CPU y fence. Las transferencias unen páginas consecutivas. La CPU puede procesar comandos independientes tras enviar un lote. Espera al necesitar sus páginas o reutilizar el asignador. El centro procede del GS original si ya coincide. Hay ocho pases privados en ese caso y nueve con desplazamiento de campo. Se envían las teselas de cada pase por separado, sin barrera global entre trabajadores.

Se conservan en CPU las primitivas sin equivalencia comprobada, los lotes pequeños y el GS original. No hay rasterización integral en GPU. La geometría DX11 mantiene un trabajador. Con DX12 y Geometry=Auto se descarta la primera medida y se comparan las medianas de seis cuadros por opción. TT_SINGLE_GEOMETRY=1 limita el trabajo a una muestra para diagnóstico. No usar TT_VERIFY_ROADS para cronometrar. Se rechazó el nivel 1 de optimización FXC por 76 divergencias de 76 lotes. La variante final sin optimización FXC en geometría coincide en los 152 lotes comprobados.

## Build 58 · Direct3D 12 parcial

src/pal_dx12.inc crea colas de cómputo, buffers mapeados y fences independientes para composición y geometría privada. El GS central y la simulación no cambian. Las nueve posiciones se suben a un único SRV, con una dimensión Z de nueve grupos en rows. Dos barreras UAV separan rows, scale y contrast. La salida se lee una vez. Los lotes de triángulos compatibles de un trabajador usan comandos locales, páginas residentes y lectura síncrona por lote. Los demás trabajos siguen en CPU. Si falla la inicialización de Direct3D 12 se intenta Direct3D 11.

El prototipo cs_5_1 divergió en profundidad y cs_5_0 optimizado en color (flip 2600, prefijo 169). Se usa cs_5_0 estricto sin optimización FXC para geometría DX12 y nivel 3 para composición. TT_VERIFY_ROADS=1 verifica 27/27 lotes contra CPU en 2517, 2600, 2700 y 2750 con tres repeticiones. No usar esa variable para medir FPS.

## Build 57 · preparación compartida de primitivas

En carrera con resolución completa, src/frame_capture.cpp prepara una lista de órdenes a partir del primer paquete dependiente de la posición de muestra. El decodificador de src/graphics_bus.hpp es común al GS principal y al constructor GifPlan. En la lista se conservan los cambios de registro, las transferencias IMAGE, los sprites, los límites de paquete y los triángulos ya montados en orden de emisión. Los vértices almacenan sus coordenadas, color y datos de textura. Los datos de imagen referencian el flujo GIF de ese fotograma y solo se usan hasta el retorno de los trabajadores.

GifPlan::run en src/triangle.cpp aplica la lista a cada GS privado. Se comparten la interpretación de etiquetas y el ensamblado de triángulos. La cobertura, interpolación y profundidad todavía se calculan para cada posición. El GS que utiliza la simulación no depende de la lista. TT_RAW_GIF=1 conserva el recorrido anterior para comparar resultados. Los diagnósticos de geometría y los selectores sin resolución completa conservan el decodificador por muestra.

## Build 56 · lecturas diferidas de memoria gráfica

En la muestra privada con geometría D3D11, cada página GS escrita se marca pendiente y conserva su dirección en el búfer de lectura. La GPU puede seguir usando esas páginas sin que la CPU las suba de nuevo. Se envían las órdenes al controlador antes de seguir interpretando el flujo GIF. Las escrituras de textura de 24 y 32 bits pueden continuar si no pisan regiones pendientes. Los triángulos de CPU con límites conocidos comprueban páginas de color, profundidad, textura y paleta antes de leer. Las operaciones sin límites demostrados fuerzan la sincronización. Una barrera final devuelve los resultados pendientes antes de consumir la muestra.

El búfer de lectura conserva la posición de cada página. Si hay varias escrituras, prevalece la última y una sola lectura recibe los intervalos contiguos. Si falla Map, se invalida la copia privada y se repite la muestra por CPU desde la instantánea del GS. No se repite la simulación. La vía de comprobación TT_VERIFY_ROADS sigue leyendo de inmediato para comparar los lotes. TT_SYNC_EACH=1 sirve de control. TT_GRID_TIMINGS=1 informa envíos, lecturas, páginas y tiempo en Map. Ese tiempo no incluye la copia posterior a memoria del programa y no se suma al tiempo de muestras porque ya forma parte de él.

En CPU se agrupan pares contiguos de píxeles en los tramos cubiertos, se evita leer el destino si la escritura lo reemplaza íntegramente y se evita interpolar canales constantes. La carga PSMT4 escribe los dos índices de cada byte juntos para anchos múltiplos de ocho y pasos pares. Las colas se resuelven de modo escalar. La prueba graphics_dma compara con el direccionamiento escalar para 24 dimensiones, incluyendo límites de página, base desplazada y colas.

## Build 55 · geometría de una muestra privada

La composición D3D11 de la 54 sigue activa. Se añade una vía de geometría para una de las muestras desplazadas. Ese trabajador envía a un contexto de cálculo separado lotes de al menos 480 triángulos con estados compatibles de color y Z. No se toca el GS principal. La GPU rasteriza las teselas, interpola las coordenadas, consulta las texturas PSMT4 y sus paletas, aplica niebla y mezcla y actualiza la profundidad cuando procede. Los formatos o lotes no admitidos conservan el orden en CPU. Se agregó la profundidad de página 0 de la fase PAL tardía, separando la marca de fase de la de envío a GPU.

La clasificación previa descarta una tesela de 8 × 8 solo cuando el valor máximo de una arista en sus esquinas incumple la regla de cobertura. El dispositivo conserva recursos y una copia de referencia para no subir páginas iguales de textura, color y profundidad. Cada lote todavía necesita recuperar los destinos antes de que pueda leerlos la CPU. No hay residencia completa de la escena. El siguiente paso consiste en identificar los consumidores de cada superficie y agrupar lotes hasta el primer consumidor real.

En Graphics.ini, Geometry=Auto compara el tiempo de la muestra asignada a GPU con la mediana de las otras muestras privadas. Si tarda más de un 5 % adicional en al menos ocho de doce imágenes, se vuelve a geometría en CPU durante la sesión. La composición GPU se controla por separado mediante GpuGrid. Geometry=GPU mantiene los lotes compatibles activos cuando hay dispositivo y GpuGrid está habilitado. Geometry=CPU desactiva esos lotes privados. El cambio no altera la física, el reloj ni la cuadrícula de muestras. El umbral es una heurística local y requiere pruebas en otros equipos.

## Build 54 · composición de carrera con Direct3D 11

En Ultra, src/frame_capture.cpp conserva las muestras del mismo instante PAL. En las carreras con resolución completa, cada trabajador entrega su superficie de 640 × 512, el campo final de 640 × 256, las tres tablas de color y las marcas de fase. Las posiciones verticales se reconstruyen con los pesos originales. Las copias privadas nunca se realimentan a la simulación.

src/pal_grid.inc gestiona un dispositivo D3D11 de hardware, recursos persistentes y una cola protegida para el contexto inmediato. Cada muestra puede empezar su reconstrucción al terminar de rasterizarse. Las nueve superficies reconstruidas permanecen en la GPU. src/pal_grid.hlsl.inc aplica la corrección de filas, interpola a 1440 × 1080 activos y ejecuta el contraste local. Solo se recuperan los píxeles finales y nueve contadores de cobertura. El presentador coloca las barras laterales y evita aplicar contraste por segunda vez. Se conserva la prueba de 81920 píxeles coincidentes por muestra. Si falla el dispositivo o no está disponible, los datos de las muestras siguen disponibles en CPU.

Graphics.ini admite GpuGrid=Auto, CPU o GPU. Auto cambia a CPU si la etapa final tarda más de 8 ms en al menos diez de doce imágenes tras dos de calentamiento. No mide la capacidad de rasterizar geometría. La opción GPU solicita la composición incluso si la lectura es lenta y conserva el respaldo si D3D11 falla. TT_GRID_GPU=0 o 1 fuerza la selección en pruebas. La opción antigua --gpu sigue siendo independiente y experimental.

Este cambio conserva el GS principal y la ejecución de geometría de las muestras en CPU. Sigue habiendo unos 17 MiB de datos de entrada por imagen completa antes de la lectura final. El siguiente paso es agrupar geometría que solo lee texturas y paletas disjuntas de los destinos. Hay que conservar en la GPU los destinos de color y Z de cada muestra entre lotes compatibles, con control explícito de qué páginas vuelve a leer la CPU. Verificar los estados intermedios de las dos fases PAL antes de ampliar cobertura. La ruta experimental de carreteras todavía sincroniza cada lote.

## Auditoría de la build 53 · por qué Ultra tarda más de 20 ms

### Recorrido del fotograma

1. El código recompilado de EE y los servicios de Machine actualizan el estado del juego. Entran listas DMA y datos VIF. Las rutinas de VU y el ensamblado de GIF preparan las primitivas. La cobertura de EE, VU y servicios sigue siendo parcial. Una captura de gráficos no contiene el coste de ejecutar toda la carrera.
2. GraphicsBus::gif interpreta las etiquetas, actualiza el estado de GS y envía vértices. El GS principal mantiene RGB y 4 MiB de memoria local, incluidos color, profundidad, texturas y paletas. Se necesita el orden correcto porque un dibujo puede leer los resultados del anterior.
3. En Ultra, captureScene en src/frame_capture.cpp registra la salida GIF una vez. No ejecuta la física nueve veces. Reproduce el prefijo común una vez y crea estados privados para las muestras desplazadas. En Tsukuba 2517, 110 paquetes suman 5 638 960 bytes con 196 048 bytes de prefijo y nueve pasadas adicionales. En 2600 son 112 paquetes, 5 589 680 bytes, 216 592 de prefijo y ocho pasadas porque se reutiliza el centro. Estas cifras corresponden a dos imágenes, no a todas las escenas.
4. recoverRows reconstruye las dos filas del mismo instante, respeta las superposiciones y la gradación. Se combinan las muestras en 1920 × 1536 para carrera y se filtra la salida de 1080p. El presentador de src/pal_window.hpp sigue los campos de src/video.hpp. El periodo PAL es 20 ms por campo. Una presentación puede abarcar varios campos. El tiempo de espera del presentador no explica las caídas de la 52, que ya excede el presupuesto trabajando.
5. Con el modo experimental D3D11, la build 52 serializaba las muestras al detectar TT_GPU y desactivaba caminos PAL especializados. En la 53 las copias privadas conservan el rasterizador CPU paralelo. Solo la escena principal puede enviar geometría compatible a Direct3D. Las pasadas de composición PAL de Ultra se quedan en CPU. Se evita que hilos de muestras compartan el contexto inmediato. No se activa D3D por defecto.

### Sincronización de Direct3D

En src/gs_compute.cpp la ruta de carreteras agrupa triángulos por tesela, sube regiones y órdenes, ejecuta Dispatch y copia las zonas modificadas a un recurso de lectura. El Map de lectura se hace dentro del mismo lote antes de continuar con el siguiente. [Microsoft documenta el bloqueo al leer inmediatamente una copia pendiente](https://learn.microsoft.com/en-us/windows/uwp/graphics-concepts/copying-and-accessing-resource-data). En la segunda repetición instrumentada de 2600, 23 lotes de 6617 triángulos en total sumaron 12,83 ms en Map y 8,27 ms de ejecución de shaders. Los intervalos se solapan y no se suman. Véase [registro](build/gfx53/gpumeter.log).

### Qué falta para 50 FPS

El siguiente cambio estructural es mantener color, Z, texturas y paletas de las muestras privadas en recursos persistentes en GPU. Antes de diferir cada lectura hay que identificar consumidores y solapamientos de páginas GS, incluidas las lecturas indirectas de CLUT. Ejecutar los lotes compatibles en el orden original y leer solo al llegar a un consumidor de CPU. Empezar por las copias privadas de 2517 y 2600, conservar la referencia de CPU para el estado principal y verificar la salida contra las capturas. No basta con quitar Map ni con leer un campo antiguo. Si la CPU necesita el resultado, retirar esa sincronización cambiaría el dibujo.

El presupuesto total es 20 ms para 50 FPS, 5 ms para 200 y 3,33 ms para 300. No se ha implementado una simulación a 200 o 300 Hz. Medir velocidad de procesamiento sin espera y conservar los tiempos del juego son objetivos compatibles. El monitor no recibirá 200 estados PAL distintos por segundo por eliminar la espera.

Windows x64, C++20, Clang y Ninja. El cargador PAL lee la ISO de solo lectura. El arranque SCES y el programa CORE son espacios separados. El segundo contiene dos segmentos en 0x100000 y 0x57c600. El empaquetado de CORE carece de cabecera ELF. El índice distingue ambas imágenes.

* El recompilador traduce bloques EE a C++ y los enlaza en coretest.exe. El manifiesto core_menu.txt enumera entradas alcanzadas. LocalStep solo amplía la cobertura durante el diagnóstico. La siguiente compilación las incorpora estáticamente.
* Machine mantiene registros, RAM, DMA y servicios. Flow coordina hilos, SIF, módulos IOP y entrada XInput mediante DBCMAN y DS2U_D. Hay servicios parciales, incluidos PBGM y SPU2.
* Las traducciones VU0 y VU1 son parciales. Los cálculos de iluminación, proyección, saturación y conversión FPU requieren comparar resultados. Ghidra ayuda a localizar flujos EE. No deducir precisión de MMI, latencias, registros superiores o microprogramas VU del pseudocódigo.
* El GS procesa GIF y VIF en CPU. Se conserva para depurar transferencias, profundidad y orden de lecturas. Una migración a Direct3D o Vulkan requiere medir primero el coste y validar lecturas de VRAM y mezcla. La presentación de 1080p interpolada es independiente de los fotogramas internos PAL.
* Ghidra, SQLite y PCSX2 quedan fuera del ejecutable. El índice almacena símbolos, etiquetas, referencias y funciones. Las direcciones de bloques recompilados se guardan aparte. El proyecto de análisis y sus derivados permanecen en local.
* El estado de HI y LO se guarda en el orden HI0, LO0, HI1, LO1. PMULTH y PMADDH conservan ocho productos de 16 bits con signo y devuelven cuatro resultados de 32 bits. Se contrastó el reparto con [PCSX2 MMI](https://github.com/PCSX2/pcsx2/blob/master/pcsx2/MMI.cpp) y la selección de VMADDA y VMSUBA con [PCSX2 VUops](https://github.com/PCSX2/pcsx2/blob/master/pcsx2/VUops.cpp). La validación dinámica de registros queda pendiente.
* En 0x26BE80 Ghidra avisó de una lectura fuera del espacio mapeado. Las funciones automáticas y sus tipos son hipótesis. Las consultas de funciones por intervalo pueden ser ambiguas si el cuerpo está fragmentado.
