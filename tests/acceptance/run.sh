#!/bin/bash
# This file is part of Edita.
# Copyright (C) 2026 Edita contributors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Pruebas de aceptación (fase 111): arranca un Edita instalado (AppImage, .deb, .rpm o el
# compilado) en una pantalla virtual con una configuración nueva, deja que acceptance.py
# recorra PROBAR.md con Python Script, hace las capturas que pide y comprueba el resultado.
#
#   tests/acceptance/run.sh SALIDA ORDEN [ARGUMENTOS…]
#   tests/acceptance/run.sh /tmp/aceptacion edita
#   tests/acceptance/run.sh /tmp/aceptacion ./Edita-1.0.0-x86_64.AppImage
#
# Necesita Xvfb, ImageMagick (import), git y Openbox (un gestor de ventanas, para que la ventana
# de Edita se active como en un escritorio). Deja en SALIDA las capturas (shots/*.png), el
# informe (results.json), el registro de Edita (edita.log) y un resumen (summary.md). Sale con
# 0 si todos los escenarios pasan.
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${1:?carpeta de salida}
shift
[[ $# -gt 0 ]] || { echo "Falta la orden que arranca Edita" >&2; exit 2; }
for tool in Xvfb import git; do
    command -v "$tool" >/dev/null || { echo "Falta $tool" >&2; exit 2; }
done

rm -rf "$OUT"
mkdir -p "$OUT/shots" "$OUT/home"
OUT=$(cd "$OUT" && pwd)
# Una configuración nueva: Python Script al arrancar, con acceptance.py como startup.py
export HOME="$OUT/home" XDG_CONFIG_HOME="$OUT/home/.config" XDG_DATA_HOME="$OUT/home/.local/share" \
       XDG_CACHE_HOME="$OUT/home/.cache"
PLUGCONF="$XDG_CONFIG_HOME/edita/plugins/config"
mkdir -p "$PLUGCONF/PythonScript/scripts"
printf 'SETTING/STARTUP/ATSTARTUP\n' > "$PLUGCONF/PythonScriptStartup.cnf"
# Sin preguntas que nadie va a contestar: un archivo cambiado fuera se recarga solo
cat > "$XDG_CONFIG_HOME/edita/config.xml" <<'XML'
<?xml version="1.0" encoding="UTF-8" ?>
<NotepadPlus>
    <GUIConfigs>
        <GUIConfig name="Auto-detection">auto</GUIConfig>
    </GUIConfigs>
</NotepadPlus>
XML
cp "$HERE/acceptance.py" "$PLUGCONF/PythonScript/scripts/startup.py"
export EDITA_ACCEPT_DIR="$OUT" EDITA_UPDATE_URL=none EDITA_PLUGIN_CATALOG_URL=none EDITA_LSP=0
export LANG=en_US.UTF-8 LC_ALL=C.UTF-8 LANGUAGE=en QT_QPA_PLATFORM=xcb APPIMAGE_EXTRACT_AND_RUN=1
git config --global init.defaultBranch main 2>/dev/null || true

# La pantalla virtual
DISPLAY_NUM=${EDITA_ACCEPT_DISPLAY:-77}
Xvfb ":$DISPLAY_NUM" -screen 0 1600x1000x24 -nolisten tcp >"$OUT/xvfb.log" 2>&1 &
XVFB=$!
export DISPLAY=":$DISPLAY_NUM"
for _ in $(seq 50); do [[ -e /tmp/.X11-unix/X$DISPLAY_NUM ]] && break; sleep 0.1; done
# Un gestor de ventanas, como en un escritorio: Edita comprueba los archivos cambiados fuera
# cuando su ventana se activa, y sin gestor ninguna ventana llega a estar activa
WM=
if command -v openbox >/dev/null; then
    openbox >"$OUT/wm.log" 2>&1 &
    WM=$!
    sleep 1
else
    echo "Aviso: sin openbox, la prueba de archivos cambiados fuera fallará" >&2
fi

"$@" --nosession --multiInst >"$OUT/edita.log" 2>&1 &
EDITA=$!
cleanup() { kill "$EDITA" $WM "$XVFB" 2>/dev/null; wait "$EDITA" $WM "$XVFB" 2>/dev/null; }
trap cleanup EXIT

# Las capturas que pide acceptance.py, hasta que deja el informe (o 10 minutos)
deadline=$((SECONDS + ${EDITA_ACCEPT_TIMEOUT:-600}))
while [[ ! -f $OUT/results.json ]] && (( SECONDS < deadline )); do
    if ! kill -0 "$EDITA" 2>/dev/null; then
        echo "Edita terminó antes de acabar las pruebas" >&2
        break
    fi
    for request in "$OUT"/shots/*.request; do
        [[ -e $request ]] || continue
        base=${request%.request}
        import -window root "$base.png" 2>>"$OUT/import.log" || true
        rm -f "$request"
        touch "$base.done"
    done
    sleep 0.2
done
rm -f "$OUT"/shots/*.done

if [[ ! -f $OUT/results.json ]]; then
    echo "No hay informe: revisa $OUT/edita.log" >&2
    tail -n 30 "$OUT/edita.log" >&2
    exit 1
fi
python3 - "$OUT" <<'EOF'
import json, sys
out = sys.argv[1]
report = json.load(open(out + "/results.json"))
results = report["results"]
failed = [r for r in results if not r["ok"]]
lines = ["# Pruebas de aceptación de Edita %s" % report["version"], ""]
for r in results:
    lines.append("- %s **%s** (%.1f s)%s" % ("✅" if r["ok"] else "❌", r["name"], r["seconds"],
                                              ": " + r["detail"] if r["detail"] else ""))
lines += ["", "%d de %d escenarios pasan." % (len(results) - len(failed), len(results))]
open(out + "/summary.md", "w").write("\n".join(lines) + "\n")
print("\n".join(lines))
for r in failed:
    print("\n--- %s\n%s" % (r["name"], r.get("trace", "")))
sys.exit(1 if failed else 0)
EOF
