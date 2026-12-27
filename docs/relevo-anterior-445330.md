# Tourist Trophy PC · retomar aquí

**Pausa solicitada. Última traza build/trace.log en 0x445330 desde 0x4553f0, 47.597.762 transiciones.** Ya añadido a core_menu.txt. Se interrumpió la serie automática tras ese paso. Siguiente paso: recompilar y ejecutar .\tools\TraceCore.ps1 sin -Extend desde consola VS x64 con pwsh (TT_FAST_TRACE=ON). La copia local contiene cambios posteriores a 056249f y archivos sin seguimiento. Un clon de GitHub no reproduce este estado.

**Objetivo inmediato** — arrancar desde la ISO PAL SCES_533.72, mostrar el menú original y navegar con mando. Port nativo Windows x64, C++20, recompilación estática, sin PCSX2. Conservar físicas y tiempo de simulación. No fabricar imágenes, saltar código ni publicar antes de v1.0.

## Primeros comandos

PowerShell desde esta carpeta. Usa -LiteralPath con rutas absolutas por los corchetes. Si build ya existe, empieza con la primera línea. El script recompila, ejecuta desde la ISO y añade al manifiesto hasta seis destinos realmente alcanzados. Sin -Extend solo observa. No dupliques el último PC del manifiesto.

```powershell
.\tools\TraceCore.ps1 -Extend 6
Select-String -Path build/trace.log -Pattern 'untranslated PC|fault |constructors |PDISTR transferred|CORE mapped|CORE video' | ForEach-Object Line | Select-Object -Last 7
Get-Content build/core_paths.inc.gaps,build/core_extra.inc.gaps,build/core_live.inc.gaps,build/core_menu.inc.gaps -First 6
```

Si falta build, si cambió la ruta o para verificar al terminar, usa una caché local compatible y ejecuta lo siguiente. El comando requiere VS 2022 Community con C++, clang++, Ninja, CMake 3.24+, 7z y PowerShell 7 (pwsh) o Windows PowerShell 5.1. La ISO por defecto es Tourist Trophy TRRS.iso junto a CMakeLists.txt. TT_DISC permite otra ruta. CMake busca pwsh primero. TraceCore invoca InspectCore en el mismo proceso y captura stderr de CORE.

```powershell
.\verify.cmd -DTT_FAST_TRACE=OFF *> verificacion-local.log
$rc=$LASTEXITCODE
Select-String -Path verificacion-local.log -Pattern 'tests passed|FAILED|untranslated PC|fault |CORE mapped|PDISTR transferred' | ForEach-Object Line
if ($rc) { throw "verify.cmd terminó con $rc" }
```

Para iterar con Clang, cmake -S . -B build -DTT_FAST_TRACE=ON compila solo la unidad incremental sin optimización. OFF restaura Release. La traza de verify puede ser más reciente que build/trace.log. Para probar ventana usa .\InspectCore.ps1 -Build "$PWD/build" -WindowTest tras compilar. El launcher aún es experimental.

## Última ejecución, prevalece sobre el histórico

- Comando pwsh -NoProfile -File tools/TraceCore.ps1 -Extend 40, interrumpido por solicitud del usuario. CORE GIF 2006 paquetes, 800 imágenes, 200 sprites, 202 flips, 205 campos, 37 IRQ de temporizador, 1379 SIF, PDISTR 1778467 bytes. No se ha comprobado visualmente el menú ni la navegación. XInput se detectó en ELF, DBCMAN aún sin enlace.
- Nueva unidad core_menu.inc. Implementadas consultas inactivas de audio, trabajo del hilo 2, despacho diferido durante IRQ, sincronización VIF1/GIF, recorte y escalado UV. Prueba gráfica aislada correcta. Falta repetir verify.cmd en Release, revisar la ventana y comprobar los píxeles de CORE. Los datos de Release anteriores son históricos.

## Avance local

- REA verificó el CORE local (SHA-256 ccc1b57d…8dd9587). La traza del recorrido en 0x4340c8 registró 193 nodos enlazados por +16. Se incorporaron los destinos de +4 y +8 al manifiesto para ambas pasadas. El recompilador sigue llamadas directas a 0x53xxxx y profundiza en 0x43xxxx–0x44xxxx. Solo se ejecutan los destinos elegidos por CORE.
- Último comando de extensión desde consola VS x64 con Clang y Ninja, tras configurar TT_FAST_TRACE=ON, pwsh -NoProfile -File tools/TraceCore.ps1 -Extend 40. Evitar ejecuciones simultáneas de coretest durante el enlace.

- La unidad nueva sigue seis niveles de llamadas. Tras 0x464350 se verificaron los 40 destinos de la tabla de 0x6053f0 (salto en 0x43dc80) y llamadas virtuales +0x48 y +0x50 en 0x45c82c y 0x43a0f4. Los manifiestos incluyen destinos estáticos, no todos ejecutados.
- PDISTR leyó además 589 bytes del sector 120650. REA no identificó el recurso por cadenas. SIF alcanzó 105 paquetes en 0x458cc0. Sin menú comprobado.

- Continuación desde 0x448428. Registro de 45 callbacks en 0x351b18 y métodos de tablas emparejadas. COP1 ACC para 0x465650 (12.567 casos de coseno, error máximo 2,94e-7). Aritmética con detección de desbordamiento, PMAXW y PMULTUW para 0x492e28 y siguientes. Prueba local de 56 casos en build/checkmath.cpp, residuo 2^-60 para -2+2 por la normalización del binario. No distribuir pruebas con bloques generados.
- CORE GIF descuenta los contadores previos al arranque de CORE. A 0x3e9278, cero paquetes, imágenes, sprites y flips propios. Nuevos sectores PDISTR 120427 (2270 bytes) y 120429 (745). REA verificó referencias de DBCMAN y DS2U_D. Hay mando XInput detectado, falta enlazarlo con CORE.

