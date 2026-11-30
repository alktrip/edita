# Edita en AM y Portable Linux Apps

[AM](https://github.com/ivan-hc/AM) es un gestor de AppImages para Linux. Su catálogo es el sitio [Portable Linux Apps](https://portable-linux-apps.github.io/en/apps.html), que se genera cada 30 minutos a partir de la lista de AM: para aparecer en el sitio, Edita tiene que estar en AM.

## Los scripts

`x86_64/edita` y `aarch64/edita` son los scripts de instalación de AM. Salen de su plantilla oficial (`templates/AM-SAMPLE-AppImage`, «AM INSTALL SCRIPT VERSION 3.6»), sin más cambios que tres:

- el nombre;
- el repositorio;
- cómo se busca la versión: `releases/latest` de la API de GitHub. Así se excluye el release `continuous` (la versión en desarrollo, marcada como *prerelease*), que la lista completa de releases traería primero. Se elige el AppImage de la arquitectura por su nombre (`-x86_64.AppImage` o `-aarch64.AppImage`).

Instalan el AppImage en `/opt/edita`, lo enlazan en `/usr/local/bin/edita`, añaden el lanzador y el icono, y dejan `AM-updater` para las actualizaciones y `remove` para desinstalar. Se probaron en un Ubuntu 22.04 limpio: instalar, arrancar, actualizar (sin versión nueva) y desinstalar.

## Enviarlo a AM

Con la versión estable (1.0.0):

1. Haz un fork de [ivan-hc/AM](https://github.com/ivan-hc/AM).
2. Copia `x86_64/edita` a `programs/x86_64/edita` y `aarch64/edita` a `programs/aarch64/edita`.
3. Añade esta línea, en orden alfabético, a `programs/x86_64-apps` y a `programs/aarch64-apps`:

   ```
   ◆ edita : Native Linux text and code editor inspired by Notepad++, with LSP, Git, a terminal and Notepad++ plugins ported from source.
   ```

4. Abre el pull request contra `main`, con el título «Add edita». En la descripción, di que eres el autor de la aplicación y que los scripts salen de la plantilla `AM-SAMPLE-AppImage` y se probaron en las dos arquitecturas.

Cuando lo acepten, Edita aparecerá en el sitio en unos 30 minutos. Para la ficha del sitio se puede añadir, con otro pull request a [Portable-Linux-Apps.github.io](https://github.com/Portable-Linux-Apps/Portable-Linux-Apps.github.io), el icono (`icons/edita.png`, PNG de 128×128 como máximo; vale `resources/icons/hicolor/128x128/apps/edita.png`) y las capturas.
