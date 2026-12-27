# Arranque PAL y CORE.TT

Análisis estático. Tras ejecutar Launcher.cmd, repetir con `pwsh -File Analyze.ps1`. El script usa las direcciones de esta revisión y la diferencia VA-offset 0xFFF000 en ambos segmentos respaldados por archivo.

Desde 0x01000008 se observa inicialización de registros. El bucle de borrado prepara el intervalo [0x01043900, 0x010563EC), con escrituras de 16 bytes y cola de bytes. Incluye la celda de la prueba inicial. Antes de las primeras JAL aparecen SYSCALL con v1 igual a 0x3C y 0x3D en 0x010001C8 y 0x010001E4.

Las JAL de 0x010001E8, 0x010001F0 y 0x010001FC apuntan a 0x0102A110, 0x01021020 y 0x01009DD0. Si retornan, la de 0x01000210 lleva a 0x01000580. Allí 0x010005B4 llama a 0x010002E8.

Dentro de esa rutina, tres pares LUI/LW leen los punteros 0x0102F688, 0x0102F680 y 0x0102F684. Todos apuntan inicialmente a core.tt en 0x0103EF78. El valor de a3 se guarda en sp+0x10 en la ranura de retardo de 0x01000358. Si la rama 0x0100037C no se toma, se recupera en a0 antes de llamar a 0x01005468. Falta demostrar si esta llamada abre el archivo y qué ruta se toma en consola. Las llamadas indirectas de 0x010005D4 y 0x01000624 requieren resolver tablas en memoria.

CORE.TT tiene 1 855 359 bytes, entropía de Shannon global de 7,999884 bits/byte y ninguna firma ELF en claro. La cadena InflateBase del ELF no demuestra el método usado en CORE.TT. Siguiente paso: seguir el retorno de 0x01005468 hasta el primer consumidor del búfer y comprobar sus transformaciones antes de atribuir un formato.

## Segundo hito · ejecución nativa parcial

La prueba carga el segundo PT_LOAD desde el ELF, usa RAM de prueba de 32 MiB y genera C++ con saltos directos. Los tramos se invocan por separado salvo el par final, donde se verifica el destino de la llamada antes de invocar la rutina siguiente.

| Intervalo inclusivo | Comprobación |
|---|---|
| 0100011C–010001C8 | Borrado del intervalo exacto, límites y argumentos de syscall 60 |
| 010001CC–010001E4 | Pila sintética devuelta en v0 y argumentos de syscall 61 |
| 0100032C–0100035C | Cuatro escrituras en pila con la dirección de core.tt, incluida la ranura de retardo |
| 01005848–010058BC | Reconstrucción de un entero little endian de 64 bits desde el prefijo local y enlace a 01005668 |
| 01005668–0100569C | Bucle de 16 bytes, escritura en la ranura de BNE y retorno a 010058C0 |

Dentro de 01005468, la llamada de 0100551C solicita 0x40 con destino 01049C40. La comparación de 01005528 conduce a 01005578 si v0 vale 64. Allí se llama a 01005848. El ensayo coloca los primeros 64 bytes de CORE.TT en ese destino como hipótesis controlada. Aún no se ha ejecutado la E/S original ni demostrado el desplazamiento del archivo en ese punto.

La rutina de 01005668 transforma datos del ELF en memoria temporal. No se exportan esos datos. A partir de 010058C0 quedan por estudiar las llamadas a 010093F8, 01009748 y 01009C40. La última recibe una dirección desplazada ocho bytes y una longitud de dos. No se ha identificado de forma concluyente el formato.

El ensayo comienza después de la inicialización de registros. No implementa las dos syscalls ni reproduce excepciones o tiempos del EE. Las pruebas comparan resultados calculados de forma independiente en PC, sin referencia de consola. No hay todavía ejecución continua, gráficos ni entrada de mando.

## Aviso PAL
verify.cmd recompila cuatro bloques desde 0x1000968. La prueba alcanza 0x100ff58 tras 49734 transiciones. Se adaptan la reserva alineada y la carga del Tex1 de 118160 bytes en RAM. Notice.ps1 descomprime el gzip del ELF en el desplazamiento de archivo 0x39880 durante la compilación. La prueba independiente pal_notice genera build/notice.bmp mediante cuatro transferencias y lectura indexada de 4 bits. El centrado de 587 × 302 en 640 × 512 se deduce de 0x1000b14 a 0x1000b88. Falta ejecutar la reubicación y el envío gráfico desde el flujo original. CORE sigue en otra prueba.

