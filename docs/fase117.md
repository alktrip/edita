# Fase 117 — Pruebas de robustez con archivos dañados

Fecha: 2026-12-07

## Por qué

Edita lee muchos formatos que vienen de fuera: sesiones, `shortcuts.xml`, menús contextuales, archivos de API, temas, `langs.xml`, lenguajes definidos por el usuario, snippets, el catálogo de plugins y su firma, JSON, YAML, CSV. Un archivo truncado, de otra versión o editado a mano no debe cerrar el editor ni dejarlo en un estado imposible. Con las funciones congeladas hasta la 1.0, conviene buscar estos fallos antes que los usuarios.

## Qué se hizo

- `tests/tst_robustness.cpp`: fuzzing por mutación, determinista. Un `Mutator` (mt19937) aplica ocho tipos de cambio a un archivo válido: cortar, borrar, duplicar o repetir un trozo, cambiar bytes, insertar bytes al azar o fichas del formato (`<`, `"`, `${`, números enormes…), e invertir mayúsculas. Cada lector recibe la semilla y sus variantes. Las comprobaciones son que no se cierre y que lo que devuelve tenga sentido: colores de pestaña en rango, tamaño de archivo correcto, un diff con índices dentro del texto, un JSON que se vuelve a leer igual, y una firma que solo valida si su firma y su comentario de confianza no cambiaron.
- Variables: `EDITA_FUZZ_ITERATIONS` (300 por omisión, lo que corre en la CI) y `EDITA_FUZZ_SEED` (20261207). Si una variante falla, se guarda junto con `.failed` para reproducirla.
- Las semillas largas están en `tests/fixtures/robustness/`. Con cadenas crudas en el `.cpp`, moc no generaba nada.

## Lo que encontró

Con AddressSanitizer y UndefinedBehaviorSanitizer (3000 iteraciones, semillas 1 y 7) apareció un caso de comportamiento indefinido: un snippet con un tabstop enorme (`$99999999999`) desbordaba un `int` al leer el número (`Snippet.cpp`). Ahora el número se queda en `snippet::kMaxTabstop` (1 000 000). La prueba `hugeTabstopNumbers` de `tst_snippets` lo cubre.

Ningún lector se cerró ni devolvió datos imposibles en las ejecuciones normales de 20 000 iteraciones con las semillas 1, 2 y 3.

## Verificación

- GCC: 82/82. clang: 70/70. GCC 12 + Qt 6.8.3 (`ci12.sh`): 81/81.
- `tst_robustness` y `tst_snippets` con ASan/UBSan, semillas 1, 7 y 42 con 3000 iteraciones: sin errores.
