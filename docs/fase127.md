# Fase 127 — Preparar la 1.0.1

Fecha: 2026-12-26

## Qué lleva

La rama `release/1.0.1` sale de la etiqueta `v1.0.0` y solo lleva correcciones. Las funciones nuevas que esperan en `feature/paridad-npp` (Scintilla 5.7, Lexilla 5.6, modo sin distracciones, paneles de proyecto) van a la 1.1.

- Fase 123: un UDL con el nombre de un lenguaje incluido se conserva al restaurar la sesión (N++ #18755).
- Fase 126: protección en la Lista de funciones ante un `mainExpr` vacío (N++ fe922d8ae). En Edita no se podía provocar desde los archivos (ver fase126.md).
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

## Prueba a mano del AppImage

Con el `Edita-1.0.1-x86_64.AppImage` de la CI de la rama (ejecución 52016815906), una configuración aparte (`XDG_CONFIG_HOME`) y un `startup.py` de Python Script que pregunta a Edita desde dentro:

- `notepad.getVersion()` da `(1, 0, 1)`.
- **Sesión con un UDL «PowerShell»**: el documento vuelve como lenguaje del usuario (`LANGTYPE.USER`, no `POWERSHELL`). La palabra clave del UDL tiene su estilo (4).
- **Lista de funciones**: con un `functionList/ini.xml` del usuario cuyo `<classRange>` tiene `mainExpr=""`, Edita abre un `.ini`, muestra la Lista de funciones y sigue respondiendo.

La misma prueba con un Edita compilado antes de la fase 126 tampoco se cuelga. Por eso se revisó el cargador. Resultado: en Edita el ciclo de Notepad++ no se podía provocar desde los archivos, y las notas de la versión se corrigieron (fase126.md).

Otro hallazgo, de antes de la 1.0.1 y no relacionado con estas correcciones: un `startup.py` que pide `MENUCOMMAND.FILE_EXIT` cierra la ventana, pero el proceso no termina. Los scripts de inicio corren en `NPPN_READY`, antes de `QApplication::exec()`, y Qt ignora la orden de salir antes de que empiece el bucle de eventos. Queda para la 1.1.

## Antes de publicar

- [x] `ctest` completo con GCC: 82 de 82.
- [x] `ctest` completo con clang: 82 de 82.
- [x] `ctest` completo con GCC 12 (`build-portable/ci12.sh`): 81 de 81, sin `tst_recipes`, que en ese chroot falla siempre.
- [x] CI de la rama en verde (ejecución 52016815906), con las pruebas de aceptación en siete distribuciones. El fuzzing con la semilla 20261224 también pasa (ejecución 52016818488).
- [x] Prueba a mano del AppImage de la CI.
- [ ] El autor da el visto bueno. Entonces: fecha del metainfo, etiqueta `v1.0.1` y merge de la rama a `main`.