## Transferencias del aviso y primer VBlank
Actualización del hito anterior. El ELF reubica Tex1, ajusta la base a 0x2800 y produce cuatro cargas GIF IMAGE. pal_blocks compara los 118016 bytes en VRAM con la textura descomprimida desde el ELF, mediante una segunda fórmula de direccionamiento. graphics_dma comprueba también la separación de etiqueta y datos y el rechazo de datos truncados.

El hilo principal alcanza 0x1024128. La prueba cambia al hilo registrado en 0x1000BC8, lo suspende en 0x1020CC4 y entrega un campo PAL al manejador registrado en 0x10145D8. Tras la llamada de despertar, el hilo prepara 640 × 512 y alcanza 0x10124C8. El cambio de contexto es dirigido por la prueba, la finalización DMA es síncrona y el reloj es virtual. Faltan la planificación autónoma, el resto de la lista de dibujo y la ejecución continua hasta CORE.TT. El visor continúa siendo independiente.

## Primera presentación desde la lista del ELF
Ejecutar verify.cmd con la ISO PAL local y después Arranque-PAL.cmd. El segundo comando usa los bloques y los recursos de build creados por el primero. No utiliza notice.bmp. El modo probe.exe --window-test comprueba una muestra de los píxeles de la ventana GDI. El BMP generado por pal_blocks queda en build/pal-frame.bmp.

El inicio de sesión de prueba guarda el contexto del hilo principal al iniciar el hilo 3. SleepThread devuelve el control al hilo principal. La recepción SIF0 queda armada y se instala el manejador 0x1023f30. La lectura de SMFLAG en 0x10211b4 queda pendiente hasta recibir la señal del IOP. No se inyecta CMDINIT. El reloj virtual despierta al hilo 3 mediante el manejador de VBlank del ELF. Esta planificación cooperativa solo cubre la ruta observada. CORE.TT se comprueba por separado.

Se procesan NEXT, DIRECT y GIF REGLIST para la ruta de sprite indexado del aviso. Las dos superficies RGB se seleccionan desde DISPFB2. La prueba comprueba 14 presentaciones a intervalos de dos campos PAL, negro inicial, brillo creciente y meseta final. El límite es de la prueba. El backend de CPU omite la profundidad de las tiras de borrado y no implementa el GS completo. No se ha contrastado la imagen con una captura de consola.

