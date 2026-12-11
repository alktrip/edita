# Preferencias y atajos

## Preferencias

{{actionPreferences}} agrupa las opciones en páginas. Los cambios se aplican al pulsar Aceptar. La
mayoría de las opciones se describen en el capítulo de su función; esto es un resumen.

![El diálogo de Preferencias](images/preferences.png)

| Página | Opciones |
|---|---|
| General | Idioma de la interfaz (cambia al reiniciar), apariencia (claro, oscuro o seguir al sistema), instancias, diálogos de archivos de Edita, barra de estado, página de inicio y barra de pestañas. |
| Barra de herramientas | Ocultarla y el tamaño de sus iconos. |
| Edición | Resaltado de la línea actual, cursor, edición múltiple, espacio virtual, desplazar más allá de la última línea, copiar la línea sin selección, letra monoespaciada del sistema, mostrar espacios y fines de línea, guías de sangría, vista previa de colores, paréntesis por colores, ruta de navegación, encabezado fijo y ajuste de línea (con el que empiezan los documentos nuevos, su sangría y su símbolo). |
| Márgenes | Números de línea, estilo del plegado, líneas de margen, margen de marcadores, historial de cambios, número de la línea actual, cambios de Git, Git en el explorador, blame y marcas en la barra de desplazamiento. |
| Documento nuevo | Fin de línea, codificación y lenguaje de los documentos nuevos, y la carpeta de los diálogos de abrir y guardar. |
| Archivos recientes | Número de archivos recientes, submenú y cómo se muestran sus nombres. |
| Asociación de archivos | Las extensiones que se abren con Edita desde el administrador de archivos (ver abajo). |
| Tabulación y sangría | Ancho de tabulación, tabulaciones o espacios, Retroceso quita sangría y sangría automática, para todos los lenguajes o para cada uno. |
| Lenguaje | El menú Lenguaje compacto (agrupado por inicial) o con todos seguidos, los lenguajes que no salen en él y si la barra invertida escapa caracteres en SQL. |
| Autocompletado | Cuándo mostrar la lista, a partir de cuántos caracteres, fragmentos con Tab, ayuda de parámetros y el cierre automático de paréntesis, comillas y etiquetas. |
| Resaltado | Resaltado inteligente y sus opciones, etiqueta HTML/XML pareja y las opciones de los estilos de token. |
| Búsqueda | La barra de buscar en línea, rellenar el campo de búsqueda con la selección, la confirmación de Reemplazar todo en todos los documentos y la fuente del diálogo Buscar. |
| Impresión | Números de línea, colores, saltos de página, márgenes, cabecera y pie. |
| Copias de seguridad | Sesión, modo snapshot, la copia de la versión anterior al guardar y la extensión de los archivos de sesión. |
| Delimitadores | Los caracteres que también forman parte de una palabra (para el doble clic, «solo palabras completas», el resaltado inteligente…) y los delimitadores de Ctrl+doble clic, en una línea o en varias. |
| Rendimiento | Desde qué tamaño un archivo es grande (por defecto 200 MB): se abre sin colores y, si no se permiten, sin autocompletado, resaltado inteligente, paréntesis pareja ni enlaces; y si se abre sin ajuste de línea. |
| Nube y enlaces | Una carpeta (sincronizada, por ejemplo) donde guardar toda la configuración, que se usa al reiniciar; y los enlaces: si se marcan, subrayados o no, con recuadro al pasar el ratón y otros esquemas además de http, https, ftp, file y mailto. |
| Buscador | El buscador de **Editar › Sobre la selección › Buscar en internet**. |
| Varios | Detección de cambios hechos por otros programas, detección de la codificación, juego de caracteres por defecto, la shell de la terminal y la búsqueda de versiones nuevas de Edita al arrancar. |
| Servidores de lenguaje | Activarlos o desactivarlos, las pistas al final de las líneas y la orden de cada servidor. |
| Formato | Dar formato al guardar y la herramienta de formato de cada lenguaje (ver [Dar formato](03-editing.md#dar-formato)). |
| Ortografía | El corrector ortográfico, sus diccionarios y si en el código se revisan solo los comentarios y las cadenas (ver [Ortografía](03-editing.md#ortografia)). |

### Asociación de archivos

Como en Notepad++: a la izquierda, los grupos de extensiones y las de cada grupo; **→** asocia la
extensión elegida con Edita y **←** quita la asociación (también con doble clic). En el grupo
*personalizada* se escribe cualquier otra extensión. Cada cambio se hace al momento, sin esperar a
Aceptar, y solo para tu usuario: no hace falta ser administrador.

En Linux los programas se asocian a un tipo de archivo y no a una extensión. Por eso, al asociar
`.cpp` también se abren con Edita los `.cc` y los `.cxx`, que son del mismo tipo. Edita se
convierte en el programa por omisión de ese tipo en `~/.config/mimeapps.list` y aparece en
**Abrir con**. Al quitar la asociación vuelve el programa que había antes. Una extensión que no es
de un tipo de texto (o que no tiene tipo) recibe uno propio, en
`~/.local/share/mime/packages/edita-associations.xml`; para eso hace falta `update-mime-database`,
del paquete shared-mime-info. Con el AppImage, Edita escribe además su `edita.desktop` en
`~/.local/share/applications`, con la ruta del AppImage; si después lo mueves o lo cambias por otra
versión, Edita corrige la ruta al abrirse. Los paquetes .deb y de AUR ya instalan ese archivo.

Algunos escritorios guardan su elección en un archivo propio (`kde-mimeapps.list`,
`gnome-mimeapps.list`) que manda sobre `mimeapps.list`. Si un tipo sigue abriéndose con otro
programa, elige Edita en **Abrir con** del administrador de archivos.

## Asignación de atajos

{{actionShortcutMapper}} cambia los atajos de teclado. Sus pestañas:

- **Menú principal**: todas las órdenes de los menús, con su menú como categoría.
- **Macros**: las macros guardadas.
- **Órdenes de Ejecutar**: las órdenes guardadas en el [menú Ejecutar](12-macros.md#el-menu-ejecutar).
- **Órdenes de plugins**: las órdenes de los plugins.
- **Órdenes de Scintilla**: las teclas del propio editor (moverse por palabras, borrar líneas,
  seleccionar…).

Escribe en el filtro para encontrar una orden. **Modificar** (o un doble clic) pide la combinación
nueva: púlsala. **Borrar** quita el atajo, y **Eliminar** quita una macro. Los cambios se aplican y
se guardan al momento. Si otra orden ya usa la combinación, Edita avisa y ofrece quitársela.

Los atajos se guardan en `~/.config/edita/shortcuts.xml` con el formato de Notepad++ (solo los que
difieren de los de serie). Este manual muestra siempre los atajos actuales.

## El menú contextual

El menú del clic derecho en el editor es el de `contextMenu.xml`, con el mismo formato que en
Notepad++ (al principio trae el de serie de Notepad++). {{actionEditContextMenu}} lo abre para
cambiarlo; los cambios se ven la próxima vez que se abre el menú, después de guardar. Cada
`<Item>` es una orden:

- `id="42001"`: por su número de Notepad++; `id="0"` es un separador.
- `MenuEntryName="Edit" MenuItemName="Cut"`: por su menú y su nombre en inglés (los de Notepad++),
  o con los nombres de los menús de Edita en el idioma que usas.
- `PluginEntryName="MIME Tools" PluginCommandItemName="Base64 Encode"`: una orden de un plugin.
- `FolderName="…"` la pone en un submenú, e `ItemNameAs="…"` le da otro nombre.

Lo que Edita no tiene, o los plugins que no están instalados, no salen.

El menú de las pestañas funciona igual con `tabContextMenu.xml` (dentro de `<TabContextMenu>`), como
en Notepad++, pero solo mientras ese archivo existe: sin él, Edita usa su propio menú de pestañas.
{{actionEditTabContextMenu}} lo crea la primera vez (con el ejemplo de Notepad++) y lo abre. Para
volver al menú de siempre, borra el archivo.

## Archivos de configuración

Edita guarda su configuración en `~/.config/edita/` (o en `$XDG_CONFIG_HOME/edita/`). Los archivos tienen el mismo formato que los de Notepad++:

| Archivo o carpeta | Contenido |
|---|---|
| `config.xml` | Las preferencias. |
| `session.xml` | Los documentos de la última sesión. |
| `langs.xml` | Los lenguajes: extensiones, palabras clave y símbolos de comentario. |
| `stylers.xml`, `themes/` | El tema de serie y los temas que cambiaste. |
| `shortcuts.xml` | Atajos y macros. |
| `contextMenu.xml` | El menú del clic derecho en el editor. |
| `tabContextMenu.xml` | El menú del clic derecho en las pestañas (opcional). |
| `fileAssociations.xml` | Las extensiones asociadas y el programa que tenía antes cada tipo. Va siempre en `~/.config/edita/`, también con la configuración en la nube. |
| `personalDictionary.txt` | Las palabras que añadiste al diccionario. |
| `userDefineLang.xml`, `userDefineLangs/` | Los lenguajes definidos por el usuario. |
| `autoCompletion/` | Tus archivos de API para el autocompletado. |
| `snippets/` | Tus fragmentos. |
| `backup/` | Las copias de los documentos sin guardar (modo snapshot). |
| `plugins/` | Los plugins instalados y su configuración. |
| `npp-import/` | Copias de los archivos que reemplazó **Importar desde Notepad++**. |

Para empezar con la configuración de serie, cierra Edita y cambia el nombre de la carpeta. Para
tener varias configuraciones independientes, arranca Edita con otro `XDG_CONFIG_HOME`.

## Importar desde Notepad++

{{actionImportFromNpp}} (en **Configuración › Importar**) trae tu configuración de Notepad++ a Edita
en un solo paso. La primera vez que Edita arranca y la encuentra, pregunta si quieres importarla; la
página de inicio también tiene un enlace. Edita la busca en Wine (`~/.wine`, `$WINEPREFIX`, `~/.local/share/wineprefixes`,
Bottles y PlayOnLinux) y en las particiones de Windows montadas en `/media`, `/run/media` o `/mnt`.
Si no la encuentra, copia la carpeta `%APPDATA%\Notepad++` desde Windows (escribe `%APPDATA%` en
la barra de direcciones del Explorador) y elígela con **Elegir carpeta…**. Para un Notepad++
portable, elige la carpeta de `notepad++.exe`.

Elige qué importar:

- **Atajos, macros y órdenes de Ejecutar** (`shortcuts.xml`): se añaden a los tuyos. Una macro con
  el mismo nombre que una tuya la reemplaza. Las órdenes de Ejecutar que solo funcionan en Windows
  (con `.exe`, `C:\` o `%VARIABLE%`) se dejan fuera, y el informe las enumera. Los atajos de los
  plugins de Notepad++ pasan a los mismos plugins de Edita.
- **Colores y fuentes del tema predeterminado** (`stylers.xml`) y **menú contextual del editor**
  (`contextMenu.xml`): reemplazan a los de Edita.
- **Temas**, **lenguajes definidos por el usuario**, **analizadores de la lista de funciones** y
  **archivos de autocompletado**: se añaden. Los que Edita ya trae no se importan, porque Edita
  tiene una versión más nueva.

Los archivos de Edita que se reemplazan se guardan antes en `~/.config/edita/npp-import/`, en una
carpeta con la fecha y la hora. El informe dice qué se importó, qué no y por qué. Edita ofrece
reiniciar para usar los atajos, estilos y menús nuevos. Los temas y los lenguajes se pueden usar
enseguida.
