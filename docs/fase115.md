# Fase 115 — Al día con Notepad++ (diciembre de 2026)

Fecha: 2026-12-07

## Por qué

Desde la fase 102, Notepad++ añadió 12 cambios a su rama principal (hasta `fa3c58a54`). Casi todos son correcciones de errores, así que entran en la congelación de funciones de la 1.0. Se revisaron uno por uno para ver cuáles le tocan a Edita.

## Qué cambió en Notepad++ y qué pasa en Edita

| Cambio en N++ | En Edita |
|---|---|
| El autocompletado de rutas no encontraba archivos con nombres en chino, japonés o coreano (b32f629d8, #16828) | **Edita tenía el mismo fallo: corregido.** También fallaba con acentos (`ábaco`) y con `_` |
| Cada tecla se notaba lenta con el autocompletado de funciones cuando ninguna palabra de la API coincidía (d8602570e, #18134) | **Edita tenía el mismo fallo: corregido** |
| Structured Text en todos los temas (6a5127c0a) | **Faltaba en los 20 temas que vienen de N++: hecho** |
| El editor perdía el foco al cerrar una pestaña con el clic central (907276dab, #18698) | Probado: en Edita no pasa. Las pestañas de Qt no toman el foco con el ratón. Queda una prueba |
| La ventana nueva aparecía fuera de la pantalla al arrastrar una pestaña a la derecha (2ccef4531, 373b4e9aa) | No aplica: Edita no abre otra ventana al soltar una pestaña fuera |
| Título equivocado del diálogo SHA-512 (edfdf0842) | En Edita ya era correcto: el título se arma con el nombre del algoritmo |
| Fugas de memoria al salir, DPI de la Lista de documentos, posición del diálogo Buscar con la barra de tareas a la izquierda | Solo de Windows |
| Guía de contribución, plantillas de issues | Del proyecto N++ |

## Qué se hizo

- **Autocompletado de rutas** (`AutoCompletion::showPathCompletion`). La lista va en el orden de `QDir`, que no es el orden byte a byte en que compara Scintilla. Con `SC_ORDER_PRESORTED`, la búsqueda binaria de Scintilla no encontraba `日本語.txt`, `ábaco.txt` ni `_privado.txt`. Ahora la lista se muestra con `SC_ORDER_CUSTOM` y después se vuelve al orden de siempre, como en N++.
- **Autocompletado de funciones** (`showAutoComplete`, tipo `Func`). Si ninguna palabra de la API empieza por lo escrito, no se muestra nada. Antes se le pasaba a Scintilla la lista entera, que con API grandes se procesaba en cada tecla.
- **Temas.** Se copió el bloque `fcST` de cada tema actualizado de N++ al tema de Edita con el mismo nombre, sin tocar nada más del archivo.

## Pruebas

- `tst_editing`:
  - `pathCompletionWithNonAsciiNames`: seis prefijos (`日`, `_p`, `áb`, `ñ`, `Ze`, `be`) eligen el archivo correcto, y el orden de la lista vuelve a `SC_ORDER_PRESORTED`.
  - `apiCompletionWithoutMatchShowsNothing`.

  Las dos fallaban antes de la corrección.
- `tst_viewtabs`, `middleClickCloseKeepsEditorFocus`: al cerrar con el clic central otra pestaña o la activa, el foco sigue en el editor.
- `tst_morelanguages`, `bundledThemesHaveEveryLexerOfTheModel`: cada tema incluido tiene todos los lenguajes de `stylers.model.xml`. Fallaba con 20 temas.
- Verificado con GCC, clang y GCC 12 + Qt 6.8.3.

La referencia de N++ (`referencia/npp`) queda en v8.9.9.1-46-gfa3c58a54.
