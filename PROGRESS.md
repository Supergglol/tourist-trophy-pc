# Tourist Trophy PAL · estado local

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

## Suzuka completo y Oeste · último lote

10 combinaciones visibles con giro en 9 circuitos según build/arcade-coverage.csv. El selector PROBAR-RUTA.cmd las enumera. Índices de la lista distintos de los pasos del guion. CTest 10/10. El motor build/coretest.exe incorpora 210390 en core_race.txt. Sin cambios en el lanzador manual.

* 9/9 tt_suzuka_west ttka0007 hasta 4021. Derecha a 148 km/h sobre hierba. Primera pasada con 210390 dinámico a 6,90 flips/s. Repetición b3defed9 sin recompilación, 8,17 flips/s, mismos pasos en los puntos de control del tramo y seis BMP idénticos por SHA256. No atribuir el cambio de velocidad al bloque sin aislar la carga del equipo.
* 10/10 tt_suzuka ttho0025 hasta 4141. Izquierda a 183 km/h y salida junto a la barrera. 6,61 flips/s. Sin fallo registrado. Guion sin ventana, sin prueba de mando físico, vuelta completa ni fidelidad gráfica.

## Suzuka Este y acceso por ruta

8/8 tt_suzuka_east con ttho0028 y rival ttka0007. Guion con gas y giro -16000, 3901 flips sin fallo ni recompilación dinámica. Capturas 3730 recta a 140 km/h, 3795 inclinación a 139, 3900 hierba a 138. 5,75 flips/s sin ventana. 210388 ya estaba incorporado. No se ha comprobado una vuelta ni XInput físico.

PROBAR-RUTA.cmd permite elegir entre trazas visibles con entrada de giro. Usa los menús originales hasta el flip 1940 + 45*c + 75*b y devuelve el control antes del gas. Tourist Trophy.exe mantiene el inicio manual. Se recompiló build/coretest.exe. Test-ArcadeRoutes repite automáticamente una ruta nueva si se recompiló al vuelo y contrasta pasos y capturas. La caché 5/5 a 8/8 se reutilizó correctamente.

## Ampliación de rutas de conducción

Óvalo tt_oval 7/7 con Yamaha ttya0013, traza route-7-7-949690a2-fc92-4842-b556-6ab1e82772ac. Alcanzó 3781 sin fallos ni recompilación local. HUD de 107 km/h en 3430 y 120 km/h al inclinarse a la derecha en 3675. 6,39 flips/s en 3050–3750 sin ventana. El informe build/arcade-coverage.csv incluye siete combinaciones distintas con modelo cargado, entrada de giro y captura final visible. Excluye trazas antiguas sin CSV o sin imagen final verificable. No es un recuento de vueltas completadas. Mando físico y cobertura completa pendientes.

Cruces 4/2 y 2/4 sin recompilación bajo demanda ni fallos en las trazas. Yamaha ttya0014 en Motegi West a 140 km/h en 2920, inclinación izquierda en 3165 y límite 3271 (12,43 flips/s). Suzuki ttsu0009 en Fisco a 106 km/h en 2980 y 119 km/h girando en 3225, límite 3331 (6,98 flips/s). No se ha medido la causa de la caída en Fisco. Son tramos cortos de pruebas con mando simulado y sin ventana.

Motegi completo 6/6 con Honda ttho0032, route-6-6-b1290038-c23a-41f6-9902-86e169578d28. 3661 flips sin Local step, HUD 118 km/h en 3490, giro simulado a izquierda en 3555 y 74 km/h en grava en 3660. 13,16 flips/s en los últimos 700 flips medidos. Los tres trazados de Motegi ya han mostrado la pista y respuesta de dirección en las combinaciones probadas. No se han completado vueltas.

Motegi East repetido con la compilación integrada y sin Local step en route-5-5-2af252ee-e81b-4e57-acdc-23c5e107674a. Seis BMP idénticos al primer recorrido y 15 muestras de pasos iguales entre 2800 y 3500. 11,46 flips/s sin ventana. CTest 10/10 tras incluir las pruebas de lectura GS de 16 y 24 bits. PROBAR-MOTEGI.cmd recorre los menús de West y devuelve el control a XInput, sin acelerar ni girar automáticamente. Pendiente comprobarlo con mando físico.

