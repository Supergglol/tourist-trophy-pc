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
