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

#include "ui/NppImportDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace edita {

using nppimport::Item;

NppImportDialog::NppImportDialog(std::vector<nppimport::Source> found, QWidget* parent)
    : QDialog(parent)
    , _sources(std::move(found))
{
    setWindowTitle(tr("Import from Notepad++"));
    auto* layout = new QVBoxLayout(this);

    auto* intro = new QLabel(tr("Bring your Notepad++ shortcuts, macros, themes and languages to Edita. "
                                "Choose where your Notepad++ settings are:"));
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto* row = new QHBoxLayout;
    _choice = new QComboBox;
    _choice->setObjectName(QStringLiteral("nppImportSource"));
    _choice->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    for (const nppimport::Source& s : _sources)
        _choice->addItem(s.label, s.dir);
    row->addWidget(_choice, 1);
    auto* browse = new QPushButton(tr("Choose &folder…"));
    row->addWidget(browse);
    layout->addLayout(row);

    _none = new QLabel(tr("No Notepad++ settings were found in Wine or in a Windows partition. Copy the folder "
                          "%APPDATA%\\Notepad++ from Windows (type %APPDATA% in the Explorer address bar) and "
                          "choose it with Choose folder. For a portable Notepad++, choose the folder of notepad++.exe."));
    _none->setWordWrap(true);
    layout->addWidget(_none);

    auto addBox = [&](Item item) {
        auto* box = new QCheckBox;
        _boxes[item] = box;
        layout->addWidget(box);
    };
    for (Item item : {Item::Shortcuts, Item::Styles, Item::Themes, Item::UserLanguages, Item::ContextMenu,
                      Item::FunctionList, Item::AutoCompletion})
        addBox(item);

    auto* note = new QLabel(tr("Files of Edita that are replaced are saved first in the npp-import folder of the "
                               "settings. Run commands that only work on Windows are left out."));
    note->setWordWrap(true);
    layout->addWidget(note);

    _buttons = new QDialogButtonBox(QDialogButtonBox::Cancel);
    _buttons->addButton(tr("&Import"), QDialogButtonBox::AcceptRole);
    layout->addWidget(_buttons);

    connect(_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(browse, &QPushButton::clicked, this, &NppImportDialog::chooseFolder);
    connect(_choice, &QComboBox::currentIndexChanged, this, &NppImportDialog::update);
    update();
}

int NppImportDialog::sourceCount() const
{
    return static_cast<int>(_sources.size());
}

const nppimport::Source* NppImportDialog::source() const
{
    const int index = _choice->currentIndex();
    return index >= 0 && index < sourceCount() ? &_sources[static_cast<size_t>(index)] : nullptr;
}

std::set<Item> NppImportDialog::items() const
{
    std::set<Item> chosen;
    for (const auto& [item, box] : _boxes) {
        if (box->isEnabled() && box->isChecked())
            chosen.insert(item);
    }
    return chosen;
}

bool NppImportDialog::setFolder(const QString& dir)
{
    if (!nppimport::looksLikeConfig(dir))
        return false;
    const QString clean = QDir::cleanPath(dir);
    for (int i = 0; i < sourceCount(); ++i) {
        if (_sources[static_cast<size_t>(i)].dir == clean) {
            _choice->setCurrentIndex(i);
            return true;
        }
    }
    // La carpeta de una versión portable (con notepad++.exe) tiene también autoCompletion
    _sources.push_back(nppimport::scan(clean));
    _choice->addItem(_sources.back().label, clean);
    _choice->setCurrentIndex(sourceCount() - 1);
    return true;
}

void NppImportDialog::chooseFolder()
{
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Notepad++ settings folder"), QDir::homePath());
    if (dir.isEmpty())
        return;
    if (!setFolder(dir)) {
        _none->setText(tr("%1 does not contain Notepad++ settings (shortcuts.xml, stylers.xml, config.xml…).")
                           .arg(QDir::toNativeSeparators(dir)));
        _none->setVisible(true);
    }
}

void NppImportDialog::update()
{
    const nppimport::Source* s = source();
    _none->setVisible(!s);
    _choice->setVisible(s);
    const nppimport::Source empty;
    const nppimport::Source& src = s ? *s : empty;
    auto names = [](const QStringList& files) {
        QStringList out;
        for (const QString& f : files)
            out << QFileInfo(f).completeBaseName();
        return out.join(QStringLiteral(", "));
    };
    auto set = [&](Item item, const QString& text) {
        QCheckBox* box = _boxes.at(item);
        const bool available = src.has(item);
        box->setText(text);
        box->setEnabled(available);
        box->setChecked(available);
    };
    QString shortcuts = tr("Shortcuts, macros and Run commands");
    if (src.shortcutsFile)
        shortcuts += QStringLiteral(" (") + tr("%n macro(s)", nullptr, src.macros) + QStringLiteral(", ")
            + tr("%n Run command(s)", nullptr, src.runCommands) + QStringLiteral(", ")
            + tr("%n shortcut(s)", nullptr, src.shortcuts) + QLatin1Char(')');
    set(Item::Shortcuts, shortcuts);
    set(Item::Styles, tr("Colors and fonts of the default theme (stylers.xml)"));
    set(Item::Themes, src.themes.isEmpty() ? tr("Style themes") : tr("Style themes: %1").arg(names(src.themes)));
    set(Item::UserLanguages, src.userLanguages.isEmpty() ? tr("User defined languages")
                                                         : tr("User defined languages: %1").arg(names(src.userLanguages)));
    set(Item::ContextMenu, tr("Context menu of the editor (contextMenu.xml)"));
    set(Item::FunctionList, src.functionList.isEmpty() ? tr("Function List parsers")
                                                       : tr("Function List parsers: %1").arg(names(src.functionList)));
    set(Item::AutoCompletion, src.autoCompletion.isEmpty() ? tr("Auto-completion files")
                                                           : tr("Auto-completion files: %1").arg(names(src.autoCompletion)));
    for (QAbstractButton* b : _buttons->buttons()) {
        if (_buttons->buttonRole(b) == QDialogButtonBox::AcceptRole)
            b->setEnabled(s && !s->isEmpty());
    }
}

} // namespace edita