**Motegi East, Honda ttho0017.** La traza 7f8afb4f-20a2-4edc-9489-b1850a4777a4 llegó al límite 3541 con la moto elegida y rival ttsu0007. Gas simulado, 123 km/h en 3370, 127 km/h en 3435 con inclinación a la derecha y 120 en 3540 junto a la barrera. El recorrido salió a la hierba. La primera pasada requirió 238c60 y 210388, añadidas a core_race.txt y comprobadas en la tabla generada.

**Motegi West visible y con dirección simulada.** La traza build/route-4-4-d62cc39d-f71b-4fb7-8006-2aa909c52ab7.log llegó a 3421 sin Local step ni fault. Suzuki ttsu0009, rival ttsu0007. A 3250 iba recta a 116 km/h. Con eje -16000 se inclina a la izquierda y sale a la grava a 117 km/h en 3315. En 3420 va recta a 75 km/h. No se completó la vuelta ni se probó mando físico. 12,87 flips/s sin ventana en 2700–3400.

El fallo de pantalla negra persistía incluso con la pista dibujada en la página 240. Cambiar el orden de las IRQ no lo arregló y se retiró. Se recompiló el manejador GS FINISH 4d3c90 y se entregan fin de DMA VIF1 y FINISH mediante las rutinas originales. Lectura local a memoria de EE con BUSDIR y FDR, formatos de color de 16, 24 y 32 bits. Se verificaron los tres tamaños en graphics_dma. Persisten limitaciones de formato, dirección y longitud en las lecturas GS. Se incorporaron ocho entradas de carrera en core_race.txt. El lanzador normal conserva el control manual.

Motegi West y Suzuki ttsu0009. La traza route-4-4-2fdf07f5-669e-45b7-8503-fda2d5406ef0 llegó a 4cf5c8 sin traducir. Se añadieron VMAXbc, VMINIbc y VFTOI0 para el bloque original y se probaron en build/vtest.exe con máscara, VF00, truncamiento y saturación. La siguiente ejecución, route-4-4-84d24511-b60c-49e6-b167-4a18ca72c597, superó esa PC y falló en la cadena DMA de 4d40f8 en 3000. Se añadieron CALL y RET con ASR0/1 y prueba de anidamiento y desbordamiento en graphics_dma. Las capturas hasta 2975 eran negras, no prueban conducción.

Las nuevas entradas detectadas por LocalStep.ps1 se incorporan a core_race.txt para recompilar una unidad pequeña sin tener que reconstruir core_menu.inc por cada entrada. El guion permite retrasar el giro con SteerAt.

Tres pulsaciones por selector, Suzuki ttsu0016 en tt_fisco_old hasta 2951 sin Local step. Gas simulado y eje izquierdo +18000 durante 40 flips. A 134 km/h estaba recta, a 141 inclinada a la derecha y volvió a enderezarse a 149. Imágenes 2855, 2895 y 2950 de build/route-3-3-91f5862f-4ec5-4504-a487-d56b9597ab64. El filtro de recursos inicial falló por una expresión regular y se volvió a validar la misma traza con el filtro corregido. No se completó una vuelta. El texto inferior del selector requiere revisión.

Dos pulsaciones a la derecha en cada selector por el mando simulado. Llegó a 2791, tt_fisco.ad, Yamaha ttya0014 seleccionada y cargada, rival ttsu0016. En el HUD de 2790 se ven 69 km/h en segunda tras gas, freno y gas. build/route22.bmp-check.png. Replay coincidente en RGB y VRAM. La validación antigua falló al exigir tt_tsukuba.ad, aunque la carrera terminó la prueba. Se añadieron y compilaron 210e38, 2dfa08 y 13adb0. Pendiente repetir la ruta sin recompilación bajo demanda y comprobar dirección.

Test-Tsukuba admite pasos independientes de circuito y moto, capturas múltiples y pulsación analógica. Los pasos añaden tiempo al guion sin modificar el reloj del juego. Read-Route comprueba el identificador de menú contra los modelos cargados. Estos datos no acreditan conducción física.

## Ensayo de triángulos Direct3D

Prototipo optativo TT_GPU=1 y TT_GPU_ROADS=1, PSMT4 con profundidad y niebla en zonas de 8×8. Se encontraron diferencias en límites de texturas. Se añadió tratamiento de coordenadas coincidentes con Q y se mantienen en CPU las primitivas de área inferior a un píxel. Las cinco referencias habituales coinciden en RGB y VRAM, con entre 0 y 766 triángulos GPU según la captura. Fuji 2550 y 2480 finales dieron 460 y 486, sin fallos GPU. CTest 10/10. Captura build/roadtest.bmp-check.png.

