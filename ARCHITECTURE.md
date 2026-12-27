# Arquitectura

Windows x64, C++20, Clang y Ninja. El cargador PAL lee la ISO de solo lectura. El arranque SCES y el programa CORE son espacios separados. El segundo contiene dos segmentos en 0x100000 y 0x57c600. El empaquetado de CORE carece de cabecera ELF. El índice distingue ambas imágenes.

* El recompilador traduce bloques EE a C++ y los enlaza en coretest.exe. El manifiesto core_menu.txt enumera entradas alcanzadas. LocalStep solo amplía la cobertura durante el diagnóstico. La siguiente compilación las incorpora estáticamente.
* Machine mantiene registros, RAM, DMA y servicios. Flow coordina hilos, SIF, módulos IOP y entrada XInput mediante DBCMAN y DS2U_D. Hay servicios parciales, incluidos PBGM y SPU2.
* Las traducciones VU0 y VU1 son parciales. Los cálculos de iluminación, proyección, saturación y conversión FPU requieren comparar resultados. Ghidra ayuda a localizar flujos EE. No deducir precisión de MMI, latencias, registros superiores o microprogramas VU del pseudocódigo.
* El GS procesa GIF y VIF en CPU. Se conserva para depurar transferencias, profundidad y orden de lecturas. Una migración a Direct3D o Vulkan requiere medir primero el coste y validar lecturas de VRAM y mezcla. La presentación de 1080p interpolada es independiente de los fotogramas internos PAL.
* Ghidra, SQLite y PCSX2 quedan fuera del ejecutable. El índice almacena símbolos, etiquetas, referencias y funciones. Las direcciones de bloques recompilados se guardan aparte. El proyecto de análisis y sus derivados permanecen en local.
* El estado de HI y LO se guarda en el orden HI0, LO0, HI1, LO1. PMULTH y PMADDH conservan ocho productos de 16 bits con signo y devuelven cuatro resultados de 32 bits. Se contrastó el reparto con [PCSX2 MMI](https://github.com/PCSX2/pcsx2/blob/master/pcsx2/MMI.cpp) y la selección de VMADDA y VMSUBA con [PCSX2 VUops](https://github.com/PCSX2/pcsx2/blob/master/pcsx2/VUops.cpp). La validación dinámica de registros queda pendiente.
* En 0x26BE80 Ghidra avisó de una lectura fuera del espacio mapeado. Las funciones automáticas y sus tipos son hipótesis. Las consultas de funciones por intervalo pueden ser ambiguas si el cuerpo está fragmentado.
