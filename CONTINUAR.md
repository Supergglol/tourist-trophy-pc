# Relevo vigente · carrera PAL

## Prueba pública y avances posteriores en español

Publicado v0.2.0-preview.1 desde 38b929b. Instalador de fuentes, descarga pública HTTP 200 y SHA-256 329B6C9FC9FFDAB674290F296E7C9D99888C291AFAFA5DC6ACBCE973F2EE3ACC. El ejecutable de juego generado se queda en local.

`./tools/Test-PalGarageMenus.ps1 -Pilotaje` abrió Forma de pilotaje hasta 1871. `./tools/Test-ArcadeRoutes.ps1 -Courses 1 -Bikes 8` confirma tt_new_fisco hasta 3236. `./tools/Test-PalBikeClassBatch.ps1 -ClassSteps 2,3,4 -BikeSteps 1 -Count 3` código 0, Yamaha RZV500R, Kawasaki GPZ900R y Zephyr 1100 en Tsukuba hasta 2755, 2800 y 2845. `./tools/Show-ArcadeCoverage.ps1` reúne 42 combinaciones, 31 pistas y 23 motos. Guiones sin vueltas ni mando físico. Siguiente lote con -BikeSteps 2. Novato 6 pendiente según el apartado siguiente.

## Instalador local y Arcade ES 30–32

`./tools/Test-PalArcadeBatch.ps1 -Courses (30..32) -Bikes (5..7) -Count 3` terminó con código 0. Las tres rutas cargan tt_newyork hasta 4316, 4436 y 4556. 38 pares, 30 circuitos distintos y 20 motos. No continuar a ciegas con 33. Verificar posición 1 y Forma de pilotaje. Novato 6 sigue bloqueado. En ambos perfiles la lectura empieza en 01fde89c y su fin exclusivo 0274d55c excede la RAM. Conservar límites y buscar referencia de ejecución válida.

`./tools/Package-PalSetup.ps1` produce el instalador de fuentes. Probado con `--plan` y la ISO PAL. Rechaza un archivo pequeño con código 2. La primera compilación nueva falló porque InspectCore intentaba iniciar probe antes de construirse. CMake ahora declara la dependencia explícita. Repetición con las fuentes del paquete y `./tools/Build-PalLocal.ps1 -Iso <ruta> -Destination <destino nuevo> -Jobs 4` completó 46/46. Ejecutable local aislado con `--check` y `--boot-test` código 0. No se verificó la instalación de herramientas en Windows limpio. Publicar solo instalador y fuentes, sin juego ni capturas.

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
