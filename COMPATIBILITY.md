# Tourist Trophy PAL · Windows x64

[Español](README.es.md) · [English](README.md) · [Build guide](BUILD.md)

## Resultados de desarrollo

La recompilación estática genera C++20 en el equipo del usuario a partir de su propia ISO PAL SCES-533.72 v1.00. Este repositorio contiene el recompilador, el entorno de ejecución y las pruebas. Las capturas de RAM, la BIOS, el código generado y las partidas se mantienen en local.

| Prueba | Resultado | Alcance |
|---|---:|---|
| Funciones del inventario estático | 24.529 indexadas | La presencia de una entrada no garantiza equivalencia |
| Saltos indirectos del inventario de partida | 586 | 10 con traza histórica, 317 con evidencia aislada o condicional, 259 sin destino concreto |
| Sitios pendientes con tablas candidatas | 209 de 259 | Falta demostrar qué objeto recibe la llamada |
| Transferencias de control | 2.344 comprobaciones | Incluye enlace y ejecución de la instrucción de retardo |
| Pruebas sobre capturas | 497 secuencias | Usan estados privados de desarrollo |
| Servicios | 1.056 comparaciones sin diferencias | Limitadas a las entradas de la batería |
| Lecturas de tarjeta | 168.064 comparaciones | Incluyen alineación, lecturas cortas y posición de archivo |
| Arranque en español | Límite 850 | 727 campos de vídeo, 128 interrupciones de temporizador y 725 informes de mando con guion |

El último lote cubre 14 llamadas indirectas de objetos en pila. Se ejecutaron 42 pruebas con fragmentos de código traducido en tres capturas. Las instrucciones intermedias y los métodos de destino aún requieren comprobación integrada. También se verificaron los límites del índice TLB en SCES y el tamaño de archivo que observa cada descriptor abierto.

Las pruebas anteriores cargaron 45 combinaciones de 31 circuitos y 26 motos. Se conservaron medallas de Novato 1 a 4 tras recargar. Falta validar campeonatos, premios, desbloqueos, progresión completa, multijugador y mando físico. Siguen abiertos el reloj de CP0.Random, rutas de excepción y servicios IOP, SIF/RPC y VU. El arranque no mide FPS ni acredita una carrera completa.

## Reproducción local

Tras configurar el proyecto según [BUILD.md](BUILD.md), estas pruebas técnicas pueden ejecutarse desde el entorno de compilación x64 sin conducir.

```powershell
cmake --build build --target coretest card_test
ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure
```

La auditoría ampliada de [AuditPal.py](tools/AuditPal.py) requiere artefactos locales de análisis. Consulte sus opciones con `python -B tools/AuditPal.py --help`. Un clon limpio carece de las capturas privadas necesarias para repetir toda la matriz. [PROGRESS.md](PROGRESS.md) conserva el historial, con los resultados más recientes al principio.

## English summary

This experimental source branch targets Windows x64 and a user-supplied PAL disc image. The Spanish boot test reached its capture limit. Of 586 indirect sites in the original review set, 10 have historical traces, 317 have isolated or conditional evidence and 259 still lack a concrete target. These counts do not measure gameplay completion. The current checks cover stack-based dispatch, TLB index validation and virtual memory card behavior. Full progression, rewards, physical controls and multiplayer remain unverified. No new installer accompanies this source update.