En ocho repeticiones calientes de fuji-gas.bin, 82,53 ms con las pasadas GPU previas frente a 96,96 ms añadiendo los triángulos. Incluye lectura de captura. Sin prueba de FPS de carrera con triángulos. PROBAR-GPU.cmd mantiene solo las pasadas previas. En el prototipo se suben 4 MiB por lote y se esperan color y Z inmediatamente. Antes de extenderlo hay que reducir esas transferencias.

## Primer renderizado Direct3D 11 en carrera

Tsukuba tras fusionar campos, sin ventana ni gas, 2200–2550 en 33,515 s (10,44 FPS frente a 10,09). Ocho puntos de simulación coincidentes. RGB y VRAM de 2550 en tsu-d3d11.bin idénticos a tsu-compact.bin. Captura build/gpu-tsu.bmp-check.png. Tras corregir el cronómetro VIF se recompiló y pasaron CTest 10/10 y los replays obligatorios GPU de Tsukuba 2550 y Fuji 2480 (4 y 5 envíos, cero fallos). No hay validación de 60 FPS ni de todas las motos, circuitos o calidad frente a PS2.

PROBAR-GPU.cmd abre Tourist Trophy.exe --gpu con controles manuales. La ruta experimental TT_GPU=1 procesa pasadas completas de profundidad por alfa, iluminación, sombreado, copia de profundidad y salida PAL. El resto de la escena sigue en CPU. Si falla Direct3D o la secuencia de franjas queda incompleta, se conserva la rutina CPU. El lanzador normal sigue usando CPU.

Fuji con aceleración y frenada simuladas, sin ventana, 2200–2500. Primera versión con seis envíos en 2480, 25,938 s y 11,57 FPS frente a 26,937 s y 11,14 FPS en la prueba anterior. Coinciden los siete puntos de pasos y la huella conjunta RGB y VRAM de fuji-d3d11.bin y fuji-compact.bin. Es una comparación entre ejecuciones, no una ganancia garantizada. build/gpu-brake.bmp-check.png y build/gpu.bmp-check.png muestran frenada y aceleración.

Versión siguiente, campos PAL consecutivos combinados en un envío. En tools/Test-Gpu.ps1 -Runs 4 las cinco referencias pasan en CPU y GPU con igualdad completa de RGB y VRAM, de tres a cinco envíos por captura. Se exige al menos una pasada real de GPU. Los tiempos de repetición incluyen lectura y el primer uso inicializa Direct3D. Aún hay sincronización con CPU tras cada lote.

## Objetivo actualizado y audio del selector

Objetivo de PC a 60 imágenes nuevas por segundo, manteniendo el tiempo PAL. Primero conducción con todas las motos y circuitos, fidelidad gráfica, menús y sonido. Después todos los modos e idiomas. Registrar por separado cobertura recompilada EE/VU, servicios sustituidos, simulación y presentación. La frecuencia de la ventana no acredita 60 FPS internos.

Se sustituyó la cola única waveOut del banco del selector por 24 voces XAudio2 con el índice de voz del juego. Reiniciar una voz no encola su sonido detrás de otra. Se mantienen los estados ENDX y ENVX calculados por el reloj PAL. Compilado y probado, CTest 10/10. Prueba sintética silenciada con voces 0 y 23 simultáneas, 5280 muestras cada una. Sin validación auditiva en partida. No implementa SPU2 completo ni arregla el sonido del motor.

## Optimización de carrera PAL

**Tsukuba, misma compilación.** Sin gas, sin ventana, 2200–2550 en 34,672 s frente a 54,063 s. 10,09 FPS frente a 6,47 (+55,93 %). Coinciden ocho muestras de pasos y los búferes RGB y VRAM del fotograma 2550 con tsu-coast.bin. Se mantienen los bordes dentados de la referencia. Captura build/tsu-compact.bmp-check.png.

**Fuji, última compilación local.** 11,14 FPS sin ventana entre 2200 y 2500, 26,937 s en 300 flips. Media de 89,79 ms y peor intervalo de 50 flips de 93,74 ms por flip. Mejora del 43,33 % frente a 7,77 FPS. Faltan 49,79 ms de ahorro medio para 25 FPS. La simulación coincide con los siete puntos previos. Coinciden los búferes RGB y VRAM completos de 2480 entre fuji-pad-final.bin y fuji-compact.bin. CTest 9/9. El lanzador Tourist Trophy.exe utiliza el coretest.exe actualizado. El mando físico no intervino en esta medición.

