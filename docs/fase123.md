# Fase 123 — Un lenguaje del usuario gana al incluido del mismo nombre en la sesión

Fecha: 2026-12-15

## Qué cambió en Notepad++

Notepad++ corrigió el issue #18755 (commit `255987b08`, 8 de diciembre de 2026). La sesión guarda el lenguaje de cada documento por su nombre de menú. Al restaurarla, `getLangFromMenuName()` buscaba primero entre los lenguajes incluidos y después entre los definidos por el usuario. Un UDL llamado igual que un lenguaje incluido (por ejemplo «PowerShell») se perdía: el documento volvía al lenguaje incluido.

Ahora los UDL van primero. Es el mismo criterio que ya seguían las extensiones: la extensión de un UDL gana a la del lenguaje incluido.

## Edita

Edita tenía el mismo error en `MainWindow::restoreSession`: comprobaba primero `langTypeFromMenuName()` y solo si el nombre no era de un lenguaje incluido buscaba un UDL.

La corrección: si existe un UDL con ese nombre, se usa el UDL. Si no existe, la sesión sigue eligiendo el lenguaje incluido, como antes.

## Pruebas

En `tests/tst_udl.cpp`:

- `sessionPrefersUserLanguageWithBuiltinName`: un UDL llamado «PowerShell», elegido para un documento. Tras cerrar y restaurar la sesión, el documento sigue con el UDL y sus estilos. Falla sin la corrección.
- `sessionKeepsBuiltinLanguageWithoutUserLanguage`: sin ese UDL, PowerShell elegido a mano se restaura como el lenguaje incluido.
