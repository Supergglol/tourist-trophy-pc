# Tourist Trophy PAL · registro del primer hito

## Repetición local

Desde la raíz, en PowerShell, ejecutar `.\verify.cmd`. Para otra ruta usar `.\verify.cmd "-DISO=C:/ruta/disco.iso"`. Requiere VS 2022 Community con VC x64 en la ruta estándar, clang++, CMake, Ninja y 7z en PATH. Probado con Clang 23.1.4, CMake 4.5.0-rc2, Ninja 1.13.2 y 7-Zip 26.05. El script extrae únicamente el ELF a build, genera blocks.inc, compila probe.exe y ejecuta CTest. No garantiza binarios idénticos entre versiones. Usar solo la edición analizada. El importador comprueba estructura y patrón parcial, no autenticidad.

## Observaciones

ISO de 3 173 777 408 bytes, volumen TOURISTTROPHY. SYSTEM.CNF declara BOOT2 SCES_533.72, PAL y VER 1.00. ELF32 little endian EM_MIPS de 281 596 bytes, SHA-256 7C8BF6210F49CABEC47C064B8A0D33839C5875EBC4E1F2C080ACBA5FCDBB92F7. Entrada 0x01000008.

| PT_LOAD | Offset | VA | Bytes de archivo | Bytes en memoria |
|---|---|---|---|---|
| RWX | 0x1000 | 0x01000000 | 0x2F668 | 0x2F668 |
| RW | 0x30680 | 0x0102F680 | 0x14224 | 0x26D6C |

Se observaron IOPRP300.IMG y módulos SIO2MAN, SIO2D, DBCMAN y MTAPMAN. Su presencia no demuestra uso. CORE.TT mide 1 855 359 bytes y no empieza por la firma ELF. Su función, formato y posible carga de código siguen abiertos.

## Resultado

Los offsets 0x1230 y 0x1240 corresponden a 0x01000230 y 0x01000240. Ambos bloques contienen LUI y JR ra. En la ranura de retardo el primero ejecuta LW desde 0x01043980 y el segundo ADDIU para producir 0x01043984. Ambas direcciones caen en la zona sin respaldo de archivo del segundo segmento. No se asignaron nombres funcionales ni se comprobó su alcanzabilidad.

CTest pasó 1/1. Se probaron 0, 1, 0x7fffffff, 0x80000000 y 0xffffffff con una celda sintética, dos destinos de retorno y un centinela en la mitad alta de v0. Referencia calculada manualmente. llvm-objdump -d build/probe.exe confirmó dos funciones x64 separadas con movslq y carga inmediata respectivamente. Falta contraste con hardware. El generador solo admite esta forma de tres instrucciones y no ejecuta el arranque.

## Decisión y hoja de ruta

1. Mantener C++20 como representación intermedia portátil. [N64Recomp](https://github.com/N64Recomp/N64Recomp) aporta un precedente. [PS2Recomp](https://github.com/ran-j/PS2Recomp) documenta análisis ELF, generación C++, MMI, VU0 y servicios parciales. Antes de adoptarlo, fijar una revisión, revisar su generador y comparar ambos bloques con estas pruebas. No se ejecutó ni se verificó compatibilidad. [Ghidra EE](https://github.com/beardypig/ghidra-emotionengine) es candidato para referencias cruzadas. [radare2](https://github.com/radareorg/radare2) anuncia MIPS, insuficiente para asumir cobertura EE. Ninguno de los tres se encontró en PATH. LLVM local rechazó mipsel en objdump pero funciona como backend x64.
2. Seguir el flujo desde la entrada, identificar llamadas, syscalls y lecturas de disco. Localizar referencias a CORE.TT y determinar si hay código cargado posteriormente antes de estimar cobertura. [OpenAdhoc](https://github.com/Nenkai/OpenAdhoc/) incluye GT4 y TT en su alcance de scripts. No acredita igualdad del motor ni de las físicas.
3. Mapear PT_LOAD con inicialización a cero, comprobar alineación y excepciones, validar saltos indirectos y retardados con trazas de referencia. Añadir MMI de 128 bits y flotantes solo con vectores diferenciales. Rechazar operaciones desconocidas.
4. Registrar servicios realmente usados. Separar llamadas EE, DMA e interrupciones de RPC SIF e IOP. Verificar orden y sincronización antes de sustituir servicios de disco, mando, guardado y audio.
5. Capturar cadenas DMA/VIF, identificar microprogramas VU y comparar paquetes GIF antes de dibujar con Vulkan. Contrastar profundidad, mezcla y framebuffer con capturas PAL. Medir cadencia original antes de separar presentación y simulación.
6. Validar arranque, menús, carreras, licencias, repeticiones, persistencia y sesiones largas con entradas repetibles. Posponer mejoras de PC hasta lograr paridad.