El paso intermedio de 10,69 FPS reutiliza el búfer DMA, conserva la cola de VIF1 sin copiar cada sufijo y amplía las franjas a 512 líneas. El paso final agrupa también el destino de ancho 128 y reutiliza las columnas de texturas PSMT8 por rectángulo. frame_replay verifica la reanudación si el paquete coincide con el sufijo pendiente. Siguen pendientes los 25 FPS, la validación con ventana y la revisión visual de todo el catálogo.

Fuji con aceleración y frenada simuladas, sin ventana, 2200–2500. Los rectángulos GS con UV fija y las colas por franjas bajaron el tiempo de 38,609 a 30,547 s (7,77 a 9,82 FPS). Los siete puntos conservan los pasos de simulación. Imagen 2480 idéntica en build/rect.bmp y build/ref.bmp. Cinco replays de Fuji y Tsukuba coinciden en RGB y VRAM. La validación de memoria detectó una desviación de profundidad invisible en RGB, corregida antes de medir. Se añadieron pruebas contra el camino de dos triángulos y diagnóstico del primer byte distinto.

## Mando físico y arranque manual (referencia anterior)

**Última medición en pista.** Fuji con gas y freno alcanzó 2501. Entre 2200 y 2500 pasó de 41,625 a 38,609 s, de 7,21 a 7,77 FPS sin ventana. Measure-Flip confirmó pasos idénticos en los siete puntos. La imagen de 2480 coincide byte a byte antes y después y ambos replays coinciden en RGB y VRAM. CTest 9/9. La meta de 25 FPS y la ausencia de errores en todo el catálogo siguen pendientes.

* El registro físico se conservó en build/live-physical-301300.log. Se recompilaron las dos entradas pendientes. La prueba posterior en Fuji con el guion de A y X recibió 16384 en 2404 y alcanzó 2501 sin Local step. build/brake.bmp-check.png muestra 55 km/h en tercera. build/fuji-ed8f5282-6050-4e0c-9887-49ee3bbe6519-times.log dio 7,21 FPS en 2200..2500. El registro confirma la secuencia simulada, no que la PC exacta se alcanzara de nuevo.
* El GS reutiliza desplazamientos de columnas y de paleta CSM1 sin almacenar colores. El rasterizador especializa las combinaciones frecuentes de textura de 4 bits y suma con UV fija. Las cinco capturas de referencia mantienen RGB y VRAM idénticos. No se alteró el tiempo de simulación.

Tourist Trophy.exe abre PROBAR-AVANCE.cmd sin argumentos. Los accesos explícitos de Arcade, Tsukuba y Fuji mantienen sus guiones. XInput se lee en un hilo cada 4 ms de espera y conserva los flancos breves hasta el siguiente informe. La ventana interactiva muestra la última imagen al recibirla sin mezcla temporal de 40 ms. Se conserva el reloj PAL. En el arranque real se observó el mando 0 en 126, cruceta desde 849, A en 1230 y navegación hasta la Yamaha en Fuji. Capturas build/live-manual.png, build/live-controller.png y build/live-riding.png. La captura de salida aún indica «Prepárate para pilotar». La prueba física terminó en 301300 desde 3014a4 tras pulsar X en 3556. Esa entrada y la anterior 389b08 están en core_menu.txt. No atribuir el fallo a X sin reproducirlo.

## Rendimiento en pista y ejecutable

Tourist Trophy.exe en la raíz se genera con play_pal y abre Arcade usando la compilación local de build. Comprobación --check con retorno 0. No se verificó la sesión física desde el lanzador. CTest 9/9. Las bandas paralelas de la escena 3D mantienen el orden de dibujo por fila y drenan el trabajo al cambiar de superficie, subir texturas o terminar VIF. Se descartó extenderlas al posprocesado por regresión. Las cinco capturas coinciden en RGB y VRAM. Tsukuba de 2200 a 2300 mejoró de 16000 a 14640 ms, 6,25 a 6,83 FPS con los mismos pasos EE. Objetivo de 25 FPS pendiente. La igualdad con el port anterior no certifica fidelidad a PS2.

## Carrera PAL · piloto y colisiones

* **Última ejecución.** Fuji con gas llegó a 2551 sin fallos ni Local step, con la Yamaha a 113 km/h al marcar 3,700 s. De 2200 a 2550 transcurrieron 50,141 s, 6,98 flips/s. Ver build/fuji-70042a53-1f97-48d9-8cb7-5b32a3db956d.log y build/fuji-yamaha-2550.png. La captura build/fuji-gas.bin coincide en RGB y VRAM. El verificador de ruta y botones pasó en ambos registros finales. Lanzadores interactivos PROBAR-FUJI.cmd, PROBAR-TSUKUBA.cmd y PROBAR-ARCADE.cmd. El nuevo acceso a Fuji comparte la secuencia del guion, sin verificación física de la entrega a XInput.

