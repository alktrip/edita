# This file is part of Edita.
# Copyright (C) 2026 Edita contributors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Pruebas de aceptación (fase 111): recorre PROBAR.md dentro de Edita real, el paquete
# instalado, con su Python Script. run.sh lo instala como startup.py de una configuración
# nueva, arranca Edita en una pantalla virtual y hace una captura en cada paso que pide
# shot(). El resultado queda en $EDITA_ACCEPT_DIR/results.json.
#
# Corre en un hilo propio: las llamadas a notepad y editor pasan al hilo de la interfaz y
# esta sigue pintándose entre un paso y otro.

import json
import os
import subprocess
import threading
import time
import traceback

from Npp import BUFFERENCODING, FINDOPTION, FORMATTYPE, MENUCOMMAND, editor, notepad

WORK = os.environ.get("EDITA_ACCEPT_DIR", "/tmp/edita-accept")
FILES = os.path.join(WORK, "files")
SHOTS = os.path.join(WORK, "shots")
results = []
_shot = [0]


def shot(name, settle=1.0):
    """Pide una captura al driver (run.sh) y espera a que la haga"""
    time.sleep(settle)  # que la interfaz termine de pintar
    _shot[0] += 1
    base = os.path.join(SHOTS, "%02d-%s" % (_shot[0], name))
    open(base + ".request", "w").close()
    for _ in range(300):
        if os.path.exists(base + ".done"):
            return
        time.sleep(0.1)


def check(condition, message):
    if not condition:
        raise AssertionError(message)


def progress(text):
    with open(os.path.join(WORK, "progress.log"), "a") as f:
        f.write("%s %s\n" % (time.strftime("%H:%M:%S"), text))


def scenario(name):
    def wrap(function):
        def run():
            progress(name)
            started = time.time()
            try:
                detail = function() or ""
                results.append({"name": name, "ok": True, "detail": detail,
                                "seconds": round(time.time() - started, 2)})
            except Exception as error:  # una que falla no para las demás
                results.append({"name": name, "ok": False, "detail": "%s: %s" % (type(error).__name__, error),
                                "trace": traceback.format_exc(), "seconds": round(time.time() - started, 2)})
        run.__name__ = function.__name__
        return run
    return wrap


def write_bytes(name, data):
    path = os.path.join(FILES, name)
    with open(path, "wb") as f:
        f.write(data)
    return path


def read_bytes(path):
    with open(path, "rb") as f:
        return f.read()


def command(idm):
    """Una orden por su IDM_* de Notepad++ (NPPM_MENUCOMMAND), como la usan los plugins"""
    check(notepad.menuCommand(idm), "NPPM_MENUCOMMAND %s: Edita no tiene esa orden" % idm)
    time.sleep(0.2)


def clean_all():
    """Marca todos los documentos como guardados: cerrar no tiene que preguntar"""
    current = notepad.getCurrentBufferID()
    for _name, buffer_id, _index, _view in notepad.getFiles():
        notepad.activateBufferID(buffer_id)
        editor.setSavePoint()
    notepad.activateBufferID(current)


def open_file(path):
    check(notepad.open(path), "no se abrió " + path)
    time.sleep(0.3)
    check(os.path.samefile(notepad.getCurrentFilename(), path), "el documento activo no es " + path)


# --- Abrir y guardar ---------------------------------------------------------------------------

@scenario("Codificaciones y fines de línea al abrir")
def encodings_open():
    cases = [
        ("utf8.txt", "Mañana — café ✓\n".encode("utf-8"), "Mañana — café ✓\n", BUFFERENCODING.COOKIE, FORMATTYPE.UNIX),
        ("utf8-bom.txt", b"\xef\xbb\xbf" + "Año\n".encode("utf-8"), "Año\n", BUFFERENCODING.UTF8, FORMATTYPE.UNIX),
        ("latin1.txt", "Mañana café, señor\r\n".encode("cp1252"), "Mañana café, señor\r\n", BUFFERENCODING.ENC8BIT, FORMATTYPE.WIN),
        ("utf16le.txt", b"\xff\xfe" + "Ñandú 🎉\r\n".encode("utf-16-le"), "Ñandú 🎉\r\n", BUFFERENCODING.UCS2LE, FORMATTYPE.WIN),
        ("mac.txt", b"uno\rdos\r", "uno\rdos\r", BUFFERENCODING.COOKIE, FORMATTYPE.MAC),
    ]
    for name, data, text, encoding, eol in cases:
        open_file(write_bytes(name, data))
        check(editor.getText() == text, "%s: texto %r" % (name, editor.getText()))
        check(notepad.getEncoding() == encoding, "%s: codificación %s" % (name, notepad.getEncoding()))
        check(notepad.getFormatType() == eol, "%s: fin de línea %s" % (name, notepad.getFormatType()))
    shot("codificaciones")
    return "%d archivos" % len(cases)


