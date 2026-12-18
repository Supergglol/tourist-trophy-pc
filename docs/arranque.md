# Arranque PAL y CORE.TT

Análisis estático. Tras ejecutar Launcher.cmd, repetir con `pwsh -File Analyze.ps1`. El script usa las direcciones de esta revisión y la diferencia VA-offset 0xFFF000 en ambos segmentos respaldados por archivo.

Desde 0x01000008 se observa inicialización de registros. El bucle de borrado prepara el intervalo [0x01043900, 0x010563EC), con escrituras de 16 bytes y cola de bytes. Incluye la celda de la prueba inicial. Antes de las primeras JAL aparecen SYSCALL con v1 igual a 0x3C y 0x3D en 0x010001C8 y 0x010001E4.

Las JAL de 0x010001E8, 0x010001F0 y 0x010001FC apuntan a 0x0102A110, 0x01021020 y 0x01009DD0. Si retornan, la de 0x01000210 lleva a 0x01000580. Allí 0x010005B4 llama a 0x010002E8.

Dentro de esa rutina, tres pares LUI/LW leen los punteros 0x0102F688, 0x0102F680 y 0x0102F684. Todos apuntan inicialmente a core.tt en 0x0103EF78. El valor de a3 se guarda en sp+0x10 en la ranura de retardo de 0x01000358. Si la rama 0x0100037C no se toma, se recupera en a0 antes de llamar a 0x01005468. Falta demostrar si esta llamada abre el archivo y qué ruta se toma en consola. Las llamadas indirectas de 0x010005D4 y 0x01000624 requieren resolver tablas en memoria.

CORE.TT tiene 1 855 359 bytes, entropía de Shannon global de 7,999884 bits/byte y ninguna firma ELF en claro. La cadena InflateBase del ELF no demuestra el método usado en CORE.TT. Siguiente paso: seguir el retorno de 0x01005468 hasta el primer consumidor del búfer y comprobar sus transformaciones antes de atribuir un formato.
