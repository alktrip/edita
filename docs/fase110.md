# Fase 110 — Edita en AM y Portable Linux Apps

Fecha: 2026-11-30

## Por qué

[Portable Linux Apps](https://portable-linux-apps.github.io/en/apps.html) es un catálogo de AppImages muy visitado. Se genera a partir de la lista de [AM](https://github.com/ivan-hc/AM), un gestor que instala y actualiza AppImages desde la terminal (`am -i edita`). Estar en AM pone a Edita en ese catálogo y le da a quien usa AppImages actualizaciones automáticas. Es trabajo de empaquetado: entra en la congelación de funciones de la 1.0.

## Qué se hizo

- **`packaging/am/x86_64/edita`** y **`packaging/am/aarch64/edita`**: los scripts de instalación de AM, con la plantilla oficial (versión 3.6). Cambia solo la búsqueda de la versión: `releases/latest` de la API de GitHub, que excluye el release `continuous` (prerelease), con el AppImage de cada arquitectura por su nombre.
- **`packaging/am/README.md`**: cómo enviarlo a AM (los dos scripts y la línea para las listas de x86_64 y aarch64) y cómo añadir el icono y las capturas a la ficha del sitio.

## Pruebas

En un Ubuntu 22.04 limpio (el chroot de `build-portable`, con root falso):

- La búsqueda de la versión da el AppImage de la rc.8 en las dos arquitecturas, no el de `continuous`.
- La instalación descarga el AppImage, lo enlaza en `/usr/local/bin/edita` y Edita arranca (`edita 1.0.0-rc.8`).
- Instala el lanzador (`Exec=edita %F`, con los tipos de archivo) y el icono (PNG).
- `AM-updater` responde que no hay versión nueva.
- `remove` lo deja todo como estaba.

## Pendiente

El pull request a `ivan-hc/AM`, con la 1.0.0.
