# Fase 126 — La Lista de funciones ya no se cuelga con un `mainExpr` vacío

Fecha: 2026-12-26

## Qué cambió en Notepad++

Notepad++ corrigió un ciclo infinito en la Lista de funciones (commit `fe922d8ae`, 23 de diciembre de 2026). Si un analizador de `functionList` tiene un `<classRange>` con el atributo `mainExpr` vacío, la búsqueda de zonas de clase coincide con la cadena vacía. Esa coincidencia mide cero caracteres, la búsqueda siguiente empieza en el mismo sitio y el programa nunca sale del ciclo.

La corrección: `FunctionZoneParser::classParse` sale sin buscar cuando la expresión está vacía.

## Edita

`FunctionZoneParser::classParse` en `src/ui/FunctionParser.cpp` es una traducción del mismo código y tenía el mismo error. Un archivo de `functionList` hecho a mano, o uno de un plugin, con `mainExpr=""` dejaba a Edita sin responder al abrir un documento de ese lenguaje.

Se aplica la misma condición que en Notepad++: sin expresión, no hay zonas de clase que buscar.

## Pruebas

En `tests/tst_panels.cpp`, `classRangeWithEmptyMainExpr`: un analizador de zonas con `mainExpr` vacío analiza un texto con una clase y termina sin encontrar funciones. Sin la corrección, la prueba no termina.
