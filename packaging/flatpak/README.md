# Edita en Flatpak

`io.github.alktrip.Edita.yml` compila Edita con el runtime de KDE de Flathub (Qt 6.11). Incluye:

- **libzip**: instalar los paquetes de plugins.
- **host-spawn**, de 1player/host-spawn, con licencia MIT-0. Ejecuta programas fuera de la sandbox con un pseudoterminal, para la terminal integrada.

## Probar en este equipo

```sh
packaging/flatpak/build.sh          # compila e instala para el usuario
flatpak run io.github.alktrip.Edita
packaging/flatpak/build.sh bundle   # además, un .flatpak para otro equipo
```

La CI (`.github/workflows/flatpak.yml`) compila el mismo manifiesto en el contenedor de Flathub, pasa el linter y guarda el `.flatpak` como artefacto.

## Cómo funciona dentro de la sandbox

Ver [docs/fase105.md](../../docs/fase105.md):

- Al arrancar, Edita crea un lanzador por cada programa del `PATH` del sistema, que lo ejecuta fuera con `host-spawn`, y pone esa carpeta primero en su `PATH`. Así llegan a los del sistema `git`, los servidores de lenguaje, los formateadores, las tareas y los programas que llaman los plugins.
- La terminal abre la shell del sistema.
- En Flatpak se desactivan las asociaciones de archivos (las hace el escritorio), los plugins que hay que compilar (no hay compilador) y el aviso de versiones (actualiza Flathub).
- Los 21 plugins compilados del catálogo cargan y pasan sus comprobaciones dentro del Flatpak (fase 106).

## Flathub

Edita no se envía a Flathub por ahora (2026-12-03). La [política de IA generativa de Flathub](https://docs.flathub.org/docs/for-app-authors/requirements) pide declarar el código hecho con IA, y aun declarado puede rechazarse. Además, el manifiesto no puede tener contenido hecho o asistido por IA, y una IA no puede abrir el PR ni redactar su descripción o las respuestas. Este manifiesto se escribió con IA, así que no sirve para Flathub. Flathub también pide un historial de desarrollo que Edita todavía no tiene.

Si algún día se envía, el manifiesto y el PR los tiene que escribir una persona, siguiendo [la guía de envío de Flathub](https://docs.flathub.org/docs/for-app-authors/submission). Este manifiesto sigue sirviendo para compilar y probar Edita en Flatpak.

En la compilación local, el linter da dos errores sobre las capturas y el icono «no replicados» (`appstream-external-screenshot-url`, `appstream-remote-icon-not-mirrored`). Es lo esperado: el servidor de Flathub copia esos archivos al compilar el paquete oficial. El catálogo que se genera ya apunta a `https://dl.flathub.org/media/`.
