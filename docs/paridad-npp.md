# Lo que tiene Notepad++ y Edita no

Fecha: 2026-11-05, revisado el 2026-11-11 con Notepad++ 8.9.9 ([fase 78](fase78.md)). Base: Notepad++ de `referencia/npp`, todas las órdenes del menú principal según su `english.xml` (339) y las páginas de Preferencias. Del lado de Edita, todas las acciones de sus menús (482, sacadas de la ventana real) y el menú contextual de las pestañas. Una orden cuenta como hecha si Edita tiene la misma (`IDM_*`) o una con el mismo nombre. Después se revisaron a mano las que tienen otro nombre: las codificaciones («Encode in UTF-8»), la búsqueda incremental (la barra de búsqueda en línea de la [fase 33](fase33.md)), cerrar a la izquierda o a la derecha y copiar la ruta (en el menú de las pestañas), y los archivos recientes.

**Resultado:** en la primera revisión Edita tenía unas 220 de las 339 órdenes. Las que faltaban se hicieron después (✅), desde la [fase 67](fase67.md) hasta la [76](fase76.md). De lo que tiene sentido en Linux solo faltan cinco órdenes: el texto de derecha a izquierda (2) y los paneles de proyecto (3). Otras 20 no aplican o se descartaron. Las novedades de la 8.9.9 y posteriores están al final.

## Faltan, y tienen sentido en Linux

### Archivo y pestañas
| Orden de N++ | Qué hace |
|---|---|
| ✅ Close All Unchanged | Cierra los documentos sin cambios |
| ✅ Pin Tab / Close All BUT Pinned | Fijar pestañas (N++ 8.6) y cerrar todas menos las fijadas |
| ✅ Rename… | Cambia el nombre del archivo en disco |
| ✅ Move to Recycle Bin | Lo manda a la papelera (en Linux, la de freedesktop) |
| ✅ Open in Default Viewer | Lo abre con la aplicación del sistema |
| ✅ Move Tab Forward/Backward, Move to Start/End | Mover la pestaña |
| ✅ 1st…9th Tab, First Tab, Last Tab | Ir a la pestaña N (Ctrl+1…9 en N++) |
| ✅ Apply Color 1…5 / Remove Color | Colores de pestaña |
| ✅ Open/Move in New Instance | Abrir el documento en otra ventana de Edita |

### Editar
| Orden de N++ | Qué hace |
|---|---|
| ✅ Increase/Decrease Line Indent | En el menú (Tab y Mayús+Tab ya lo hacen en el editor) |
| ✅ Begin/End Select (y en modo columna) | Marcar el inicio y el fin de una selección larga sin arrastrar |
| ✅ Date Time (short, long, customized) | Insertar fecha y hora; el formato se elige en Preferencias |
| ✅ Copy Current File Path/Filename/Dir. Path | En el menú Editar (hoy solo en el menú de la pestaña) |
| ✅ Copy All Filenames / File Paths | De todos los documentos abiertos |
| ✅ Multi-select: seleccionar la siguiente coincidencia (4 variantes ×2), deshacer la última añadida, saltar la actual | Selección múltiple como en VS Code (Ctrl+D) |
| ✅ Read-Only for All Documents / Clear | Solo lectura para todos |
| ✅ Search on Internet / Change Search Engine | Buscar la selección en la web (y página de Preferencias «Search Engine») |
| ✅ Open File / Open Containing Folder (de la selección) | Abrir la ruta seleccionada |
| ✅ Character Panel | Panel con la tabla ASCII y sus códigos |
| ✅ Clipboard History | Panel con lo último copiado |
| ✅ Paste HTML/RTF Content, Copy/Cut/Paste Binary Content | Pegar el formato enriquecido como texto, y copiar texto con caracteres NUL |
| Text Direction RTL/LTR | Texto de derecha a izquierda (árabe, hebreo) |
| ✅ Redact Selection | Tapar la selección con █ |

### Buscar
| Orden de N++ | Qué hace |
|---|---|
| ✅ Find characters in range… | Buscar caracteres por rango de código (no ASCII, de control…) |

### Ver
| Orden de N++ | Qué hace |
|---|---|
| ✅ Toggle Full Screen Mode (F11) | Pantalla completa |
| ✅ Post-It (F12) | Ventana sin barras ni bordes |
| ✅ Always on Top | Siempre visible |
| ✅ Synchronize Vertical/Horizontal Scrolling | Desplazar las dos vistas juntas |
| ✅ Summary… | Líneas, palabras, caracteres, tamaño, fechas del documento |
| ✅ Monitoring (tail -f) | Seguir un archivo de registro que crece |
| ✅ Show Non-Printing Characters, Show Control Characters & Unicode EOL | Las opciones de símbolos nuevas de N++ 8.x |
| Project Panel 1…3 | Los paneles de proyecto (`.workspace` de N++) |

