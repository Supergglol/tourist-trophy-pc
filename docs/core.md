# Segundo ejecutable PAL

El lanzador ejecuta dos pruebas. pal_blocks verifica las rutinas del ELF y core_entry repite la extracción local y ejecuta la entrada contenida en CORE.TT. Solo se distribuye el código del proceso. Todo resultado de compilación o extracción es privado.

## Datos observados

La rutina 0x010056A0 valida la suma del archivo y devuelve 1. La de 0x01005728 usa un descriptor en RAM y procesa 1 855 347 bytes. La prueba asigna los búferes y entrega el descriptor directamente. La lectura original de disco sigue pendiente. La cabecera procesada contiene el valor 257 y una longitud de 5 370 984 bytes. DeflateStream de .NET produce exactamente esa longitud desde el sexto byte (offset 6). Se usa como sustitución local de la descompresión. Las transferencias entre procesos se realizan por tuberías.

Dos campos de longitud de 128 bytes preceden a una estructura que empieza en el offset 260. Se validan los límites de los dos segmentos, incluido el final exacto del segundo.

| Dirección EE | Longitud |
|---|---|
| 0x00100000 | 0x47C5B0 |
| 0x0057C600 | 0xA2D7C |

La segunda pasada recompila instrucciones leídas de la primera región. La prueba carga ambos segmentos. El ELF comienza en 0x01000008 y el segundo programa en 0x00100008. Cada prueba sigue las llamadas y los retornos mediante el PC generado. Aún son contextos distintos. No se ha ejecutado la transferencia de control del cargador al segundo programa.

