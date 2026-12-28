# Relevo vigente · carrera PAL

## Objetos en pila y tamaño por descriptor · 259 pendientes

273 a 259 sin destino concreto, 209 con hipótesis de tabla, 576 sin transferencia histórica. GeneratePalIndirectTests.py sigue 6 llamadas y 14 sitios adicionales con 42 pruebas sobre tres capturas (162 paired). Fragmentos de constructores, JAL, guardias seleccionadas y sufijos JALR con datos auxiliares. No se ejecutan cuerpos completos.

Tarjeta MCMAN corrige tamaño por descriptor, tests 85–87. Lector previo ve EOF en 5 tras ampliación a 10, al reabrir ve 10. Kernel SCES 102c508 llama a 102c4f8, seis pruebas de límites y estado.
python -B tools/GeneratePalIndirectTests.py
Con vcvars64, cmake --build build --target indirect_test coretest card_test indirect_fuzz (build/swarm-stackpaths.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure 2/2.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-stackpaths-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias, 168064 lecturas MCSERV.
pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-c3338d2e-6770-482d-8107-22d2d221ef3d. ES 850, 727 campos, 128 interrupciones, 725 DS2U_D, 16892 pares, ninguna escritura al slot 124 y hash de copia intacto. Siguiente lote member:20/c y member:1c/24. Sin jugar ni modificar build pública. Sin candidata completa.

## Continuación de receptores, TLB SCES y DMA de escritura · 273 pendientes

283 a 273 sin destino concreto, 212 con hipótesis de tabla y 576 sin transferencia histórica. GeneratePalIndirectTests.py añade 10 sitios con 30 casos sobre tres capturas (120 paired en total). Comprueba ramas de 10e5e8, nulo y no nulo para 10e784 y pasos por argumento y pila en 10e9c0, 10eda0, 10f0a0, 10f3a8 y 10f518. Solo fragmentos aislados con memoria auxiliar y conservación de objeto condicionada al camino, sin probar rutas completas.

MCMAN evita truncar con lector activo (-43), pruebas 83–84 y rollback. MCSERV 6 valida DMA tras escribir prefijo y por bloque, pruebas de error sin DMA, cero bytes y 5+8192+109. Kernel incorpora ocho envoltorios SCES restantes. Falló pal_services línea 120 al esperar escritura con segmento 6, y 125 al probar 5. Revisada rutina 80075038 en copia 5a7ae8. Prueba final mantiene rechazo de 6 sin consumir Random y verifica escritura con 3 para ±85. Muestras inyectadas, reloj real pendiente.

python -B tools/GeneratePalIndirectTests.py
Con vcvars64, cmake --build build --target card_test coretest indirect_test indirect_fuzz (build/swarm-continuation.log y swarm-sces-valid.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure tarjeta OK y pal_services OK tras repetir el afectado.
pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-1848aa58-ef4a-4d87-bc51-c87028f08c83. ES 850, 727 campos, 128 interrupciones, 725 DS2U_D, 16892 pares, ninguna escritura al slot 124 y hash de copia intacto.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-continuation-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias, 168064 lecturas MCSERV. Próximo lote rastrear s1 en 10b560, 10dc50, 10fdfc, 110410 y 1110f0. Sin jugar ni modificar build pública. Sin candidata completa.

## Dos receptores y DMA de lectura · 283 pendientes

313 a 283 sin destino concreto, 214 con hipótesis de tabla. 576 siguen sin transferencia histórica. GeneratePalIndirectTests.py, tests/indirect.cpp y AuditPal.py añaden 30 sitios y 90 pruebas en tres capturas. Receptores de 262e78 y 263e30 con tablas 5bb118 (+134) y 5bac10 (+64), copias s6 → s2 → s0 y paso a 26e748 y 10e938. Ensayo de fragmentos generados con reserva no nula preparada, llamadas directas, instalación, enlace y despacho. No prueba rutas completas ni conservación por el código intermedio. Etiquetas ausentes 10e134 y 10e28c resueltas incluyendo BEQ y delay slot por la rama no tomada.

RPC corrigió MCSERV 5 en flow.hpp y pal_card_rpc.hpp para validar tramos DMA realmente transferidos. Pruebas en tests/card.cpp verifican alineación, direcciones, longitudes y descriptor inválido sin DMA. Agentes de tarjeta y kernel alcanzaron límite de uso. Se verificaron cambios de tarjeta locales, sin atribuir cambios nuevos al kernel.

python -B tools/GeneratePalIndirectTests.py
Con vcvars64, cmake --build build --target indirect_test card_test coretest indirect_fuzz (build/swarm-paired.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure 2/2.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-paired-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias, 168064 lecturas MCSERV.
pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-b10bd634-5d4c-4a24-b752-44824c45632d. ES 850, 727 campos, 128 interrupciones, 725 DS2U_D, 16892 pares, ninguna escritura al slot 124 y hash de copia intacto. Siguiente paso 10e5e8 con ambas ramas, 10e784 con guardia y trazado de otros llamadores de 26e748. Sin jugar ni modificar build pública. Sin candidata completa.

## Paso de objetos entre funciones · 313 pendientes

323 a 313, 233 con hipótesis de tabla. 576 sin transferencia histórica. PalHeapTargets.py y GeneratePalIndirectTests.py rastrean el argumento de JAL desde la reserva y constructor hasta el registro s0 de la función llamada. Diez sitios member:64/2d4, ocho tablas, 30 pruebas adicionales en tres RAM (497 secuencias, 79 sitios heap). Se ejecutan fragmentos JAL, delay slot, copia del argumento y sufijo JALR. Evidencia condicionada a que se conserve el receptor y la tabla durante el código intermedio. Búsqueda de llamadores limitada a 100000..11ffff. Siguiente paso seguir copias entre registros como 10dfc4 y origen de s6 antes de 10e070. No extrapolar a 3f6878.

MCSERV GetDir con cero registros retorna antes de montar, leer ruta o DMA según b68..c44. MCMAN conserva bits 1800 en creación según 9bcc y 9c98. Pruebas 72–76 de tarjeta. Kernel 13/14 refleja vectores de excepción en RAM 15900+4*code y aplica marco EUR. Fallo inicial en pal_tlb_cases.inc línea 74, syscall 13 con Status 3 y EPC 511fa0 heredados de BREAK. Restaurar State solo no bastaba. pal_tlb_tests.inc aísla CP0 de Machine y restaura contexto de refill. Comprobación de EXL conservada.

python -B tools/PalHeapTargets.py y python -B tools/GeneratePalIndirectTests.py. Con vcvars64, cmake --build build --target indirect_test indirect_fuzz coretest card_test (build/swarm-forward.log, recompilación de coretest en swarm-cp0-isolated.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure tarjeta OK y pal_services OK tras repetir el afectado.
pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-e1103ebf-cfb3-4e0f-9f40-0db4e4c70247. ES 850, 727 campos, 128 interrupciones, 725 DS2U_D, 16892 pares, ninguna escritura al slot 124, hash de copia intacto.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-forward-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias, 168064 lecturas MCSERV. Pendientes entrega completa de excepciones y Random real entre otros. Sin jugar ni modificar la build pública. Sin candidata completa.

## Tablas por nombre, MCSERV 14 y TLB reubicado · 323 pendientes

334 a 323 sin destino concreto, 243 con hipótesis de tabla. Persisten 576 sin transferencia histórica. GeneratePalIndirectTests.py, tests/indirect.cpp y AuditPal.py identifican tablas por base, tamaño y cálculo del final en el buscador. Primer intento detectó también carga +8 en 332eec, ampliado a ambos campos +4/+8 de registros de 8/12 bytes. 11 sitios, 83 combinaciones por captura, 249 despachos y 33 ramas nulas en tres RAM. Se inyecta resultado de búsqueda en v0, sin demostrar la búsqueda ni la ejecución del destino.

MCSERV 14 en tests/flow.hpp y pal_card_rpc.hpp copia DMA de 64 bytes desde word(4) según mcserv-analysis.txt 2154..2178. MCMAN 16 normal en pal_card.hpp según 1d9c → 7a18 y 4d0. Pruebas 64–71 tests/card.cpp para fechas, atributos, máscara 180f de directorio, renombrado, errores y remontaje. Modo privilegiado pendiente. Kernel 102c4f8 en flow.hpp y pal_tlb_cases.inc usa tabla instalada y retorno EUR, pal_tlb_tests.inc comprueba 47/48 y EPC. Check-PalKernelContracts.py verifica SCES y CORE.

python -B tools/GeneratePalIndirectTests.py
Con vcvars64, cmake --build build --target card_test coretest indirect_test indirect_fuzz (build/swarm-lookup.log y swarm-lookup8.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure 2/2.
pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-b766d511-04af-4b7f-aab8-a6ed72ba6150. ES 850, 727 campos, 128 interrupciones, 725 DS2U_D, 16892 pares, ninguna escritura al slot 124, hash de copia intacto.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-lookup-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias, 168064 lecturas MCSERV. Próximo lote rastrear 436f90 y constructor 436a70, tabla 5da308 y campo 8c → 436e98. Verificar si 447cf8 sustituye el receptor antes de 3f6878 y siguientes. Sin jugar ni cambiar exe público. Sin candidata completa.

## Lote de objetos, MCSERV 15 y TLB · 334 pendientes

348 a 334, 243 con hipótesis de tabla. GeneratePalIndirectTests.py, tests/indirect.cpp y AuditPal.py comprueban 14 sitios 225548..2256b4 en tres capturas, 42/42. Orden de constructores de 224bd8 y matriz por fila de 1b4 revisados en CORE. Se ejecutan fragmentos de instalación de tabla y despacho con puntero preparado, no el ciclo de vida completo. Destinos condicionales 22c870, 22f120 y 22b858. Siguen 576 de 586 sin transferencia histórica.

MCSERV 15 en flow.hpp y pal_card_rpc.hpp, MCMAN 1ffc → ad40 → a5b0 en pal_card.hpp. tests/card.cpp 58–63 cubren borrado virtual, errores, listado, fallo de persistencia, espacio y remontaje. Restauración sin registros borrados sigue sin soporte. TLB positivo 85–89 con prólogo y retorno EUR 8000029c..328 en pal_tlb_cases.inc, blocks.cpp y pal_tlb_tests.inc. Check-PalKernelContracts.py verifica referencia. Pendientes 102c4f8 reubicado y reloj Random.

python -B tools/GeneratePalIndirectTests.py
Con vcvars64, cmake --build build --target indirect_test indirect_fuzz coretest card_test (build/swarm-object.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure 2/2.
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-object-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias y 168064 lecturas MCSERV.
pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en build/swarm-copy-7a342820-aea0-4607-bf2c-d95d51b68094. Arranque ES 850, 727 campos, 128 interrupciones, 725 DS2U_D, 16892 pares, ninguna escritura al slot 124, hash de copia intacto. Sin jugar ni cambiar exe público. Próximo lote member:4/8c y 4/6c, revisar MCSERV 14 y DMA. Sin candidata completa.

## Lote de formato PAL · 348 pendientes de destino concreto

De 364 a 348. GeneratePalIndirectTests.py, tests/indirect.cpp y AuditPal.py comprueban 16 JALR 5003b0..5007e8 con tres callbacks 500828, 500880 y 5008a8 en tres capturas. 144/144 secuencias aisladas con instrucciones de materialización, guardado de a0 en sp+44 en 4ffb4c, recarga, enlace y delay slot. Cinco llamadores constantes, 5008f4 reenvía argumento dinámico. No se ejecutó el formateador completo. Persisten 576 sin transferencia histórica y 257 de los 348 con hipótesis de tabla.

Tarjeta en pal_card.hpp y tests/card.cpp según MCMAN 9360..9388 y 7f7c. Creación implica escritura antes de comprobar conflictos, sin conceder lectura. Escritura vacía conserva posición sin extender. tests/pal_tlb_tests.inc añade 24 pruebas de ASID, G, PageMask 6000 y memoria en fallo. CTest 2/2. RPC pendiente en tests/flow.hpp para MCSERV 14 y 15, revisar build/mcserv-analysis.txt 616..623 y contrato MCMAN antes de implementar. Sin evidencia de uso en arranque.

python -B tools/GeneratePalIndirectTests.py
Con vcvars64, cmake --build build --target indirect_test indirect_fuzz coretest card_test (logs swarm-create y swarm-format, avisos de enlace). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure
& ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac > build/swarm-format-audit.log
Auditoría 4/4, 1056 comparaciones sin diferencias, 168064 lecturas MCSERV. Próximo análisis de procedencia en member:0/5c y member:4/8c. Sin jugar ni modificar la build pública. Aún sin candidata completa.

## 28/12/2026 · 364 saltos sin destino concreto tras la auditoría

De 427 a 364 por 63 destinos condicionales. De los 586 iniciales solo 10 tienen transferencia histórica, quedan 576 sin esa evidencia. 257 de los 364 tienen hipótesis de tabla. Las 24.529 funciones indexadas no acreditan equivalencia ni jugabilidad.

GeneratePalIndirectTests.py, AuditPal.py, tests/indirect.cpp y pal_caller_tests.inc verifican 53 sitios en tres capturas (159 casos, build/pal-chains.tsv). 14 encadenan 303690 y 304280, 23 usan 584180+30 → 5d9f40+14 → 42d250 y 16 dependen del objeto de 26e748 y su tabla intacta. Constructor 274248 ejecutado 3/3, tabla 5bd880 en +974 y destino 2742e8 con argumento 3. PalHeapTargets.py añade 10 load:4 hacia 1d6b70 con ambas ramas en cuatro sitios, 69 en total. 467 secuencias de captura, 2344 comprobaciones de transferencia y 18213 pruebas condicionales de tabla.

tests/flow.hpp instrumentado bajo TT_TRACE_TRANSFERS. pwsh -NoProfile -File tools/Test-PalTransfers.ps1 en copia ES llegó a 850, 727 campos, 128 interrupciones y 725 DS2U_D. 16892 pares, sin slot 124, tarjeta copiada sin cambio de hash. 240 llamadas al lector desde otros cinco sitios, sin acreditar los 23.

Pruebas TLB -85 a -88 en tests/pal_tlb_cases.inc y pal_tlb_tests.inc con retorno ERET y estado CP0. python -B tools/Check-PalKernelContracts.py verificó EUR 4/4 y 39/39. Random inyectado, reloj real pendiente. src/runtime/pal_card.hpp invalida descriptor tras -3 de espacio agotado según FUN_0000170c en build/mcman-analysis.txt. tests/card.cpp comprueba -4 y conserva 8192 bytes tras reabrir.

Con vcvars64 y procesos libres, cmake --build build --target coretest card_test indirect_test indirect_fuzz. Ninja -n sin trabajo. ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure pasó 2/2. 1056 comparaciones de servicios sin diferencias y 168064 de lectura MCSERV. ./build/indirect_fuzz.exe -runs=250000 -max_len=6 -seed=53373 sin fallo, incluye entradas descartadas.

python -B tools/AuditPal.py --check --edges build/swarm-copy-9f41279b-3e01-40ff-baac-e383fa5f7f40/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac
Resultado en build/swarm-forks-audit.log, cuatro códigos cero. Conservar trace.log junto a edges. Próximo lote member:4/8c, member:4/6c, member:0/5c y load:44. Pendientes excepciones, SIF/RPC, VU y audio. Sin jugar ni sustituir el ejecutable público. Sin candidata completa.

## 28/12/2026 · Relevo posterior, flujo de registros, constructores y CP0

Comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. En vcvars64 cmake --build build --target coretest card_test indirect_test indirect_fuzz. Último ninja -C build -n coretest card_test indirect_test indirect_fuzz sin trabajo pendiente. Ver build/swarm-cp0.log, swarm-heap-loader.log y swarm-heap-tails.log. CTest pal_services y card_persistence 2/2. Servicios 85 a 89 redirigidos a sus rutinas PAL instaladas y arranque 102c4f8 al SetTLBEntry reubicado. Pruebas sobre 48 índices y CP0, índice inválido y muestra de TLBWR inyectada. Random real sigue pendiente. Tarjeta MCMAN corrige seek de 32 bits con saturación a cero y errores -4/-5 de descriptor y permiso. Test-PalTransfers.ps1 ES en copia llegó a 850 con 727 campos, 128 interrupciones y 725 informes DS2U_D. Sin jugar ni editar el exe público.

Auditoría vigente desde raíz con & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-ccb296aa-3d91-42ac-9e2f-3995d289a927/trace.edges.tsv --heap-logs build/swarm-decomp0.log build/heap-f2d2cfeb-ba2e-4918-9f4e-a4a1a0dde6ac
Usar los flags completos para no perder grupos al regenerar. Sin --check genera los fixtures para recompilar indirect_test si cambian. Para renovar las diez pruebas de constructor usar pwsh -NoProfile -File tools/Test-PalHeap.ps1 y pasar la carpeta nueva a --heap-logs. No ejecutar dos coretest. Ver build/swarm-heap-audit.log y pal-audit.json. 4/4 suites correctas. 1056 comparaciones de servicios sin diferencias, 168064 de lectura, 2344 de transferencias, 425 secuencias aisladas y 18213 comprobaciones de tabla.

De los 528 anteriores se identificaron 9 sitios por ejecución desde constructores originales de pila en --pal-caller (incluidos 109914 y 10993c hacia 531c90), 33 destinos condicionales por PalGraphTargets.py (unión de registros por ramas, hipótesis de RAM estable y convenio de llamadas) y 59 condicionales por PalHeapTargets.py. Son 101 avances de distinta fuerza, no 101 rutas de juego demostradas. De los 586 de base, solo 10 se observaron en traza histórica adicional. 12 por llamador aislado en total, 30 de snapshots, 15 sufijos ABI, 33 de grafo y 59 de tabla de constructor. Quedan 427 sin destino concreto, 310 con hipótesis de tabla.

Errores del ensayo de constructores: las copias sin estado de hilos o SIF fallaron en 4fde94 y 4fe324. En el arranque 420 el primer límite de prueba de 100000 transiciones fue insuficiente durante la descompresión. Se amplió solo el ensayo sin modificar el watchdog de Session. TT_CHECK_HEAP en coretest sin tarjeta ejecuta un constructor al final de cada proceso de prueba con dirección de objeto y pila de ensayo. Verificados 10/10 retornos y tablas a +64 hex. Por separado se reprodujeron los 59 sufijos en tres RAM con esa tabla, incluidos siete delay slots con condición explícita de caída. No se ha demostrado continuidad del receptor desde la asignación hasta el salto. Sigue pendiente completar esa cadena. Siguiente agrupar load:4 (41), member:30/14 (23), member:0/44 (19), revisar posibles alias y continuaciones. Siguen abiertos Random, excepciones, IOP/SIF, VU y audio. Sin candidata completa ni publicación.

## 28/12/2026 · Relevo posterior, llamadores PAL reales en aislamiento, GetDir y vectores

Antes de compilar consultar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. En vcvars64 usar cmake --build build --target coretest card_test. Ver build/swarm-getdir.log y swarm-caller-batch.log. ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure dio 2/2. Servicios 13/14 ahora devuelven el puntero registrado o cero para código inválido según ROM EUR, 14 casos nuevos. MCSERV op13 GetDir modo de 16 bits, petición cero sin consumo, negativo sin DMA y validación por cada registro de 64 B, sin tope arbitrario 8192. Cinco pruebas nuevas. pwsh -NoProfile -File tools/Test-PalTransfers.ps1 dio límite 850, 727 campos, 128 interrupciones, 725 informes DS2U_D. Dos consultas GetDir y lecturas de 153344 y 64 bytes, hash de copia ES conservado. build/swarm-copy-7236f7ad-251a-4991-8cde-a4f8b7ce1c46/trace.log. Los dos --lesson-replay sobre novice5-local.bin y novice6-local.bin solo copiaron registros del cargador en 27 pasos, sin conducción.

En build ejecutar coretest.exe --pal-caller con TT_TRACE_TRANSFERS=1. La primera prueba de despacho puro se detuvo en GetThreadId 4fde54. Ahora usa Session::advance con hilo principal y copias privadas, sin omitir la sincronización. En tres RAM, 9/9 pruebas de entrada 1063e0, 106410 y 1064c8. Con entrada a0=0, 1060f8 y 106170 → 101c60. En 106294 → 101d40 si contador 1, con 0 vuelve sin llamar. No se ejecuta el destino final. Resultados de aislamiento, no de campaña.

Desde raíz & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check --edges build/swarm-copy-829c14fd-da00-4907-9b1a-56ef5b0ddb2e/trace.edges.tsv y después Python -B tools/PalCallerTargets.py. Usar --check para incorporar los llamadores, sin ello vuelve a la base de 531. Ver build/audit-callers.log, pal-audit.json, swarm-caller-audit.log y pal-caller-targets.tsv. 4/4 suites con código 0, 1056 comparaciones sin diferencias, 168064 de lectura, 2344 de transferencias y 18213 de tablas condicionales. De 586 hay 10 históricos, 30 de snapshots, 15 sufijos condicionales y 3 por llamador aislado. 528 sin destino concreto, 402 con hipótesis de tabla, 50 con candidatos de receptor del nuevo análisis. No confundir las 576 sin traza histórica con las 528 sin destino en pruebas. Siguiente propagar registros desde llamadores reales por ramas y llamadas, revisar 50 receptores sin imponerlos. Persisten Random, excepciones, SIF/RPC, VU y audio. Sin candidata ni modificación del ejecutable público.

## 28/12/2026 · Relevo posterior, compilación por partes y saltos aislados

Antes de compilar comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. En vcvars64 ejecutar cmake --build build --target coretest card_test. Se dividieron extra/live/menu en 3/3/6 unidades estables. InspectCore e IndexDispatch conservan fechas con contenido idéntico. Python -B tools/Check-PalParts.py --baseline verificó 97862 cuerpos idénticos a los originales de esta tanda. Reservar --baseline para esa comparación histórica. Ninja registró 74,804 s al cambiar la estructura y 12,663 s al cambiar después servicios, frente a 23,167 s en otro cambio de servicios anterior, cargas no idénticas. Sin cambios Ninja no tenía trabajo. No se ha enlazado el exe público. Ver build/swarm-split.log y swarm-refill.log.

Kernel implementa retorno -84 solo instalado hacia 50a100. Probados retorno de TLB por ERET con 29 GPR de 128 bits, HI/LO, SA y EPC y segunda entrega de BREAK en 50a318. No se ha implementado detección completa de fallos TLB ni reloj Random. MCSERV op6 escritura por bloques de 8192, prefijo y caso vacío. 168064 comparaciones op5, 1056 comparaciones de servicios sin diferencias. pwsh -NoProfile -File tools/Test-PalTransfers.ps1 hasta límite 850, 727 campos, 128 interrupciones, 725 informes DS2U_D. Copia temporal ES con hash conservado, 153344 y 64 bytes leídos. Las 16892 aristas coinciden byte a byte con la sesión anterior. Sin jugar ni mando físico.

Desde raíz usar & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --edges build/swarm-copy-829c14fd-da00-4907-9b1a-56ef5b0ddb2e/trace.edges.tsv para regenerar entradas locales, luego cmake --build build --target indirect_test indirect_fuzz con la comprobación previa. Repetir AuditPal.py con el mismo --edges y --check. Último resultado build/pal-audit.json y build/swarm-final-audit.log, tres pruebas con salida 0. En build ejecutar ./indirect_fuzz.exe -runs=250000 -max_len=6 -seed=53372. Ver swarm-fuzz-250k.log. Corregido enlace CRT MT de LibFuzzer en objetivo independiente. 250000 iteraciones sin fallo, incluye entradas cortas descartadas. No mide jugabilidad.

586 sitios pendientes de la traza base, 2344 comprobaciones aisladas de transferencia y delay slot correctas. Check-PalFieldEdges.py recupera 10 sitios históricos de ee-field-local.bin, quedan 576 sin ejecución observada. ResolvePalIndirect y FollowPalIndirect identifican 30 sitios con datos de tres copias RAM y 15 más si registros conservados y RAM sin cambios, en total 135 sufijos ejecutados. Estos últimos usan RAM de prueba para cargas laterales ajenas al destino. Quedan 531 sin destino concreto, 405 con candidatos estáticos. Dentro de estos, PalTableFixtures prueba 18213 combinaciones de receptor y tabla en 226 sitios, verificando destino, enlace y ajuste del receptor. La coincidencia de puntero en RAM no identifica el receptor real. No cerrar sitios por estas hipótesis. Ver build/pal-indirect-remaining.tsv, pal-indirect-follow.tsv, pal-table-fixtures.tsv.

Siguiente identificar receptor desde los llamadores y constructores, ampliar cobertura de excepciones, Random, IOP y VU. Mantener pruebas separadas de juego. Sin candidata 100 % ni publicación.

## 28/12/2026 · Relevo posterior, DECI2, BREAK, TLBWR y lectura RPC

Corrección de la hipótesis anterior sobre 124. En BIOS EUR 2.20 el vector 80000288 desvía a 800147f4 antes del fallback de tabla. Python -B tools/Check-PalKernelContracts.py verifica esa ruta y los cuatro protocolos iniciales. En dos arranques ES hasta 850 hubo 37 escrituras por ejecución en la tabla de servicios, ninguna para 124. Slot final a5a5a5a5 (relleno de RAM). Esto solo descarta sustitución en estas trazas. Implementado perfil DECI2 sin depurador. Los 12 wrappers PAL se ejecutaron en prueba aislada, -6 solo ruta de error. Pendientes transporte activo, envío alineado y colas de otros destinos. 167 wrappers, 82 sin caso, cero sin caso con JAL directo. No es equivalencia completa.

Comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. En vcvars64 cmake --build build --target coretest card_test (build/swarm-transfers.log y swarm-deci.log). ctest --test-dir build -R '^(pal_services|card_persistence)$' --output-on-failure 2/2. En la última compilación & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check salió 0, tarjeta y servicios OK, 1056 comparaciones sin diferencias más aserciones. BREAK registrado 4de090 → 50a200 → 50a2fc → 150000, comprobados contexto, EPC y Cause. TLBWR generado en 800750ac, prueba controlada de 17 ranuras con Wired 31, faltan muestras reales de CP0.Random, se mantiene error sin muestra. Sin huecos de emisión en las tres ventanas. MCSERV op 5 ahora usa DMA alineado y paquete de 192 bytes para extremos. Relleno no usado a cero.

Para repetir la prueba técnica sin jugar, desde raíz pwsh -NoProfile -File tools/Test-PalTransfers.ps1. Script empaqueta los comandos de las dos pruebas, usar proceso independiente. Último registro build/swarm-copy-450ed055-4526-4a03-9813-ca2024701ec7/trace.log y anterior build/swarm-copy-9bd83a86-0b1e-4d6b-9ca3-6530afc3fd22/trace.log. Python -B tools/Check-PalTransfers.py RUTA_LOG. TT_TRACE_TRANSFERS=1. TSV de aristas idénticos, 16892 pares, 1073 sitios CORE excluyendo retornos, 131 de 717 sin referencia calculada observados, 586 aún sin observar en ese conjunto. Sin destino pendiente en los observados fuera de retornos. Límite 850, 727 campos, 128 interrupciones, 725 informes DS2U_D. Sin Local step ni fallo. Tarjeta española temporal con hash idéntico tras leer 153344 y 64 bytes en flip 334. Guion de arranque, sin mando físico ni conducción.

Tercera ejecución con el script final, salida 0 y mismos recuentos en build/swarm-copy-5cf23c4e-652e-4b77-9fa9-fcceb438c705/trace.log. Sin instalación de 124.

Siguiente revisar reloj de EE y Random sin inventar contador, excepciones distintas de BREAK y retorno ERET, verificar destinos de 586 sitios por análisis de valores y callbacks SIF. Mantener el ejecutable público intacto. Aún sin candidata completa.

## 28/12/2026 · Relevo posterior, auditoría global y núcleo integrado

Compilados coretest y card_test, sin enlazar el ejecutable público. Sin campaña, partidas del usuario ni mando físico. REA FUNCTIONS.db ev_8e401815c98d5d2e1375f165b819438f1aa5c51da3c91b4fa0800a2b6f98f33c. Conservar cambios sin confirmar y archivos nuevos.

Antes de compilar comprobar Get-Process coretest,ninja,clang*,cl,msbuild -ErrorAction Ignore. En vcvars64 ejecutar cmake --build build --target coretest card_test. Registros audit-integrated.log y audit-tlb.log en build. Aviso de enlace de xinput.lib sobre DllMain. Ejecutar desde raíz & ~/AppData/Local/Python/bin/python.exe -B tools/AuditPal.py --check (unos 6 segundos). build/pal-audit.json, pal-review.tsv, pal-indirect.tsv y pal-kernel-flow.tsv. Ambas pruebas terminaron con código 0, 1056 comparaciones sin diferencias más aserciones de servicios, ventanas y tarjeta. ./InspectCore.ps1 -TraceFile (Join-Path $PWD 'build/audit-tlb-boot.log') alcanzó límite 420, 297 campos, 53 interrupciones, 295 informes DS2U_D, sin Local step ni fault. Solo arranque.

EE conserva KSEG0 en ADDIU y resuelve destinos entre tramos separados por huecos. Pruebas ejecutadas de tabla, delay slot y salto 8007506c a 800750c0 con retorno. 100 directos y 133 ADDIU sin discrepancias estáticas. 47 dinámicos sin validar destino. TLBWR 800750ac sigue pendiente de Random. 9/9 funciones reubicadas con despacho, 24529 entradas de función en texto indexadas, 244061 PC, 1587 PC de archivo sin huecos. Grafo ampliado con 785 sitios indirectos, 706 JALR y 11 JR sin referencia calculada en la base. No equivalen a fallos en ejecución.

Kernel añade 115 señal de campo de un uso y CSR, 126 tipo retail EUR y 130 condicionado a tabla original. Ejecutar Python -B tools/Check-PalKernelContracts.py con referencia local EUR 2.20, 39/39 descriptores iguales al CORE. _InitTLB slots 1..47 OK en audit-services.log, el arranque 32 MiB evita 130. De 167 envoltorios detectados 83 sin caso explícito, solo 124 con JAL directo (12 sitios). ROM 80001564 indefinido, sin 124 en tablas copiadas. No inventar retorno. PalCard revierte cambios al fallar persistencia, corrige comodines MCMAN y GetDir negativo con cursor. Pruebas temporales en tests/card.cpp.

Próximo paso instrumentar registros dinámicos por 116 para comprobar sustituciones de 124 y destinos JALR sin referencia. Revisar 17 sequence_guard de pal-review.tsv, distinguir invariantes de arranque y restricciones de servicio (flushes, installed). No quitar controles sin contrato. Siguen pendientes entrega de excepciones, TLBWR, SIF/RPC, VU, audio y pruebas de escritorio. Sin candidata ni porcentaje de jugabilidad.

## 28/12/2026 · Núcleo PAL, reubicación y servicios verificados

Prioridad conversión funcional, las pruebas de campaña y premios las hará el usuario. Sin carreras ni publicación. Tourist Trophy.exe de la raíz intacto. Compilados coretest y ambos objetos de play_pal sin enlazar el ejecutable público. Antes de compilar comprobar Get-Process coretest,ninja -ErrorAction Ignore. Desde vcvars64 usar cmake --build build --target coretest. Ver build/kernel-next.log y kernel-desktop.log.

./build/coretest.exe --pal-services pasó con 1056 comparaciones y 0 diferencias, más aserciones de ventanas, hilos, excepciones, TLB, configuración y preparación del relevo de programa. ./InspectCore.ps1 -TraceFile (Join-Path $PWD 'build/kernel-boot.log') llegó al límite 420, 297 campos de vídeo, 53 interrupciones y 295 informes DS2U_D. Sin Local step ni fallo. No mide FPS, mando físico ni jugabilidad.

Ejecutar Python local con -B sobre tools/Check-PalKernelCopies.py, tools/AuditPalRoutes.py y tools/RankPalServices.py. 3/3 copias SCES/CORE idénticas. lift genera despacho para 9/9 funciones internas antes ausentes y las entradas de tabla dentro de las copias. 80075330 cae fuera. Ver build/pal-kernel-copies.tsv. Se conserva KSEG0 en los saltos y el enlace. Estos recuentos no certifican cada ruta interna. TLBWR 800750ac sigue pendiente de Random real y hay accesos de hardware por validar.

De 12 servicios con JAL sin caso quedan 4 (15 sitios). Añadidos 13/14 registro de vectores, 43/55/-56 hilos, 86 SetTLBEntry, 111 configuración extendida por manejador instalado y 7 ExecPS2 limitado al mismo CORE PAL con dos argumentos. También 57/-58 y 110. Se verifican el relevo hasta la entrada y el registro, no una segunda partida ni todas las excepciones. En la prueba OSD registrar 110/111 con 116 antes de invocar. Auditoría incluye tests/pal_tlb_cases.inc. 1571 PC históricos cubiertos. REA local FUNCTIONS.db ev_42e01126f4488defe85843bd03a0b58bd44df927313315f1dccbbe145706784b.

Pendientes 124 Deci2Call (12 sitios de diagnóstico), 115 SetVSyncFlag, 126 MachineType y 130 _InitTLB. La prueba original 509d70 con 32 MiB llega a 509db0 y evita 130. No inventar retornos. Siguiente contrastar el contrato de diagnóstico 509310 y la señal de vídeo 4fe480 con evidencias originales y comprobar la entrega de excepciones tras registro. Siguen parciales servicios IOP, VU y audio. Sin certificar 100 % ni actualizar GitHub.

## 28/12/2026 · Prioridad nueva, conversión funcional sin campaña exhaustiva

El usuario se encargará de probar la campaña y trofeos. No volver a conducir para contar medallas. Foco en código, servicios y pruebas técnicas por subsistema. No actualizar el exe público ni GitHub. N5 previo al cambio de prioridad, automatizado en copia menu-es-6fd8efdc-c3b5-420f-8518-e2b2cb615118, 11 variantes con reintentos, captura step-11010 a 20,620 s, fracaso. Sin medalla ni traza final de cierre disponible. 4/10 histórico. Invoke-PalRaceSteps y N6-N9-candidates.csv solo preparados en seco.

Corregido PalCard::open según build/mcman-analysis.txt FUN_00009344, límite de 3 descriptores antes de crear, exclusión de escritores y recreación con 0x200 sin cola antigua. Tras comprobar coretest y ninja inactivos, compilar con vcvars64 y cmake --build build --target card_test coretest. ctest --test-dir build -R '^(card_persistence|pal_services)$' --output-on-failure dio 2/2. Sin prueba de campaña. Registro build/pc-functional-build.log.

Ejecutar Python local con -B sobre tools/InventoryPal.py sin --seed, tools/AuditPalWords.py, tools/AuditPalRoutes.py y tools/RankPalServices.py en orden. 244061 PC indexados, 24529 funciones en texto cubiertas, cero destinos conocidos pendientes en JAL/JR/tablas/ramas y 1571 PC históricos con despacho o caso. 86 palabras no marcadas son ordinales de importación. Nueve funciones externas son candidatas a reubicación en build/catalog-relocations.tsv. No implica semántica verificada.

Siguiente revisar build/pal-service-paths.tsv y build/pal-syscalls.tsv. 12 servicios con 32 JAL sin caso explícito. 9 sitios con camino directo posible desde 100008 agrupados en 4 servicios. Revisar 509cd4, 4fe3d4 y 4fe394, distinguir rutas de depuración y kernel instalado. 4fe274 pasa por el caso 4df2b8 del port para OSD por defecto. Los otros 23 sitios no quedan descartados. Comprobar destinos reubicados, servicios IOP, VU y audio antes de declarar versión completa.

## 28/12/2026 · N5 y sesiones largas ES

./tools/Invoke-PalMedalBatch.ps1 -ResumeVerified -Plan tools/N5-right.csv -Execute en copia N4. menu-es-2f43af6e-0301-4226-9f01-fd03b20f4d34, campo 3050 a 13,040 s por la derecha de la línea, fracaso en 3250, nuevo inicio y cierre 4331. Read-PalOutcome confirma retire, 0 escrituras, tarjeta intacta. No repetir esa variante. Step-PalRetries -Audit ahora reconoce 3250 tanto aquí como en menu-es-32419498-6a9e-4de8-9b41-79a07f17094b. Los diarios nuevos de Invoke-PalMedalBatch guardan la clave de fracasos para omitir duplicados. La ejecución anterior arrancó antes de ese cambio. Recarga encadenada entre lecciones consecutivas pendiente de verificar con nuevas medallas.

./tools/Test-PalMatrix.ps1 9,85 s, 362 trazas, 66 sesiones de carrera, sin señales concluyentes de vueltas o premios. 11 objetivos pendientes, Novato 4/10. Siguiente cambiar la vuelta hacia la izquierda antes del campo 3050 y usar reintentos sobre la misma sesión. Para Desafío usar ./tools/Test-PalCareer.ps1 -Route Challenge -Step -BeforeTurn -StepLimit 30000 -StaticOnly (pausa 2900). Para Copa usar -Route Cup -Step -StepLimit 30000 -StaticOnly (2951). Planes comprobados con -PlanOnly, también Test-PalTimeTrial -Step. Pasar el mismo StepLimit a Invoke-N5Trials o Step-PalRetries en sesiones largas. Sin cambios en exe público ni GitHub.

## 28/12/2026 · Matriz ES ampliada por lotes

Ejecutar ./tools/Test-PalMatrix.ps1 sin -Current para revisar evidencias sin arrancar el juego. Última ejecución 9,78 s, 361 registros con señales, 0 reindexados en caché de menús (-Refresh fuerza relectura), 43 capturas en cuatro auditorías. 97 recursos ES históricos, 50 con contexto en 15 secciones y 47 genéricos. No equivalen a menús distintos.

build/pal-matrix.json y build/pal-pendientes.csv con 11 objetivos agrupados. 66 sesiones limpias de un solo modo (49 Arcade, 12 Contrarreloj, 3 Desafío, 1 Carreras, 1 Recorrido libre). Sin señales de resultado o premio en esas trazas. Novato 4/10 tras recarga, N5 a N10 pendientes. No hay acceso positivo a N10 ni moto concedida y recargada acreditada. El detector de recursos orienta la revisión, no demuestra victoria ni cobertura total.

Siguiente paso enlazar clasificación de la Copa Street Machine etapa 1 con el cambio de etapa y en Desafío comparar garaje tras guardar y recargar. Para Novato partir de N5. Reutilizar sesiones y revisar señales antes de repetir. Sin cambios del ejecutable ni publicación.

## 28/12/2026 · Matriz global ES, Novato 4/10

Prioridad del usuario avanzar todo el port, evitar dedicar sesiones a una sola prueba. Ejecutar ./tools/Test-PalMatrix.ps1 -Current sin coretest/ninja activo. Probada en 15,47 s con acceso local a build (la lectura restringida denegó analysis-local). 14/14 CTest y core_entry mediante InspectCore.ps1 porque CTest apunta a un PowerShell obsoleto. Incluye Test-PalFast, 4 copias de lección, historial de 3 recargas, 361 logs con señales, 97 rutas de recursos Root ES con al menos un cierre limpio y 4 auditorías con 43 archivos de captura. build/pal-matrix.json contiene Repeat y NeedsReview. Las 1587 agrupaciones históricas incluyen Local step, no son fallos activos. Las rutas pueden ser alias. No se acredita acceso a todos los menús ni finalización.

Dos referencias antiguas fallaron la auditoría. Reejecutadas ./tools/Test-PalMenuRoutes.ps1 -Route Options y -Route World, logs build/matrix-Options.log y build/matrix-World.log. Ahora cierre limpio en 3751 y 3761, 16+7 recursos y 20+13 capturas. SplitRace y SplitDrive son históricos. Lote N5 con Invoke-N5Trials.ps1 -Run menu-es-2c254f71-e3dd-4f08-900f-cc9b762ffef8 -Field 3690 -Elapsed 485 -Plan tools/N5-series.csv. Tres variantes, fracaso sin medalla, cierre 7105. No repetir. Siguiente ampliar la matriz a final de Copa, resultados, premios y persistencia y validar transiciones pendientes en lote. Mantener tarjeta de N4, sin actualizar exe ni GitHub. No quedan pruebas en marcha.

## 28/12/2026 · Novato 4/10, lote continuo N2–N4 y fracaso controlado N5

Prioridad del usuario juego completo ES por lotes sin conducción tramo a tramo. Revisar y entregar versión solo si se considera completable. No hay tal evidencia todavía. No tocar el exe habitual ni GitHub. Sin proceso abierto. Verificar coretest y ninja antes de compilar.

Nuevas ejecuciones desde ISO con coretest estático, sin pausas ni mando físico. N2Save desde N1 y continuación con Test-PalContinuous.ps1 -Runs y -Execute -VerifyLast. Herramienta nueva con tools/novice-continuous.json (180 entradas en 3 planes). N2 plata 18,459 s, N3 plata 41,174 s, N4 bronce 38,468 s. Tres tarjetas idénticas a referencias por SHA256 y recargadas entre sesiones. BMP de N2 en 3540 difiere visualmente del desktop, N3 y N4 coinciden con la versión por pasos. La recarga final muestra cuatro medallas en 1580. Para auditar sin ejecutar otra vez usar ./tools/Test-PalContinuous.ps1 -Through 4 -Runs menu-es-a0a803ac-1eee-4b22-a963-65537d0591b3,menu-es-4634fc1c-125f-49fa-86b5-8c0dc7856cef,menu-es-1cf87208-e4ef-4657-90a1-5f6ec8371f4a -ReloadRun menu-es-032dcf7a-916c-49bb-989d-0b1fa54a1315. Test-PalFast.ps1 también comprueba esta cadena histórica. Para regenerar solo si cambia el núcleo usar ./tools/Test-PalContinuous.ps1 -Execute -VerifyLast.

./tools/Invoke-PalMedalBatch.ps1 -ResumeVerified -Plan tools/N5-batch.csv -Execute, sesión menu-es-32419498-6a9e-4de8-9b41-79a07f17094b, fin 4331. Se derriba un cono y el guion arranca otro intento, cero escrituras y tarjeta sin cambios. Read-PalOutcome.ps1 -Run menu-es-32419498-6a9e-4de8-9b41-79a07f17094b distingue retire del siguiente license_start, comprobado también en los tres éxitos. -ResumeVerified parte de la última tarjeta verificada, omite N3/N4 y cuenta su progreso para el examen. No repetir sin cambiar el plan. Próximo trabajo automatizar variantes de N5 en lote, ampliar a N6–9, comprobar N10 y finalización de Copa. Faltan 6 pruebas de Novato. Última tarjeta acreditada ./build/menu-es-867a37d9-0347-4a19-831b-a9185a6725b2-card/PAL-slot1.ttmc. No certificar el 100 % a partir de cargas ni de esta regresión parcial.

## 28/12/2026 · Prioridad nueva, comprobar el port sin conducir tramo a tramo

Ejecutar ./tools/Test-PalFast.ps1. Verificado en 2,63 s sin arrancar ISO, build/pal-fast.json. Cuatro copias actuales de N5/N6 en dos despachos, seis informes .gaps vacíos, comprobación OSD 8/8 (Test-PalRelocation.ps1, el sondeo evita la copia 80074000). Evidencia histórica de recursos de seis modos y 45 pares Arcade, 31 circuitos y 26 motos. No son carreras nuevas. Novato 4/10. Solo N10 sin cierre registrado en el índice de lecciones. -Offline omite pruebas del núcleo si hay sesión activa. Test-PalSaveChain con -ReloadField permite confirmar el guardado anterior durante la siguiente sesión con una escritura posterior. Probado N3→N4 con 1580 y rechazo 7700. Export-PalRetry.ps1 -Lesson 4 comprobado con 57 entradas.

N5 desde copia de N4, sesión menu-es-dd6e721e-7221-4915-a78a-7b5509e980ef, build/n5-cones.log, Step-PalRetries, Measure-PalCones.ps1. En pista a 12,32 s en 7295, fracaso posterior y nuevo inicio en 7950, Stop normal, sin medalla. Última tarjeta intacta ./build/menu-es-867a37d9-0347-4a19-831b-a9185a6725b2-card/PAL-slot1.ttmc. Próximo paso priorizar comprobación por lotes de resultados, Copa, premios y guardado mediante secuencias completas y trazas. No invertir tiempo en ajustes manuales curva a curva. Mantener contador x/10. No cambiar exe ni publicar. Sin sesión activa.

## 28/12/2026 · Novato 4/10. Bronce N4 persistido. Faltan N5–N9 y examen N10

Prioridad del usuario juego completo ES antes de gráficos, optimización, instalador y GitHub. Mantener el ejecutable habitual y GitHub intactos. Antes de compilar comprobar coretest y ninja. Última tarjeta ./build/menu-es-867a37d9-0347-4a19-831b-a9185a6725b2-card/PAL-slot1.ttmc. Usar copias. N4 guion desde ISO con Test-PalMenus, entradas de arranque en build/n4-arc.log. Reintento de Step-PalRetries en 4440 con build/n4-4440.csv y continuación por pasos en build/menu-es-867a37d9-0347-4a19-831b-a9185a6725b2.log. Bronce 38,468 s (7000), escritura de 153344 en 7684, Stop 7780. tools/N4-bronze.csv reúne las 57 entradas del intento ganador para futuras pruebas, sin repetirlas. Recarga independiente menu-es-7ebae494-5823-46be-a39f-69dc9f75c6a7 en 1580 muestra 3 platas y bronce. N5 Eslalon 1 en 1730 Yamaha TMAX 05 Fuji. ./tools/Test-PalProgression.ps1 -ReplayLessons pasó, contador 4/10 por capturas y cadena de tarjetas, incluye Measure-PalModesES. Sin sesión abierta.

Siguiente ./tools/Test-PalNovice.ps1 -Lessons 5 -Step -SavedCard ./build/menu-es-867a37d9-0347-4a19-831b-a9185a6725b2-card/PAL-slot1.ttmc. Mantener x/10. En paralelo revisar final de Copa. Inventario de seis modos ES con acceso a recursos, finales sin acreditar. Auditoría histórica Arcade con 18/18 destinos antes bajo demanda ya estáticos, seis .gaps vacíos. Sin fallo vigente demostrado en las rutas revisadas. Verificar si se alcanza la reubicación 507440 a 80074000 antes de cambiar nada. Nunca deducir finalización del juego por recuento estático.

## 28/12/2026 · Novato 3/10, plata N3 confirmada, faltan N4–N9 y examen N10

Nuevo guardado de referencia ./build/menu-es-8a029e38-cd1f-4fa5-8072-eeb3ce297797-card/PAL-slot1.ttmc. Usar copias. N3 completada en español desde ISO por guion de mando en coretest. build/n3-arc.log contiene las entradas iniciales, build/menu-es-8a029e38-cd1f-4fa5-8072-eeb3ce297797.log conserva los pasos. Tras un fracaso, reintento sobre el mismo proceso. T1 16,823 s, T2 28,900 s, final 41,174 s plata (captura 5640), escritura de 153344 en 6134 y Stop 6230. Recarga independiente menu-es-9b7ac7af-40e8-4dda-ad7a-a3b99ae297a9 en 1440 muestra las tres platas y 1580 muestra N4. ./tools/Test-PalProgression.ps1 -ReplayLessons pasó y lee tools/novice-medals.csv. tools/N3-silver.csv conserva el guion ganador relativo a 2770, aún no reproducido de una sola vez. Measure-N3Line.ps1 mide el marcador rojo solo como ayuda. No actualizar exe habitual ni GitHub. Enseñar x/10. Prioridad siguiente N4, mismo círculo con XJR1300. No repetir N3.

## 28/12/2026 · Novato 2/10, faltan N3–N9 y examen N10

Reintentos automáticos verificados desde ISO en una sesión ES menu-es-249b4022-c3c8-4602-8de9-8ecdbfc318f7. ./tools/Test-PalCareer.ps1 -Route N3 -Step -StaticOnly -Steer 19000 -SavedCard ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc. Step-Pal 2411→2490 con 2411=4096:79:31500 y 2490→2590 sin entradas. ./tools/Step-PalRetries.ps1 -Run <prefijo> -Field 2590 -Plan tools/N3-retries.csv envió dos reintentos, después N3-curve.csv en 4890, build/n3-max.csv en 6000 y tools/N3-coast.csv en 7180. Registro en build/<prefijo>-retries.csv. Admite gas, soltar y freno. Traza con seis inicios y seis fracasos, cinco reintentos sin reiniciar. Stop normal en 8510. Ningún premio nuevo. Test-PalProgression.ps1 -ReplayLessons pasó e incluye contador de referencias acreditadas. Mostrar siempre x/10 al usuario.

Mejor avance de la tanda en 8450, 15,820 s de vuelta 1/3 a 50 km/h. Salida interior en 8510. tools/N3-long.csv agrupa el quinto intento hasta 8450 en una sola orden relativa, pendiente verificar si coincide sin pausas. Próximo paso usarlo en 2590 en vez de N3-retries, corregir antes de entrar al césped reduciendo giro antes del campo relativo 1270. No repetir los cinco fallos. N10 sigue bloqueado. Sin procesos de prueba abiertos. Mantener exe habitual y GitHub intactos.

## 28/12/2026 · Lotes de progresión ES y reintentos N3

Prioridad jugabilidad ES. Mantener el ejecutable habitual y GitHub intactos. Solo N1 y N2 con platas verificadas. No hay medallas nuevas ni evidencia de premio de moto. No cambiar la tarjeta original. Antes de compilar comprobar coretest y ninja. La corrección de N6 sigue vigente.

./tools/Test-PalProgression.ps1 -ReplayLessons incluye ahora Test-PalSaveChain (N1Save → N2Save campo 3654 → lectura en la sesión de N6, también probado con recarga N3 y rechazo al atribuir N2 a N3). ./tools/Invoke-PalMedalBatch.ps1 sin parámetros usa el índice incremental y genera build/novice-results.csv. Los sonidos son indicios, no resultados certificados. Write solo enlaza la escritura inmediata sin recarga intermedia de recurso, por lo que puede omitir guardados como N1. Las capturas y recargas verificadas siguen prevaleciendo.

./tools/Invoke-PalMedalBatch.ps1 -Plan ruta.csv -CheckExam prepara rutas. CSV con Lesson,Drive,Exit, por ejemplo 3,"0=4096:300,300=4096:230:22100",3300 (solo sintaxis). Se probaron en seco siete rutas y el plan de examen. Añadir -Execute solo con entradas calibradas. El lote intenta la salida de N2, exige señal de medalla y escritura antes de recargar en otra sesión y encadenar la tarjeta. Registra build/batch-*.jsonl. -CheckExam con lote exige siete candidatos persistidos, o usar solo -CheckExam -Card ruta -Execute para una tarjeta ya preparada. No probado aún el flujo positivo en vivo. Revisar capturas, señales de oro y bronce y premios. N10 denegado en la referencia con dos platas.

N3 desde ISO con ./tools/Test-PalMenus.ps1 -Languages es -ResumeCard -StaticOnly -CardCopy ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc y entradas en build/n3-batch1.log. Sesión menu-es-3b822c33-dee0-4ccc-90f8-960c9f4c3535, en pista 2410, fuera entre conos 2580, fracaso 2700. Evitar repetir la espera de la repetición. Próximo intento con ./tools/Test-PalCareer.ps1 -Route N3 -Step -StaticOnly -Steer 19000 -SavedCard (ruta anterior), avanzar de 2411 a 2590 con Step-Pal. Si coincide FRACASO y REINTENTAR, ./tools/Step-PalRetries.ps1 -Run <prefijo> -Field 2590 -Plan ./tools/N3-retries.csv. El CSV es experimental. -Audit con BMP reales reconoció 2590 de la sesión 81ec2e48 y 2700/2900 de 3b822c33, rechazó 2410/2580. El envío en vivo sigue pendiente. Si cambia la pantalla, inspeccionar la pausa y continuar o cerrar con Step-Pal -Stop.

Cierre normal en 4401, índice detectó retire sin escritura. Test-PalProgression -ReplayLessons pasó tras incorporar la sesión.

## 28/12/2026 · Novato 6 y pruebas de progresión ES

Prioridad del usuario. Juego completo en español, después gráficos y finalmente rendimiento. No actualizar Tourist Trophy.exe habitual ni GitHub. Revisar procesos coretest y ninja antes de compilar. Último cambio de jugabilidad en src/runtime/ee_division.hpp y machine.hpp. DIV.S usa 25 dígitos de cociente con signo y conserva el resto en dos partes. Corrección general de precisión sin cambiar datos de lecciones ni límites de copia. Casos comprobables en ps2autotests cpu/ee_fpu/muldiv.expected y resultados de consola de https://github.com/PCSX2/pcsx2/issues/14794 (1/3 = 3eaaaaab). Referencia de aritmética aislada PR 12001. Revisar también regresiones VU porque comparte eeDivide.

./dev.ps1 core-only, ./build/coretest.exe --pal-services, 1056 comparaciones sin diferencias. ./tools/Test-LessonReplay.ps1 -Lessons 5,6 -CompareDispatch completó las cuatro copias en 27 pasos cada una. N6 antes se detenía en 4f9bec a los 4787 pasos. Historial de fallos conservado.

Nuevo ./tools/Test-PalProgression.ps1 ejecuta Measure-PalProgress, Test-PalMedals y Test-PalUnlocks. -ReplayLessons añade pruebas con el coretest compilado y su hash. build/progression-es.json distingue pruebas históricas de reproducciones actuales. N1 plata 27,919 s, N2 plata 18,459 s, comprobación por capturas y cadena de guardado y lectura en sesiones diferentes. N8/N9 acceso a pista y N10 denegado con dos platas. Se rechazaron controles negativos. Ninguno de estos históricos certifica victoria, premios nuevos ni finalización en esta compilación.

Verificación posterior que sustituye el bloqueo N6 descrito más abajo. ./tools/Test-PalNovice.ps1 -Lessons 6 -TraceLicense desde ISO y copia de tarjeta ES, sesión menu-es-e2c8ec00-1fda-4c01-b677-c5138bf33d7f. Detalle N6 en 1680, pista en 2190 (132 km/h, A TODO GAS), FRACASO de Carné N6 en 2375, fin previsto 2451 sin fallo del núcleo. Entrada automatizada, sin medalla ni prueba de mando físico. En career-es-evidence.csv N6 tiene un cierre limpio entre cinco sesiones históricas. CTest 5/5 pal_blocks, pal_services, core_entry, catalog_ops, graphics_dma (build/lesson-div-ctest.log).

Ejecutar ./tools/Test-PalProgression.ps1 -ReplayLessons para comprobar en segundos las referencias anteriores incluida N6 por defecto. Probado, sin fallos de auditoría. -Novice6Run acepta otro prefijo menu-es del mismo guion. Solo atribuir fracaso si coinciden ambas capturas revisadas. No confundir las referencias con nuevas ejecuciones desde ISO. Próximo paso desde la tarjeta N2Save del apartado anterior de N3 (más abajo). Automatizar tandas N3–N9 por resultados y escritura de tarjeta, comprobar recarga y acceso positivo a N10 con requisitos cumplidos. Faltan estas medallas, examen y premios de otros modos. No certificar el 100 % por cobertura de recursos.

## 28/12/2026 · Relevo principal · jugabilidad ES primero

Última petición del usuario. Acelerar la comprobación de que el juego se puede completar al 100 % sin ensayar cada movimiento o nivel manualmente. Reservar gráficos y rendimiento para después. No hay certificación de finalización. No publicar ni actualizar el ejecutable habitual. No repetir secuencias manuales para aumentar cobertura.

Empezar con ./tools/Measure-PalProgress.ps1. Creado y probado con -Refresh sobre 98 trazas locales, segunda pasada 0 nuevas. Genera build/career-es-index.json y build/career-es-evidence.csv. Comprueba recursos, paradas, fin de guion y cambio de tarjeta con lectura posterior del mismo archivo por hash en otra sesión. -RequireNoviceSaves exige evidencia por lección, no certifica el juego. N1 y N2 con cadena de guardado y lectura, platas vistas previamente. N6 falla en cuatro trazas en 4f9bec y también en reproducción corta tras corregir MUL.S. N10 bloqueado por las lecciones previas. Los fallos históricos de otras lecciones pueden ser anteriores a arreglos posteriores. ./tools/Measure-ArcadeCoverage.ps1 recontó 45 pares cargados, 31 pistas y 26 motos. Los CSV antiguos de resumen son parciales, no usarlos para el total.

Último guion real de N3 terminado normalmente con Step-Pal -Stop en 5550. menu-es-81ec2e48-70b4-4dfb-80f9-ef95ffd1324e, build/n3-19000.log. Comando ./tools/Test-PalCareer.ps1 -Route N3 -Step -StaticOnly -Steer 19000 -SavedCard ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc. Varios reintentos originales. Última salida 4640=4096,4830=4096:300,5130=4096:230:22100,5360=4096:90:27500,5450=4096:30:32000,5480=4096:70:32767. Captura -step-5550.png en pista, vuelta 1/3 sin medalla ni guardado. No quedó sesión de juego abierta.

Siguiente objetivo técnico de progresión. Automatizar rutas completas con hitos de resultado, premio, desbloqueo, escritura y lectura en otra sesión. Usar partida ES de dos platas en copia, conservar las originales. Para N6 buscar referencia independiente de la ejecución original y mantener límites de memoria. No alterar resultados ni saltar controles. Usar las secciones de gráficos inferiores solo para contexto hasta completar jugabilidad.

## 28/12/2026 · Prioridad vigente del usuario, completar el juego en español

Primero progresión real de principio a fin, después gráficos y por último rendimiento. Mantener el ejecutable habitual y GitHub intactos. Solo N1 y N2 con plata guardada y recargada. N3–5 y N7–9 vistas en pista, N6 bloqueada y N10 exige completar las nueve. No confundir entrar en pista con medalla, vuelta o premio. Usar copias de la tarjeta y guiones con Step-Pal. Verificar que no hay coretest ni ninja antes de compilar.

N6. py tools/Check-LessonRead.py confirmó 7800 y 7480 bytes de N5 y N6 idénticos a la ISO. Se añadió el acarreo del multiplicador escalar R5900 en src/runtime/ee_product.hpp y machine.hpp con dos pruebas asimétricas en tests/pal_services.hpp. Referencias aisladas de aritmética, ps2autotests cpu/ee_fpu/muldiv.expected y estudio de hardware PCSX2 PR 12001. ./dev.ps1 core-only, ./build/coretest.exe --pal-services pasó 1056 comparaciones y ambas aserciones. ./tools/Test-LessonReplay.ps1 -Lessons 5,6 -CompareDispatch dio N5 OK en 27 pasos y N6 sigue detenida en 4787 pasos en ambos despachos, PC 4f9bec RA 1f18c8. No repetir sin evidencia nueva. No recortar copias, forzar contadores ni falsear medallas. Falta referencia independiente de ejecución de la lección.

Antes del cambio de prioridad, ./tools/Test-PalTimeTrial.ps1 -Short con TT_TRACE_WINDOW, TT_PRESENT, TT_NATIVE_PRESENT, TT_TRACE_CADENCE y TT_TRACE_SPU_KEYS a 1. build/contra-scene60-timing.log campos 2400–2650 en 22,640 s, 11,042 campos/s, 41860654 pasos y ocho BMP idénticos al control ac2f6235. Guion con Spyro activo. Sin vuelta ni mando físico. La GPU experimental corrigió diferencias de profundidad en la comparación por lotes de 14 capturas. Persisten divergencias antiguas de cuadro completo. TT_DRAW_THREAD opcional se quedó pendiente al cerrar frame_replay con verificación GPU, se detuvo solo esa prueba y se cambió la vida del hilo. Falta validar el cierre combinado. Mantener desactivado. No retomar rendimiento antes de la progresión.

## Contrarreloj · procesamiento de geometría, escenas GPU y borrado por páginas

Compilar después de comprobar coretest y ninja inactivos con cmake --build build --target frame_replay graphics_test en MSVC x64. La vía de CPU agrupa los paquetes STQ/RGBA/XYZF2, especializa los UNPACK más frecuentes y procesa las franjas completas de 64×32 por páginas GS. Conserva la ruta anterior en solapes o formatos incompatibles. ./tools/Compare-PalReplay.ps1 -Baseline build/pre-clear60.exe -Pairs 4 -Samples 5 midió el cambio de borrado por separado en 20 muestras por circuito. Tsukuba 77,32 → 64,65 ms y Motegi 53,92 → 42,63 ms. Comparación previa del cambio VIF y de límites de textura frente a pre-scene-gpu.exe, 1,49 % y 1,44 % de ahorro, insuficiente para concluir por sí sola. TT_RENDER_COST=1 mide llamadas de rasterizado por estado (tiempos anidados, no sumar).

GPU experimental con TT_GPU, TT_GPU_ROADS, TT_GPU_REGION_ROADS, TT_GPU_SCENE, TT_GPU_PARTIAL_TRANSFERS, TT_GPU_CHAIN y TT_VERIFY_ROADS a 1. ./build/frame_replay.exe build/contra-baseline.bin build/road-contra-baseline.bmp 1 y equivalente motegi3300. Incluye modos de textura por eje, umbrales alpha, niebla, mezcla y máscaras, conserva trabajos compatibles a través de IRQ dentro de la misma cadena VIF. Se vacía antes de descargas, presentación y accesos incompatibles. Verificar cada lote contra la CPU con TT_VERIFY_ROADS, quitar la variable para medir D3D11 real. En Tsukuba 823 → 6099 de 24128 triángulos. La agrupación redujo 21 pases a 18. Motegi 231 → 2181 de 8029 con 13 pases. No activar por defecto mientras se tarde más en transferir y sincronizar que lo que ahorra el dibujo.

## Contrarreloj · sombreado, profundidad y texturas

Pruebas locales. Tras descartar coretest y ninja activos, compilar con cmake --build build --target frame_replay en entorno MSVC x64. ./tools/Compare-PalReplay.ps1 -Baseline build/pre-strips60.exe -Pairs 4 -Samples 5 alterna AB/BA y valida incluso calentamiento. Se descartó repartir todas las franjas en paralelo (Tsukuba +8,84 % de tiempo). En src/triangle.cpp se procesan superficies completas de sombreado y profundidad por SSE2, con reserva escalar para lotes incompletos. Con TT_GPU=1, TT_GPU_ROADS=1 y TT_GPU_REGION_ROADS=1, Tsukuba pasa de 8 a 6 pases D3D11 conservando 823 triángulos GPU. En 10 muestras por variante la ruta GPU experimental mejoró en Tsukuba pero empeoró en Motegi, sigue desactivada.

Ruta normal, 20 muestras por binario y captura. Comparación pre-strips60.exe → simd60.exe, Tsukuba 78,91 → 75,46 ms, Motegi 55,12 → 51,48 ms. Comparación independiente simd60.exe → frame_replay.exe con cálculo de texturas PSMT4 por ejes y truncamiento después de limitar coordenadas, Tsukuba 80,12 → 75,68 ms y Motegi 55,58 → 51,51 ms. No sumar porcentajes. Comprobación en compilación de 16384 posiciones de página. Spyro activo durante las mediciones. RGB y VRAM iguales a la referencia en contra-baseline, motegi3300, hd-source-1180, hd-opening905 y split-2820. En fuji-gas, fuji-d3d11, route-2-2 y tsu-d3d11 persisten discrepancias con las referencias antiguas, BMP idénticos entre ambas versiones. gs-bike1658 no se pudo reproducir en ninguna.

Comparación directa final pre-strips60.exe → frame_replay.exe con 20 muestras por binario. Tsukuba 82,56 → 77,23 ms y Motegi 50,35 → 48,13 ms. Se descartó ejecutar en serie los lotes diminutos por beneficio incierto. En ventana con TT_TRACE_WINDOW, TT_PRESENT, TT_NATIVE_PRESENT, TT_TRACE_CADENCE y TT_TRACE_SPU_KEYS a 1, ./tools/Test-PalTimeTrial.ps1 -Short. Medir con ./tools/Measure-PalFields.ps1 -Log build/contra-simd60-timing.log -From 2400 -To 2650. Tsukuba ttya0008 ES por guion 26,250 s, 9,524 campos/s, 41.860.654 pasos iguales y ocho BMP idénticos al control 95226801. Spyro activo, no se puede atribuir la caída desde 12,412 al cambio. No se verificó vuelta. Captura build/menu-es-ac2f6235-0e25-479a-902b-eb3577d8b9d1-2679.png. build/contra-simd60-gs.log registra 19.879 ms en VIF incluidas tareas gráficas sobre 26.250 ms. Siguiente paso separar tiempo de procesamiento vectorial, rasterizado y esperas por lote, ampliar lotes compatibles en GPU sin lectura de vuelta entre ellos y repetir sin carga externa. Sin actualizar ejecutable de usuario.

## Transferencias parciales de GPU · Contrarreloj

Tras verificar que no hay coretest ni ninja activos, cmake --build build --target frame_replay. Con TT_GPU, TT_GPU_ROADS, TT_GPU_REGION_ROADS, TT_GPU_PROFILE y TT_GPU_PARTIAL_TRANSFERS a 1 ejecutar ./build/frame_replay.exe build/contra-baseline.bin build/tsu60gpu.bmp 2 y repetir con build/motegi3300.bin. Tsukuba envía 429/2048 páginas y lee 185/640 por superficie en los cuatro pases de carretera. Comparación alternada con build/pre-page60.exe, cuatro tandas de seis descartando la primera muestra de cada tanda. Medianas de 20 muestras por variante, Tsukuba 97,21 → 100,57 ms, Motegi 78,74 → 75,99 ms. RGB y VRAM iguales. Nuevo selector experimental apagado por defecto y verificado tras recompilar. Otro juego abierto al revisar procesos, repetir con GPU libre antes de concluir. Sigue vigente 12,412 campos/s en pista, sin medición nueva de conducción. Próximo paso identificar las esperas de Map evitables entre pases consecutivos sin lecturas intermedias de CPU.

## Contrarreloj · GPU en Tsukuba

Tras comprobar coretest y ninja, cmake --build build --target frame_replay en MSVC x64. Ejecutar ./build/frame_replay.exe build/contra-baseline.bin build/tsu60gpu.bmp 3 con TT_GPU=1, TT_GPU_ROADS=1 y TT_GPU_REGION_ROADS=1. Ruta experimental para wrap 10. RTX 3060, cuadro 2520 de 24128 triángulos, 0 → 823 en GPU y 4 → 8 pases. RGB y VRAM idénticos en tres repeticiones. Tras inicialización 63,33 y 62,17 ms frente a 55,75–61,72 ms sin la nueva opción. Mantenerla apagada. Revertido ensayo de 64 bandas frente a 12 (57,09 vs 57,26 ms, 32 muestras por variante). Sigue vigente 12,412 campos/s en ventana. Próximo paso medir transferencias y sincronización de VRAM por pase y agrupar lotes compatibles.

## 28/12/2026 · Cadencia PAL, sonido e intro

Versión local separada preparada con `./tools/Build-PalLocal.ps1 -Destination build/TT-PAL-Cadencia -Jobs 4`. Ejecutable en build/TT-PAL-Cadencia/src-local. Con la ISO local, --check y --boot-test devolvieron 0. Lanzador PROBAR-PAL-CADENCIA.cmd.

La salida usa los campos de vídeo originales en vez de esperar siempre 40 ms. Un campo PAL dura 20 ms. El trazado registra un campo por presentación durante los tramos medidos. Se reutiliza el tinte de paleta del selector mientras coincidan los datos. En Arcade 30,32 → 30,37 campos/s con cuatro BMP idénticos, sin ganancia concluyente. En PowerShell con TT_TRACE_WINDOW, TT_PRESENT, TT_NATIVE_PRESENT y TT_TRACE_CADENCE a 1, `./tools/Test-PalMenus.ps1 -Languages es -StaticOnly -Taps '1250=2,1340=1,1440=2,1540=1,1640=2,1740=1' -Shots 1199,1389,1590,1799 -Limit 1801` dio 40,09 campos/s en el menú principal ES con XAudio2 activo, sin interpolar (build/main-real-timing.log, 1250–1800 en 13,719 s).

Se corrigieron bucles y solapamientos de voces. Falta escuchar la mezcla completa y comprobar sincronía. Se acotó el filtrado de color de vídeo al compactar líneas duplicadas. Con TT_REPLAY_HD=1, `./build/frame_replay.exe build/hd-opening905.bin build/intro-chroma-905.bmp` y equivalentes 1030 y 1340 conservaron RGB y VRAM. Los tres BMP HD quedaron idénticos al control. Sigue pendiente aislar una escena que revele el defecto. `ctest --test-dir build -R '^(graphics_dma|pss_audio|selector_mixer|pal_video)$' --output-on-failure` pasó 4/4.

`./tools/Test-PalTimeTrialBatch.ps1 -Courses 5 -Classes 0 -Bikes 2` llegó a 3055 en Motegi Este con ttya0004 y 280 inicios de voz registrados. Seis circuitos con cobertura parcial, sin vuelta completa acreditada. Se retiró una optimización del canal rojo tras 24 pares de repeticiones del cuadro 2520 de build/contra-baseline.bin, mediana 62,45 → 62,88 ms.

Última prueba con las cuatro variables anteriores y TT_TRACE_SPU_KEYS=1, `./tools/Test-PalTimeTrial.ps1 -Short` en ventana, Tsukuba ttya0008 por guion con 210 inicios de voz. `./tools/Measure-PalFields.ps1 -Log build/contra-cadencia-timing.log -From 2400 -To 2650` midió 250 campos en 20,141 s (12,412 campos/s). Presentaciones finales entre 11,39 y 12,95/s. Captura build/menu-es-95226801-6581-4070-b3a8-63bfe3ece45f-2679.png con HUD en español, fuera del asfalto y sin vuelta verificada. No comparar directamente con mediciones sin ventana. Falta perfilar el renderizado de pista y medir de nuevo con la misma ruta. La señal de 50 campos/s requiere desacoplar presentación y simulación para obtener 60 imágenes distintas por segundo sin acelerar el juego. Siguiente lote desde el índice 6.

## Contrarreloj ES · rendimiento, intro y memoria de sonido

`./tools/Test-PalTimeTrialBatch.ps1 -Courses 3,4 -Classes 3,4 -Bikes 1,1` guardó Fuji de los 80 con Kawasaki GPZ900R hasta 3025. Se interrumpió al abrirse el juego y reanudó solo Motegi Oeste con Triumph Speed Triple RacingModify hasta 3115. Tsukuba y tres variantes de Fuji más Motegi Oeste ya cubren cinco grupos con cinco motos, sin acreditar vueltas completas. En Contrarreloj se ven 77 motos. Registro incremental build/time-trial-es.csv. Siguiente lote desde índice 5.

`./tools/Measure-PalFields.ps1 -Log build/contra-before-times.log` y contra-after-times.log en Tsukuba 2400–2750 sin ventana. 56,109 frente a 50,359 s, 6,238 y 6,950 campos/s, 57.409.368 pasos idénticos y mismos BMP 1389, 2440, 2600 y 2730. La primera pasada además grabó un campo con TT_RECORD_FRAME=2520. No medir como FPS de presentación. 16 pares alternados de replay-pre-fog.exe y frame_replay.exe con build/contra-baseline.bin, mediana 101,75 vs 96,11 ms, RGB y VRAM idénticos. Especialización para dos combinaciones de niebla. Motegi3300 coincide. tsu-throttle, tsu-coast y tsu-compact divergen de referencias antiguas en página 160 byte 7788 con ambos binarios. BMP anterior y nuevo iguales. Descartada tabla PSMT4 tras 24 pares sin mejora. El escritorio aplica 40 ms por presentación, revisar antes de plantear 60 FPS sin alterar reloj PAL.

Replays hd-opening905, 1030 y 1340 con TT_REPLAY_HD=1 coinciden en RGB y VRAM. Solo cambia el BMP HD de 905 frente a los HD anteriores. El escalonado de 1340 sigue pendiente. Se compactan filas duplicadas solo si todas coinciden. Intro con TT_TEST_PSS_OUTPUT=1 TT_KEEP_OPENING=1 TT_PAD_SEQUENCE=1 TT_MENU_TAPS=1900=2 TT_TEST_FLIPS=1342 y ./InspectCore.ps1 -Build (Get-Item build).FullName -TraceFile (Join-Path $PWD 'build/intro-fifo.log'). Primer flujo privado A1 01, ADPCM estéreo 48 kHz. De 519680 tramas, antes se descartaban 388864. Con cola, 510720 enviadas, 8960 pendientes al corte y 0 descartadas. Falta validar sincronización y duración completa.

`$env:TT_TEST_TRACK_OUTPUT='1'; $env:TT_TRACE_SPU_KEYS='1'; ./tools/Test-PalTimeTrial.ps1 -CourseSteps 2 -ClassSteps 2 -BikeSteps 1 -Short` llegó a 2935 en tt_fisco con ttya0031. 283 inicios de voz XAudio2 antes y después de sustituir la lista de transferencias por RAM SPU de 2 MiB. Capturas 2695 y 2934 idénticas. Sin verificación auditiva. `ctest --test-dir build -R '^(graphics_dma|pss_audio|selector_mixer|pal_video)$' --output-on-failure` 4/4. Pruebas con guion, no mando físico. Sin GitHub. Novato 6 sigue pendiente.

`./tools/Build-PalLocal.ps1 -Destination build/TT-Contrarreloj-SPU -Jobs 4` terminó 46/46, --check y --boot-test devolvieron 0. PROBAR-CONTRARRELOJ-SPU.cmd arranca esa copia independiente. Conservar TT-Contrarreloj-Audio y su tarjeta.

## Contrarreloj ES en pista y tres motos de Arcade

`./tools/Test-PalBikeClassBatch.ps1 -ClassSteps 2,3,4 -BikeSteps 2 -Count 3` código 0, Yamaha TMAX, Aprilia RSV1000R Factory y Suzuki GSX1100S Katana Final Edition. Campos 2830, 2875 y 2920. `./tools/Show-ArcadeCoverage.ps1` reúne 45 pares, 31 circuitos y 26 motos en pruebas parciales. `./tools/Plan-PalRemainingBikes.ps1` propone el siguiente lote con -ClassSteps 1,2,3,4 -BikeSteps 3 -Count 4.

`./tools/Test-PalTimeTrial.ps1 -Step` y Step-Pal hasta 3920 en menu-es-e8e5271c-390d-4c7f-8b6b-668cad30ca04.log. Selector de 77 motos. Yamaha TZ125 del 03 ttya0008 en tt_tsukuba, salida 2440, caída y recuperación, cronómetro 2,130 en 3600 y 3,430 en pausa 3710. Salir devuelve a TimeTrialRoot en 3920. Sin récord, vuelta completa ni mando físico. Cierre 0 sin fallo ni paso local. El guion sin -Step contiene las mismas entradas comprobadas con -PlanOnly contra la traza. Falta ejecutar la versión continua. Mantener el recuento separado del selector de 54 motos.

Novato 6 bloqueado en 4f9bec en cuatro trazas. La referencia local aislada solo cubre el arranque. Falta una referencia fiable de la lección. Sin publicar cambios nuevos ni modificar el ejecutable principal.

## Prueba pública y avances posteriores en español

Publicado v0.2.0-preview.1 desde 38b929b. Instalador de fuentes, descarga pública HTTP 200 y SHA-256 329B6C9FC9FFDAB674290F296E7C9D99888C291AFAFA5DC6ACBCE973F2EE3ACC. El ejecutable de juego generado se queda en local.

`./tools/Test-PalGarageMenus.ps1 -Pilotaje` abrió Forma de pilotaje hasta 1871. `./tools/Test-ArcadeRoutes.ps1 -Courses 1 -Bikes 8` confirma tt_new_fisco hasta 3236. `./tools/Test-PalBikeClassBatch.ps1 -ClassSteps 2,3,4 -BikeSteps 1 -Count 3` código 0, Yamaha RZV500R, Kawasaki GPZ900R y Zephyr 1100 en Tsukuba hasta 2755, 2800 y 2845. `./tools/Show-ArcadeCoverage.ps1` reúne 42 combinaciones, 31 pistas y 23 motos. Guiones sin vueltas ni mando físico. Siguiente lote con -BikeSteps 2. Novato 6 pendiente según el apartado siguiente.

## Instalador local y Arcade ES 30–32

`./tools/Test-PalArcadeBatch.ps1 -Courses (30..32) -Bikes (5..7) -Count 3` terminó con código 0. Las tres rutas cargan tt_newyork hasta 4316, 4436 y 4556. 38 pares, 30 circuitos distintos y 20 motos. No continuar a ciegas con 33. Verificar posición 1 y Forma de pilotaje. Novato 6 sigue bloqueado. En ambos perfiles la lectura empieza en 01fde89c y su fin exclusivo 0274d55c excede la RAM. Conservar límites y buscar referencia de ejecución válida.

`./tools/Package-PalSetup.ps1` produce el instalador de fuentes. Probado con `--plan` y la ISO PAL. Rechaza un archivo pequeño con código 2. La primera compilación nueva falló porque InspectCore intentaba iniciar probe antes de construirse. CMake ahora declara la dependencia explícita. Repetición con las fuentes del paquete y `./tools/Build-PalLocal.ps1 -Iso <ruta> -Destination <destino nuevo> -Jobs 4` completó 46/46. Ejecutable local aislado con `--check` y `--boot-test` código 0. No se verificó la instalación de herramientas en Windows limpio. Publicar solo instalador y fuentes, sin juego ni capturas.

## Arcade ES 27–29, Estado y Novato 6 con otra tarjeta

`./tools/Test-PalArcadeBatch.ps1 -Courses (27..29) -Bikes (2..4) -Count 3` código 0, Route 5, Seúl y Hong Kong hasta 3956, 4076 y 4196. build/arcade-27-29.png muestra Hong Kong aún en salida.

`./tools/Test-PalNovice.ps1 -Lessons 6 -SavedCard ./build/desktop-N1Save-303d27f2-08b0-463f-a7d9-1b334e03844e/PAL-Logs/PAL-slot1.ttmc -TraceLicense` devuelve 1. Copia de partida con una plata, recurso presente, mismo fallo al comprobar los límites de memoria 4f9bec, ra 1f18c8, 522003197 pasos. build/menu-es-6ac1f1e3-77b1-4aa0-9cd0-0c2255c6bf04.log. El fallo no es exclusivo de la tarjeta con dos platas. Pendiente referencia válida de ejecución.

`./tools/Test-PalGarageMenus.ps1 -Estado` abre Estado en español, una plata y una moto en build/estado-check.png. `./tools/Test-PalBikeClassBatch.ps1 -ClassSteps 1 -BikeSteps 1,2 -Count 2` carga ttho0015 y ttsu0001 en Tsukuba hasta 2710 y 2785. -PlanOnly ya omite las dos. Registro build/pal-bike-class-races.csv. 32 pares, 29 pistas y 17 motos, pruebas parciales con guion sin vuelta acreditada ni mando físico.

`./tools/Test-ArcadeRoutes.ps1 -Courses 29 -Bikes 4 -Extended` hasta 4546. Hong Kong en marcha, impacto contra barrera, cronómetro 10,760 s en build/hong-check.png. `./tools/Test-PalGarageMenus.ps1 -Estado -Pages 6` solo dos vistas distintas. `./tools/Test-PalClassList.ps1` confirmó cinco grupos, índices 5–8 repiten el cuarto índice (última categoría). Lotes limitados a 0–4.

`./tools/Test-PalBikeClassBatch.ps1 -ClassSteps 2,3,4` código 0, Suzuki RG500 Gamma, Honda VFR y Triumph Speed Triple hasta 2680, 2725 y 2770. Sin dirección en el guion, dos salen de pista. Total actualizado 35 pares, 29 circuitos, 20 motos. `./tools/Show-ArcadeCoverage.ps1` genera build/arcade-coverage.png. SHA256 de Tourist Trophy.exe intacto. Sin GitHub. Próximos lotes -ClassSteps 2,3,4 -BikeSteps 1,2 -Count 6 y circuitos desde 30. Pendiente Novato 6 y vueltas completas.

## Arcade ES 24–26, cilindradas y garaje

`./tools/Test-PalArcadeBatch.ps1 -Courses (24..26) -Bikes (1..3) -Count 3` terminó con código 0. Grand Valley, Akasaka y Route 5 Club con ttya0004 frente a ttho0008 hasta 3746, 3791 y 3836. En build/arcade-24-26.png se ven 116, 115 y 110 km/h. Measure-ArcadeCoverage registra 26 pares, 25 pistas y 14 motos antes de probar la segunda cilindrada. Plan-PalArcade alterna motos en empates. Próximo lote desde 27.

`./tools/Test-PalBikeClass.ps1 -ClassSteps 1 -Count 3` confirma 251–400 cc y tres motos en build/class-check.png. Perfil sin tarjeta de 54 motos y 10 fabricantes.

`./tools/Test-PalBikeClass.ps1 -ClassSteps 1 -Count 1 -Race` llegó a 2635 en Tsukuba con Honda NS400R '85 ttho0036 frente a ttya0031. Sale de pista sin dirección programada. build/class-race-check.png. Read-Route sobre build/menu-es-c2cdf805-3701-42ef-8b73-d956b0518d72.log confirmó SelectedLoaded, sin fallos ni pasos locales. CSV generado por separado al terminar. El guion ya incluye la exportación para próximas carreras. Measure-ArcadeCoverage da 27 pares, 26 identificadores de circuito y 15 motos. Pruebas parciales automatizadas, sin vueltas completas ni mando físico.

`./tools/Test-PalGarageMenus.ps1` hasta 1991, nueve iconos seleccionados en build/garage-check.png. Faltan acciones internas. Novato 6 sigue bloqueado en 4f9bec. Revisión paralela de N5/N6 sin diferencias en código, datos de solo lectura ni estado inicial COP1 (0x20). Pendiente referencia independiente de ejecución. Siguiente prueba de 251–400 cc con -Count 2 -Race y lote desde 27. Sin tocar Tourist Trophy.exe ni GitHub.

## Trial Mountain corregido · Arcade ES 21–23

./tools/Test-PalArcadeBatch.ps1 -Courses (21..23) -Bikes (0..2) -Count 3. Guion eligió 21/0, 22/0 y 23/0. Fallo en Trial Mountain, 4d3e80 VU1 material 20, ruta c758c4e1. Continuó y validó Deep Forest y Grand Valley Este hasta 3581 y 3626. Salida de lote con error por el fallo inicial. Revisado build/vu1-local.bin. Entradas 12h y 14h llaman a 332h y 347h y regresan a 16h. src/triangle.cpp usa las rutinas existentes sin iluminación adicional. Solo 14h verificada directamente. Compilado core-only. ./tools/Test-ArcadeRoutes.ps1 -Courses 21 -Bikes 0 supera el bloqueo, captura build/route-21-0-fcb45d80-ab4c-4d39-b997-9244100b80be-3535.png. Cierre 3536 sin fallo ni paso local. 23 pares, 22 circuitos, 14 motos en Measure-ArcadeCoverage. Pruebas automatizadas parciales, sin vueltas ni mandos físicos. SHA256 de Tourist Trophy.exe intacto. Siguiente lote desde 24 y revisar selector de categorías. Pendiente Novato 6 según apartado siguiente. Sin GitHub.

## Novato 6 y lote Arcade ES 18–20 · solo pruebas locales

Sin actualizar Tourist Trophy.exe ni GitHub. ./dev.ps1 core-only, ./build/coretest.exe --pal-services, 1056 comparaciones sin diferencias. ./build/coretest.exe --lesson-replay build/novice6-local.bin reproduce 4f9bec. En 1081c4, 275490, 284dd8 y 1f1f48 el contador ya es 2139062143, frente a cero para N5. python tools/Check-LessonRead.py contrasta descompresión DEFLATE directa de los sectores 373327 y 373328 con memoria EE anterior a 1081bc. N5 7800 bytes y N6 7480 bytes idénticos. Pendiente comprobar la ejecución original entre 1081bc y 1081c4 con referencia independiente.

./tools/Test-PalArcadeBatch.ps1 -Courses (18..21) -Bikes (15..18) -Count 3 terminó 4526/4646/4766. Apricot Hill, Autumn Ring Mini y Autumn Ring. Tres carreras parciales, guion sin mandos físicos ni vueltas completas. En Mini chocó contra la barrera. ./tools/Measure-PalBikeSelector.ps1 separa consultas de menú y modelos de carrera. Índices 14 y 15 sin nueva consulta, misma Honda ttho0009 que con 13. ./tools/Measure-ArcadeCoverage.ps1 da 20 parejas, 19 pistas y 13 motos distintas. Próximo lote 21 a 23 con posiciones 0 a 2.

## Novato 6 y Midfield ES · solo coretest

./dev.ps1 core-only y ./build/coretest.exe --pal-services tras verificar ausencia de coretest y ninja. 1056 comparaciones sin diferencias. ./build/coretest.exe --lesson-replay build/novice5-local.bin copia en 27 pasos. Repetir con novice6-local.bin reproduce 4f9bec en 4787 pasos. Diagnóstico de tests/probe.cpp en 1081c4, 275490, 284dd8 y 1f1f48: N5 contador 0, N6 contador 2139062143 desde el primer punto y sin cambios. En N6 solo quedan 664 bytes y no cabe ningún registro fijo de 18836. No se corrige forzando el contador ni recortando copias. Pendiente aislar la divergencia anterior a 1081c4 con referencia válida de lectura y aritmética EE.

./tools/Test-ArcadeRoutes.ps1 -Courses 17 -Bikes 14 terminó 4406 sin fallo ni recompilación local. build/route-17-14-d1a39691-b2a6-4eee-be0f-6d3f940a1686.log, captura 4405 PNG, Midfield tt_midfield, Honda ttho0009 contra ttya0014, 142 km/h, segunda posición, vuelta 1/2. Guion sin mando físico, sin vuelta completa. ./tools/Measure-ArcadeCoverage.ps1 registra 17 pares, 16 circuitos y 13 motos. Nuevo ./tools/Test-PalArcadeBatch.ps1 -Courses (18..21) -Bikes (15..18) -Count 3 -PlanOnly comprobado en planificación. Próximo lote sin -PlanOnly. No se ha probado aún la recuperación automática de un fallo de lote. Sin GitHub ni actualización del ejecutable principal.

## 27/12/2026 · Novato ES por lotes, solo coretest

No compilar play_pal ni actualizar Tourist Trophy.exe hasta nueva instrucción. SHA256 B992E53ED39FD3C4EBFEF0DF7B3F119E5A7B361ACB3BFFF077F59409F6FA2F47. Usar ./dev.ps1 core-only, nunca build global. Test-PalMenus y Test-Tsukuba ya invocan core-only. Sin GitHub. Automatización con copias del perfil ES de dos platas. Sin conducción física.

- ./tools/Test-PalCareer.ps1 -Route Novice -Lesson 10 -SavedCard ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc -StaticOnly -Step. menu-es-d820449a-7eb1-4438-a4aa-5aae46005e9d, fichas 1 a 10. Intento de examen 2311=4096, aviso original en 2540 exige las lecciones previas. Regreso N3 y pista 3960. Timeout del guion después de la captura, no es fallo de traducción.
- menu-es-3d44e852-4934-40fd-a262-fe2d05d579eb, N4 en Círculo, pausa 2150, Salir 2210, menú de prueba 2290, ficha N5 2540. N5 eslalon en Fuji, pausa 3240. Entrada en N6 detiene la copia 4f9bec desde 1f18c8 en 3713. Arranque aislado de N6 menu-es-32982e0d-58ec-4e34-a661-c9502759ffca reproduce en 1833 con uklt10006, tt_motegi.ad y ttya0012.pat. No eliminar los límites de memoria.
- ./tools/Test-PalNovice.ps1 -Lessons 7 -Step -TraceLicense -AuditRun menu-es-bb41a446-a44d-4433-932a-e7739b50efd0. Quitar -AuditRun para ejecutar. N7 Laguna Seca, Triumph, salida 2310 y fracaso 2570. Step-Pal 2570 a 2900 con '2570=2,2600=4096,2710=32768,2850=8'. De 2900 a 3640 con '2950=4096,3210=4096,3390=4096:30,3430=16'. N8 El Capitán Honda, pausa 3640 a 80 km/h. ./tools/Step-PalNovice.ps1 -Run menu-es-bb41a446-a44d-4433-932a-e7739b50efd0 -Field 3640 -Lesson 8 -Reference ./build/menu-es-3d44e852-4934-40fd-a262-fe2d05d579eb-step-2150.bmp -StopAtEnd verificó la pausa y pasó automáticamente a N9 High Speed Ring Suzuki, pausa 4730 y cierre limpio. Usar -Audit para revisar sin enviar órdenes. 8/9 lecciones previas vistas en pista incluyendo N1 y N2 anteriores, solo esas dos con medalla. Aún no se ha abierto el examen en pista.
- ./tools/Plan-PalArcade.ps1 -Courses (17..21) -Bikes (14..18) -Count 5 prioriza índices sin evidencia. ./tools/Measure-ArcadeCoverage.ps1 confirma 16 parejas cargadas, 15 circuitos y 13 motos distintas. No equivale a carreras terminadas.
- ./build/coretest.exe --pal-services, 1056 comparaciones sin diferencias y comprobaciones adicionales de EndOfHeap, GetMemorySize, iEnableIntc IPU e iEnableDmac/iDisableDmac para canales registrados, más iSifSetDma para los mismos descriptores de buzón que SifSetDma. REA y FUNCTIONS.db locales. AuditPalRoutes.py da 70/167 con caso explícito, 12 sin caso con 32 llamadas directas frente a 18/38. No implica que se hayan ejecutado durante la partida.

Reproducción rápida local del bloqueo. Nuevos estados de coretest tras la lectura, solo para el mismo formato de prueba, sin publicarlos. Para regenerarlos, usar $env:TT_LESSON_SNAPSHOT='novice5-local.bin' y ./tools/Test-PalNovice.ps1 -Lessons 5 -TraceLicense (menu-es-4cb388bf-48c2-49a2-a507-a74fa66add79). Para N6 cambiar nombre y número a 6 (menu-es-10c868b0-2397-4fa2-adb3-5abedf3ec17a). Quitar TT_LESSON_SNAPSHOT al acabar. Sin variable no se guarda ningún estado.

./tools/Test-LessonReplay.ps1 -Lessons 5,6 -CompareDispatch. N5 copia en 27 pasos (52/54 ms). N6 se detiene en 4787 pasos (64/74 ms) con ambos despachos frente a 522204518 desde arranque. Error explícito esperado mientras siga fallando. El primer registro fuera de rango aparece en 1f2030, fuente 1aff0e8, final 1aff380. Quedan 664 bytes, el registro fijo requiere 18836. El fallo posterior de 4f9bec es consecuencia. No recortar ni inventar contenido. Próximo paso contrastar el estado de la estructura de la lección en 1081bc, 1081c4, 275490 y 1f1f48 con una referencia válida para determinar la primera divergencia. Repetir N6 completa solo tras corregirlo. ctest --test-dir build -R '^(pal_services|core_entry|pal_blocks)$' --output-on-failure 3/3. Sin examen ni premios nuevos.

## 27/12/2026 · Arcade ES, pantalla dividida y controles independientes

Tourist Trophy.exe SHA256 B992E53ED39FD3C4EBFEF0DF7B3F119E5A7B361ACB3BFFF077F59409F6FA2F47. ./dev.ps1 build tras comprobar coretest y ninja. ctest --test-dir build -R 'graphics_dma|pal_video' --output-on-failure 2/2. Perfil ES copiado, guion estático en coretest sin mando físico.

La ejecución menu-es-39e9a973-6730-4d94-9f26-6cf7c293de6d llegó a 3351 con audio solicitado y menú residual. DISPFB2 11400/114a0 selecciona PSMCT16, FBW 10, SMODE2 1. GraphicsBus::scanoutPixels lee las páginas 0 y 160 en VRAM con byte16 y expande RGB5 solo para la presentación, capturas y replay. No se toca el estado simulado. Evitar la composición HD de menús en este modo.

./tools/Test-PalMenuRoutes.ps1 -Route SplitRace -AuditRun menu-es-bb47a5d0-0515-4413-b101-f6bb9c2fd1e3 confirma eventos diferenciados en los dos búferes DS2 y salida 2971. Captura antes del cambio de presentación con TT_SCANOUT_TRACE=1, TT_RECORD_FRAME=2820 y TT_FRAME_PATH=split-2820.bin. Con la corrección, $env:TT_REPLAY_HD='1' y ./build/frame_replay.exe build/split-2820.bin build/hd-split-2820.bmp muestra ambas motos en parrilla en Tsukuba. 186 paquetes y 17033 triángulos, rgb_equal 1 vram_equal 1. Test-PalMenus.ps1 admite -TapsP2 independiente. Los comandos con -AuditRun solo comprueban registros y archivos.

./tools/Test-PalMenuRoutes.ps1 -Route SplitDrive -AuditRun menu-es-e2b204eb-458e-488e-b92f-bccb8f3902fc confirma entrada independiente y cierre en 3631 sin Local step, fault ni untranslated. Quitar -AuditRun para ejecutar desde cero. Partida real automatizada con la corrección. Capturas build/menu-es-e2b204eb-458e-488e-b92f-bccb8f3902fc-CAMPO.png. Parrilla 2820, aceleración escalonada 3100 y 3300 (117 y 90 km/h), salida de pista de J1 en 3500 y regreso en 3575. Freno de J2 en 3520, baja de 82 a 52 km/h entre 3500 y 3575. START J1 en 3580, pausa ES en 3630 con Continuar, Reintentar y Salir. No se completó una vuelta ni se verificaron mandos físicos.

Siguiente paso: usar la secuencia SplitDrive por pasos desde 3630 para comprobar las tres acciones de pausa. Retomar progresión de Autoescuela N3 y carrera completa. Conservar tarjeta original. Todo local.

## 27/12/2026 · Muestreo 3D experimental y vídeo PAL

./dev.ps1 build y ./build/video_test.exe correctos. PROBAR-HD-EXPERIMENTAL.cmd activa TT_SCENE_HD=1 solo para el proceso. Prueba en PowerShell con $env:TT_SCENE_HD='1' y $env:TT_REPLAY_HD='1', luego ./build/frame_replay.exe build/tsu-throttle.bin build/hd-scene-tsu-throttle.bmp y ./build/frame_replay.exe build/fuji-pad-final.bin build/hd-scene-fuji-pad-final.bmp. Se muestrean geometría de página 240 y HUD indexado en 3×5 posiciones sobre copias del GS, rejilla 1920×1280 y salida 1440×1080 en 1920×1080. Centro RGB y VRAM verificado contra ejecución actual. Código 2 de las grabaciones antiguas por HUD, diferencia página 160 byte 7788. BMP base idénticos por SHA256 a hud-first y hud-fuji-test. 2157 y 1896 ms por campo respectivamente, sin incluir toda la presentación. No activarlo por defecto. Capturas por replay, sin prueba interactiva ni mando.

Introducción con TT_KEEP_OPENING=1 TT_PAD_SEQUENCE=1 TT_MENU_TAPS=1900=2 TT_TEST_FLIPS=1342 TT_RECORD_FRAME=1340 TT_FRAME_PATH=hd-opening1340.bin y ./InspectCore.ps1 -Build (Get-Item build).FullName -TraceFile (Join-Path (Get-Item build).FullName 'hd-late.log'). Replay TT_REPLAY_HD=1 en hd-opening1030, hd-opening1340 y hd-source-1180 con direct 1 rgb_equal 1 vram_equal 1. Filtrado cromático para vídeo 640×256 y 640×512 en presentación. No recupera detalle ausente. Quedan artefactos en 1340.

Siguiente paso: trasladar el muestreo a una sola pasada de rasterización con profundidad HD, comprobar capturas actuales en vivo, revisar decodificación MPEG y continuar progresión ES. Sin cambios en GitHub.

## 27/12/2026 · Presentación 1080p y Opciones ES

./dev.ps1 build y ./build/video_test.exe correctos. Salida 1920×1080 con 1440×1080 activos 4:3. Opciones ES admite fondo PSMT8 modulado y tolerancia UV de 0,001 (640,999939). Composición HD directa. Filtro bicúbico, reconstrucción direccional de campos y realce limitado solo para presentación.

Captura ES con TT_RECORD_FRAME=1180, TT_FRAME_PATH=hd-source-1180.bin y ./tools/Test-PalMenus.ps1 -ResumeCard -Languages es -CardCopy ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc -StaticOnly -Taps '700=32768,755=4096,940=2,980=2,1020=2,1070=4096' -Shots 170,675,1180 -Limit 1230. Introducción con TT_PAD_SEQUENCE=1 TT_TEST_FLIPS=912 TT_RECORD_FRAME=905 TT_FRAME_PATH=hd-opening905.bin y ./InspectCore.ps1 -Build (Get-Item build).FullName.
PowerShell $env:TT_REPLAY_HD='1' seguido de ./build/frame_replay.exe build/hd-source-1180.bin build/hd-hd-source-1180.bmp (direct 1) y repetir con hd-opening905 (direct 0). Ambos rgb_equal 1 vram_equal 1. tsu-throttle y fuji-pad-final difieren de grabaciones anteriores al HUD pero sus BMP PAL coinciden por SHA256 con hud-first y hud-fuji-test. Guion y capturas, sin mando físico.

Pendiente rastrear reducción previa de la textura 640×256 en 905 y render 3D interno HD. Pista aún escalada. Retomar menús ES y progresión tras verificar. Sin publicación.

## 27/12/2026 · Menús ES y selección de dos jugadores, solo local

Prioridad actual de acceso a menús. Tourist Trophy.exe SHA256 2B38B85F2482FB980F92972005E31F82C26E143B9725D1F83C36CFACA31C85BC. No publicar. Tras comprobar coretest y ninja, ./dev.ps1 build y ctest --test-dir build -R graphics_dma --output-on-failure 1/1. src/triangle.cpp incorpora materiales VU1 B6, F1 y 12C con matrices difusa y especular separadas según build/vu1-local.bin. Verificado en ejecución el bloqueo de 12C (300 decimal), no las otras dos variantes por separado.

Auditorías de recursos y capturas reales en build. Para repetir cada ruta con la copia ES de dos platas, quitar -AuditRun y su identificador. Los guiones continuos se derivan de las pruebas por pasos. No se repitieron desde cero. El auditor comprueba archivos y búsquedas, no interpreta imágenes.

    ./tools/Test-PalMenuRoutes.ps1 -Route World -AuditRun menu-es-4fd7704a-d175-491d-8432-5ef0d358024e
    ./tools/Test-PalMenuRoutes.ps1 -Route Options -AuditRun menu-es-80c29046-f896-457d-bf35-a5b7e2dd13ae
    ./tools/Test-PalMenuRoutes.ps1 -Route Split -AuditRun menu-es-69c0c558-5571-45e5-84a7-da61e0961f44

World 13 capturas, fotografía, laboratorio, sesión de fotos 37 circuitos, carga de repetición, opciones de tarjeta, recorrido libre, equipo Carrera A y Calle A, Zona Rep. con 10 demos y lista, biblioteca. La pausa 3760 caducó. Options 20 capturas, abiertos los 14 apartados de Opciones cancelando, Guardar sin escribir, Licencias 1/3 y Sala de música con biblioteca, carrera y diapositivas. Después falló VU1 material 300 al confirmar J1 en Arcade. Split tras la corrección, 11 capturas, J1 confirmado 1910, J2 2050, ambas motos e Iniciar 2410. Vuelta a selección y acceso a circuitos desde Contrarreloj, Carrera y 1 contra 1. Salida limpia 3350 sin Local step, fault ni untranslated. Solo coretest estático con guion, sin partida física a dos ni carrera iniciada. No se alteró la tarjeta fuente.

Siguiente paso revisar los submenús del garaje, ajustes de pilotaje y menús de pausa y resultados en español. Separar contenido vacío, bloqueado por progreso y fallo técnico. No confundir el acceso a un menú con que todas sus operaciones estén verificadas.

## 27/12/2026 · HUD de pista y servicios compartidos, solo local

Tourist Trophy.exe SHA256 93BCBA6E016F8458B5B92982A98BB9DC96BC3DC9D9BDCA58D4D338A14B561CC5. Tras comprobar coretest y ninja se ejecutaron ./dev.ps1 replay -Capture build/tsu-throttle.bin y ./dev.ps1 build. Los sprites PSMT4 con mezcla o prueba alfa usan ahora la ruta completa de fragmentos. build/frame_replay.exe build/tsu-throttle.bin build/hud-first.bmp y build/frame_replay.exe build/fuji-pad-final.bin build/hud-fuji-test.bmp. Ambos retornan 2 por cambio esperado frente a RGB y VRAM antiguos. Repeticiones de comandos gráficos capturados, sin modificar imágenes a mano. Tsukuba campo 2550, 7722 píxeles RGB distintos respecto a build/hud-before.bmp, cero dentro de 180<x<465 y 90<y<510. Fuji campo 2480. Prueba específica de transparencia, mezcla y conservación de VRAM en tests/graphics.cpp. Sin verificación de una partida completa con el nuevo HUD.

11 entradas adicionales para servicios -47, 60, 61, 90, 91 y 116 en tests/flow.hpp. Se verifican instalación y despacho a direcciones registradas, no la ejecución íntegra de los destinos del kernel. build/coretest.exe --pal-services y ctest --test-dir build -R 'pal_services|core_entry|graphics_dma|pal_blocks|catalog_ops' --output-on-failure 5/5 en 11,07 s, build/phase1-wrappers-tests.log. python tools/AuditPalRoutes.py cruza trazas archivadas, sesiones y casos emitidos. 1570 direcciones de paradas anteriores tienen entrada o caso actual, sin garantía de semántica. 167 envoltorios SYSCALL, 64 con caso explícito y 18 sin caso con 38 llamadas directas. Revisar build/pal-syscalls.tsv, primero 4fe394, 509cd4 y 4fdc14. Separar llamadas de diagnóstico de las necesarias para la partida.

Fin de la prueba N3 de caché anterior al cambio de HUD. Salida por el exterior con eje 15500, fracaso y reintento sin reiniciar. Cierre solicitado por guion en el campo 3030, sin fallo de traducción ni medalla nueva. No repetir secuencias de giro para medir cobertura.

    ./tools/Step-Pal.ps1 -Run menu-es-523d35ab-d7c3-4927-acc5-baa9d4e61b1b -Field 2411 -Next 2640 -Taps '2411=0'
    ./tools/Step-Pal.ps1 -Run menu-es-523d35ab-d7c3-4927-acc5-baa9d4e61b1b -Field 2640 -Next 3030 -Taps '2640=4096:390'
    ./tools/Step-Pal.ps1 -Run menu-es-523d35ab-d7c3-4927-acc5-baa9d4e61b1b -Field 3030 -Stop

## 27/12/2026 · Caché indexada y excepciones PAL, solo local

Tourist Trophy.exe SHA256 622B5E1106C230114896E0DA3586CA4524A4A95F5CB1FC5263C6A55EAA3B9E7A. GitHub sin cambios. Tras comprobar coretest y ninja, ./dev.ps1 build generó 244061 entradas. Se retiraron los atajos de sesión para 4fe7b0 y 4fe8f0. El catálogo ejecuta ambos bucles EE con DXLTG, DXWBIN, DXIN, MFC0 TagLo y SYNC. El mapeo nativo mantiene una única RAM coherente con DMA y etiquetas indexadas sin simular latencia ni asignar líneas privadas en cada acceso. No se ha demostrado paridad completa con la caché física de PS2.

BREAK preserva EPC y BD al anidar EXL, actualiza Cause y detiene la ejecución ante una excepción sin enlace. Los stubs admiten un salto J si el enlazador ha escrito el destino y conserva la ranura ADDIU original. Pruebas sintéticas de enlace, ordinal alterado, BREAK y barridos con límites inclusivos. El primer pal_services falló al buscar 4de090 solo en el catálogo, ya estaba en core_live. Corregida la prueba para usar todas las unidades. ctest --test-dir build -R 'pal_services|catalog_ops|pal_blocks|core_entry' --output-on-failure 4/4 en 10,11 s (build/phase1-cache-final.log) y build/coretest.exe --pal-services 1056 comparaciones sin diferencias.

python tools/InventoryPal.py, python tools/IndexPAL.py --image core, python tools/AuditPalWords.py. Cero entradas en core_catalog.inc.gaps. Las 86 palabras no marcadas pertenecen a los ordinales de los cuatro descriptores ErXsTuB. sysmem 12, loadcore 39, modload 23 y EPSPDRV 12. Se registran 94 llamadas JAL a estos stubs, no necesariamente ejecutadas. Otros tres BREAK no corresponden a importaciones. build/catalog-imports.tsv y build/catalog-traps.tsv. Las nueve funciones fuera de texto proceden de tres regiones destinadas a 80074000, 80075000 y 80076000 según las instrucciones de copia. Revisar build/catalog-relocations.tsv antes de traducir desde las direcciones reubicadas. La clasificación no demuestra jugabilidad completa ni que las 86 importaciones estén resueltas en ejecución.

    ./tools/Test-PalCareer.ps1 -Route N3 -Step -StaticOnly -Steer 15500 -SavedCard ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc

Ejecución menu-es-523d35ab-d7c3-4927-acc5-baa9d4e61b1b con copia de la partida. El BMP 1200 coincide con la referencia de las dos platas. Guion, no mando físico.

## 27/12/2026 · Lotes de excepciones, servicios y recarga de Novato 3

Tourist Trophy.exe local SHA256 F74E91C4B73BE1718AA3781E1ADFCFFB345A83865FCC89C1875A5D9316B1BCE3. Antes de compilar se comprobó coretest. Comandos usados en los lotes

    python tools/InventoryPal.py --seed
    ./dev.ps1 build
    ctest --test-dir build -R 'pal_services|catalog_ops|pal_blocks|core_entry' --output-on-failure
    python tools/InventoryPal.py
    python tools/IndexPAL.py --image core
    python tools/AuditPalWords.py
    ./tools/Test-PalCareer.ps1 -Route N3 -Desktop -SavedCard ./build/desktop-N2Save-95e92f43-7a59-4bba-aaee-9f168e3f6572/PAL-Logs/PAL-slot1.ttmc

4/4 en 10,07 s, build/phase1-services-tests.log. Las 1056 comparaciones directas de búsqueda, longitud, copia y relleno dieron cero diferencias. 244047 entradas. De 952 palabras sin etiqueta quedan 144 en build/pal-unmarked.tsv. 86 parecen identificadores tras BREAK y 58 corresponden a dos barridos de caché. Los siete servicios restantes tienen copias recompiladas en el catálogo, con prioridad de los manejadores existentes. Cuatro puntos interiores de caché y nueve direcciones fuera del texto siguen pendientes. Se tradujeron las rutas de registros COP0 y ERET. Los 89 puntos BREAK de build/catalog-traps.tsv siguen deteniendo la ejecución con diagnóstico. 43 reciben 95 llamadas JAL verificadas estáticamente.

EXE N3 OK 2411 en build/desktop-N3-212cfc13-6b69-4a56-8e68-a969983ef02d/PAL-Logs. Guion con copia de tarjeta de dos platas. Captura 1200 idéntica a la referencia de 18,459 s. 12/15 BMP iguales a desktop-N3-8e2422eb-1065-42c4-80d8-a0473f712ea6. Difieren 2200, 2300 y 2410 tras el giro. Última imagen 33 km/h, vuelta 1/3 sin medalla nueva. No se verificó mando físico. Siguiente paso contrastar el guion de dirección y la primera divergencia, comprobar enlaces de las tablas 4de090, 4de150 y 4de088 y sus llamadas reales antes de implementar reanudación. Los nombres de carpetas corresponden a la máquina de prueba. Usar copias propias en otro equipo.

## Lote PAL ES · MADD1 y destinos indirectos

CORE original 1a7a04 MADD1 y 1a7a98 PMFHL.LH contrastados con eecore.sinc y build/core-local.bin local (REA sin documento abierto). Añadidos MADD1, MADDU, MADDU1 y PMFHL.LH con pruebas de acumuladores y orden de medias palabras. tools/InventoryPal.py --seed incorpora 95 destinos referenciados tras saltos sin caída secuencial. Antes de cada ./dev.ps1 build se comprobó coretest y ninja. ctest --test-dir build -R 'catalog_ops|pal_blocks|core_entry' --output-on-failure 3/3 en los tres lotes, último 10,40 s en build/phase1-arms-tests.log.
tools/InventoryPal.py, tools/IndexPAL.py --image core y build/inspect-static.py dan 243820 entradas (+310), 952 palabras no nulas sin marcar (antes 2320). SHA256 Tourist Trophy.exe B1F0289D860D2E1DB64E85C3E36273A3EF0F7F74EF341841CF77F1763B48EF7C. Sin unsupported en catalog-issues.tsv, quedan 45 BREAK, 9 servicios, 4 interiores de caché y 9 fuera de texto. Revisar 509fc0, 4e0308 y 42ac58 y separar excepciones de código alcanzable antes de generar más entradas. Pendiente progresión ES N3 y Copa, sin conducción nueva ni mando verificado en este lote.

## 27/12/2026 · Lote de funciones hoja y MTLO1

tools/InventoryPal.py --seed con la imagen local, ./dev.ps1 build tras comprobar coretest, corrección MTLO1 y nueva compilación de 28,14 s. ctest --test-dir build -R 'catalog_ops|pal_blocks|core_entry' --output-on-failure 3/3 en 10,55 s (build/phase1-mtlo1-tests.log). tools/InventoryPal.py, tools/IndexPAL.py --image core y build/inspect-static.py. 243510 entradas, 2320 palabras no nulas sin marcar entre 1120713, antes 24716. Posibles datos. EXE SHA256 DEEF9F79A98E65EFABC6C3054E6F524395AC2D86B403C2055FDE94B9C5DE2310.
Siguiente paso comprobar 70c42020 en 1a7a04 contra el original y seguir sus sucesores. Quedan también 45 BREAK, 9 servicios, 4 interiores de caché y 9 fuera de texto por clasificar. Sin nueva prueba de conducción ni progresión ES. La cobertura estática no mide jugabilidad.

## 27/12/2026 · Prioridad ES, ampliación estática sin repetir carreras

EXE 2CF28A9939B59787D6D2B974DD825250E65C966D92CB54D07D28C1A9E104F992. tools/InventoryPal.py --seed con la imagen verificada, ./dev.ps1 build sin coretest previo, tools/InventoryPal.py y tools/IndexPAL.py --image core. Se buscan marcos de pila alineados con guardado de RA y llamadas JAL corroboradas por punteros de datos. 560 candidatos adicionales, 829 bloques nuevos, 237656 entradas en FUNCTIONS.db. CTest catalog_ops, pal_blocks y core_entry 3/3 en 9,68 s, build/phase1-frames-tests.log. Sin nueva partida completa. No equivale al 100 %. Persisten excepciones, servicios y huecos. build/inspect-static.py detecta 24716 palabras no nulas sin etiqueta ni ranura contabilizada, incluidas posibles zonas de datos. Siguiente paso clasificar por referencias y retornos los huecos grandes desde 4d472c, 320640 y 5399f8, agrupando funciones antes de compilar. Priorizar código y pruebas breves, aplazar gráficos y rendimiento.

Antes de este lote, N2Save del EXE cerró en 3751 y coincidieron tarjeta y cuatro BMP con la prueba de plata. N3 -Step con copia de dos platas en menu-es-9d44a88c-edd8-4628-9443-30b41e48a8a0 cerró en 5450, reintento a 44 km/h, vuelta 1/3 sin superar. Guion, no mando físico. No prolongar ajustes del guion como condición para recompilar.

## 27/12/2026 · Novato 2, plata y recarga en español

En la primera ejecución del EXE 10458D46 se detuvo el campo 2727 con PC 272f58 desde 1b2b74. Verificado el destino en 5bccdc de la segunda sección de CORE. tools/InventoryPal.py ya comprueba tablas de métodos con ajuste cero y dos referencias conocidas. La incorporación de 1577 destinos antes ausentes generó 2023 bloques. Con EXE 3EEE840EADC9D23460F094C47987334E48404E63B2DF1510EBB79F2529AB34BE, ./tools/Test-PalCareer.ps1 -Route N2 -Desktop -BrakeAt 2605 -SavedCard ./build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443-card/PAL-slot1.ttmc cerró en 3051. Coinciden ocho BMP hasta 2700. Esta frenada tardía dio FRACASO, no es la prueba de plata.

./tools/Test-PalCareer.ps1 -Route N2 -Step -BrakeAt 2556 -SavedCard ./build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443-card/PAL-slot1.ttmc. Pausa en 3051, luego 3160, 3320, 3540 y 3750. Comandos integrados en -Route N2Save. Sin Local step, Honda CBR600RR (JP) '05, 18,459 s, plata visible en build/menu-es-011033a1-4fbf-47bb-a740-9be6d87896bc-step-3540.png. Volver mediante Triángulo, escritura MCSERV de 153344 bytes en 3654, cierre correcto en 3750. Tarjeta privada ./build/menu-es-011033a1-4fbf-47bb-a740-9be6d87896bc-card/PAL-slot1.ttmc con dos platas. ./tools/Test-PalCareer.ps1 -Route Novice -Lesson 3 -Desktop -SavedCard ./build/menu-es-011033a1-4fbf-47bb-a740-9be6d87896bc-card/PAL-slot1.ttmc terminó en 1471 y conservó ambas en build/desktop-Novice-57bed08f-403a-4a24-b374-7828eceb8ad4/PAL-Logs/career-1200.png. Selector de Pilotaje 1 en 1470. Todos los mandos de estas pruebas son de guion.

Última build EDAA95CACD292C71A7E2D29A040994B538643A8DC38FC22597EA659C7AA111A1. Se añadieron destinos de ramas comprobados con Ghidra y las instrucciones originales, y fin de bloque ERET sin delay slot. ./dev.ps1 build, tools/InventoryPal.py, tools/IndexPAL.py --image core, ctest --test-dir build -R "catalog_ops|pal_blocks|core_entry" --output-on-failure 3/3. 236827 entradas indexadas, 100735 del catálogo. 63380 de 63384 destinos de rama del análisis, los cuatro restantes pertenecen al interior de dos servicios de caché. Permanecen los 43 BREAK, 9 servicios y 9 candidatos fuera del texto. No cubre todas las posibles llamadas indirectas ni demuestra el 100 % jugable.

## 27/12/2026 · Lote estático de CORE y Garaje ES

./dev.ps1 build con coretest cerrado. EXE 10458D46EBD6DEA3CFEE5320CE46869392EAF8F69E88C71639D92314586BB12E. En build/phase1-ops3-build.log y phase1-ops4-build.log. Las pruebas pal_blocks y core_entry pasaron. catalog_ops falló inicialmente por la dirección LD inválida del caso sintético, corregida a 0x100 y CTest catalog_ops pasó. Prueba independiente de MTLO, LD a cero, PCPYH, PSLLW, PXOR, PCEQB, PPAC5 y JR con escritura en el registro del salto durante la ranura de retardo. REA confirmó dependencias de Visual C++ y XInput 1.4. No validado en otro PC.

Python local en python.exe (entorno local). tools/InventoryPal.py --seed solo para renovar src/recompiler/core_catalog.txt desde FUNCTIONS.db y la imagen CORE de igual SHA256. ./dev.ps1 build compila en 12 unidades y conserva primero los servicios existentes. Después ejecutar tools/InventoryPal.py sin argumentos y tools/IndexPAL.py --image core. Backup build/FUNCTIONS-before-catalog-2f927479-eea1-425c-9a1a-a6251b099f08.db. 136092 entradas previas al catálogo + 97968 nuevas = 234060 distintas, 24477 de 24529 inicios de función en texto y 2503 destinos JR de Ghidra cubiertos. build/catalog-issues.tsv separa 43 BREAK sin traducir, 9 servicios del host y 9 candidatos fuera del texto. No mide todos los destinos dinámicos, ni cobertura del juego.

Con la tarjeta de plata, ./tools/Test-PalCareer.ps1 -Route GarageN2 -Desktop -SavedCard ./build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443-card/PAL-slot1.ttmc. La ejecución por pasos anterior menu-es-2bf4856f-c466-4b6e-9b8c-ff34fe7519a5 se interrumpió en la pausa 2830. Incorporadas 14 raíces y 1274 bloques tras el primer fallo en 14c0b8. EXE de prueba 1E084E6BFFFF17D1272045F70CC0F8627F606089C5F7B8D906DBAD9E9074A9A7 cerró en 2831, build/phase1-ES-catalog-garage.log. Coinciden los cinco BMP en 1931,2010,2110,2350 y 2830. Tus motos, ordenación, aviso de moto ya seleccionada, regreso al mundo, selección de Frenadas 2. El EXE anterior BDE3E127 completó N1Save en 7171, misma tarjeta B2CA1039 y cinco capturas idénticas tras la reutilización PDISTR. Sin cambios en la partida del usuario.

## 27/12/2026 · Novato 1 ES, persistencia comprobada

Tras plata, Y (Triángulo, tecla T) sale del selector y de Autoescuela. B confirma. La ruta larga de regresión N1Save pasa por pausa y repite entradas a N1. El primer intento menu-es-fc0f0dd3-d178-4fb3-9689-79c790c3dd9f cayó en 6031 al abrir el archivo 257. tests/flow.hpp reutiliza únicamente posiciones PDISTR cerradas, conserva metadatos de los primeros diez archivos para la prueba final y habilita el máximo ya existente del diagnóstico al leer una partida de 153344 bytes. No cambia el reloj. 20 raíces nuevas al explorar pausa y 4 al regresar al mundo, 387 bloques en total.

En build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443.log se reutilizó la posición 0 en 6031 y MCSERV escribió en 6954. Esta compilación aún falló la comprobación al cerrar en 7170 porque se habían reutilizado los primeros descriptores. La copia privada de tarjeta quedó en build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443-card/PAL-slot1.ttmc, SHA256 B2CA1039378FB0DD56E292DF8518FEFD088EC8730AEA8766900572D70C4E9253.

./tools/Test-PalCareer.ps1 -Route N1Reload -Desktop -SavedCard ./build/menu-es-d402c0bf-3187-4b62-b584-df65b7362443-card/PAL-slot1.ttmc. EXE 9D6B36976A269AB84EDF8E502874831E1A1E1050B766826D41DA93DA1E5324D6 cerró con éxito en 1231. build/desktop-N1Reload-36f0d862-5306-4f88-9c9c-3f251ec07e6e/PAL-Logs/career-1110.png muestra plata y 27,919 s. Check-PalN1.ps1 compara la referencia. Guion sin mando físico. La reanudación entra directamente al mundo TT sobre Garaje. Ruta GarageES descubrió 14bac8 y luego 14c0b8. Pendiente completar selector y Novato 2. Mantener el español como única prioridad.

## 27/12/2026 · Prioridad vigente, completar el 100 % en español

Primero terminar la progresión en español, todos los modos, pruebas, premios, desbloqueos, motos, circuitos y persistencia. Aplazar demás idiomas, fidelidad y rendimiento. Se cerraron las copias de prueba extranjeras. Antes del cambio de prioridad, fallos 4b4570, 4b42a0 y 4b42b0 llevaron a integrar los destinos restantes de las tablas 615ca0 y 615bf0 del CORE. Último EXE C6963912357924A777269FA499F9D62CEA69C5C01EAD42A1569D7EF8C43DE72F, 15856 bloques en core_race.inc. Idiomas adicionales sin validar. En marcha ./tools/Test-PalCareer.ps1 -Route N1 -Step, build/menu-es-fc0f0dd3-d178-4fb3-9689-79c790c3dd9f, copia privada para comprobar el guardado de plata y su recuperación.

## 27/12/2026 · Carreras, Copa Street Machine etapa 1

./tools/Test-PalCareer.ps1 -Route Cup -Desktop -Language es. Descubrimiento en build/menu-es-09b0a2e6-e67a-4917-84e0-69f2cdfa4427.log hasta 2950 con tarjeta española inicial duplicada. 29 raíces añadidas a src/recompiler/core_race.txt, 450 direcciones distintas en build/trace-25680-5643109 comprobadas en core_race.inc. Tras cerrar coretest, ./dev.ps1 build, EXE C88E45943177B95D440C4A3A0CA753AE20978BBF460342544031023ADAF0C579. build/phase1-cup-es.log, límite 2951, 857778445 pasos a 2950. Coinciden los siete BMP del EXE estático en 1820,1940,2050,2180,2320,2600,2950 con las pausas originales.

Grand Valley Este, Yamaha Grand Majesty 250 '05 contra Yamaha TZR250SPR '95. Guion, segunda posición, vuelta 1/3, 2 s y 98 km/h. Ninguna vuelta completa. Pendiente conducir la primera curva y terminar la copa. Para el siguiente paso usar -Route Cup -Step y continuar desde 2951. Comprobar idiomas en build/phase1-cup-*.log. Prioridad funcional antes de gráficos y rendimiento.

## 27/12/2026 · Cesión a XInput en pista

Sin coretest activo, vcvars64.bat y cmake --build build --target play_pal. Tourist Trophy.exe SHA256 56585B999DA7BAC9ED695BEFC95A2F17CDA9873BA16DB5F668E7FA42BC0D74C6. ./tools/Test-PalCareer.ps1 -Route Challenge -ProbePad, ISO local y copia de tarjeta española, sin ventana. Primera lectura tardía en 2651 (desktop-Challenge-f45c331e-b55d-4e92-a0c3-6756a658bb56). Tras iniciar el muestreo durante los menús y consumir los flancos previos, primer informe en 2650 sin aceleración programada. Límite 2711. Coinciden los 51 controles de pasos hasta 2650 y BMP 2080 y 2570 con la ruta anterior. Tarjeta de referencia intacta.

./tools/Check-PalHandoff.ps1 -Logs build/desktop-Challenge-f1720d9e-3e8c-4d02-b19d-2272c71f2ee3/PAL-Logs -RequireImmediate pasó. XInput 0 en reposo, botones 255 255, LX 2294 convertido a 136. career-2710.png muestra 108 km/h por la salida lanzada. Sin pulsaciones ni giro comprobados. El valor LX separado del centro merece revisión antes de atribuirle dirección. Sin cambios de física ni de zona muerta.

Siguiente paso ./tools/Test-PalCareer.ps1 -Route Challenge -Live con piloto presente. Variante con ventana pendiente. Revisar prueba-visual.log con Check-PalHandoff y contrastar A, X y LX con el HUD. En paralelo de desarrollo queda ajustar la primera curva con Challenge -Step, verificar victoria, regreso y persistencia.

## 27/12/2026 · Modo desafío en el ejecutable

./tools/Test-PalCareer.ps1 -Route Challenge -Desktop. Ejecutable 714005571B0E1929DFB13E2206D65ED08364D8AE58AE312113E34AA3C9ECFB6C con ISO externa, partida duplicada bajo build/desktop-Challenge-4b76c857-091d-4b5e-88cf-a879da129ff3/PAL-Logs, sin ventana ni compilación dinámica. Límite 3381 y nueve BMP idénticos por SHA256 a menu-es-dadfe01a-fc4d-4224-8210-0bd68d0fe492. Se incorporaron 76 entradas nuevas al grafo de carrera. Selector de 10 fabricantes y 93 motos, Honda FTR 05 tricolor, Autumn Ring Mini contra Yamaha TW225E. Salida de pista, fracaso en 3100 y reintento, 113 km/h en 3230 y frenada hasta 28 en 3380 fuera de pista. Sin victoria. 700 campos en 87,829 s con reintento. Imágenes career-2080.png y career-3310.png en PAL-Logs de la copia. No confundir con partida del usuario.

Se conservan los flancos breves de LT/RT hasta el siguiente informe DS2, pruebas de umbral, liberación y desconexión. CTest 12/12. --mando lee diez segundos sin ISO. El diagnóstico detectó XInput 0 en reposo, sin acciones físicas verificadas. La conducción en la prueba es por guion.

Siguiente paso ./tools/Test-PalCareer.ps1 -Route Challenge -Step, reintentar y ajustar la primera curva. Comprobar salida al selector, Carreras y guardado. Para probar con el mando real iniciar el EXE normal y revisar PAL-Logs/prueba-visual.log. Pendiente completar modos, motos, circuitos e idiomas, gráficos y 60 FPS.

## 26/12/2026 · Inicio de vuelta cronometrada en Tsukuba

./tools/Compare-PalDispatch.ps1 comparó el mismo binario y partida ES entre 150 y 1500. Menús y arranque, 100000 ms con TT_LEGACY_DISPATCH=1 (menu-es-6f687696), 79984 ms con índice de 118394 entradas estables (menu-es-ddefc15c), 28 muestras de pasos y 2 BMP idénticos. Mejora observada del 20,02 % en tiempo, una pareja de medidas. El grafo de carrera conserva su índice independiente para recompilar más rápido. Menú y pista tienen cargas distintas.

menu-es-e8364642 concluyó en 10000, escritura de 153344 bytes a GAMEDATA en 2514. ./tools/Test-PalCareer.ps1 -Route Tsukuba -Steer 18000 -From 3470 -Duration 145 -Step con Step-Pal hasta 4960 y -Stop (menu-es-3fb4ffb2-7d45-4788-b582-8bbe6628262c). Dos caídas y reposición original. Giro derecho con LX 11300, 21500 y 18200, corrección izquierda y aceleración. 49 km/h inclinado en 4550, 75 en 4790, 89 con reloj 0:00.964 en 4960. Incorporados 2a07b0, 2a0aa0 y 205778. No se midió el mando físico en esta sesión.

./dev.ps1 build, CTest 12/12. Tourist Trophy.exe SHA256 A5C7E04A3E6A759A4C9E7A0ADE7638245447FF77C564D8FEB3FFAEBB34AF2E8C, --boot-test en build/exe-test-6a625488-d1e2-4dd2-a0af-efcd419776cc con solo el binario e ISO externa, código 0. ./tools/Test-PalCareer.ps1 -Route Line -StaticOnly llegó a 4961 en coretest sin traducción dinámica, menu-es-6f38a034-e0ec-44d0-ab1d-3a0bf8ab269f. BMP idénticos en 3781,4100,4330,4550,4650,4790,4960. Campos 3500 a 4950 en 194266 ms, 7,46 campos/s sin ventana. Falta completar la vuelta, catálogo, modos, persistencia de licencias, mando físico en pista, gráficos y 60 FPS.

Próximo paso ./tools/Test-PalCareer.ps1 -Route Line -Step, reanudar en 4961 con Step-Pal para la primera frenada y curva. Revisar la lectura de la tarjeta al volver al garaje y medir mando físico manual. Capturas build/menu-es-3fb4ffb2-7d45-4788-b582-8bbe6628262c-step-4550.png y -step-4960.png.

## 26/12/2026 · Plata en N1 y Recorrido libre

Superada la parada VU1 de 2441. MSCAL 361 procesa ocho grupos con sus colores. La detección de ciclos DMA admite cadenas válidas por encima de 4096 etiquetas. Tras el ajuste FPU, con partida ES, acelerar desde 2250 y frenar en 3640 dejó la Yamaha corta. Frenando en 3685 se detuvo dentro de la zona en 27,919 s. Plata visible en build/menu-es-9af0b79d-f78d-4b30-8d98-bc496f17baa9-5230.png. Repetición menu-es-c0013b96 hasta 6301. Segunda prueba cargada en menu-es-02bb98f9, campo 5900. Persistencia de la medalla al reiniciar pendiente. Texto duplicado en resultado y trofeo oscuro. Perfiles de prueba creados para cinco idiomas, build/menus-card-five.log. No equivale a completar el juego.

Repetir con ./tools/Test-PalCareer.ps1 -Route N1 o -Route Tsukuba. Los guiones parten de copias privadas de build/PAL-test-first-save.ttmc. Referencia anterior por pasos menu-es-e8364642, Recorrido libre, 1710 con 507639381 pasos, garaje 2100, selector 2850, Yamaha a 72 km/h sobre hierba en 3670 y 84 en grava en 3780 tras pulsar derecha. La tarjeta de desarrollo cambió en esta sesión. Guardar la referencia inicial. Mando por guion, sin vuelta completa.

Con -Step, usar ./tools/Step-Pal.ps1 -Run menu-es-UUID -Field 3781 -Next 3850 -Taps '3781=4096:69:12000' o -Stop en la pausa actual. El último número es el eje LX de XInput. El reloj invitado queda quieto esperando órdenes. No contar las pausas al medir rendimiento.

## 26/12/2026 · Tarjeta, idiomas y Autoescuela

./tools/Test-ArcadeRoutes.ps1 -Extended -Courses 14,15,16 -Bikes 1,2,3. Antes del cambio FPU, 14/1 tt_20r60r ttya0004 caída, 15/2 tt_kashiwa ttya0014 grava a 29, 16/3 tt_highspeedring ttsu0016 a 189. Tras 2e4aa0 y 2e4a70, 16/3 coincidió en pasos y seis capturas. build/routes1416.log. CSV histórico 16 parejas cargadas, 15 circuitos. No certifica vueltas ni mando. Registro de LX en ventanas y pruebas sintéticas de stick y desconexión.

./tools/Test-PalMenus.ps1 sin tarjeta llegó al TopRoot de GB, FR, DE, IT y ES. Ver build/menus-five.log. Inglés 1499 muestra el aviso de tarjeta al entrar en TT. No se verificó completar ningún idioma. Analizados MCSERV y MCMAN en build/ghidra/MCService mediante tools/InspectMcService.java. Resultados locales build/mcserv-analysis.txt y mcman-analysis.txt. Puente de tarjeta por RPC parcial, contenedor propio en PAL-Saves/PAL-slot1.ttmc para arranque manual de escritorio. Las pruebas usan build/PAL-slot1.ttmc. No mezclar. Sin formateo ni borrado de tarjetas del usuario.

Con tarjeta de prueba vacía se ejecutó ./tools/Test-PalMenus.ps1 -Card -Languages es -Taps '800=8,820=4096,870=4,910=4096,1050=4096,1200=4096,1530=4096,1680=4096,1830=4096,1980=4096,2130=4096,2350=4096,2500=4096,2650=4096,2850=4096' -Shots 2130,2300,2450,2700,3100 -Limit 3101. Éxito al guardar en menu-es-4145472d a 2130. Se conservó build/PAL-test-first-save.ttmc. Corregido tamaño GetDir +16 tras fallo en 520ca8. Reinicio leyó 153344 bytes y 64 del garaje. Primera bienvenida TT menu-es-458e516d y repetición menu-es-91c55836 idénticas a 1499 antes de FPU. Watchdog anfitrión por campo para cargas largas, sin cambiar reloj invitado.

./tools/Test-PalMenus.ps1 -ResumeCard -Languages es -Taps '680=2,740=4096,1520=4096,1660=4096,1800=4096,1940=4096,2080=4096' -Shots 1499,1780,1920,2060,2300 -Limit 2301. Autoescuela Novato 1. Parada 4f9bec desde 1f18c8 a 605450272 transiciones. Revisado CORE con AnalyzePAL.ps1 y FUNCTIONS.db. MUL.S y DIV.S escalares con truncado, referencia local FPU.Roundmode=3. Alcanzado 2301 sin saltar rutinas, menu-es-7f6a767b. Cambian los pasos desde este ajuste. Revalidar rutas anteriores con -Repeat, no usar caché para atribuir rendimiento.

Prueba de conducción en Autoescuela con tarjeta de desarrollo existente. ./tools/Test-PalMenus.ps1 -ResumeCard -Languages es -Taps '680=2,740=4096,1520=4096,1660=4096,1800=4096,1940=4096,2080=4096,2250=4096:1390,3640=16384:360' -Shots 2300,2500,2700,3000,3300,3500,3600,3700,3800,3900,4000,4200 -Limit 4201. Parada VU1 en 2441, build/license-vu361.bin con TT_TRACE_LICENSE=1, NREG 3, 64 vértices y ocho grupos de ocho. Se amplió runStrip en graphics_bus.hpp.

## 26/12/2026 · Port PC y rutas 11–13

Tourist Trophy.exe enlaza pal_core y pal_raster en Windows x64. Abre ISO por arrastre, --iso, TT_DISC o nombre local, valida SHA-256 PAL, lee ISO9660 y descomprime el aviso y el flujo de CORE en memoria. Ensayo en build/pc-clean con solo el EXE y la ISO externa. Sin CMD, coretest ni caché de compilación en ejecución. --boot-test pasó. --check rechazó un archivo ajeno. Manual en PORT-PC.md. CTest 11/11, incluye mapeo de teclado sintético. Sigue siendo experimental.

./tools/Test-ArcadeRoutes.ps1 -Extended -Courses 11,12,13 -Bikes 11,12,13 y ./tools/Measure-ArcadeCoverage.ps1 | Export-Csv -LiteralPath build/arcade-coverage.csv -NoTypeInformation. Ver build/routes1113.log. Total del CSV 13 parejas en 12 circuitos. Laguna ttya0019 154 km/h fuera, Infineon ttya0010 46 y Valencia ttho0009 55 km/h. 6,88 / 6,98 / 6,99 flips/s de carrera sin ventana. Laguna e Infineon repitieron pasos y seis capturas idénticas tras 210e30,2e3da8 y 22bf30,257ec8,1ad000 respectivamente. Valencia sin bloques nuevos.

Prueba adicional desde carpeta limpia fuera del CSV. Variables TT_TEST_COURSE_STEPS=0, TT_TEST_BIKE_STEPS=11, TT_TEST_FLIPS=3766, TT_TEST_THROTTLE=1, TT_TEST_BRAKE=1, TT_TEST_STEER=16000, TT_TEST_STEER_AT=2796, TT_FIELD_PREFIX=cross-0-11, TT_FIELD_LIST=2575,3229,3320,3520,3595,3660,3765. Ejecutar Tourist Trophy.exe --route-test "ruta absoluta ISO". Primer intento interrumpido en 283868 desde 283a28 con falso éxito, ver build/cross-before-283868.log. Confirmado inicio por FUNCTIONS.db de Ghidra (283868–28391f). Incorporado a core_race.txt y corregido fallo silencioso en TT_DESKTOP. Repetición alcanzó 3766 sin fallo. Ver build/pc-clean/PAL-Logs/cross-0-11.csv y desktop-boot.log. Tsukuba ttya0019 frenó de 121 a 64, acabó a 57 km/h. 7,89 flips/s entre 3050 y 3750. Guion, no vuelta manual.

Escritorio interactivo con Tourist Trophy.exe --ruta 0 0. Ventana respondió y cerró con 0. PAL-Logs/prueba-visual.log muestra XInput slot 0 directions 0 flip 1940, último control de tiempo 2000. Aislado 1167 en todos los puertos, escritorio 60 muestras de puerto 0 en reposo. No prueba giro físico. Bloqueo de validación manual por falta de pulsaciones observadas. Próximo paso, registrar aceleración, freno, dirección y vuelta manual, ampliar cruces y recompilar cualquier PC nuevo. Pendientes gráficos y 60 FPS reales sin modificar la simulación. Sin publicación.

## Última comprobación vigente · Suzuka 8/8 a 10/10

Completado ./tools/Test-ArcadeRoutes.ps1 -Extended -Courses 8,9,10 -Bikes 8,9,10 y repetido el mismo comando tras incorporar 210390. Ver build/routes810.log y build/recheck810.log. Se reutilizaron 8 y 10. En 9 coincidieron los pasos de carrera y las seis capturas. 10/10 CTest. El lote acabó y no hay prueba pendiente en segundo plano.

Siguiente lote tras comprobar Get-Process coretest -ErrorAction Ignore

    ./tools/Test-ArcadeRoutes.ps1 -Extended -Courses 11,12,13 -Bikes 11,12,13
    ./tools/Measure-ArcadeCoverage.ps1 | Export-Csv -LiteralPath build/arcade-coverage.csv -NoTypeInformation

Comprobar IDs por si el menú vuelve al inicio. Probar también combinaciones cruzadas. Para revisar el giro usar BMP 2770, 2835 y 2940 más 45*c + 75*b. Pendientes XInput al salir del guion de menús, frenada y vuelta controlada. Las rutas de Suzuka acaban fuera del asfalto. Rendimiento sin ventana 5,75 a 8,17 flips/s. No inferir 60 FPS ni cobertura total.

## Acceso por ruta

Consultar build/routes810.log y comprobar Get-Process coretest -ErrorAction Ignore antes de ejecutar nada. 8/8 completada en build/route-8-8-f06658f4-a4d6-48bc-accf-7c19c39c2d38.log. Las pruebas 9/9 y 10/10 usan el motor recompilado con el nuevo acceso opcional. Para listar sin jugar usar ./tools/Start-ArcadeRoute.ps1 -ListOnly. Verificar físicamente la transición a XInput de PROBAR-RUTA.cmd. La matriz sin ventana solo comprueba el guion.

## Prioridad de conducción y cobertura

Última traza 7/7 completada, tt_oval con ttya0013 hasta 3781. El informe se genera con ./tools/Measure-ArcadeCoverage.ps1 y registra evidencia de entradas y pantalla visible. Para avanzar comprobar primero Get-Process coretest y ejecutar

    ./tools/Test-ArcadeRoutes.ps1 -Extended -Courses 8,9,10 -Bikes 8,9,10

Mantener los tiempos originales. Inspeccionar las imágenes de antes y después del giro. En los circuitos lentos la ejecución completa llegó a tardar varios minutos. La tabla de rutas no acredita vueltas ni compara calidad con el original.

Últimos cruces route-4-2-9b383992-f79c-4b07-b400-0f427fb811a6 y route-2-4-bee144ed-33a3-40d4-b4c0-d37d2de3755d completados, ambas con respuesta al giro y sin nuevas PC. Comprobar Get-Process coretest y continuar por los índices 7 y siguientes. Los números son pulsaciones en el selector, no identificadores fijos. El núcleo build/coretest.exe ya incorpora 238c60 y 210388. Los tres trazados de Motegi se han visto con entradas simuladas, no certificar compatibilidad universal.

Última referencia de East 5/5, route-5-5-2af252ee-e81b-4e57-acdc-23c5e107674a. Pasó sin PC nuevas y el guion Extended la reutiliza. Al comparar dos ejecuciones, Measure-Flip sobre 2800 a 3500 y huellas de BMP en 2350, 3190, 3295, 3370, 3435 y 3540.

    ./tools/Test-ArcadeRoutes.ps1 -Extended -Courses 5,6 -Bikes 5,6

Extended añade capturas hasta el flip de guion 2940 y sitúa el giro en 2796. Confirmar con imagen y log que los pasos han cambiado de circuito y modelo, especialmente al cambiar de categoría. El script reutiliza las pruebas terminadas sin compilación local con las mismas entradas y capturas. No contabilizar como validada una pareja por alcanzar el límite.

**Motegi 4/4 resuelto en la prueba de 3421 flips** con el comando siguiente, traza d62cc39d-f71b-4fb7-8006-2aa909c52ab7. Capturas 3070, 3250, 3315 y 3420. Dirección simulada a la izquierda en la curva a derechas, termina en grava. TT_TRACE_DOWNLOAD=1 para comprobar las lecturas GS. No usar la antigua traza negra como referencia jugable. PROBAR-MOTEGI.cmd selecciona por menú y entrega el control antes del inicio. Validación física pendiente.

    ./tools/Test-Tsukuba.ps1 -Flips 2941 -CourseSteps 4 -BikeSteps 4 -ExpectedCourse tt_motegi_west -ExpectedBike ttsu0009 -Throttle -SteerAt 2796 -Steer -16000 -Screenshots 2590,2695,2770,2835,2940

Para Motegi el desplazamiento del guion es 480. Verificar imágenes reales y registro de entradas nuevas en src/recompiler/core_race.txt. Si se añaden con LocalStep, recompilar con el juego cerrado y repetir. Las trazas anteriores se detuvieron primero en 4cf5c8 y después en DMA en 3000.

    ./tools/Test-ArcadeRoutes.ps1 -Courses 3,4 -Bikes 3,4

Por defecto empareja posiciones y reutiliza trazas con 5 capturas e inputs coincidentes sin PC pendientes. -Repeat fuerza ejecución. -CrossProduct recorre las combinaciones. Un CSV de traza registra recursos e inputs, no demuestra giro por sí solo. Buscar las capturas de 2495, 2535 y 2590 más el desplazamiento. Suzuki ttsu0016, tt_fisco_old, giro derecho comprobado con mando simulado.

    ./tools/Read-Route.ps1 build/tsukuba-e6885469-f55d-4f25-9151-c67f6641b715.log
    ./tools/Test-Tsukuba.ps1 -CourseSteps 2 -BikeSteps 2 -Flips 2551 -Throttle -Brake -ExpectedCourse tt_fisco -ExpectedBike ttya0014 -Screenshots 1750,2400,2480,2550

La primera traza se llama tsukuba por el guion antiguo, corresponde a Fisco. Los números de captura en el comando son del guion, a los archivos se añaden 45 flips por paso de circuito y 75 por paso de moto. No compilar con coretest en marcha. El lanzador manual no utiliza el guion. Separar selección, carga, respuesta de la moto y vuelta completa en el registro.

## Prototipo de triángulos

    $env:TT_GPU='1'
    $env:TT_GPU_ROADS='1'
    ./build/frame_replay.exe build/fuji-gas.bin build/roadtest.bmp 9

460 triángulos GPU, coincidencia RGB y VRAM. Para la referencia quitar TT_GPU_ROADS. TT_VERIFY_ROADS=1 compara lote a lote y conserva la salida de CPU, solo para diagnóstico. No usarlo para medir. La prueba GPU de triángulos retrocede de 82,53 a 96,96 ms. Mantenerla opcional. Medir bytes y esperas por lote, agrupar accesos y mantener páginas residentes con invalidación cuando lea o escriba CPU. En paralelo de planificación, priorizar rutas de conducción que bloqueen el uso real, con matriz de motos y circuitos y registro de PC pendientes. No extrapolar los replays a FPS en pista.

## Direct3D 11 en RTX 3060

Última traza tras fusionar campos, build/tsukuba-a1138bde-215b-4e2b-a338-cc684bd1034f-times.log, 10,44 FPS. Repetir con TT_GPU=1 y ./tools/Test-Tsukuba.ps1 -Flips 2551 -CircuitBaseline build/tsukuba-90e93b94-52bb-4845-b416-f963b7745aae-times.log. Verificar TT_REQUIRE_GPU=1 con frame_replay.exe sobre tsu-d3d11.bin y fuji-d3d11.bin. Siguiente paso, medir el paquete 7 y separar transformación VU de rasterización antes de trasladar geometría.

Ya existe el prototipo en src/gs_compute.cpp y src/triangle.cpp. No repetir el arranque desde cero. El lote completo se ejecuta en GPU con TT_GPU=1 y se devuelve a memoria de CPU antes del siguiente consumidor. Solo dentro de VIF1, sin TT_DRAW_PROFILE. TT_GPU_PROFILE=1 registra tiempo total por envío con las transferencias. PROBAR-GPU.cmd es la prueba manual. Antes de compilar, comprobar Get-Process coretest.

    ./tools/Test-Gpu.ps1 -Runs 4
    $env:TT_GPU='1'
    ./tools/Test-Tsukuba.ps1 -Flips 2501 -Fuji -Throttle -Brake -CircuitBaseline build/fuji-183da066-cf7e-4223-80ea-e64dc7ccc204-times.log

Primera carrera GPU build/fuji-8c2f522a-7ee8-4483-999b-af32f064f4ca-times.log, 11,57 FPS antes de fusionar campos. Próximo cuello de botella, triángulos texturados y lecturas CPU de VRAM. El cronómetro inclusivo de VIF se corrigió tras las primeras carreras GPU para incluir el drenaje de PacketBands. Mantener comparación con RGB y VRAM completos y pasos, no extrapolar FPS de frame_replay.

## Prioridad de PC a 60 FPS

Último cambio integrado, mezclador del selector en src/selector_audio.hpp y tests/flow.hpp. Get-Process coretest antes de ./dev.ps1 build, luego ctest --test-dir build --output-on-failure. Pasan 10/10 incluido selector_mixer. Pendiente comprobar eventos y latencia reales en menú. El resto del sonido requiere seguir los bancos y comandos originales.

Siguiente paso gráfico, prototipo de cómputo Direct3D para un lote GS en frame_replay con comparación RGB y VRAM contra CPU. Medir también sincronización y transferencias antes de activarlo. Equipo local RTX 3060. Mantener el camino CPU como referencia. El objetivo es 16,67 ms por imagen nueva. VIF solo ya supera ese presupuesto y también hay trabajo fuera de VIF. Medir CORE en paralelo al análisis gráfico. Separar el reloj de simulación de la frecuencia de dibujo. En modo interactivo pal_window.hpp desactiva la mezcla del presentador y aplica cadencia PAL. No quitar el límite para acelerar el tiempo de juego.

## Rendimiento del GS

Tsukuba sin gas comprobado hasta 2551, 10,09 FPS en 2200–2550. Ocho pasos coincidentes, RGB y VRAM idénticos a tsu-coast.bin en 2550. Nueva traza build/tsukuba-90e93b94-52bb-4845-b416-f963b7745aae-times.log. En los últimos 50 flips VIF consume 3254 ms, de ellos 1984 ms en triángulos. No sumar los contadores inclusivos.

    ./tools/Test-Tsukuba.ps1 -Flips 2551 -CircuitBaseline build/tsukuba-5ea92b3c-4a74-47d7-bebf-ed6a5314c87d-times.log

Compilación en build/coretest.exe, lanzador manual Tourist Trophy.exe. Fuji verificado a 11,14 FPS con guion y sin ventana. CTest 9/9. build/compact.bmp-check.png y build/fuji-compact.bin en 2480. Repetir con TT_RECORD_FRAME=2480 y TT_FRAME_PATH distinto. Antes de compilar comprobar Get-Process coretest.

    ./tools/Test-Tsukuba.ps1 -Flips 2501 -Fuji -Throttle -Brake -CircuitBaseline build/fuji-183da066-cf7e-4223-80ea-e64dc7ccc204-times.log
    ./tools/fliptrace/Measure-Flip.ps1 build/fuji-183da066-cf7e-4223-80ea-e64dc7ccc204-times.log 2200 2500 -Baseline build/fuji-d126e811-34a8-472e-a167-a007e0871dc0-times.log

Pendiente reducir los 89,79 ms a 40 ms. Perfilar por separado el coste de VU1 y el rasterizado del paquete 7 de fuji-gas.bin con TT_REPLAY_TIMINGS=1. Comparar siempre los cinco replays y la traza de simulación. No confundir la media de cada intervalo con el peor fotograma individual.

Primera referencia optimizada, 9,82 FPS en Fuji. Comando de comparación

    ./tools/fliptrace/Measure-Flip.ps1 build/fuji-74a9fdd2-0376-4ee8-b722-59285164816d-times.log 2200 2500 -Baseline build/fuji-d126e811-34a8-472e-a167-a007e0871dc0-times.log

Captura build/fuji-rect.bin, fotograma 2480. Usar build/frame_replay.exe con las referencias previas a los cambios para comprobar también la profundidad. El tiempo de replay incluye lectura de paquetes, no es una medición de FPS en carrera.

## Sesión física

Último binario integrado con especialización de estados GS. Fuji 7,77 FPS sin ventana, 300 flips en 38,609 s. CTest 9/9. Captura build/final-brake.bmp-check.png y datos build/fuji-pad-final.bin. Comando comprobado para comparar las dos pruebas de frenada

    ./tools/fliptrace/Measure-Flip.ps1 build/fuji-d126e811-34a8-472e-a167-a007e0871dc0-times.log 2200 2500 -Baseline build/fuji-ed8f5282-6050-4e0c-9887-49ee3bbe6519-times.log

Para el próximo cambio, usar la traza d126e811 como referencia. El tramo de 2400 a 2450 consume 4924 ms en VIF de 6266 ms totales. El presupuesto total es 2000 ms. Medir aparte el coste de las copias con UV fija y las barreras de las bandas. No usar la tasa de presentación como FPS de simulación. El selector de motos sigue oscuro en build/live-controller.png.

La traza de la ventana real se guardó en build/live-physical-301300.log. Con 389b08 y 301300 ya traducidas, la prueba simulada alcanzó el límite 2501 en Fuji. Para comparar, usar la referencia de frenada y verificar igualdad de pasos tras 2200 por separado.

    ./tools/Test-Tsukuba.ps1 -Flips 2501 -Fuji -Throttle -Brake -Baseline build/fuji-ed8f5282-6050-4e0c-9887-49ee3bbe6519-times.log
    ./build/frame_replay.exe build/fuji-pad-brake.bin build/brake-check.bmp

El EXE abre el juego desde el inicio. La selección automática es optativa en los CMD específicos. El mando XInput 0 navegó hasta Fuji con Yamaha en la ventana real. El programa encontró 301300 después de recibir X en 3556. Antes de abrir otra sesión conservar build/prueba-visual.log si se necesita la traza. Integrados 389b08 y 301300. Para reproducir la combinación simulada, usar en pwsh 7 tras verificar que no hay coretest activo

    ./tools/Test-Tsukuba.ps1 -Flips 2501 -Fuji -Throttle -Brake

El guion pulsa X desde 2404 hasta 2495 y mantiene A antes y después. Los tiempos absolutos difieren de la sesión física. No mezclar estos datos con las referencias sin frenada. Ver build/pad-brake-result.log.

## Última prueba de rendimiento

    Get-Process coretest -ErrorAction Ignore
    ./dev.ps1 build
    ./tools/Test-Tsukuba.ps1 -Flips 2300 -Baseline build/tsukuba-ec5287a7-bab0-47f0-a7fd-010ffbcbc43d-times.log
    ./tools/fliptrace/Measure-Flip.ps1 build/tsukuba-ec5287a7-bab0-47f0-a7fd-010ffbcbc43d-times.log 2200 2300 -Baseline build/tsukuba-5ea92b3c-4a74-47d7-bebf-ed6a5314c87d-times.log

Resultado de 6,83 FPS en 100 flips. Capturas build/bands.png y build/fast.png. El ejecutable de raíz Tourist Trophy.exe usa PROBAR-ARCADE.cmd. Mantenerlo junto al proyecto. --check valida archivos. Las cinco capturas siguen idénticas. TT_DRAW_PROFILE y TT_SERIAL_GS desactivan las bandas. Con bandas, el contador tri mide preparación y el trabajo diferido está dentro de VIF. En 2200 VIF consume 6069 ms por 50 flips frente a 2000 ms disponibles para todo. Perfilar de nuevo con TT_REPLAY_TIMINGS, priorizar el muestreo indexado y la interpolación de Z. No extender el lote de escena directamente a los pases de posprocesado, empeoró los tiempos. Falta validar sesión física y estabilidad en los demás circuitos.

**Último avance verificable.** Tras recompilar, las dos rutas llegaron a 2551 sin Local step. Tsukuba sin gas dio 60 km/h en 5,040 s y 6,47 flips/s entre 2200 y 2550. La prueba anterior con gas dio 110 km/h al mismo tiempo de juego. Fuji con gas dio 113 km/h en 3,700 s y 6,98 flips/s. CTest 9/9. Las capturas son de replay local con coincidencia de RGB y VRAM. La entrada es simulada. PROBAR-FUJI.cmd usa --auto-fuji para entregar el control a XInput en 1940, sin cambiar el diagnóstico --fuji.

    ./tools/Test-Tsukuba.ps1 -Flips 2551 -Baseline build/tsukuba-5ea92b3c-4a74-47d7-bebf-ed6a5314c87d-times.log
    ./tools/Test-Tsukuba.ps1 -Fuji -Throttle -Flips 2551 -Baseline build/fuji-70042a53-1f97-48d9-8cb7-5b32a3db956d-times.log
    ./build/frame_replay.exe build/tsu-coast.bin build/check-libre.bmp
    ./build/frame_replay.exe build/fuji-gas.bin build/check-gas-fuji.bmp

**Bloqueo y próximo paso.** No hay un PC pendiente en estos tramos. El límite es el rasterizador CPU. En Tsukuba, de 2200 a 2250 se midieron 5577 ms de triángulos dentro de 6774 ms de VIF, sobre 8000 ms totales. Perfilar 3c con PSMT4 y el paquete 85 de 2250 (8960 triángulos). Mantener orden de lectura y escritura si textura y destino comparten páginas. Comparar las cinco capturas en modo normal y TT_SERIAL_GS antes de repetir una carrera. Probar dirección y frenada, otras cilindradas, más pistas y mando físico. Pendientes el aliasing de cables y carteles, la fidelidad del filtrado, la cobertura de carreras y 25 FPS.

Antes de compilar, comprueba que no hay coretest activo. Las pruebas siguientes usan PowerShell 7 desde la raíz y entrada DS2U_D simulada. Los binarios y las capturas se quedan en build.

    Get-Process coretest -ErrorAction Ignore
    ./dev.ps1 capture
    ./tools/Test-Tsukuba.ps1 -Flips 2251 -Fuji
    ./tools/Test-Tsukuba.ps1 -Flips 2551 -Throttle

Para registrar otro flip N, define TT_RECORD_FRAME=N y TT_FRAME_PATH con un nombre .bin nuevo antes de Test-Tsukuba, con al menos N+1 flips. Para perfilar el trabajo de GS sin arrancar CORE, usa TT_REPLAY_TIMINGS=1 y el ejecutable de replay. Los campos del .times son paquete, microsegundos, triángulos y bytes. TT_REPLAY_PAGE=240 genera PPM por etapa y altera los tiempos. TT_TRACE_EE_FIELD=2250 escribe en build/ee-field-local.bin filas de 64 palabras de 32 bits con PC, GPR 1..31 bajos y FP 0..31. No activar en medidas.

    ./build/frame_replay.exe build/tsu2250-33b6c98e-e4e6-4fdc-960a-6cc7a6ea977c.bin build/check-tsu.bmp
    ./build/frame_replay.exe build/fuji-hh.bin build/check-fuji.bmp
    ./build/frame_replay.exe build/tsu-throttle.bin build/check-gas.bmp

La corrección de COP1 en 282c40 recuperó la pista. Honda FTR y Tsukuba alcanzaron 2251, Yamaha TW225E y Fuji Speedway 2005 también. El rechazo inicial de la comparación contra la traza anterior en 2000 fue correcto porque ha cambiado la simulación. Para comparar rendimiento usa -Baseline solo con la misma ruta, entradas y bloques. El guion ya mide aparte desde 2200. Los PPM de los paquetes 7 y 9 distinguen el cielo de los cables entre torres. Evitar ocultar geometría.

El guion con acelerador desde 2150 llegó a 2551 en build/tsu-throttle.log. Se registraron nueve Local step adicionales en core_menu.txt. En build/tsu-gas-2550.png se ven 110 km/h y 5,040 s. Las tres reproducciones con las optimizaciones GS dieron rgb_equal 1 y vram_equal 1. Para el mando físico, PROBAR-TSUKUBA.cmd entrega el control en 1940 y PROBAR-ARCADE.cmd en 1400. PROBAR-CONDUCCION.cmd es un diagnóstico antiguo limitado a 2110.

## Historial del menú principal

**Menú principal PAL · última verificación** — PROBAR-MENU.cmd interactivo alcanzó 1300 y cerró normalmente. 300 flips en 12 s de 1000 a 1300, seis intervalos a 25 FPS, presentación interpolada a ~60 Hz. Ver build/menu-live-fixed.log. El fondo avanza una imagen por dos flips en este tramo. No se verificó velocidad de reproducción de un bucle completo, mando físico ni equivalencia total PS2. Con guion y capturas hasta 1200, abajo en 1150 y arriba en 1175, 24,66 FPS entre 1000 y 1200. Ver build/menu-trace-fixed.log, build/fix-1149.png y build/fix-1174.png.

**Líneas resueltas en las muestras** — SETIQ leía desde el comienzo de la FIFO en vez de ipuBit=96, introduciendo la cabecera MPEG en la matriz inter. Ahora consume desde el bit correcto. Referencia independiente de start_game.pss con FFmpeg local, 129 imágenes de luminancia alineadas antes de CSC, error medio absoluto 0,0165/255, máximo 3. La caché HD conserva los texeles filtrados y aplica tinte y opacidad en cada dibujo. BMP 1149 y 1174 idénticos antes y después de optimizar. Pasan pal_video, graphics_dma e ipu_setup.

**Historial del selector de motos** — Corregida lectura posterior de superficies PSMCT24, paleta PSMT8 de TEX2 para PSMT4 y fase vertical. Guion TT_BIKE_SWEEP=1 hasta 2485 mostró 12 modelos de calle, no todo el catálogo. Se anuló el recorrido ampliado al cambiar la prioridad. Persisten materiales oscuros. El recorte 4b8/5fc experimental previo permanece fuera del port.

Antes de compilar comprobar Get-Process coretest. CMake local TT_FAST_TRACE y TT_OPT_MENU activos. Prueba interactiva .\PROBAR-MENU.cmd. Para repetir capturas desde PowerShell nuevo sin TT_BIKE_SWEEP ni TT_AUTO_MENU:

    $env:TT_CAPTURE_PAL='1'
    $env:TT_TRACE_WINDOW='1'
    $env:TT_TEST_FLIPS='1200'
    $env:TT_LOCAL_STEPS='180'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TIMINGS='1'
    $env:TT_PRESENT='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd
    rg 'CORE capture limit|fault |Test pad 1150 |Test pad 1175 ' build/trace.log

    pwsh -NoProfile -File tools/CompararVideoMenu.ps1

Usar build/menu-y.raw ya generado con FFmpeg (extractplanes=y, 150 imágenes de 640×512). La referencia solo interviene en la prueba. No distribuir. Para medir sin captura usar .\PROBAR-MENU.cmd con entorno limpio. Próximo paso si se amplía el objetivo: verificar bucle y tiempo del vídeo respecto a campos PAL, sin acelerar simulación. No hay fallo de ejecución observado hasta 1300.

# Historial · rendimiento PAL

**Prioridad anterior** — Antes de conducción, 25 FPS reales y gráficos correctos. Enviar capturas al avanzar. Entregar lanzador cuando sea jugable. Última prueba con ventana y guion terminó en 2110, antes de Inicio. De 1650 a 2100 pasó de 6,89 a 11,89 FPS (84,10 ms). Parrilla 2000–2100 a 10,11. Comparados los pasos cada 50 y seis BMP idénticos a build/fps-base. La geometría sigue deformada. graphics_dma pasó. La prueba de recorte 4b8/5fc produjo fondo negro, retirada y guardada en build/clip-trial.cpp y build/clip-trial-test.cpp. No usar sus FPS. Pendientes audio de carrera, física y mando en pista.

**Avance posterior a Inicio** — VU1 7AA superado. Captura build/tt-2156.png. Último fallo en 4d3c30 paso 494370156, PRIM 15e TEX0 7fc0629b28000, formato 27 (PSMT8H), sin implementar. No se repitió esta rama desde el cambio de prioridad. DMA PATH3 aún completa al encolar. El despacho MSCALF comprueba pending global.

Comprobar Get-Process coretest antes de compilar. La caché CMake actual usa TT_FAST_TRACE=ON y TT_OPT_MENU=ON. Para reproducir la medición local:

    $env:TT_DRAW_PROFILE='1'
    $env:TT_CAPTURE_PAL='1'
    $env:TT_TRACE_WINDOW='1'
    $env:TT_TEST_FLIPS='2110'
    $env:TT_LOCAL_STEPS='180'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TIMINGS='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd
    pwsh -NoProfile -File tools/MedirSelector.ps1

Siguiente paso: aislar y comparar la matriz VF28–31 y los vértices antes de proyectar en 0x460 con la referencia local. Revisar Z y CLIP antes de volver a activar recorte. Para rendimiento, analizar en build/draw-profile.log las pasadas 15e con máscara completa y 7c con PSMT4 en 2100. TT_SERIAL_GS=1 desactiva paralelismo de filas. build/gs-times.log incluye VIF con dibujo, no sumar ambos. Los tiempos se miden por flips, sin contar imágenes interpoladas. No sobrescribir build/fps-base.

# Historial · VU1 7AA

**Última ejecución · 2155** — Implementados PSMCT24, cola MSKPATH3 y despacho MSCALF. graphics_dma pasó. Guion detenido en 4d3e80, paso 494094138, MSCALF 0x7AA ITOP 0x2DF TOP 0. Recuperar microprograma VU1 cargado por MPG y traducirlo. Sin conducción ni FPS de pista verificados. DMA finaliza al encolar PATH3 y MSCALF comprueba pending global.

Traza build/race-7aa.log y datos build/vu-7aa.log. Comprobar Get-Process coretest antes de compilar.

    $env:TT_TEST_FLIPS='2350'
    $env:TT_LOCAL_STEPS='180'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TIMINGS='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd
    rg 'fault |untranslated PC|CORE capture limit|CORE thread .*fields|Test pad 212[04]' build/trace.log | Select-Object -Last 8

# Tourist Trophy PAL · Relevo local

## Relevo anterior · tras Inicio, fotograma 2155

Leer AGENTS.md y PROGRESS.md. Última traza preservada en build/race-2155-gs24.log. Se superó el bloqueo MMI de 4c1a44 dentro de FUN_004c19d0. La traza añadió 1ae1e8, 1b50d8 y 1bbfc8 al manifiesto. El fallo actual en el hilo 4, PC 4d3e80, paso 494094138, es «GS upload format 1 size 16x16 bytes 768». GS pending 0x300, BITBLTBUF 0x1013ee000000000, TRXPOS 0, TRXREG 0x1000000010, TRXDIR 0.

    $env:TT_TEST_FLIPS='2350'
    $env:TT_LOCAL_STEPS='180'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TIMINGS='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd
    rg 'fault |untranslated PC|CORE capture limit|CORE thread .*fields|Test pad 212[04]' build/trace.log | Select-Object -Last 8

Ejecutar en una sesión nueva sin TT_TRACE_WINDOW, TT_VU_TRACE ni TT_TEST_ALTERNATE. Primero añadir prueba en tests/graphics.cpp y resolver fmt 1 en src/triangle.cpp respetando el cuarto byte y el orden de VRAM. Diferenciarlo de la copia PSMZ24 ya implementada. Para inspección visual activar TT_TRACE_WINDOW y TT_CAPTURE_PAL. PROBAR-CONDUCCION.cmd termina voluntariamente en 2110, antes de pulsar Inicio. No repetir los análisis previos.

## Historial anterior · hasta 2110

Primero comprobar Get-Process coretest y las últimas trazas. No duplicar una prueba ni recompilar sobre una sesión abierta. Mantener todos los cambios locales, sin distribuir nada.

Verificado en ventana con .\REANUDAR-TT.cmd y TT_TRACE_WINDOW=1, TT_CAPTURE_PAL=1 más las variables de la prueba rápida. Se leyó «Circuito de Tsukuba», «HONDA FTR ’05» y equipo Arai / Kushitani. Captura build/pal-tsukuba-loading.bmp. Es carga. No se verificó la conducción.

* Superado 4d60c0 (VCALLMS 92, reducción angular). PBGM op 2 envía evento 7 según PDISTR.IRX e04. En flip 2009 se solicitó quick-arcade/ES/ArcadeRoot.gpb y en 2010 tt_quick1.adm y .ads. Superado 4c3e60 con VCLIPw. Se alcanzó flip 2011 y el material 2df en 3bb. Ver build/vu-2df-local.log. Se añadió escala de color y opacidad de capa y se corrigió la conversión duplicada de prep 6. Repetir pruebas tras los cambios. Leer también "stopped at" y "Module RPC" si no hay fault. REANUDAR puede devolver éxito aun deteniéndose antes del límite.

Últimos avances de carrera

* DIV.S superada. Solicitudes de gt4race2.ins, sombras, LOD del piloto y tt/ES/display.gpb. Se implementaron VOPMULA y VOPMSUB en 4bbde8 y CVT.W.S saturada en 465d5c. Revisar más adelante el origen del ángulo extremo en F12. Ver build/race-cross-local.log y build/race-cvt-local.log.
* Ya se supera el flip 1997. Se añadieron superficies PSMCT24 y PSMCT16 locales, Z24, borrado de alfa, prueba de alfa de destino y conversión VU1 XITOP 10h con posiciones enteras y ST/4096. En 2000 el paquete 361 tenía q196.w=1 y q199.w=0. DIV toma VF03.w en paralelo a MINI hacia VF06 (3de), también en 4fd antes de 4fe. Corregido el divisor en ambos caminos. Ver build/race-divw-local.log. No confundir solicitudes de recursos con modelos o audio validados.

Prueba rápida sin ventana desde PowerShell, con un único coretest y sin TT_VU_TRACE, TT_TRACE_WINDOW ni TT_TEST_ALTERNATE.

    $env:TT_TEST_FLIPS='2110'
    $env:TT_LOCAL_STEPS='150'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TIMINGS='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd
    Select-String -LiteralPath build/trace.log -Pattern 'fault |untranslated PC|capture limit|CORE lookup' | Select-Object -Last 10

* Tras FLUSHA se llegó a RACES/00000023000010D7. Se recompiló VRINIT en 4d630c y se añadió VRNEXT. La prueba siguiente solicitó tt_tsukuba, tt_tsukuba.ad, ttho0008 y ttya0004. Véase build/race-div-local.log. El flip 1997 falló en DIV.S de 282c3c, bloque 282c34. Se añadió eeDivide para exponentes extremos y ceros con signo. CTest 9/9, incluido barrido de 384 triángulos. La equivalencia completa de FPU y VU sigue pendiente.
* Ventana PAL a 1080p. En los flips 1600–1800 de la Honda el tiempo bajó de 33,078 a 25,641 s (6,05 a 7,80 FPS). El dibujado de triángulos aún domina. Se usa recorte por línea, prueba Z antes de textura, transferencias agrupadas y -march=native solo en triangle.cpp con TT_FAST_TRACE. Mantener el binario local.
* Manual .\PROBAR-ARCADE.cmd. build/prueba-visual.log sí registró cruceta, A y liberaciones con XInput 0 hasta 1831. El fallo 166df8 ya está incorporado.
* Automático .\PROBAR-CONDUCCION.cmd recompila y reproduce Tsukuba con Honda. A en 1840 confirma equipo. Captura build/pal-1920.bmp comprobada en ventana de 1920×1080 con Opciones conducción y Aceptar. A en 1930 y liberación en 1934. CORE pidió jp_race.kf y falló en flip 1996, PC 4d3e80, comando VIF1 13000000. Ver build/race-flusha-local.log. Implementada FLUSHA con GIF síncrono y comprobación de IMAGE pendiente.
* Medir con build/pal-timing.log y build/gs-times.log por grupos de 50. VIF incluye triángulos. La presentación interpolada y los pasos de la simulación tienen tiempos distintos. Evitar TT_VU_TRACE en mediciones porque escribe cada paquete VIF0 en disco.

## Historial de selectores
* .\PROBAR-ARCADE.cmd usa TT_AUTO_ARCADE en vivo hasta 1400 y después entrega el selector de circuito a XInput. No simula la elección de pista ni moto. .\PROBAR-AVANCE.cmd permite controlar desde el arranque.
* .\PROBAR-AVANCE.cmd --fuji terminó con rc 0, límite voluntario 1830. Capturas verificadas en la ventana 1920x1080 con entrada simulada por DBCMAN y DS2U_D. Derecha a 1390 cambia Tsukuba a Fuji Speedway 2005, A 1430, Menos de 250cc A 1570, derecha a 1620 cambia Honda a Yamaha TW225E '05, A 1660, Blue Metallic C A 1760, aparece Combinación de equipamiento 1. Guardados build/fuji-yamaha-1830.log y build/pal-fuji-yamaha-1830.bmp. DS2U_D 1705 informes.
* Sin TT_TEST_ALTERNATE, mismo recorrido con Tsukuba y Honda FTR '05, Tricolore, comprobado hasta equipamiento mediante .\REANUDAR-TT.cmd y build/pal-tsukuba-honda-1830.bmp. .\PROBAR-AVANCE.cmd --test usa ese guion. CTest 9/9. Las capturas son de diagnóstico, nunca se usan para dibujar.
* Límites: la vista previa 3D es oscura y defectuosa, va lenta. Hay aproximaciones en VU1, VU0, profundidad y vídeo. El audio sigue incompleto. No se ha comprobado una carrera con mando físico. No afirmar que funciona el catálogo entero.
* Paso ya completado en tests/flow.hpp, extender TT_PAD_SEQUENCE con A en 1840..1843 y liberación, en tests/probe.cpp capturar después. Subir TT_TEST_FLIPS a 2020, seguir solo el siguiente fallo tras equipamiento. Recompilar estáticamente si aparecen Local step. Mantener el código original sin saltos, ni launcher ni pulido hasta poder correr.

    $env:TT_LOCAL_STEPS='125'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TEST_FLIPS='1830'
    $env:TT_VU_TRACE='1'
    $env:TT_TRACE_WINDOW='1'
    $env:TT_CAPTURE_PAL='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd

TT_TEST_ALTERNATE=1 para Fuji y Yamaha. Omitir TT_TRACE_WINDOW y TT_CAPTURE_PAL para traza rápida sin ventana. Consultar build/trace.log y comprobar el límite incluso con exit 0. No confundir build/vu-packet.log antiguo con un fallo nuevo.

## Historial de Arcade 1 contra 1

Prueba manual nueva con .\PROBAR-ARCADE.cmd. TT_AUTO_ARCADE reproduce las pulsaciones normales sin guardar hasta el selector de circuito, a partir de 1400 usa XInput. Sin prueba física por ahora. .\PROBAR-AVANCE.cmd conserva el arranque manual. Dejar launcher y pulido para después.

    $env:TT_LOCAL_STEPS='125'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TEST_FLIPS='1830'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd

Para ver la ventana en esa misma traza, activar TT_CAPTURE_PAL y TT_TRACE_WINDOW a 1. No duplicar procesos. La ejecución hasta 1570 confirmó visualmente en 1429 Seleccionar circuito (Tsukuba), A en 1430 y Selección de moto por cilindrada (Menos de 250cc). El vídeo tiene artefactos. El guion añade A en 1570, 1660 y 1760. Recompilar tras Local step antes de probar en vivo. Cambios en VIF1 3bb/2c1 para la geometría del selector, abanicos de triángulos, VDEC, RSQRT.S y operaciones VU0. No se ha comprobado una carrera.

## Historial · 1290 · submenú Arcade original

Prioridad del usuario: partida jugable antes de launcher y pulido. Todo local. Comandos PowerShell verificados

    $env:TT_LOCAL_STEPS='60'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_TEST_FLIPS='1290'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd

Tras incorporar los bloques al ejecutable estático, con TT_LOCAL_STEPS desactivado y TT_CAPTURE_PAL, TT_TIMINGS, TT_PRESENT a 1, .\PROBAR-TT.cmd --test alcanzó 1290. .\PROBAR-AVANCE.cmd --test actualizado para reproducirlo. Sin argumento usa mando físico, pulsar START en Polyphony Digital. Capturas locales pal-1149, 1174, 1199 y last muestran Modo Arcade, abajo Modo Tourist Trophy, arriba Arcade, A abre iconos de Arcade en 1 contra 1. Entrada simulada 1150,1175,1200 durante 4 flips con liberación, DS2U_D 1165 informes. Sin prueba física nueva. 1920x1080 a 60 Hz de presentación, simulación PAL. Artefactos de vídeo y audio incompleto. CTest 9/9. Corregidos relleno GIF, CLUT, mezcla, texturas pequeñas y reanudación BDEC al recargar DMA. LocalStep usa PCH por traza (TT_NO_PCH=1 desactiva). Medición de compilación y enlace 370358.cpp 1705 ms frente a 374 ms tras preparar 1569 ms una vez.

Último límite voluntario 1290 sin fallo. Siguiente paso añadir A en 1300 y liberar 1304 en tests/flow.hpp, elevar TT_TEST_FLIPS, observar selección de moto/circuito y resolver primer fallo. No hay carrera verificada. Las notas siguientes son históricas.

## Historial · 946

PowerShell local, sin otra instancia activa

    $env:TT_TEST_FLIPS='1100'
    $env:TT_LOCAL_STEPS='20'
    $env:TT_PAD_SEQUENCE='1'
    $env:TT_COMPARE_IPU='1'
    .\REANUDAR-TT.cmd

Español, aceptar sin guardar, Iniciar y START en 910 por mando simulado. opening.pss reproduce parcialmente, sin audio de vídeo y con artefactos. Sin START sigue pendiente la recarga BDEC cerca de 938. Se supera IDEC en 943 con salida dividida entre DMA, alarma limitada al caso síncrono ya terminado, apertura de start_game.pss (13993984 bytes) y DeleteSema con retorno negativo provisional -1 a quienes esperaban. Se alcanzan 946 flips, hilo 4, fallo 0x4d40f8 RA 0x4d40a8, paquete gráfico línea 154. Revisar src/triangle.cpp, registrar stride, formato, w, h y tamaño real para comprobar relleno o transferencia parcial. Recompilar los nuevos bloques Local step. Verificar captura en ventana antes de afirmar que TopRoot es menú interactivo. Pendiente repetir pruebas, navegación, sonido y tiempos. PROBAR-AVANCE.cmd --test sigue limitado a 840. En manual pulsar START al ver Polyphony Digital.

## Objetivo vigente · menú principal original

El usuario ya autorizó salir del selector. Mantener C++20 x64, presentación HD 1920×1080 a 60 Hz y simulación PAL. A confirma, cruceta navega. Probar con .\PROBAR-AVANCE.cmd y Esc para salir. El argumento --test automatiza Español, aceptación sin guardar y Derecha + A en Iniciar, hasta 840, sin escritura en tarjeta. No duplicar procesos. Para continuar en PowerShell activar $env:TT_LOCAL_STEPS="100" y $env:TT_PAD_SEQUENCE="1" antes de .\REANUDAR-TT.cmd. TT_AUDIO_TEST debe estar desactivado salvo para repetir los 24 sonidos del selector. No publicar. A futuro ampliar el launcher local con gráficos y resolución al estilo de Tourist Trophy, cuando el port esté más avanzado.

Se han habilitado botones XInput, reutilización de búferes del presentador y actualización sin mezcla al pulsar. PDISTR.IRX MPG1 abre opening.pss, 220432384 bytes, 4 transferencias iniciales de 8 paquetes E0. La reproducción de vídeo es parcial. No confundir 840/855 con menú. Rigen las instrucciones de este apartado por encima del historial anterior.

## Historial del selector

Mantener el selector sin avanzar. Comprobar si .\PROBAR-TT.cmd sigue abierto antes de lanzar o enlazar. En PowerShell activar las variables de entorno TT_PRESENT, TT_AUDIO_TEST, TT_TIMINGS, TT_PAD_SEQUENCE, TT_CAPTURE_PAL y TT_TEST_DBC a 1 y TT_TEST_FLIPS a 710 para .\PROBAR-TT.cmd --test. En vivo basta .\PROBAR-TT.cmd, sin secuencia. Esc sale.

Verificado en ventana el fotograma 170 Sony Computer Entertainment Europe Presents y la web. El sprite usa las 448 líneas y la paleta PSMT8 de TEX2 con la sección de 16 colores indicada por TEX0. Desde el flip 127, src/pal_presenter.hpp presenta por GDI con interpolación temporal independiente, ~60 Hz en build/pal-present.log. CORE conserva 25 Hz en build/pal-timing.log. No se modificó física ni se probó carrera. Sonido del selector antes agotado tras 12 eventos. ENDX y ENVX de las voces de navegación actualizados en tests/flow.hpp según duración ADPCM con envolvente simplificada. Incorporado bloque 488ab8. En build/selector-sony-60-24.log hay 24 eventos con 1554 muestras, pico 4900 y waveOut 0 para 24 movimientos, CTest 8/8. No se ha comprobado la salida acústica. Próximo paso limitado al selector, revisar con el usuario si oye el sonido y si percibe estelas por interpolación. No continuar a otros menús.
## Límite vigente del usuario · solo selector de idioma

No avanzar ni confirmar idioma. El ejecutable interactivo .\PROBAR-TT.cmd usa XInput real, limitado a Arriba y Abajo, con Esc para salir. Comprobar si sigue abierto antes de recompilar. No duplicar. Para pruebas en PowerShell activar TT_PAD_SEQUENCE=1, TT_CAPTURE_PAL=1, TT_TIMINGS=1, TT_TEST_DBC=1 como variables de entorno y usar .\PROBAR-TT.cmd --test. Final en 520. La secuencia ahora solo baja cuatro veces y sube una. Sin ventana .\REANUDAR-TT.cmd. No publicar ni distribuir.

Salida 1920×1080 con 1440×1080 activos 4:3. src/selector_hd.hpp usa geometría y texturas GS del selector, filtra y compensa desfase de 8 subpíxeles en campos alternos. src/pal_hd.hpp interpola el arranque. HD comprobado en capturas 419,420,489. El único cambio RGB 419-420 corresponde al resaltado. 25 fps entre 400-500. XInput 0 conectado, DBCMAN y DS2U_D. Cinco sonidos originales del banco gt4sys en eventos PDISPU2, ADPCM, 1554 muestras estéreo por evento, pico 4900, waveOut devolvió 0. No es SPU2 completo. Ver build/selector-1080-verificado.log, build/pal-timing.log y build/prueba-visual.log. CTest 8/8 en 7,01 s. En vivo, mando físico XInput 0 Abajo 406 y soltar 408, Arriba 423 y soltar 427, ambos con evento de audio y waveOut 0. 25 fps de 550 a 800. Pendiente comprobar escucha en equipo del usuario y revisar cualquier defecto del selector. No asumir nitidez de texturas HD originales. Ignorar instrucciones antiguas de pasar al menú.

## Historial anterior al límite del selector

El usuario pidió optimizar antes de continuar. En PowerShell $env:TT_TIMINGS="1" y $env:TT_PAD_SEQUENCE="1" antes de .\REANUDAR-TT.cmd. Sin TT_TEST_FLIPS el límite de esta secuencia es 1000. Último resultado en build/trace.log tras seleccionar Iniciar y buscar opening.pss, flip 855, hilo 19, fault 0x4fdc54 RA 0x46e15c a0=8, tests/flow.hpp AddIntcHandler. Ya pasó 0x4fdcb4 DisableIntc. Siguiente paso: analizar registro y habilitación del canal 8 IPU y su handler para el vídeo sin omitir rutinas. No hay menú principal probado.

Prueba visual .\PROBAR-TT.cmd --test con TT_TIMINGS=1 TT_TEST_FLIPS=840 TT_PAD_SEQUENCE=1 TT_CAPTURE_PAL=1 TT_TEST_DBC=1. A en 620 acepta seguir sin guardar, Derecha en 800 mueve de Reintentar a Iniciar (captura 819), A en 820, liberación 824. Entrada simulada. Mando físico pendiente. El modo TT exige guardar. Texto aún pixelado. Quitar TT_TEST_FLIPS para seguir. Para traza y ventana juntas se añadió TT_TRACE_WINDOW=1 en --stream, pendiente validar combinación con TT_LOCAL_STEPS.

Pruebas Release 8/8 en 6,81 s frente a 73,77 s con igual número de transiciones a flip 400. Tabla directa en paths.cpp evita 14.105 comparaciones lineales de Clang -O0. Ventana 25 fps de 400 a 500 y de 600 a 750. De 500 a 550 tardó 2,907 s. Ver build/pal-timing.log. src/triangle.cpp aislado en pal_raster.lib permite recompilar y enlazar cambios de triángulos en 1,36 s. No editar .inc.

## Historial anterior

     
En PowerShell, $env:TT_PAD_SEQUENCE="1" y $env:TT_LOCAL_STEPS="150" antes de .\REANUDAR-TT.cmd. En este modo sí se incorporan destinos alcanzados. Recompilar si aparecen Local step antes de probar la ventana. No duplicar procesos.

Verificado en ventana con .\PROBAR-TT.cmd --test y TT_CAPTURE_PAL=1 mediante XInput simulado por DBCMAN y DS2U_D. English 420, Français 434, Español 489, A y Español dorado 505. CORE abre spanish_StrDB.sdb, ES y ConfirmDialog.gpb. Hay liberación entre pulsaciones. Pendientes mando físico y menú principal. A los 543 flips fallaba la carga GS formato 2 en 0x4d3e40. Añadido soporte parcial PSMCT16 y CLUT de 16 bits.

## Historial de arranque

Desde la raíz, en PowerShell, ejecuta `.\REANUDAR-TT.cmd`. Prepara VS x64, configura Ninja y Clang con TT_FAST_TRACE=ON, compila coretest y ejecuta tools/TraceCore.ps1 sin -Extend. No añade destinos. Con `--check` solo comprueba el entorno. Cierra antes cualquier ventana de PROBAR-TT.cmd para que Windows permita enlazar el ejecutable.

**Selector de idioma original visible** con .\PROBAR-TT.cmd --test, TT_CAPTURE_PAL=1 y TT_TEST_DBC=1. Fotograma 420 seleccionado English. Con TT_PAD_SEQUENCE=1 la primera pulsación de Abajo llega a 0x3dedd0 desde 0x38df88, 54.844.378 transiciones. Se está ampliando esa ruta. Consultar build/rounds-local.log, build/trace.log, build/extend.log y build/prueba-visual.log. No ejecutar dos series en paralelo. Sin TT_PAD_SEQUENCE, el diagnóstico termina intencionadamente en 420. El modo interactivo .\PROBAR-TT.cmd usa XInput real sin ese límite. El menú principal todavía no está verificado.

Si hay una ejecución posterior, usa la evidencia más reciente. Compara build/trace.log, build/prueba-visual.log y verificacion-local.log. Comprueba build/extend.log si falla la compilación, pues la traza podría ser antigua. El directorio local contiene cambios sin confirmar y archivos nuevos. No uses git reset, clean ni un clon para reemplazarlo. Mantén todo local hasta v1.0.

## Prueba de navegación en curso

En PowerShell x64 de VS, activar $env:TT_PAD_SEQUENCE="1" antes de pwsh -NoProfile -File tools/TraceCore.ps1 -Extend 10. Simula Abajo en 420, 435, 450 y 465, liberando entre pulsaciones, y A en 490. .\PROBAR-TT.cmd --test con TT_CAPTURE_PAL=1 permite comparar 420, 434, 489, 505 y pal-last en build. Comprobar fechas. No confundir las lecturas aisladas de 4e1518 con navegación. Se corrigieron vf29, VCALLMS b8/c9/f4, MTSAB, interrupciones repetidas VIF1, triángulos STQ y UV, cargas PSMT4 y PSMCT32. Precisión de VU y filtrado GS parciales.

## Qué está demostrado

- Port nativo C++20 Windows x64, recompilación estática desde la ISO PAL SCES_533.72 del usuario. Mantener el tiempo simulado, sin PCSX2, pantallas artificiales ni saltos de código.
- Fotograma 170 comprobado por GDI y captura local: Sony Computer Entertainment Europe Presents. La presentación duplica las líneas del modo PAL de 256 filas. Queda una franja tenue del aviso abajo. El 335 es negro. El 347 muestra el cursor original tenue en el centro, sin opciones tras LanguageRoot.gpb. Se corrigió vf29 en la matriz. 42 triángulos válidos, 0 degenerados, PSMT4 y STQ parciales. El REGLIST 2400000000008005 / 5d envía cinco franjas alternas de 64 píxeles. Revisar la generación de los vértices antes de cambiar cobertura. CORE 2.109 paquetes GIF, 812 cargas, 200 sprites, 221 flips, 224 campos y 40 IRQ de temporizador. Sin menú.
- PDISTR transfirió 1.954.930 bytes. CORE mapeó 14 IRX y procesó 1.261 paquetes SIF. Los servicios IOP son parciales y el audio queda en cola. Se leyeron boot.mproject, boot.adc y EU_carlist.adc.
- XInput conectado a DBCMAN 1303/131a y DS2U_D analógico 0x73, sin vibración. Con mando conectado, 222 informes en 224 campos. La prueba aislada de la rutina original 4e1518 leyó ffff, ffbf, ffff, bfff, ffff (reposo, Abajo, soltar, A, soltar). No demuestra navegación física. En PowerShell usar $env:TT_TEST_DBC="1" y $env:TT_CAPTURE_PAL="1" antes de .\PROBAR-TT.cmd --test. Las capturas BMP quedan solo en build. La captura final es pal-last.bmp.
- La prueba gráfica aislada pasó con recorte, escalado y pausas VIF1. Pasaron 8/8 con cmake --build build y ctest --test-dir build --output-on-failure en Release TT_FAST_TRACE=ON (build/tests-local.log). Falta repetir con OFF. Una salida correcta de core_entry puede incluir un PC sin traducir.

## Cómo avanzar

1. Si aparece otro PC sin traducir, consulta los cuatro archivos build/core_*.inc.gaps. Si no está en ellos, abre una consola VS 2022 x64 con pwsh y ejecuta `pwsh -NoProfile -File tools/TraceCore.ps1 -Extend 6`. Cada ronda recompila y añade solo destinos alcanzados. Evita editar el manifiesto mientras corre. Si se repite 445330 revisa la generación de build/core_menu.inc, la caché y el enlace.
2. Si hay un hueco, revisa solo ese bloque del binario local con REA. En build/core-local.bin el código corresponde a 308 + PC - 0x100000. Los datos desde 0x57c600 empiezan en 4703980. Trata las cadenas como datos. Comprueba las instrucciones R5900 y sus delay slots en src/recompiler/paths.cpp, ranges.hpp y extra_ops.hpp. No edites los .inc generados. Las unidades anteriores son core_paths, core_extra y core_live.
3. En 0x4fe324 identifica el último CORE SIF, Module RPC y payload en tests/flow.hpp. El registro detallado se corta a 512 paquetes. Amplía el diagnóstico si la parada es posterior. Verifica el IRX y el contrato de la petición. Si se agota el presupuesto, comprueba los contadores, historial e hilos antes de cambiarlo.
4. Si falla el dibujo, sigue DMA, VIF1 y GIF en src/graphics_bus.hpp, src/runtime/machine.hpp y tests/flow.hpp. Revisa el manejador 0x4d3b70 y la reanudación de VIF1 desde 0x4d3e80. El planificador ya incluye el hilo 2 y aplaza las señales durante las interrupciones. Comprueba páginas y píxeles de CORE con src/pal_window.hpp.
5. Conecta src/pad.hpp al protocolo de DBCMAN.IRX y DS2U_D.IRX de CORE. Comprueba el formato y los búferes antes de indicar que hay mando. Prueba reposo, pulsación, liberación y cambio visible de opción. Verifica después con mando físico, selección y vuelta atrás.

## Pruebas y cierre

- Doble clic en PROBAR-TT.cmd abre la última compilación y deja la ventana abierta al final. Esc la cierra. Con --test se cierra sola y escribe build/prueba-visual.log. Usa la ISO local, build/coretest.exe y build/core-local.bin.
- Para verificar en PowerShell, desde la raíz, usa los comandos siguientes. No ejecutes dos compilaciones o pruebas a la vez.

~~~powershell
.\verify.cmd -DTT_FAST_TRACE=OFF *> verificacion-local.log
$rc=$LASTEXITCODE
Select-String -LiteralPath verificacion-local.log -Pattern 'tests passed|FAILED|untranslated PC|fault |CORE GIF|CORE video|XInput connected' | ForEach-Object Line
if ($rc) { throw "verify.cmd terminó con $rc" }
.\PROBAR-TT.cmd --test
~~~

El equipo necesita VS 2022 Community con C++, clang++, Ninja, CMake 3.24+, 7z y pwsh. La ISO predeterminada es Tourist Trophy TRRS.iso junto a CMakeLists.txt. TT_DISC admite una ruta alternativa. Si cambia la ruta de trabajo, conserva build y aparta su caché incompatible antes de regenerarla. Usa -LiteralPath con rutas que incluyen corchetes. Nunca distribuyas la ISO, las extracciones ni código generado.

Actualiza este archivo tras cada avance con comando, evidencia, bloqueo y siguiente paso. Para antecedentes consulta docs/relevo-anterior-445330.md y docs/arranque.md solo bajo demanda. El resumen de arriba prevalece sobre el histórico.




**23/12/2026 · Investigación local** — Desde la raíz en pwsh 7, ./tools/fliptrace/Test-Flip.ps1 pasó 8 comprobaciones y ./tools/fliptrace/Measure-Flip.ps1 build/menu-live-times.log 1000 1300 reprodujo 22,46 flips/s en 7 muestras. Sin nueva ejecución del juego ni mando. README inglés, original en README.es.md y MIT limitada a tools/fliptrace. Candidatura pendiente de repositorio público tras v1.0 y réplica externa. Ver docs/candidatura.md. Sigue pendiente comparar bloques de vídeo en 1149 y 1174.

**23/12/2026 · Publicación autorizada** — git push origin 8c78c8e:refs/heads/main confirmado con ls-remote. Fliptrace y documentación públicos. GitHub Actions 51427548759 pasó en Windows y Ubuntu. README de uso local en .tt-local/local-README.es.md. Port avanzado y datos privados sin publicar. Pendiente réplica externa. Próximo paso técnico local, comparar bloques 1149 y 1174.

**26/12/2026 — Desarrollo local**. PowerShell 7, ./dev.ps1 setup (Release clang++ Ninja, 4,53 s), ./dev.ps1 test-fast (8/8 CTest en 0,98 s, excluye core_entry), ./dev.ps1 test (9/9 en 10,51 s), 11 controles sintéticos. Build incremental previo 5,70 s (unaligned_test), sin cambios 4,12 s con vcvars frente a 56–74 ms con consulta Ninja. ./dev.ps1 benchmark procesa menu-live-fixed.log histórico, 25 flips/s. ./dev.ps1 compare -Trace build/menu-live-times.log detecta pérdida histórica 10,17 % con pasos iguales, umbral configurable 5 %. Percentiles de medias por intervalo. package solo Fliptrace, ZIP local de cinco archivos verificado. Sin nueva medición del juego ni mando. Pendiente aislar diferencias visuales 1149/1174, capturar traza nueva y validar XInput físico.
