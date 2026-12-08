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

// Configuración › Importar › Importar desde Notepad++…: elegir la configuración de Notepad++
// (una encontrada en Wine o en una partición de Windows, o una carpeta) y qué partes importar.
// La importación la hace MainWindow::importFromNpp con nppimport::run.

#pragma once

#include "ui/NppImport.h"

#include <QDialog>

#include <map>
#include <vector>

class QCheckBox;
class QComboBox;
class QDialogButtonBox;
class QLabel;

namespace edita {

class NppImportDialog : public QDialog
{
    Q_OBJECT

public:
    explicit NppImportDialog(std::vector<nppimport::Source> found, QWidget* parent = nullptr);

    // Usar la configuración de esta carpeta (Elegir carpeta…, y las pruebas). Falso si no lo parece
    bool setFolder(const QString& dir);

    const nppimport::Source* source() const;
    std::set<nppimport::Item> items() const;

    // Para las pruebas
    QCheckBox* checkBox(nppimport::Item item) const { return _boxes.at(item); }
    int sourceCount() const;

private:
    void chooseFolder();
    void update();

    std::vector<nppimport::Source> _sources;
    QComboBox* _choice = nullptr;
    QLabel* _none = nullptr;
    std::map<nppimport::Item, QCheckBox*> _boxes;
    QDialogButtonBox* _buttons = nullptr;
};

} // namespace edita