En el primer ensayo ambas rutas alcanzaron SetSyscall (116) después de 18 transiciones. Se usan modelos parciales de SetupThread, SetupHeap y CreateSema, una pila de prueba sin argumentos y sustituciones de copia y relleno de memoria. No hay planificador ni BIOS. Nombres de servicios según [EE Syscalls](https://www.psdevwiki.com/ps2/Syscalls). El recuento incluye servicios y bloques, no instrucciones ni ciclos. No se ha comparado con una consola.

## Cargador y temporizadores

La prueba entra con un descriptor de archivo en 0x01004338. Las llamadas originales enlazan la comprobación, la reserva temporal y la transformación. En 0x0100CC88 el proceso envía los datos por tubería a DeflateStream, recibe la salida en RAM y retoma el retorno guardado. El código original separa las tres regiones. El adaptador de PC comprueba y copia los dos segmentos antes de entregar el control a la segunda entrada. La prueba negativa cambia un byte en RAM y comprueba el rechazo por la rutina de integridad.

Ambos programas registran servicios en una tabla experimental de RAM. Se traduce el manejador copiado en 0x80076000 y se comprueba su correspondencia con los datos del ELF. Se supone inactivo el temporizador 3. Se comprueba que el programa configura el temporizador 2 con modo 0x382 y comparación 65535 y registra la línea 11. Referencia de registros en [Memory Map](https://www.psdevwiki.com/ps2/Memory_Map). El modelo no genera ticks ni entrega interrupciones asíncronas.

Tras 153 transiciones cada entrada alcanzó la inicialización de servicios en 0x01021B78 y 0x004FED38. Este punto es posterior a los dos registros SetSyscall del primer ensayo. La prueba no conecta todavía el inicio del ELF con la creación del descriptor de archivo. El modo de prueba reserva direcciones fijas y presupone los tamaños observados en la ISO PAL.

## Hilos, memoria y fecha

Ambas entradas completan 327 transiciones antes de parar en 0x0100E1D0 y 0x00483A48. Se verifican 18 registros de servicios, tres semáforos, dos manejadores copiados, límites del heap y conversión BCD del año 2001. El hilo auxiliar se ejecuta en una prueba cooperativa hasta WaitSema. No se simulan cambios de contexto asíncronos. La configuración OSD de prueba comienza en cero y admite lectura y escritura temporal.

Una prueba independiente entra en 0x0101A070, comprueba la solicitud de rom0:ROMVER y devuelve error de apertura. La rutina regresa con la pila restaurada y el primer byte del búfer a cero. No se ha comprobado el efecto posterior de ese error.

El flujo principal está pendiente de la conversión de calendario a tiempo, la inicialización de la E/S y el acceso original al disco. El descriptor usado para ejecutar el cargador sigue procediendo del banco de pruebas. Ninguno de estos ensayos prueba el arranque completo.

## Después de launcher-v0.1.0

El ELF llega a 0x0100BBD0 después de 365 transiciones. Se recompiló JALR con su ranura de retardo y se comprobó la primera llamada de la tabla de inicialización. CORE llega a 0x001046F8 tras 350 transiciones. La prueba usa chrono para la diferencia entre dos fechas y admite solamente la configuración OSD inicial sin cambio de zona. No se ha implementado el reloj de consola.

El descriptor de CORE.TT y el traspaso entre programas aún dependen del ensayo. La prerelease corresponde al hito anterior de 327 transiciones.

## 0.1.2 · Primer acceso al registro gráfico

La ruta del ELF recorre los tres constructores y alcanza 0x01019ED0 tras 429 transiciones. Se usa una reserva temporal lineal para cadenas y se reproduce la búsqueda de terminador con límites. El código original limpia 0x1840 bytes de scratchpad desde 0x70002000 y selecciona el valor 3 en 0x700020B0. La prueba comprueba dos escrituras de 8 a 0x12001000. Al faltar reloj de vídeo, las lecturas devuelven cero y el programa agota su bucle de 0x3A980 consultas. No hay renderizado.

La ruta interna permanece en 0x001046F8 tras 350 transiciones. La lectura de CORE.TT todavía depende de la prueba, sin transferencia continua entre las entradas. No se ha alcanzado el menú.

## 0.1.3 · Reloj PAL y registro de canales

La prueba PAL usa un tiempo virtual de 20 ms por campo. Al repetir la espera conocida en 0x01010A94 adelanta el reloj al próximo campo. Leer CSR no consume tiempo ni borra VSINT. El programa reconoce el evento mediante escritura. El modelo no mide ciclos del EE ni sincroniza con un monitor. Se comprueban la frontera de campo, paridad, máscara, reconocimiento y acumulación durante 60 segundos virtuales.

El ELF alcanza 0x010140F0 tras 511 transiciones, con dimensiones de 640 por 448 en scratchpad. Se comprueban las escrituras iniciales y el registro de tres canales. No se implementan todavía las transferencias DMA ni los microprogramas VU. CORE continúa como prueba separada hasta 0x001046F8. No hay imagen ni menú.

## 0.1.4 · Transferencias de microprogramas

El flujo del ELF alcanza 0x01000968 con 49 727 transiciones. El aumento incluye un bucle repetido de preparación de datos y no representa un porcentaje del juego. En esa misma ejecución, la rutina 0x01011D88 construye cadenas de etiquetas REF y END. El modelo DMA síncrono entrega comandos VIF y carga 2336 bytes en VU0 y 16368 en VU1 mediante MPG. Se comparan ambas memorias con los datos preparados por el ELF en RAM. No se ejecutan aún los microprogramas. La finalización libera el indicador de espera de la rutina de forma síncrona, sin temporización del bus.

El procesador GIF admite PACKED A+D y NOP sin PRE, con entrada directa o VIF1 DIRECT. La prueba usa datos sintéticos, comprueba los registros escritos y rechaza una lectura fuera de RAM. No hay rasterización. El siguiente tramo del ELF apunta a un recurso gzip en 0x01038880 que produce 118160 bytes en una prueba independiente de descompresión. No se ha conectado este tramo con la lectura de CORE.TT.

La entrada de CORE.TT sigue en el ensayo separado. No hay arranque continuo hasta el menú.
