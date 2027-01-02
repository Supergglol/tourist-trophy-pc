# Tourist Trophy PAL para Windows x64

## 72b · estado de la rama

Tras [compilar](BUILD.md), abre Jugar.exe y elige Ultra rendimiento para probar el modo rápido. Marca la salida 16:9 si el juego emite vídeo anamórfico. F10 cambia la proporción, F9 muestra presentaciones por segundo y Esc cierra. En el lanzador, «Abrir registros» permite consultar ultima-partida.txt y ultima-incidencia.txt. Conserva una copia de PAL-Saves antes de cambiar de versión. [Resultados y tareas pendientes](docs/72b.md).

## Prueba local independiente

Si ya tienes la compilación de desarrollo en esta carpeta, abre `PROBAR-PAL-LOCAL.cmd`. Usa `Tourist Trophy TRRS.iso` junto al CMD. También puedes arrastrar tu ISO al CMD. El programa comprueba la imagen al inicio, lo que puede tardar varios segundos.

Esta versión usa `build/PAL-Preview/Tourist Trophy.exe` y guarda la partida en `build/PAL-Preview/PAL-Saves`. Es normal que la primera vez pida crear los datos. Elige español, crea un piloto de prueba y espera a que termine el guardado. Cierra con Esc fuera del guardado y abre el mismo CMD para comprobar que se recupera el perfil. Conserva aparte cualquier tarjeta anterior.

Para una prueba corta, entra en Modo Tourist Trophy y abre el garaje. Después prueba Autoescuela → Novato → Frenadas 1 o vuelve al menú principal para elegir Arcade. Si hay un bloqueo, anota la pantalla y el último botón. Conserva `build/PAL-Preview/PAL-Logs/prueba-visual.log` antes de abrir otra vez la aplicación.

Si no hay mando XInput, haz clic en la ventana para usar el teclado. Usa las flechas, Intro para Start y W para aceptar. En Autoescuela también se usa S para confirmar y T para volver. En pista, W acelera, Espacio frena y A/D giran.

## Instalador experimental

Ejecuta `Tourist-Trophy-PAL-Setup.exe` en Windows x64 y selecciona tu ISO original PAL v1.00 de 3.173.777.408 bytes. El asistente comprueba el SHA-256 antes de preparar las fuentes. Solo acepta `3eef5d72ffb9a6f949a6b98949f50ddba2f4cbab89bd8798860d81dd64e9efd1`.

Necesitas .NET Framework 4.8, Windows PowerShell 5.1 con permiso para ejecutar scripts locales y, si faltan herramientas, WinGet e Internet. Revisa la lista antes de escribir `SI`. Visual Studio con C++ y Windows SDK puede requerir varios GB, permisos de administrador y reinicio. Si la política del equipo impide ejecutar scripts, consulta con el administrador. No desactives la protección del equipo.

Cada ejecución crea una instalación independiente en `%LOCALAPPDATA%\TT-PAL\<id>`. Cuando termine, el Explorador mostrará `game\src-local\Tourist Trophy.exe`. Conserva esa carpeta y tu ISO para jugar. Para volver a jugar abre el ejecutable generado, sin repetir el instalador. Las tarjetas y registros quedan en la carpeta de esa instalación. Haz copia de las partidas antes de cambiar de versión. Mantén en privado el ejecutable generado y los archivos de trabajo.

El asistente y el port son experimentales. Novato 6 sigue bloqueado. Las pruebas automáticas de salida no acreditan vueltas completas. No compartas ISO, tarjetas ni registros con información personal al informar de problemas.

## Ejecutable local

Arrastra tu ISO PAL SCES-533.72 a Tourist Trophy.exe. Con doble clic busca Tourist Trophy TRRS.iso junto al ejecutable o usa TT_DISC si existe. Para elegir otro disco usa `--iso`. La validación SHA-256 puede tardar varios segundos antes de mostrar la ventana.

Guarda el ejecutable en una carpeta con permiso de escritura. PAL-Logs contiene los diagnósticos. El programa lee los datos de la ISO y descomprime el arranque en memoria. No requiere instalar el entorno de compilación. Pruebas hechas en el PC de desarrollo.

## Partida local

Al arrancar manualmente se monta una tarjeta virtual en la primera ranura. Elige el idioma con la cruceta, confirma con A y acepta crear los datos. El juego te pedirá el nombre y la altura del piloto. La primera licencia está en Modo Tourist Trophy → Autoescuela → Novato → Frenadas 1.

