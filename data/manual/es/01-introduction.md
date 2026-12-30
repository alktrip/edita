# Introducción

Edita es un editor de texto y de código fuente para Mac y Linux, inspirado en Notepad++. Usa el
mismo motor de edición que Notepad++ (Scintilla y Lexilla, con expresiones regulares de Boost) y
una interfaz nativa en Qt 6. Lee los formatos de configuración de Notepad++ (`langs.xml`,
`stylers.xml`, temas, `shortcuts.xml`, lenguajes definidos por el usuario, archivos de
autocompletado), así que lo que ya sabes de Notepad++ también sirve aquí.

Además de lo que ofrece Notepad++, Edita incluye funciones de los editores modernos: paleta de
órdenes, servidores de lenguaje (diagnósticos, autocompletado, ir a la definición…), integración
con Git, comparación de archivos, fragmentos de código, terminal integrada y un probador de
expresiones regulares.

Este manual describe todas las funciones. Usa el campo de búsqueda que está sobre el índice para
encontrar un tema: no distingue mayúsculas ni acentos. Las órdenes de los menús aparecen con su
atajo actual, así que si cambias un atajo en {{actionShortcutMapper}}, el manual muestra el nuevo.

## Instalación

### Linux

Edita se publica para PC (**x86_64**) y para ARM de 64 bits (**arm64** o aarch64: Raspberry Pi 4 y
5, portátiles y servidores ARM). `uname -m` en una terminal dice cuál es tu equipo. En x86_64
funciona en Ubuntu 22.04 o posterior, Debian 12 o posterior, Fedora 36 o posterior, openSUSE
Tumbleweed y la mayoría de las distribuciones actuales. En arm64 necesita Ubuntu 24.04, Debian 13,
Raspberry Pi OS 13 (trixie), Fedora 40 o posteriores.

- **Debian, Ubuntu, Linux Mint:** instala el paquete `.deb` con `sudo apt install ./edita_*.deb`.
- **Fedora, openSUSE y compatibles:** instala el `.rpm` con `sudo dnf install ./edita-*.rpm` (en
  openSUSE, `sudo zypper install ./edita-*.rpm`).

Los paquetes dejan Edita en el menú de aplicaciones y en **Abrir con**. En cualquier otra
distribución usa el **AppImage**, un solo archivo que no se instala:

1. Descarga `Edita-<versión>-x86_64.AppImage` (o `-aarch64.AppImage`) de la página de Releases del proyecto.
2. Dale permiso de ejecución: clic derecho › Propiedades › Permitir ejecutar, o en una terminal
   `chmod +x Edita-*.AppImage`.
3. Ábrelo con doble clic o desde una terminal.

También puedes compilar Edita desde el código con CMake (Qt 6, un compilador de C++20 y Ninja);
el archivo `README.md` del proyecto explica los pasos y los paquetes necesarios.

### macOS