* **Resultado integrado.** Honda FTR ’05 en Tsukuba y Yamaha TW225E ’05 en Fuji Speedway 2005 muestran piloto, asfalto, pianos, sombras y HUD. En la primera pista el guion con A desde 2150 llegó a 110 km/h al marcar 5,040 s. Al soltar A tras confirmar la salida, marcó 60 km/h en el mismo instante. Ambos alcanzaron 2551. Ver build/tsu-throttle.log, build/tsukuba-5ea92b3c-4a74-47d7-bebf-ed6a5314c87d.log y las capturas build/tsu-gas-2550.png y build/tsu-libre-2550.png. Son informes simulados, sin prueba de mando físico, frenada, giro ni vuelta completa.
* El segundo recorrido de Honda sin gas, con las 14 entradas nuevas integradas en core_menu.txt, no necesitó Local step. Entre 2200 y 2250 pasó de 9,656 a 8,000 s con los mismos contadores de pasos en ambos extremos. Entre 2200 y 2550 dio 6,47 flips/s sin ventana. No alcanza 25 FPS. La serie anterior a la corrección del suelo difiere desde 2000.
* Fuji fallaba en 4d3e80 al muestrear PSMT4HH. Implementados PSMT4HL y PSMT4HH desde los dos nibbles altos de PSMCT32 y la paleta CSM1. La repetición de build/fuji-hh.bin coincide en RGB y VRAM. build/fuji-yamaha-ground.png muestra la Yamaha a 82 km/h antes del cronometraje.
* Optimizados los pases de UV fija con PSMT8, suma con factor fijo y escritura exclusiva de Z condicionada por alfa. Pruebas contra el RGB y la VRAM previos en los dos circuitos y en la Honda con gas. CTest 9/9 en build/road-ctest.log. Los cables del fondo de Tsukuba aún muestran aliasing. Sin garantía de compatibilidad para el resto del catálogo.

* El guion de Tsukuba con Honda FTR llegó al flip 2251. En VU0 4b/4d, el par 55 consume VF04.x, cargado desde la pila en 4c5f38 y 4c60f8. La ranura 242 contiene pesos VIF y colapsaba la malla. Con VF04, el piloto aparece completo en build/tsukuba-vf04.png. El replay de build/tsu2250-c3a5d20d-4d6a-4328-9d91-693195f71551.bin dio 132 paquetes, 51706 triángulos, rgb_equal 1 y vram_equal 1.
* VU1 4f5/55b. Activado el descarte de caras con signos opuestos según el producto vectorial y la paridad de la tira, incluido el recorte. En la misma entrada se procesaron 34509 triángulos en build/tsukuba-winding.png. El área aún usa coordenadas cuantizadas. Las pruebas graphics_dma e ipu_setup pasaron. Descartada la prueba aislada de elevar la cámara. No se aplica ninguna altura fija.
* Traza local del EE en el flip 2250, build/ee-field-local.bin. En 282c40, el cociente 0,837 se comparaba con F25 = 0x7fffffff. El host trataba el máximo finito de PS2 como NaN y rechazaba una intersección válida con el suelo. Corregido el orden en las comparaciones de COP1 y MIN/MAX con signo y exponente cero. La aritmética general sigue usando float de host.

**Menú principal PAL · última verificación** — PROBAR-MENU.cmd interactivo alcanzó 1300 y cerró normalmente. 300 flips en 12 s de 1000 a 1300, seis intervalos a 25 FPS, presentación interpolada a ~60 Hz. Ver build/menu-live-fixed.log. El fondo avanza una imagen por dos flips en este tramo. No se verificó velocidad de reproducción de un bucle completo, mando físico ni equivalencia total PS2. Con guion y capturas hasta 1200, abajo en 1150 y arriba en 1175, 24,66 FPS entre 1000 y 1200. Ver build/menu-trace-fixed.log, build/fix-1149.png y build/fix-1174.png.