@scenario("Guardar conserva la codificación y los fines de línea")
def encodings_save():
    expected = {
        "latin1.txt": "Mañana café, señor\r\nñu\r\n".encode("cp1252"),
        "utf16le.txt": b"\xff\xfe" + "Ñandú 🎉\r\nñu\r\n".encode("utf-16-le"),
        "utf8-bom.txt": b"\xef\xbb\xbf" + "Año\nñu\n".encode("utf-8"),
    }
    for name, data in expected.items():
        path = os.path.join(FILES, name)
        open_file(path)
        eol = "\r\n" if notepad.getFormatType() == FORMATTYPE.WIN else "\n"
        editor.documentEnd()
        editor.addText("ñu" + eol)
        check(notepad.save(), name + ": no se guardó")
        time.sleep(0.3)
        check(read_bytes(path) == data, "%s: en disco %r" % (name, read_bytes(path)))
    return "%d archivos" % len(expected)


@scenario("Archivo grande (20 MB)")
def large_file():
    line = b"int valor_%d = calcular(x, y); // un comentario normal\n"
    data = b"".join(line % i for i in range(380000))
    path = write_bytes("grande.cpp", data)
    started = time.time()
    open_file(path)
    seconds = time.time() - started
    check(editor.getLineCount() == 380001, "líneas: %d" % editor.getLineCount())
    check(editor.getLength() == len(data), "longitud %d" % editor.getLength())
    editor.gotoLine(200000)
    shot("archivo-grande")
    notepad.close()
    return "%.1f MB abiertos en %.1f s" % (len(data) / 1e6, seconds)


@scenario("Un archivo cambia fuera de Edita")
def external_change():
    path = write_bytes("externo.txt", b"antes\n")
    open_file(path)
    time.sleep(1.2)  # otra marca de tiempo
    write_bytes("externo.txt", b"antes\ndespues\n")
    # Sin cambios sin guardar, se recarga sola (o pregunta, según Preferencias)
    for _ in range(50):
        if editor.getText() == "antes\ndespues\n":
            break
        time.sleep(0.2)
    shot("cambio-externo")
    check(editor.getText() == "antes\ndespues\n", "texto %r" % editor.getText())


# --- Buscar y reemplazar -----------------------------------------------------------------------

@scenario("Buscar y reemplazar con expresiones regulares")
def regex_replace():
    path = write_bytes("cuentas.py", b"cuenta_1 = 10\ncuenta_22 = 5\notra = 3\n")
    open_file(path)
    found = editor.findText(FINDOPTION.REGEXP, 0, editor.getLength(), r"cuenta_(\d+)")
    check(found is not None and found[0] == 0, "findText %r" % (found,))
    editor.rereplace(r"cuenta_(\d+)", r"total_\1")
    check(editor.getText() == "total_1 = 10\ntotal_22 = 5\notra = 3\n", "texto %r" % editor.getText())
    shot("reemplazar")


# --- Lo de Notepad++ ---------------------------------------------------------------------------

@scenario("Grabar y reproducir una macro")
def macro():
    notepad.new()
    time.sleep(0.3)
    command(MENUCOMMAND.MACRO_STARTRECORDINGMACRO)
    editor.replaceSel("hola ")
    command(MENUCOMMAND.MACRO_STOPRECORDINGMACRO)
    command(MENUCOMMAND.MACRO_PLAYBACKRECORDEDMACRO)
    command(MENUCOMMAND.MACRO_PLAYBACKRECORDEDMACRO)
    time.sleep(0.3)
    check(editor.getText() == "hola hola hola ", "texto %r" % editor.getText())
    editor.setSavePoint()


@scenario("Sesiones: guardar, cerrar todo y volver a abrir")
def sessions():
    paths = [write_bytes("s%d.txt" % i, b"sesion %d\n" % i) for i in range(3)]
    for path in paths:
        open_file(path)
    session = os.path.join(WORK, "prueba.session")
    check(notepad.saveCurrentSession(session), "no se guardó la sesión")
    clean_all()
    notepad.closeAll()
    time.sleep(0.5)
    check(notepad.loadSession(session), "no se cargó la sesión")
    time.sleep(0.5)
    open_now = [os.path.realpath(f[0]) for f in notepad.getFiles()]
    for path in paths:
        check(os.path.realpath(path) in open_now, "falta %s en %r" % (path, open_now))
    shot("sesion")


@scenario("Paneles: mapa del documento y lista de funciones")
def panels():
    code = b"".join(b"int funcion_%d(int a)\n{\n    return a + %d;\n}\n\n" % (i, i) for i in range(40))
    open_file(write_bytes("funciones.c", code))
    command(MENUCOMMAND.VIEW_DOC_MAP)
    command(MENUCOMMAND.VIEW_FUNC_LIST)
    shot("paneles", settle=2.0)
    notepad.menuCommand(MENUCOMMAND.VIEW_DOC_MAP)
    notepad.menuCommand(MENUCOMMAND.VIEW_FUNC_LIST)


# --- Herramientas ------------------------------------------------------------------------------