Edita funciona en Mac con procesador Apple o Intel, con macOS 12 o posterior. La versión para Mac es
preliminar: su archivo `.dmg` está en la versión de desarrollo, *continuous*, de la
[página de Releases](https://github.com/alktrip/edita/releases/tag/continuous).

1. Abre `Edita-<versión>-macos-universal.dmg` y arrastra Edita a **Aplicaciones**.
2. La primera vez, macOS avisa de que no puede verificar la aplicación. Ábrela desde
   **Ajustes del Sistema › Privacidad y seguridad › Abrir igualmente**.

En Mac, la configuración está en `~/Library/Preferences/edita/`: es la carpeta que corresponde donde
este manual dice `~/.config/edita/`. Python Script todavía no está en la versión para Mac.

## Iniciar Edita

Ejecuta `edita` para abrir el editor. En la línea de órdenes puedes pasar archivos y opciones:

```
edita [archivos…] [-n línea] [-c columna] [--nosession] [--multiInst] [--openSession archivo]
```

| Opción | Significado |
|---|---|
| `archivos…` | Los archivos que se abren. Las carpetas no se abren como archivos. |
| `-n línea` | Pone el cursor en esa línea del (último) archivo. |
| `-c columna` | Pone el cursor en esa columna. |
| `--nosession` | Ni restaura ni guarda la sesión (los archivos que estaban abiertos). |
| `--multiInst` | Abre otra ventana aunque Edita ya esté abierto. |
| `--openSession archivo` | Abre los archivos de un archivo de sesión (ver [Sesiones con nombre](02-files.md#sesiones-con-nombre)). |

Edita funciona como **una sola instancia**: si ya hay una ventana abierta, los archivos que abras
desde el administrador de archivos o desde la línea de órdenes se abren como pestañas en esa
ventana. Para abrir siempre otra ventana, cambia **Instancias** en {{actionPreferences}} (página
General) o usa `--multiInst`.

Al arrancar, Edita restaura la sesión anterior: los archivos que estaban abiertos, la posición
del cursor en cada uno y los documentos que nunca se guardaron (ver
[Sesiones y copias de seguridad](02-files.md#sesiones-y-copias-de-seguridad)).

## La ventana

De arriba abajo, la ventana de Edita tiene estas partes:

![La ventana de Edita con el Explorador de carpetas](images/window.png)

- **Barra de menús**: todas las órdenes están en un menú. También aparecen en la
  [paleta de órdenes](05-views.md#paleta-de-ordenes).
- **Barra de herramientas**: botones para las órdenes más usadas (nuevo, abrir, guardar, cortar,
  copiar, pegar, deshacer, buscar, zoom, ajuste de línea, mostrar todos los caracteres, paneles y
  macros). Se puede ocultar o hacer más pequeña en {{actionPreferences}}.
- **Barra de pestañas**: una pestaña por documento abierto. Un punto en la pestaña indica que el
  documento tiene cambios sin guardar. Arrastra las pestañas para cambiarlas de orden; el clic
  central cierra una pestaña y el clic derecho muestra un menú con más órdenes (cerrar las demás,
  copiar la ruta, abrir la carpeta que la contiene o una terminal en ella…).
- **Ruta de navegación** (opcional): las carpetas, el archivo y la clase y la función donde está
  el cursor. Pulsa una carpeta para ver la lista de sus archivos, o el archivo o un símbolo para
  ver la lista de los símbolos del documento, con buscador.
- **Editor**: el texto, con los números de línea, un margen para los marcadores y otros símbolos,
  el margen del historial de cambios y el de plegado.
- **Paneles**: alrededor del editor se pueden mostrar la Lista de documentos, la Lista de
  funciones, el Explorador de carpetas, el Mapa del documento, los Resultados de búsqueda,
  Problemas y la Terminal (ver [Vistas y paneles](05-views.md)).
- **Barra de estado**: el lenguaje, la posición del cursor, la selección, el fin de línea, la
  codificación, la sangría y el modo insertar/sobrescribir.

### La barra de estado

Casi todos los campos de la barra de estado son botones:

| Campo | Al pulsarlo… |
|---|---|
| Lenguaje | Elige el lenguaje del resaltado de sintaxis en una lista con buscador. |
| `Lín: … Col: …` | Va a una línea ({{actionGoTo}}). |
| Fin de línea | Convierte los fines de línea a Windows (CR LF), Unix (LF) o Macintosh (CR). |
| Codificación | Vuelve a abrir el archivo con otra codificación o lo convierte. |
| Sangría | Elige tabulaciones o espacios y el ancho de la sangría. |
| `INS` / `SOB` | Cambia entre insertar y sobrescribir (también con la tecla Insert). |

## La página de inicio

Cuando no hay documentos abiertos, Edita muestra la página de inicio en lugar de un documento
vacío. Tiene accesos para crear un archivo y abrir un archivo o una carpeta, los archivos y las
carpetas recientes, la apariencia (claro, oscuro o seguir al sistema, y el tema de colores) y una
lista de atajos útiles. Empieza a escribir para hacerlo en un documento nuevo, o pulsa Esc para
cerrar la página.

La página se abre en cualquier momento con {{actionWelcomePage}}, y se desactiva con la casilla
que está al pie de la página o en {{actionPreferences}} (página General).

## Obtener ayuda

- {{actionUserManual}} abre este manual. Las flechas van atrás y adelante por las páginas que
  visitaste; la casa va al primer capítulo. En un diálogo o un panel (Buscar, Preferencias, la
  lista de funciones, la terminal…), {{key:actionUserManual}} abre directamente el apartado que
  lo explica; si el diálogo no deja usar otras ventanas, el manual se abre encima de él. {{key:actionCommandPalette}} abre la paleta de
  órdenes, la forma más rápida de encontrar una orden cuando no recuerdas en qué menú está.
- {{actionAbout}} muestra la versión de Edita, con la arquitectura (x86_64 o arm64), cómo la instalaste (AppImage, .deb, .rpm) y la compilación. Dice si hay una versión nueva y tiene enlaces a la página del proyecto, el manual, reportar un problema, el catálogo de plugins y las notas de la versión. **Copiar la información de la versión** la deja lista para pegar en un reporte. La pestaña **Componentes** lista los proyectos sobre los que está hecho Edita, con su versión y su licencia, y **Licencia** muestra el texto de la GPL.
- {{actionCheckForUpdates}} pregunta si hay una versión nueva. Edita también lo comprueba al
  arrancar: cada día en una beta y cada 15 días en una versión estable (se cambia en
  {{actionPreferences}}, página Varios). Una versión estable solo avisa de versiones estables; una
  beta avisa también de las betas nuevas. Si la hay, lo dice en la barra de avisos, con un botón
  para ir a su página de descarga y otro para omitir esa versión. Edita no se actualiza solo: solo
  pregunta a GitHub cuál es la última versión, sin enviar más dato que la versión que usas.
- {{actionReportProblem}} abre el formulario para informar de un error en GitHub, con tu versión
  y tu sistema ya escritos.