**Líneas resueltas en las muestras** — SETIQ leía desde el comienzo de la FIFO en vez de ipuBit=96, introduciendo la cabecera MPEG en la matriz inter. Ahora consume desde el bit correcto. Referencia independiente de start_game.pss con FFmpeg local, 129 imágenes de luminancia alineadas antes de CSC, error medio absoluto 0,0165/255, máximo 3. La caché HD conserva los texeles filtrados y aplica tinte y opacidad en cada dibujo. BMP 1149 y 1174 idénticos antes y después de optimizar. Pasan pal_video, graphics_dma e ipu_setup.

**Historial del selector de motos** — Corregida lectura posterior de superficies PSMCT24, paleta PSMT8 de TEX2 para PSMT4 y fase vertical. Guion TT_BIKE_SWEEP=1 hasta 2485 mostró 12 modelos de calle, no todo el catálogo. Se anuló el recorrido ampliado al cambiar la prioridad. Persisten materiales oscuros. El recorte 4b8/5fc experimental previo permanece fuera del port.

**Avance posterior a Inicio** — VU1 7AA superado. Captura build/tt-2156.png. Último fallo en 4d3c30 paso 494370156, PRIM 15e TEX0 7fc0629b28000, formato 27 (PSMT8H), sin implementar. No se repitió esta rama desde el cambio de prioridad. DMA PATH3 aún completa al encolar. El despacho MSCALF comprueba pending global.

**Último paso** — Traducidos VU0 109, DSRA y PMULTH/PMADDH. Corregida la distinción VMADDA/VMSUBA. La ejecución superó 4d1480, 4d0bf4 y 4c1a44. Pasaron pal_blocks y core_entry. No se repitió la suite completa en este paso.

**Análisis persistente** — Ghidra R5900 guardó SCES y CORE. FUNCTIONS.db contiene 25.432 funciones, 235.320 referencias y pseudocódigo de 004d0918 y 004c19d0. Integridad SQLite correcta. PCSX2 1.6.0 identificó SCES_533.72, CRC CA9AA903 y entrada 01000008 con BIOS europea. No se compararon registros en ejecución ni capturas equivalentes. Consultar [BUILD.md](BUILD.md) y [ARCHITECTURE.md](ARCHITECTURE.md).


**VU1 0x7AA** — El microcódigo en vivo coincide con build/vu1-local.bin. Copia por pares, doble búfer y XGKICK hasta EOP. build/replay7.cpp con vu1-7aa-data.bin y vu1-7aa-gs.bin reproduce 80 paquetes con VRAM vacía. graphics_dma pasó. Añadidos REGION_REPEAT, TEX0 en REGLIST, contexto 2 y DECAL. Sin validar equivalencia visual ni tiempos de DMA.



**23/12/2026 · Investigación local** — Desde la raíz en pwsh 7, ./tools/fliptrace/Test-Flip.ps1 pasó 8 comprobaciones y ./tools/fliptrace/Measure-Flip.ps1 build/menu-live-times.log 1000 1300 reprodujo 22,46 flips/s en 7 muestras. Sin nueva ejecución del juego ni mando. README inglés, original en README.es.md y MIT limitada a tools/fliptrace. Candidatura pendiente de repositorio público tras v1.0 y réplica externa. Ver docs/candidatura.md. Sigue pendiente comparar bloques de vídeo en 1149 y 1174.

**23/12/2026 · Publicación autorizada** — git push origin 8c78c8e:refs/heads/main confirmado con ls-remote. Fliptrace y documentación públicos. GitHub Actions 51427548759 pasó en Windows y Ubuntu. README de uso local en .tt-local/local-README.es.md. Port avanzado y datos privados sin publicar. Pendiente réplica externa. Próximo paso técnico local, comparar bloques 1149 y 1174.

**26/12/2026 — Desarrollo local**. PowerShell 7, ./dev.ps1 setup (Release clang++ Ninja, 4,53 s), ./dev.ps1 test-fast (8/8 CTest en 0,98 s, excluye core_entry), ./dev.ps1 test (9/9 en 10,51 s), 11 controles sintéticos. Build incremental previo 5,70 s (unaligned_test), sin cambios 4,12 s con vcvars frente a 56–74 ms con consulta Ninja. ./dev.ps1 benchmark procesa menu-live-fixed.log histórico, 25 flips/s. ./dev.ps1 compare -Trace build/menu-live-times.log detecta pérdida histórica 10,17 % con pasos iguales, umbral configurable 5 %. Percentiles de medias por intervalo. package solo Fliptrace, ZIP local de cinco archivos verificado. Sin nueva medición del juego ni mando. Pendiente aislar diferencias visuales 1149/1174, capturar traza nueva y validar XInput físico.
