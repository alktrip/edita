# Fase 127 — Preparar la 1.0.1

Fecha: 2026-12-26

## Qué lleva

La rama `release/1.0.1` sale de la etiqueta `v1.0.0` y solo lleva correcciones. Las funciones nuevas que esperan en `feature/paridad-npp` (Scintilla 5.7, Lexilla 5.6, modo sin distracciones, paneles de proyecto) van a la 1.1.

- Fase 123: un UDL con el nombre de un lenguaje incluido se conserva al restaurar la sesión (N++ #18755).
- Fase 126: la Lista de funciones ya no se cuelga con un `mainExpr` vacío (N++ fe922d8ae).
- El fuzzing nocturno da una hora a cada prueba (issue #1). Con los sanitizadores, `textFiles` tarda unos 6 minutos y QtTest corta a los 5. Las noches del 19 y el 24 de diciembre fallaron por ese límite, no por un error de lectura: la semilla 20261224 pasa completa en 369 s.

## Qué cambia en la rama

- `CMakeLists.txt`: versión 1.0.1, sin sufijo.
- `resources/edita.metainfo.xml.in`: `<release version="1.0.1">` con fecha provisional 2026-12-26. Si se publica otro día, se cambia la fecha.
- `packaging/release-notes/v1.0.1.md`: las notas, en español y en inglés.

## Otros arreglos de Notepad++ desde la base de Edita

Desde el 15 de diciembre, Notepad++ tiene 26 commits nuevos. Además del de la fase 126, estos arreglan fallos, y no afectan a Edita:

| Commit de N++ | Qué arregla | En Edita |
|---|---|---|
| 1c7b23e4e | Desbordamiento con un `fontSize` negativo en el Configurador de estilos | El tamaño se lleva a 0 antes de buscarlo en la lista (`StyleConfiguratorDialog`) |
| fcaaca3cb | Cierre al guardar con un tema inválido | `SyntaxManager::setTheme` conserva el tema anterior si el nuevo no carga |
| 59deaaefd | UDL anteriores a la 2.0 con `Delimiters` cortos | La lectura ya comprueba los límites |
| 5b8f339e2 | Cierre al quitar un UDL | Error del arreglo de UDL de N++; Edita los guarda en otro contenedor |
| 4cd56911a | Lista de documentos ordenada | Lo introdujo un cambio de N++ (#18774) que Edita no tiene |
| b8579aa2a | Índice fuera de rango en `Buffer` con un `langVal` inválido | `NPPM_SETCURRENTLANGTYPE` y `NPPM_SETBUFFERLANGTYPE` comprueban el rango, y `languageInfo()` acota el índice |

## Antes de publicar

- [ ] `ctest` completo con GCC.
- [ ] `ctest` completo con clang.
- [ ] `ctest` completo con GCC 12 (`build-portable/ci12.sh`).
- [ ] CI de la rama en verde, con las pruebas de aceptación.
- [ ] Prueba a mano del paquete de la CI: abrir, sesión con un UDL «PowerShell», Lista de funciones.
- [ ] El autor da el visto bueno. Entonces: fecha del metainfo, etiqueta `v1.0.1` y merge de la rama a `main`.