### Configuración, Macro, Ayuda
| Orden de N++ | Qué hace |
|---|---|
| ✅ Import plugin(s)… / Import style theme(s)… | Instalar un plugin o un tema desde un archivo |
| ✅ Modify Shortcut/Delete Macro… | Editar las macros guardadas (para el menú Ejecutar ya existe) |
| ✅ Edit Popup ContextMenu | Personalizar el menú contextual (`contextMenu.xml`) |
| ✅ Generate MD5/SHA-1/SHA-256/SHA-512 | Calcular hashes del texto, de archivos o de la selección |
| ✅ Toggle macro record | Empezar y parar con una sola orden |
| ✅ Function Parameters Previous/Next Hint | Recorrer las sobrecargas en la ayuda de parámetros |
| ✅ Debug Info… | La versión, el sistema, los plugins y la configuración, para copiar en un reporte |
| ✅ Command Line Arguments… | La ayuda de la línea de órdenes |
| ✅ Home / Project Page / Online Manual / Forum | Enlaces (en Edita: el repositorio, las discusiones y los reportes) |

### Páginas de Preferencias que faltan
| Página de N++ | Qué tiene |
|---|---|
| ✅ Toolbar | Ocultar la barra, tamaño de los iconos |
| ✅ Language | Menú de lenguajes compacto y lenguajes ocultos del menú |
| ✅ Multi-Instance & Date | El formato de la fecha y hora personalizada |
| ✅ Delimiter | Qué caracteres forman una palabra (doble clic, resaltado) |
| ✅ Performance | Los límites para archivos grandes (Edita los tiene, sin página) |
| ✅ Cloud & Link | Configuración en una carpeta de la nube; enlaces que se pueden pulsar |
| ✅ Search Engine | El buscador de «Search on Internet» |
| ✅ File Association | Asociar extensiones con Edita (en Linux, el tipo MIME del escritorio) |

## Novedades de Notepad++ 8.9.9

| Novedad | Qué hace |
|---|---|
| ✅ Highlight all matches while typing | Casilla junto a «Buscar»: resalta lo que coincide mientras el diálogo está abierto |
| ✅ After replacing, don't move to the following occurrence | La opción pasó de Preferencias a una casilla junto a «Reemplazar» |
| ✅ Scintilla 5.6.9, Lexilla 5.5.5, boost 1.92 | Las versiones de los componentes |
| ✅ Lista de funciones de Bash, INI y PowerShell; escapes de R; puntos de los espacios con el zoom | Arreglos pequeños |

## Novedades de Notepad++ 8.9.9.1 y posteriores (hasta el 7 de diciembre de 2026)

Revisadas en las fases [102](fase102.md), [103](fase103.md) y [115](fase115.md).

| Novedad | Qué hace |
|---|---|
| ✅ Highlight all matches for Find dialog (8.9.9.1) | Ya estaba desde la fase 78 |
| ✅ Estilo USERLITERAL de C++ | Los literales de usuario (`10_km`) con su color en el modelo y en todos los temas |
| ✅ Recortar espacios sin mover la vista | También al ordenar líneas y convertir tabuladores |
| ✅ Ordenar pestañas respeta las fijadas | En Ventana › Ordenar por y en el diálogo Ventanas |
| ✅ Actualizar los estilos del usuario desde el modelo (`updateStylesXml`, de antes) | Lo nuevo de los estilos llega al `stylers.xml` y a los temas copiados |
| ✅ Ajuste de línea por documento (c3ed07bda) | Ver › Ajuste de línea cambia el del documento actual; la preferencia, el de los nuevos; se guarda en la sesión ([fase 103](fase103.md)) |
| ✅ Lista de funciones de Bash con `<<'EOF'` | El `bash.xml` de N++ |
| ✅ Iconos de estado iguales en pestañas y Lista de documentos | Con un icono propio para Seguimiento |
| ✅ Structured Text en Deep Black | El tema de N++ |
| ✅ Structured Text en todos los temas (6a5127c0a) | Los 20 temas que vienen de N++ ([fase 115](fase115.md)) |
| ✅ Autocompletado de rutas con nombres CJK (b32f629d8) | También con acentos y «_» |
| ✅ Sin lentitud al escribir cuando nada coincide con la API (d8602570e) | La lista no se le pasa a Scintilla |
| ✅ El editor no pierde el foco al cerrar una pestaña con el clic central (907276dab) | Ya era así; con prueba |

## No aplican en Linux, o se descartaron

| Orden de N++ | Por qué |
|---|---|
| Explorer, cmd, PowerShell (abrir la carpeta del archivo) | De Windows; en Edita, Archivo › Abrir la carpeta contenedora tiene el administrador de archivos y la terminal ([fase 69](fase69.md)) |
| Read-Only Attribute in Windows | El atributo de Windows; en Linux son los permisos |
| Set Updater Proxy… | Edita usa el proxy del sistema |
| Get More Plugins, Notepad++ User Defined Languages Collection | Enlaces al sitio de N++ (los plugins de Edita llegan por su catálogo) |
| Distraction Free Mode | Descartado (el «modo Zen»: decisión del proyecto) |
| Validate shortcuts.xml | Interna de N++ |
