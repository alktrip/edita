# This file is part of Edita.
# Copyright (C) 2026 Edita contributors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# La animación del README (fase 114). record.sh lo instala como startup.py de Python Script en una
# configuración nueva y graba la pantalla virtual mientras este guion usa Edita como una persona
# que viene de Notepad++: escribe código, duplica una línea con Ctrl+D, abre los paneles de
# Notepad++, cambia a un tema de Notepad++ y abre la terminal.
#
# Corre en un hilo propio, como las pruebas de aceptación: las llamadas a notepad y editor pasan al
# hilo de la interfaz, que sigue pintándose entre un paso y otro.

import os
import threading
import time

from Npp import LANGTYPE, MENUCOMMAND, editor, notepad

WORK = os.environ.get("EDITA_DEMO_DIR", "/tmp/edita-demo")
FILES = os.path.join(os.path.expanduser("~"), "projects", "report")

PYTHON = '''import csv
from pathlib import Path


def total_by_month(path):
    """Add up the amounts of a CSV file, month by month"""
    totals = {}
    with Path(path).open() as f:
        for row in csv.DictReader(f):
            month = row["date"][:7]
            totals[month] = totals.get(month, 0) + float(row["amount"])
    return totals
'''

C_CODE = '''#include <stdio.h>
#include <string.h>

static int count_words(const char *text)
{
    int words = 0, inside = 0;
    for (; *text; text++) {
        if (*text == ' ' || *text == '\\n')
            inside = 0;
        else if (!inside) {
            inside = 1;
            words++;
        }
    }
    return words;
}

static void print_report(const char *name, const char *text)
{
    printf("%s: %zu bytes, %d words\\n", name, strlen(text), count_words(text));
}

int main(void)
{
    print_report("hello", "Hello from Edita");
    return 0;
}
'''


def signal(name):
    open(os.path.join(WORK, name), "w").close()


def pause(seconds):
    time.sleep(seconds)


def type_text(text, delay=0.018):
    """Escribe como una persona, un trozo cada vez"""
    for i in range(0, len(text), 2):
        editor.addText(text[i:i + 2])
        time.sleep(delay)


def main():
    os.makedirs(FILES, exist_ok=True)
    c_path = os.path.join(FILES, "words.c")
    with open(c_path, "w") as f:
        f.write(C_CODE)
    py_path = os.path.join(FILES, "report.py")
    with open(py_path, "w") as f:
        f.write("")

    time.sleep(4)  # que la ventana termine de abrirse
    notepad.open(py_path)
    notepad.setLangType(LANGTYPE.PYTHON)
    pause(0.8)
    signal("start")
    pause(1.0)

    # Escribir código, con su color
    type_text(PYTHON)
    pause(1.2)

    # Ctrl+D, como en Notepad++: duplicar la línea
    editor.gotoLine(11)
    pause(0.6)
    notepad.menuCommand(MENUCOMMAND.EDIT_DUP_LINE)
    pause(1.0)
    editor.undo()
    pause(0.8)

    # Otra pestaña, con la Lista de funciones y el Mapa del documento de Notepad++
    notepad.open(c_path)
    pause(1.0)
    notepad.menuCommand(MENUCOMMAND.VIEW_FUNC_LIST)
    pause(1.0)
    notepad.menuCommand(MENUCOMMAND.VIEW_DOC_MAP)
    pause(1.6)

    # Un tema de Notepad++
    notepad.runMenuCommand("Theme", "Monokai")
    pause(2.0)

    # La terminal integrada
    notepad.menuCommand(MENUCOMMAND.VIEW_DOC_MAP)
    pause(0.4)
    notepad.runMenuCommand("View", "Terminal")
    pause(3.0)

    signal("stop")
    pause(1.0)
    editor.setSavePoint()
    signal("done")


threading.Thread(target=main, name="edita-demo", daemon=True).start()
