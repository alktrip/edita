// This file is part of Edita.
// Copyright (C) 2026 Edita contributors
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

// Importar la configuración de Notepad++ (Configuración › Importar › Importar desde Notepad++…).
//
// Notepad++ guarda la configuración del usuario en %APPDATA%\Notepad++ (o junto a notepad++.exe
// en la versión portable) y los archivos de API en la carpeta del programa (autoCompletion\).
// Edita usa los mismos formatos y nombres en su carpeta de configuración, así que importar es
// copiar con cuidado:
//   - shortcuts.xml se mezcla: los atajos, macros y órdenes de Ejecutar de Notepad++ se añaden a
//     los de Edita; los plugins pasan de .dll a .so, y las órdenes que solo funcionan en Windows
//     (.exe, C:\…, %VARIABLE%) se dejan fuera y se cuentan en el informe;
//   - stylers.xml y contextMenu.xml se reemplazan, con copia de los de Edita;
//   - temas, lenguajes definidos por el usuario, analizadores de la lista de funciones y archivos
//     de API se añaden, salvo los que Edita ya trae (que estarían en una versión más antigua).

#pragma once

#include <QString>
#include <QStringList>

#include <set>
#include <vector>

namespace edita::nppimport {

enum class Item { Shortcuts, Styles, Themes, UserLanguages, ContextMenu, FunctionList, AutoCompletion };

// Una configuración de Notepad++ encontrada y lo que tiene
struct Source
{
    QString dir;        // la de %APPDATA%\Notepad++ (o la de la versión portable)
    QString programDir; // la del programa, con autoCompletion\; puede estar vacía
    QString label;      // de dónde sale: «Wine (~/.wine)», «Windows (/media/ana/OS)», la carpeta

    bool shortcutsFile = false; // hay shortcuts.xml (aunque no se pueda leer: lo dirá el informe)
    int macros = 0;
    int runCommands = 0;       // órdenes de Ejecutar que funcionan en Linux
    int windowsRunCommands = 0; // las que no (se dejan fuera)
    int shortcuts = 0;         // atajos cambiados: menús, plugins y Scintilla
    bool styles = false;       // hay stylers.xml
    bool contextMenu = false;  // hay contextMenu.xml
    QStringList themes;        // archivos que se importarían (sin los que Edita ya trae)
    QStringList userLanguages; // archivos de lenguajes (userDefineLang.xml y userDefineLangs\)
    QStringList functionList;  // analizadores
    QStringList autoCompletion;

    bool has(Item item) const;
    bool isEmpty() const;
};

// ¿Parece la carpeta de configuración de Notepad++? (tiene alguno de sus archivos)
bool looksLikeConfig(const QString& dir);

// Lo que se puede importar de `dir`. Sin `programDir`, se busca autoCompletion\ en la propia
// carpeta (la versión portable)
Source scan(const QString& dir, const QString& programDir = {});

// Las configuraciones de Notepad++ que se encuentran solas: en los prefijos de Wine (~/.wine,
// $WINEPREFIX, ~/.local/share/wineprefixes, Bottles, PlayOnLinux) y en las particiones de
// Windows montadas en `mountRoots` (por omisión /media/<usuario>, /run/media/<usuario> y /mnt)
std::vector<Source> detect(const QString& home, const QStringList& mountRoots = {});

// ¿Una orden de Ejecutar que solo tiene sentido en Windows?
bool isWindowsOnlyCommand(const QString& command);

struct Report
{
    QStringList imported; // una línea por cosa importada
    QStringList skipped;  // lo que no se importó, con el motivo
    QStringList problems; // archivos que no se pudieron leer o escribir
    QString backupDir;    // la copia de lo que se reemplazó (vacía si no hizo falta)
    bool needsRestart = false;
};

// Importa en `configDir` las partes `items` de `source`. Lo que se reemplaza se copia antes a
// <configDir>/npp-import/<fecha-hora>/
Report run(const Source& source, const std::set<Item>& items, const QString& configDir);

} // namespace edita::nppimport