Conserva la carpeta `PAL-Saves` junto al ejecutable. El archivo `PAL-slot1.ttmc` es un contenedor propio del port. Al abrir una partida existente se guarda una copia de la sesión anterior con extensión `.bak`. El modo de prueba `--ruta` funciona sin tarjeta y no guarda progreso.

Para mantener varias partidas usa `--perfil en`, `--perfil fr`, `--perfil de`, `--perfil it` o `--perfil es`. Cada perfil monta su propia tarjeta. Por ejemplo, `& '.\Tourist Trophy.exe' --perfil fr 'D:\Discos\Tourist Trophy.iso'` usa `PAL-slot1-fr.ttmc`. El idioma se elige con el mando en el menú original. Al volver, abre el mismo perfil para recuperar sus datos. El doble clic usa siempre la tarjeta sin sufijo.

El soporte de tarjeta sigue en pruebas. La creación y la lectura inicial se comprobaron en español con el motor de pruebas. No se han validado todos los cambios de progreso ni todas las operaciones de tarjeta. Conserva una copia aparte de las partidas que quieras mantener.

## Controles

El mando XInput tiene prioridad. Si no se detecta ninguno, con la ventana activa puedes usar el teclado.

| Acción | Mando | Teclado |
|---|---|---|
| Menús | Cruceta | Flechas |
| Inicio | Start | Intro |
| Confirmar o acelerar | A | W |
| Volver en Autoescuela (Triángulo) | Y | T |
| Círculo, también confirma en Autoescuela | B | S |
| Freno | X | Espacio |
| Dirección | Stick izquierdo | A y D |
| Salir | | Esc |

Para comprobar la detección sin abrir la ISO, ejecuta `& '.\Tourist Trophy.exe' --mando`. Durante diez segundos mueve los sticks y pulsa y suelta botones y gatillos. El informe local `PAL-Logs/mando.txt` recoge los cambios de cada mando XInput. Los dos primeros bytes DS2 contienen los botones y los cuatro siguientes corresponden a RX, RY, LX y LY. Un valor cercano a 128 indica reposo. El código de salida 3 indica que no se detectó ningún mando. La lectura en reposo solo confirma la conexión.

## Desafío con mando desde el entorno de desarrollo

Ejecuta `./tools/Test-PalCareer.ps1 -Route Challenge -Live` desde la raíz en PowerShell 7. El script copia el EXE y la tarjeta española de referencia a una carpeta nueva en build. Requiere la ISO local y build/PAL-test-first-save.ttmc. No modifica PAL-Saves. La partida de prueba queda en la carpeta que imprime el comando.

Deja el mando en reposo durante los menús. El guion elige la Honda FTR 05 en Autumn Ring Mini y termina antes de acelerar, en el campo 2650. Acelera con A, gira con el stick izquierdo y frena con X. Esc cierra la ventana. El modo normal de doble clic sigue siendo manual.

Para una comprobación breve sin ventana usa `./tools/Test-PalCareer.ps1 -Route Challenge -ProbePad`. Termina en 2711. Para revisar una sesión guardada ejecuta `./tools/Check-PalHandoff.ps1 -Logs 'ruta a PAL-Logs de la prueba'`. Verifica dos capturas de referencia y resume los cambios registrados en el primer puerto. En este registro DS2 indica los dos bytes de botones y el eje LX. La conexión en reposo no demuestra conducción.

## Pruebas locales

En PowerShell, desde la carpeta del ejecutable

```powershell
& '.\Tourist Trophy.exe' --check 'D:\Discos\Tourist Trophy.iso'
& '.\Tourist Trophy.exe' --boot-test 'D:\Discos\Tourist Trophy.iso'
& '.\Tourist Trophy.exe' --ruta 11 11 'D:\Discos\Tourist Trophy.iso'
```

La opción `--ruta` indica pulsaciones de circuito y moto desde la selección inicial de Arcade. El guion recorre los menús originales y cede el control durante la carga. Confirma con W o A del mando. Los índices pueden repetirse al dar la vuelta en un selector. El doble clic normal deja el control manual desde el principio.

Versión experimental. La prueba de arranque sin ventana no verifica la interacción, el guardado ni una vuelta completa. No se ha comprobado todo el catálogo.