Referencias de SIF en [ps2sdk](https://github.com/ps2dev/ps2sdk/blob/master/ee/kernel/src/sifcmd.c) y [números de syscall](https://github.com/ps2dev/ps2sdk/blob/master/ee/kernel/include/syscallnr.h).

## Ruta PAL hasta la apertura del mando
El límite SIF anterior queda superado mediante servicios de alto nivel en tests/flow.hpp. El ELF emite cuatro paquetes de inicialización y un reinicio con rom0:UDNL y la ruta de IOPRP300.IMG. Tras reiniciar se validan 13 envíos. El receptor local emplea identificadores privados, respuestas síncronas y los manejadores recompilados del ELF. La disponibilidad del disco se comprueba leyendo el descriptor ISO 9660. La respuesta de versión del servicio de disco usa metadatos de los módulos. Esta ruta está restringida a la secuencia PAL observada.

Se mapean segmentos de SIO2MAN, MTAPMAN, MCMAN, MCSERV y PADMAN. No se ejecutan sus instrucciones IOP. La capa local atiende las consultas de PADMAN, abre el puerto 0 y actualiza alternativamente dos bloques de 128 bytes en RAM desde XInput. pal_blocks verifica por separado la lectura de arriba y cruz y el estado desconectado mediante las funciones recompiladas del ELF.

El hilo principal se pausa en 0x100a090 tras abrir el puerto. La prueba mantiene el límite de 14 presentaciones del aviso. Falta integrar la inicialización de la tarjeta de memoria y la carga de CORE.TT en este mismo flujo. La prueba core_entry sigue siendo independiente.

## Estado PAL comprobado con Arranque-PAL.cmd

La sesión lee CORE.TT de la ISO, delega la descompresión en InspectCore.ps1 y recibe 5.370.984 bytes en la misma RAM. El ELF copia los segmentos a 0x100000 y 0x57c600. Se comprueban los bytes y el retorno 0x100008 en 0x1000604. El hilo principal espera al semáforo 8, termina el hilo del aviso y se elimina el semáforo. El ELF continúa hasta ExecPS2 en 0x10209F0. El runtime conserva la RAM y crea un contexto de ejecución para 0x100008 con dos argumentos. El registro de entradas TLB es parcial y no implementa traducción virtual general.

verify.cmd pasó 5 pruebas. InspectCore.ps1 -WindowTest comparó la ventana con el búfer en las presentaciones 14 y 126, con 348 y 0 muestras visibles respectivamente. El aviso se desvanece y la ventana queda negra. Esc cierra la prueba. XInput detectó un mando. No hay menú navegable todavía. La inicialización RPC de tarjeta representa ranuras vacías y no persiste partidas.

REA identificó SCES_533.72 como ELF MIPS (ev_727aa603363aa2d0d6b4a999799c2a7fa2be7a3911032615d3405ee7991bfb89). Sin proveedor de descompilación disponible. El análisis local del bloque en 0x50C7AC muestra un recorrido inverso de 308 entradas. WindowTest y core_entry alcanzaron 0x4ECBB0 dentro del primer inicializador tras comprobar 80 bytes a cero. La espera en 0x4FDFA4 corresponde a una comprobación separada del hilo auxiliar. Quedan pendientes el resto de la inicialización, la imagen del menú y su control.

Actualización de CORE.TT. Tras comprobar el estado inicial en 0x4ECBB0, la prueba cuenta retornos a 0x50C824 y comprueba el índice descendente. Han terminado 25 de 308. Parada en 0x575768 con retorno 0x4731CC. Las cinco pruebas pasan. La exploración automática parte de las últimas 48 entradas de la tabla y limita las llamadas directas. REA ev_e37bbb0a1e061156a43a51aa562ccd40c2171b6144e70f57761b8216ba8bafa7 solo describe el ELF exterior. El contador procede de la ejecución local.

Siguiente prueba PAL. 39 retornos de 308, parada 0x4F9BEC desde 0x512908. Se admiten semáforos de CORE con límites del descriptor y destinos indirectos 0x548FB8 y 0x549068. El tratamiento de 0x467D68 como longitud de cadena es una inferencia del bucle y del uso en 0x46099C, pendiente de comparación con PS2. REA ev_22977daf2d147bc96ffb1dd4fe65fe7a1037353b0af1af2849e8f1377638e6d9 corresponde al examen estático de 256 bytes en el bloque inicial. El recuento procede de core_entry. 5/5 pruebas locales.

CORE.TT alcanza 65 retornos comprobados. Parada 0x56AC88, retorno 0x56AB4C. Copia de memoria 0x4F9BEC y traducción de DIVU en el bloque 0x480794. verify.cmd 5/5. REA ev_e736e0d137df05fd4bc96c7fed8a63a6067754aa6e7c986eabf3efa16b9025cb inventaría cadenas del segundo segmento, sin demostrar acceso al menú.

CORE.TT alcanza 195 retornos verificados en core_entry, parada 0x340260 desde 0x3402B0. La prueba exige al menos 193. Se exploran las 308 entradas y se amplía la cobertura de funciones cortas, sin asumir que todos los bloques estén traducidos. verify.cmd 5/5. REA ev_0300ffb57133c55dec2ca23cc5563438aeb91c619f8b58d129ae19102474d213 corresponde a la inspección estática de 512 bytes desde 0x5DEB60. No valida ejecución ni menú.

Prueba PAL core_entry. 247 retornos de 308 observados, mínimo de regresión 244. PC 0x479AE0, RA 0x27354C. Se reconocen funciones cortas de hasta 16 instrucciones y se exploran llamadas adicionales de los constructores. verify.cmd 5/5. REA ev_a98fc333974e25172f9695ce9ff6625a309810609fd67e46f08f1f79bf323a2c examina 256 bytes del segundo segmento desde 0x5821C0. La traza dinámica procede del runtime local. Menú y navegación pendientes.

CORE.TT completó los 308 retornos de la tabla. core_entry exige el total exacto. verify.cmd 5/5 y WindowTest alcanzan PC 0x478910, RA 0x478538. XInput detectó un mando. La ventana mostró el aviso y acabó negra (348 y 0 muestras visibles). Falta el menú. DIV.S usa precisión simple de host con guardas, sin validación de redondeo en consola. Se registra la prioridad del hilo principal sin planificación preventiva. REA ev_1fe8d5b81139d8ec8032e005297abc415efc292561b33ed0970f26d9fb2fe60d solo examinó datos desde 0x5DEB48, los retornos proceden de la traza nativa.

Tras 308 retornos, CORE actualiza el búfer SIF y enlaza 0x80000592 y 0x80000593. Se verifican cinco paquetes y modo DVD. Respuestas de compatibilidad parcial, sin ejecución completa del IOP. PC 0x4FEB10, RA 0x500E18. verify.cmd 5/5 y WindowTest con mando detectado y 348 muestras visibles seguidas de cero. Menú pendiente. REA ev_5da60ad2dc967447ca83b8d8af460f016e77e9618c26791566e52ca6e4dfa0fe corresponde a una búsqueda estática en 0x5DEAA8. Los destinos se comprobaron leyendo palabras y mediante la traza.

Tras 308 inicializadores, CORE reinicia el IOP, restablece SIF y crea los hilos 3 y 4 con prioridades 64 y 24. Se activa el hilo 4 por prioridad. Planificación parcial. La llamada SetGsCrt configura PAL entrelazado con modo de cuadro 1. Parada 0x4C8E00, retorno 0x4C8964. verify.cmd 5/5. WindowTest detectó 348 muestras visibles y después cero. XInput sin mando en esta prueba. No se ha alcanzado el menú.

Tras 0x4C8E00, core_entry y WindowTest comprobaron 2336 bytes de VU0 y 16368 de VU1 contra la RAM de CORE. Dos campos PAL con incremento del contador de vídeo y reactivación del hilo 4. ROMVER ausente, se usa la rama de error original. PC 0x473288, RA 0x100E14. 5/5 pruebas. Aviso seguido de negro, XInput 0. REA ev_76817fc0fb976769fda48eeb9cf11775453b0c52abb0dba4acd29876c47a11b7 inspeccionó datos desde 0x59F290. La verificación de transferencias procede de la ejecución local.

## Continuación desde 0x473288

El planificador deja ejecutar los hilos 1, 3 y 4 durante las esperas, conserva el contexto y despacha dos manejadores de campo. Se observaron dos campos PAL, 308 inicializadores y la petición SIF 12 en 0x4FE324 con retorno 0x50104C. LOADFILE responde a 0xFF leyendo la palabra del módulo en IOPRP300.IMG. Se mapearon SIO2MAN, MCMAN, MCSERV y SIO2D en memoria local. La siguiente petición es DBCMAN.IRX. Este mapeo parcial no ejecuta los módulos IOP.

verify.cmd superó 7 de 7 pruebas. XInput devolvió 0. No se validaron el menú ni la navegación. Tras compilar, tools/TraceCore.ps1 -Extend 8 permite seguir llamadas a bloques pendientes. Las peticiones de servicio requieren revisión manual. Los datos generados permanecen en build.

REA ev_c355f4db76dcbe0c2dcbff26643d2e70e285e43497cdd308e6f0a5050ac333a4 identificó referencias estáticas a /tt.vol y pad2/ds2u_d.irx. La traza aún no demuestra acceso a esos recursos.

## Servicios IOP a partir del paquete 12

La imagen PAL aporta 16 ficheros IRX. La prueba independiente iop_inventory valida el segmento de carga, la identidad y los identificadores de servicio esperados. CORE sigue su propia secuencia de peticiones. El mapeo HLE admite las solicitudes observadas y no ejecuta las instrucciones de cada módulo del IOP.

- DBCMAN registra 0x80001300 y devuelve la versión leída en el desplazamiento 0x2714 del segmento. Se han observado dos canales con búferes dobles. El estado sin periférico devuelve −12. La entrada de XInput todavía no está conectada a estos canales.
- MCSERV 0x15 usa la entrada 26 de MCMAN y la 59 de SIO2MAN. Se usa una ranura por puerto, sin multitap. Se conserva el estado sin tarjeta con detección fallida, sin escribir en el disco. El callback 0x4DFEE0 lee tipo, espacio libre y formato en +0, +4 y +0x90.
- PDICDVD expone 0x50434456 y 0x50636476. Se observó el registro de un bloque de estado de 64 bytes en 0x7748C0. El estado inicial es inactivo. Queda implementar el seguimiento de transferencias.
- PDIUSB enlaza el servicio inverso registrado por CORE en 0x501F48. Se verifican el identificador, la función y el búfer. Los controladores USB registrados se consideran sin dispositivo conectado.
- La prueba graphics_dma comprueba la limpieza de 512 páginas en 16 franjas de 64 píxeles. La lista se observó mientras se investigaba una espera errónea de la tarjeta. El resultado negro de esa lista no demuestra la llegada al menú.

Las evidencias estáticas locales de REA corresponden a DBCMAN (ev_f250d9476f246e357fde2339cdaf4bf4e0547c1856b1681df2033284f34ae322), DS2U_D (ev_3465414e2980af33917d554afe53d0f943cf31053f726a6314abb2c0e158124b) y PDICDVD (ev_e5c752c80993fc6d3cfafbfb04799ae73ade4be8345882e9f074c4890401b23f). Los detalles de control se contrastaron con el código local y las trazas de los paquetes.

### Lecturas de la ISO solicitadas por CORE

Tras la petición de USTORAGE, la sesión ha mapeado 14 módulos. El inventario independiente también incluye MTAPMAN y PADMAN, usados por el ELF inicial. Las altas de los servicios no comprueban reproducción de sonido, datos de mandos ni escritura de tarjetas.

El hilo 14 ejecuta solicitudes al servicio PDICDVD 0x50434456. La lectura inicial de 2048 bytes del sector 16 llega a 0x770500. La suma ponderada calculada por el código recompilado en 0x469780 coincide con 0xE1BEB7. Se vuelve a calcular sobre los bytes recibidos y se valida al registrar la petición 2. El sector 261 contiene la entrada de TT.VOL, con inicio en 106972 y tamaño de 2954696704 bytes. El sector 115725 está dentro del volumen. Se observaron dos solicitudes de 64 y 154816 bytes desde ese mismo sector, por lo que las dos lecturas se solapan. core_entry calcula los límites desde el directorio leído y contabiliza las solicitudes que están dentro de ese intervalo.

### Primera transferencia PDISTR

La operación 3 abre el recurso del sector 115809 con longitud 46353 y capacidad 32768. La operación 4 alterna dos destinos EE con solicitudes de 16384 bytes. La implementación limita la copia al final del recurso y deja el destino intacto en la petición posterior al final. CORE ejecutó el cierre por operación 2. El modelo es síncrono y todavía no se ha comparado la temporización con una consola. La prueba iop_inventory cubre recarga, alias de memoria, lectura parcial, fin de archivo y rechazo tras el cierre.

verify.cmd -DTT_FAST_TRACE=OFF superó 8/8 con 79 paquetes, 14 módulos y 46353 bytes transferidos. La siguiente parada fue 0x47A928 desde 0x430F78. El éxito de las pruebas cubre estos hitos del arranque parcial. No se ha observado el menú.

### Cuatro recursos en la ruta PAL

La traza en 0x42B1C0 registró las búsquedas de uk/tt.img, loading.img, ttloading.img y TTsystem.fnt. PDISTR abrió los sectores 115809, 115801, 115808 y 115833. La prueba exige los cuatro cierres con 46353, 12860, 1017 y 172524 bytes entregados. La suma es 232754 bytes. REA ev_6dde521b0eb8cc8efa9416f7008cd137fc7c3dbea5ba7fe3d03aaae9d6b33a61 confirmó cadenas de rutas. La asociación con las lecturas procede del orden de ejecución.
 
verify.cmd con TT_FAST_TRACE desactivado pasó 8/8. Parada 0x535500 desde 0x535440. Todavía no se ha verificado el dibujo de esos recursos ni la navegación con mando.
