#!/bin/bash
# This file is part of Edita.
# Copyright (C) 2026 Edita contributors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Graba la animación del README (fase 114): arranca Edita en una pantalla virtual con una
# configuración nueva, deja que demo.py lo use con Python Script y convierte la grabación en GIF.
#
#   tools/demo/record.sh SALIDA.gif ORDEN [ARGUMENTOS…]
#   tools/demo/record.sh docs/images/en/edita-demo.gif ./Edita-1.0.0-x86_64.AppImage
#
# Necesita Xvfb y ffmpeg.
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
GIF=${1:?archivo GIF de salida}
shift
[[ $# -gt 0 ]] || { echo "Falta la orden que arranca Edita" >&2; exit 2; }
for tool in Xvfb ffmpeg; do
    command -v "$tool" >/dev/null || { echo "Falta $tool" >&2; exit 2; }
done
GIF=$(realpath -m "$GIF")
WIDTH=${EDITA_DEMO_WIDTH:-1280}
HEIGHT=${EDITA_DEMO_HEIGHT:-800}

WORK=$(mktemp -d)
mkdir -p "$WORK/home"
export HOME="$WORK/home" XDG_CONFIG_HOME="$WORK/home/.config" XDG_DATA_HOME="$WORK/home/.local/share" \
       XDG_CACHE_HOME="$WORK/home/.cache"
PLUGCONF="$XDG_CONFIG_HOME/edita/plugins/config"
mkdir -p "$PLUGCONF/PythonScript/scripts"
printf 'SETTING/STARTUP/ATSTARTUP\n' > "$PLUGCONF/PythonScriptStartup.cnf"
cp "$HERE/demo.py" "$PLUGCONF/PythonScript/scripts/startup.py"
export EDITA_DEMO_DIR="$WORK" EDITA_UPDATE_URL=none EDITA_PLUGIN_CATALOG_URL=none EDITA_LSP=0
export LANG=en_US.UTF-8 LC_ALL=C.UTF-8 LANGUAGE=en QT_QPA_PLATFORM=xcb APPIMAGE_EXTRACT_AND_RUN=1
# Una terminal limpia: bash sin la configuración de nadie (ni la del sistema), con un prompt que
# no muestra el usuario ni el nombre del equipo
cat > "$WORK/shell" <<'SH'
#!/bin/bash
export PS1='\W $ '
exec /bin/bash --noprofile --norc -i
SH
chmod +x "$WORK/shell"
export SHELL="$WORK/shell"
# El aspecto por omisión, claro: ni el tema del escritorio ni su modo oscuro (por D-Bus)
unset DBUS_SESSION_BUS_ADDRESS QT_QPA_PLATFORMTHEME QT_STYLE_OVERRIDE KDE_FULL_SESSION XDG_CURRENT_DESKTOP
cd "$WORK"

DISPLAY_NUM=${EDITA_DEMO_DISPLAY:-78}
Xvfb ":$DISPLAY_NUM" -screen 0 "${WIDTH}x${HEIGHT}x24" -nolisten tcp >"$WORK/xvfb.log" 2>&1 &
XVFB=$!
export DISPLAY=":$DISPLAY_NUM"
for _ in $(seq 50); do [[ -e /tmp/.X11-unix/X$DISPLAY_NUM ]] && break; sleep 0.1; done

# Sin gestor de ventanas: la ventana ocupa la pantalla entera, sin bordes
"$@" --nosession --multiInst -geometry "${WIDTH}x${HEIGHT}+0+0" >"$WORK/edita.log" 2>&1 &
EDITA=$!
FFMPEG=
cleanup() {
    [[ -n $FFMPEG ]] && kill "$FFMPEG" 2>/dev/null
    kill "$EDITA" "$XVFB" 2>/dev/null
    wait 2>/dev/null
}
trap cleanup EXIT

deadline=$((SECONDS + 120))
until [[ -e $WORK/start ]]; do
    (( SECONDS < deadline )) && kill -0 "$EDITA" 2>/dev/null || { echo "Edita no empezó la demo" >&2; tail -20 "$WORK/edita.log" >&2; exit 1; }
    sleep 0.05
done
ffmpeg -loglevel error -y -f x11grab -framerate 15 -video_size "${WIDTH}x${HEIGHT}" -i "$DISPLAY" \
       -c:v libx264rgb -crf 0 -preset ultrafast "$WORK/demo.mkv" </dev/null &
FFMPEG=$!
until [[ -e $WORK/stop ]]; do
    (( SECONDS < deadline )) && kill -0 "$EDITA" 2>/dev/null || { echo "La demo no terminó" >&2; tail -20 "$WORK/edita.log" >&2; exit 1; }
    sleep 0.05
done
kill -INT "$FFMPEG"
wait "$FFMPEG" 2>/dev/null
FFMPEG=

# A GIF: 10 imágenes por segundo, 960 px de ancho, una paleta propia
mkdir -p "$(dirname "$GIF")"
ffmpeg -loglevel error -y -i "$WORK/demo.mkv" -vf \
    "fps=10,scale=960:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=160:stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle" \
    "$GIF"
ls -l "$GIF"
rm -rf "$WORK"
