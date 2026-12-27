# Fase 126 — Protección de la Lista de funciones ante un `mainExpr` vacío

Fecha: 2026-12-26

## Qué cambió en Notepad++

Notepad++ corrigió un ciclo infinito en la Lista de funciones (commit `fe922d8ae`, 23 de diciembre de 2026). Si un analizador de `functionList` tiene un `<classRange>` con el atributo `mainExpr` vacío, la búsqueda de zonas de clase coincide con la cadena vacía. Esa coincidencia mide cero caracteres, la búsqueda siguiente empieza en el mismo sitio y el programa nunca sale del ciclo.

La corrección: `FunctionZoneParser::classParse` sale sin buscar cuando la expresión está vacía.

## Edita

`FunctionZoneParser::classParse` en `src/ui/FunctionParser.cpp` es una traducción del mismo código y tiene el mismo ciclo. Pero en Edita **no se podía provocar desde los archivos de configuración**: `FunctionParsers::load` solo crea un analizador de zonas cuando `<classRange>` tiene un `mainExpr` no vacío. Con `mainExpr=""` el `<classRange>` se ignora. Solo se llegaba al ciclo construyendo el analizador desde código con una expresión vacía.

Se aplica la misma condición que en Notepad++ como protección: sin expresión, no hay zonas de clase que buscar. Así `classParse` no depende de que quien lo llama haya filtrado la expresión.

Se comprobó además que una expresión no vacía que coincide con cero caracteres (`x*`) no provoca el ciclo: el analizador termina sin encontrar nada, con y sin símbolos de apertura y cierre.

Esto se descubrió en la prueba a mano de la 1.0.1 (fase 127). Hasta entonces, esta página decía que un `functionList` hecho a mano con `mainExpr=""` dejaba a Edita sin responder. No era cierto.

## Pruebas

En `tests/tst_panels.cpp`, `classRangeWithEmptyMainExpr`: un analizador de zonas con `mainExpr` vacío analiza un texto con una clase y termina sin encontrar funciones. Sin la corrección, la prueba no termina (el analizador se construye desde código, sin pasar por el cargador de XML).