@scenario("Git: marcas de cambios y panel")
def git():
    repo = os.path.join(WORK, "repo")
    os.makedirs(repo, exist_ok=True)
    env = dict(os.environ, GIT_AUTHOR_NAME="Prueba", GIT_AUTHOR_EMAIL="prueba@example.org",
               GIT_COMMITTER_NAME="Prueba", GIT_COMMITTER_EMAIL="prueba@example.org")
    path = os.path.join(repo, "main.c")
    with open(path, "w") as f:
        f.write("int main(void)\n{\n    return 0;\n}\n")
    for args in (["init", "-q", "-b", "main"], ["add", "main.c"], ["commit", "-q", "-m", "Primero"]):
        subprocess.run(["git"] + args, cwd=repo, env=env, check=True)
    open_file(path)
    editor.gotoLine(2)
    editor.addText("    int cambio = 1;\n")
    check(notepad.save(), "no se guardó")
    check(notepad.runMenuCommand("View", "Git"), "no está View › Git")
    shot("git", settle=3.0)
    status = subprocess.run(["git", "status", "--porcelain"], cwd=repo, capture_output=True, text=True).stdout
    check(" M main.c" in status, "git status %r" % status)
    notepad.runMenuCommand("View", "Git")


@scenario("Terminal integrada")
def terminal():
    check(notepad.runMenuCommand("View", "Terminal"), "no está View › Terminal")
    shot("terminal", settle=3.0)
    notepad.runMenuCommand("View", "Terminal")


@scenario("CSV y JSON")
def csv_json():
    open_file(write_bytes("datos.csv", b"id,nombre,cantidad\n1,Ana,10\n22,Bob,3\n"))
    check(notepad.runMenuCommand("CSV", "Align Columns"), "no está Edit › CSV › Align Columns")
    time.sleep(0.3)
    check(editor.getText() == "id,nombre,cantidad\n1 ,Ana   ,10\n22,Bob   ,3\n", "CSV %r" % editor.getText())
    shot("csv")
    editor.setSavePoint()
    open_file(write_bytes("datos.json", b'{"b":1,"a":[1,2,{"c":null}]}'))
    check(notepad.runMenuCommand("JSON/YAML", "Format JSON"), "no está Edit › JSON/YAML › Format JSON")
    time.sleep(0.3)
    text = editor.getText()
    check(json.loads(text) == {"b": 1, "a": [1, 2, {"c": None}]} and "\n" in text, "JSON %r" % text)
    check(text.index('"b"') < text.index('"a"'), "el formato cambió el orden de las claves")
    shot("json")
    editor.setSavePoint()


@scenario("Comparar con la versión guardada")
def compare():
    path = write_bytes("comparar.txt", b"uno\ndos\ntres\n")
    open_file(path)
    editor.gotoLine(1)
    editor.addText("DOS\n")
    check(notepad.runMenuCommand("Compare", "Compare with Last Saved Version"), "no está View › Compare")
    shot("comparar", settle=2.0)
    notepad.runMenuCommand("Compare", "Clear Comparison")
    editor.undo()
    editor.setSavePoint()


# --- Plugins incluidos -------------------------------------------------------------------------

@scenario("MarkdownViewer++")
def markdown():
    open_file(write_bytes("notas.md", "# Título\n\n- uno\n- **dos**\n\n```c\nint x;\n```\n".encode("utf-8")))
    check(notepad.runPluginCommand("MarkdownViewer++", "MarkdownViewer++"), "no está el plugin MarkdownViewer++")
    shot("markdown", settle=2.0)
    notepad.runPluginCommand("MarkdownViewer++", "MarkdownViewer++")


@scenario("Detector de secretos")
def secrets():
    key = "ghp_" + "A1b2C3d4E5f6G7h8I9j0" + "K1l2M3n4O5p6Q7r8S9t0"  # falso, en dos trozos
    open_file(write_bytes("config.py", ("TOKEN = '%s'\n" % key).encode("utf-8")))
    shot("secretos", settle=2.0)


# --- Tu escritorio -----------------------------------------------------------------------------

@scenario("Tema oscuro")
def dark_theme():
    open_file(os.path.join(FILES, "funciones.c"))
    check(notepad.runMenuCommand("Theme", "Monokai"), "no está View › Theme › Monokai")
    shot("tema-oscuro", settle=1.5)
    background = notepad.getEditorDefaultBackgroundColor()
    check(sum(background) < 3 * 100, "fondo %r" % (background,))


@scenario("Manual (F1)")
def manual():
    check(notepad.runMenuCommand("Help", "User Manual"), "no está Help › User Manual")
    shot("manual", settle=2.0)


def main():
    os.makedirs(FILES, exist_ok=True)
    os.makedirs(SHOTS, exist_ok=True)
    time.sleep(3)  # que la ventana termine de abrirse
    shot("inicio")
    for run in (encodings_open, encodings_save, large_file, external_change, regex_replace, macro, sessions,
                panels, git, terminal, csv_json, compare, markdown, secrets, dark_theme, manual):
        run()
    with open(os.path.join(WORK, "results.json.part"), "w") as f:
        json.dump({"version": ".".join(str(n) for n in notepad.getVersion()), "results": results}, f, ensure_ascii=False, indent=2)
    os.replace(os.path.join(WORK, "results.json.part"), os.path.join(WORK, "results.json"))


threading.Thread(target=main, name="edita-acceptance", daemon=True).start()
