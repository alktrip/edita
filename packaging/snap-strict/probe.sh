#!/usr/bin/env bash
# Prueba el snap ESTRICTO de Edita (edita-strict, fase 112) en un equipo con AppArmor y deja un
# informe con lo que pasa y las denegaciones reales de AppArmor. Requiere el snap ya instalado.
#   probe.sh <carpeta-del-informe>
# Prepara el equipo como el de un desarrollador (git, compilador, servidor de lenguaje, zsh,
# ~/.gitconfig, herramientas en ~/.local/bin y /opt) y ejecuta cada prueba DENTRO del
# confinamiento de la aplicación («snap run --shell», el mismo perfil de AppArmor que Edita)
set -u
out=${1:-strict-report}
mkdir -p "$out"
report="$out/report.md"
H=$HOME

sudo apt-get install -y --no-install-recommends zsh clangd build-essential git >/dev/null

git config --global user.name "Edita CI"
git config --global user.email "ci@example.invalid"
mkdir -p "$H/.local/bin" "$H/proyecto"
printf '#!/bin/sh\necho "language server ok"\n' > "$H/.local/bin/mi-lsp"
chmod +x "$H/.local/bin/mi-lsp"
sudo mkdir -p /opt/toolchain/bin
sudo cp "$H/.local/bin/mi-lsp" /opt/toolchain/bin/tool
(cd "$H/proyecto" && git init -q && printf 'int main(void) { return 0; }\n' > main.c &&
 printf 'all:\n\tcc -o main main.c\n' > Makefile && git add . && git commit -qm init)

# Un instante de margen: el registro del kernel usa segundos
start=$(date '+%Y-%m-%d %H:%M:%S')
sleep 1

{
    echo "# Edita under strict confinement: probe results"
    echo
    echo "Host: $(lsb_release -ds), kernel $(uname -r), snapd $(snap version | awk '/^snapd/{print $2}')."
    echo "Every command runs inside the AppArmor profile of the app"
    echo "(\`snap run --shell edita-strict -c ...\`). The host has git, gcc, make, clangd and"
    echo "zsh installed, a ~/.gitconfig, a tool in ~/.local/bin and another in /opt."
    echo
    echo "AppArmor sandbox features: \`$(snap debug sandbox-features | grep "^apparmor:" | cut -c1-200)\`"
    echo
} > "$report"

probe() {
    local what=$1 cmd=$2 output code
    output=$(cd "$H" && snap run --shell edita-strict -c "$cmd" 2>&1)
    code=$?
    {
        echo "## $what"
        echo
        echo '```'
        echo "\$ $cmd"
        printf '%s\n' "$output" | head -n 15
        echo "[exit code $code]"
        echo '```'
        echo
    } >> "$report"
}

probe "Edita itself starts" "QT_QPA_PLATFORM=offscreen \$SNAP/usr/bin/edita --version"
probe "Integrated terminal: the user's login shell (zsh on this host)" "/usr/bin/zsh -lc 'echo shell ok'"
probe "Git panel: host git" "git -C $H/proyecto status --short --branch"
probe "Run/build task: make + host compiler" "cd $H/proyecto && make"
probe "Compiler on PATH" "gcc --version"
probe "LSP: clangd installed on the host" "clangd --version"
probe "LSP: language server installed in ~/.local/bin" "$H/.local/bin/mi-lsp"
probe "Toolchain installed in /opt" "/opt/toolchain/bin/tool"
probe "Git configuration of the user (~/.gitconfig)" "cat $H/.gitconfig"
probe "Host binaries through /var/lib/snapd/hostfs" "/var/lib/snapd/hostfs/usr/bin/git --version"
probe "What /usr/bin is inside the sandbox" "ls /usr/bin | wc -l; ls /usr/bin/git /usr/bin/gcc /usr/bin/make /usr/bin/zsh /usr/bin/clangd"

sleep 2
sudo journalctl -k --no-pager --since "$start" | grep 'apparmor="DENIED"' | grep 'edita-strict' > "$out/apparmor-denials.log"
{
    echo "## AppArmor denials for snap.edita-strict.* ($(wc -l < "$out/apparmor-denials.log") lines)"
    echo
    echo '```'
    sed -E 's/^.*audit: //' "$out/apparmor-denials.log" | head -n 60
    echo '```'
} >> "$report"
cat "$report"