- A 10M transiciones se comprobó bucle finito de 7 elementos (0x28def8, paso 0x154). A 20M se verificó la copia de bytes con avance en 0x47c8e8 (lectura 38 de jp_menu.kf). A 35M la traza ADC record todavía avanzaba por listas distintas de boot.adc en 0x43a0d8. CORE tiene 40M más 5M por cada 512 KiB transferidos, tope 100M. Las pruebas ahora exigen al menos 380 paquetes, diez primeros recursos cerrados, 72 abiertos en total y colas de audio. No cambiar el límite sin traza.
- 0x4fe324 superado en PDISPU2 servicio 24 op 5 (cola de 960 bytes), PDISTR 16 op 5 (muestras separadas de RAM EE, primer destino 0xa7040, 4976 bytes) y PBGM 18 op 4 (evento 1, parámetro 0x3970). Audio sin mezclar. Comprobar Module RPC y payload en la próxima espera. Límite del log SIF ampliado a 512.
- Se buscan GT4Application.adc, MenuClassDefine.adc, Prototypes.mwidget, config-tt.adc, sound/gt4shutter.ins, spanish_StrDB.sdb, british_StrDB.sdb y DISABLED_CAR. La traza de Release sigue con 0 paquetes GIF propios. La rama 0x44b194 lee la ranura +0x58, se han añadido tablas relacionadas a core_live.txt.

- CORE alcanza TTmenu.fnt, jp_menu.kf (687233 bytes) y boot/boot.mproject (5290 bytes). Se verificó la tabla de modos 0x5e27f0 y REA confirmó las propiedades de texto de 0x5fe540. El método 0x386948 toma el puntero +8 cuando el selector +6 es negativo. Se añadieron variantes a core_extra.txt. Los huecos en .inc.gaps solo bloquean si la ejecución llega a ellos.

- Últimos recursos leídos y cerrados: boot/boot.adc (37347 bytes) y boot/EU_carlist.adc (2713). Release llega a 0x43bb38, 0 paquetes GIF, 0 imágenes, 0 sprites y 0 flips propios. No hay menú visible. XInput 1 en ELF, DBCMAN aún devuelve -12 en CORE. Mantener Release para iterar mientras no se separe otra unidad, porque core_live.inc ya tiene más de 12000 bloques y -O0 ralentiza mucho la ejecución. No confundir build/trace.log anterior con verificacion-local.log.

## Estado comprobado

- 8/8 pruebas de regresión parciales con verify.cmd -DTT_FAST_TRACE=OFF. core_entry admite detenerse en un PC desconocido. Compara siempre PC, RA, campos y lecturas. El aviso inicial del ELF sí se ve. No se ha visto el menú. XInput devolvió 1 en la última prueba.
- ELF → CORE.TT → 308 inicializadores → 14 IRX mapeados por CORE, 471 paquetes SIF, 2 campos de vídeo. El inventario independiente valida 16 IRX. Los servicios IOP son parciales, sin ejecución íntegra de módulos.
- TT.VOL empieza en el sector 106972 de esta ISO. PDICDVD leyó el descriptor y directorio y dos rangos solapados dentro del volumen. PDISTR entregó 236.358 bytes. Se observaron búsquedas de uk/tt.img, loading.img, ttloading.img y TTsystem.fnt. Falta comprobar su presentación. Audio en cola, tarjeta ausente y canales DBCMAN sin mando.

## Decisión según la próxima parada

1. PC nuevo sin hueco de traducción → repetir TraceCore. Si aparece en .gaps, examinar solo ese bloque del binario local con REA y la palabra R5900. Offset de código en build/core-local.bin = 308 + PC − 0x100000. Datos desde 0x57C600 en offset 4703980. No editar .inc a mano. Revisar src/recompiler/paths.cpp, extra_ops.hpp y ranges.hpp. Verificar delay slots.
2. Parada en 0x4FE324 → mirar últimos CORE SIF y Module RPC, comprobar el IRX y añadir solo el servicio observado en tests/flow.hpp. Para bucles mirar history, hilos y temporizador. No aumentar el presupuesto sin diagnosticarlo.
3. Seguir las listas DMA/VIF/GIF reales hasta GS, contexto de dibujo y cambio de framebuffer. Revisar src/runtime/machine.hpp, src/graphics_bus.hpp, src/video.hpp y tests/graphics.cpp. Validar píxeles de CORE por separado del aviso del ELF.
4. Conectar src/pad.hpp a DBCMAN y DS2U_D de CORE. Comprobar pulsación y liberación con muestras controladas y después con XInput físico. Verificar navegación y selección en pantalla.
5. Después del menú quedan jugabilidad, audio, guardado, ajustes nativos, estabilidad y empaquetado con ISO del usuario. Sin subir nada ahora.

## Referencias bajo demanda

tests/flow.hpp contiene Session, planificador, servicios y comprobaciones. src/runtime/wait_queue.hpp gestiona esperas. InspectCore.ps1 conecta los procesos nativos con la descompresión. src/recompiler/core_paths.txt contiene la base estable. TraceCore añade a src/recompiler/core_menu.txt. El generador excluye lo ya compilado en core.inc, core_paths.inc y core_extra.inc. docs/arranque.md contiene el historial técnico, docs/core.md y docs/viabilidad.md los antecedentes. Evidencias locales de REA en build/rea-resource-paths.json y build/rea-iop-4fe324.json. No envíes estos ficheros a terceros.

Copia de seguridad local del código y documentación en generated/relevo-535500.zip. La carpeta de trabajo es la fuente principal. El ZIP no contiene la ISO ni sustituye los datos de build.
