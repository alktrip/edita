# Fase 112 — El snap estricto de prueba

Fecha: 2026-12-01

## Por qué

La Snap Store pide pruebas para conceder el confinamiento classic: registros de la aplicación o denegaciones de AppArmor que muestren que la aplicación no funciona en modo estricto con las interfaces que existen. Sin esas pruebas, la solicitud puede quedarse sin revisar. La solicitud de Edita (fase 109) explicaba las razones, pero no traía registros. Es trabajo de empaquetado: entra en la congelación de funciones de la 1.0.

## Qué se hizo

- **`packaging/snap-strict/snapcraft.yaml`**: una variante estricta del snap, solo de prueba, con otro nombre (`edita-strict`) para que no choque con el snap real. Envuelve el mismo AppImage y lleva dentro las bibliotecas que el AppImage toma del sistema (las Depends del .deb), porque en un snap estricto «el sistema» es core24. Interfaces: home, removable-media, desktop, desktop-legacy, x11, wayland, opengl, network y network-bind.
- **`packaging/snap-strict/probe.sh`**: prepara el equipo como el de un desarrollador: git, gcc, make, clangd y zsh instalados, un `~/.gitconfig`, un servidor de lenguaje en `~/.local/bin`, una herramienta en `/opt` y un proyecto con Makefile. Después ejecuta cada prueba dentro del perfil de AppArmor de la aplicación con `snap run --shell` y deja un informe con las denegaciones del registro del kernel.
- **`.github/workflows/snap-strict.yml`**: lo construye con el AppImage del release continuo, lo instala en Ubuntu 24.04, que tiene AppArmor activo, y lo prueba. Se ejecuta a mano o cuando cambia esa carpeta. No publica nada.

## Resultado

![Pruebas del snap estricto](images/fase112-snap-estricto.png)

Edita arranca en modo estricto. Lo que hace como editor de código, no:

- La terminal no encuentra la shell del usuario (zsh), porque `/usr/bin` es el de core24.
- git, make, gcc y clangd: `command not found`.
- La herramienta instalada en `/opt` no existe dentro del snap.
- AppArmor deniega ejecutar el servidor de lenguaje de `~/.local/bin`, leer `~/.gitconfig` y ejecutar binarios del sistema por `/var/lib/snapd/hostfs`.

El registro tuvo además una sexta denegación, `mkdir ~/.config/edita`. Viene de que el equipo de GitHub define `XDG_CONFIG_HOME=/home/runner/.config`, no de Edita, y por eso no se presenta como prueba.

La imagen se adjuntó a la solicitud de classic en el foro de Snapcraft.
