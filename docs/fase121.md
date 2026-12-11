# Fase 121 — Ofrecer la importación de Notepad++ al arrancar (para la 1.1)

Fecha: 2026-12-11 · Rama: `feature/importar-npp` (no se mezcla en `main` antes de la 1.0)

## Por qué

El asistente de la fase 120 sirve solo si se encuentra. Quien llega de Notepad++ abre Edita por primera vez sin saber que existe **Configuración › Importar › Importar desde Notepad++**. Edita ya sabe dónde buscar esa configuración (Wine, Bottles, particiones de Windows), así que puede ofrecerla él mismo.

## Qué se hizo

- **Al arrancar** (`main.cpp`, después de la sesión y de abrir los archivos, solo en la primera instancia), `MainWindow::offerNppImport(home)` busca con `nppimport::detect`:
  - Si encuentra una configuración, pregunta una vez: «Edita encontró tu configuración de Notepad++ en Wine (~/.wine). ¿Importar ahora…?». Si la respuesta es sí, abre el asistente con lo encontrado.
  - La pregunta queda anotada en `config.xml` (`<GUIConfig name="EditaNppImport" offered="yes"/>`) y no se repite, conteste lo que conteste.
  - Si no encuentra nada, no anota nada: volverá a mirar en el próximo arranque, por si se instala Notepad++ en Wine después.
- **Página de inicio**: una franja «¿Vienes de Notepad++? Importa tus atajos, macros, temas y lenguajes →», debajo de las tarjetas, que abre el asistente. Después de una importación que traiga algo se oculta y se anota `imported="yes"`.
- El menú, la franja y el aviso pasan por `MainWindow::showNppImport`. `setNppImportRunner` deja a las pruebas cambiar el diálogo por una función, como `setInstanceLauncher`.
- El manual (página de inicio e «Importar desde Notepad++», en inglés y español) y las traducciones.

## Pruebas

- `tst_importmenu`, `offerImportOnceAtStartup`:
  - sin Notepad++ no pregunta;
  - con Notepad++ en Wine pregunta una vez, y «no» no abre el asistente;
  - no vuelve a preguntar, tampoco en otra ventana con el mismo `config.xml`;
  - con una configuración nueva, «sí» abre el asistente con lo encontrado;
  - el menú usa el mismo camino.
- `tst_welcome`, `importFromNotepadPlusPlusLink`: la franja abre el asistente, se oculta al importar y no vuelve en la siguiente ventana.
- Captura en Xvfb de la página de inicio con la franja, con una configuración nueva.
- GCC: 83/83. clang: 83/83. GCC 12 + Qt 6.8.3: la CI de la rama.
