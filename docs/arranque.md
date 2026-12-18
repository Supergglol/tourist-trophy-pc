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
