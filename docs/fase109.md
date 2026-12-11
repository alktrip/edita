# Fase 109 — El snap para la Snap Store

Fecha: 2026-11-30

## Por qué

La Snap Store es la tienda de Ubuntu y la que ven por defecto muchos de sus usuarios (Ubuntu Software / App Center). El nombre `edita` ya está registrado a nombre del proyecto (fase 108). Esta fase prepara el paquete; se publicará después de Flathub. Es trabajo de empaquetado, así que entra en la congelación de funciones de la 1.0.

## Decisiones

- **Classic, no strict.** En el confinamiento estricto de Snap, Edita no puede ejecutar los programas del usuario: git, los servidores de lenguaje, los formateadores, las tareas ni la shell de la terminal. Y Snap no tiene un puente como el de Flatpak (fase 105). Es el mismo caso que VS Code o Sublime Text, que están en la tienda como classic. Classic hay que pedirlo en el foro de Snapcraft, y lo aprueba a mano el equipo de la tienda.
- **El snap envuelve el AppImage**, no recompila Edita. La base de los snaps (core24, Ubuntu 24.04) trae Qt 6.4 y Edita necesita Qt 6.7 o más nuevo. El AppImage lleva su propio Qt 6.8.3 y es el binario que la CI ya prueba, instala en Fedora y Debian, y del que salen el `.deb` y el `.rpm`. Un snap classic se ejecuta en el sistema como el AppImage, con los mismos requisitos: glibc 2.35 en x86_64 y 2.39 en arm64.
- **Dentro de un snap**, Edita se comporta como en Flatpak en lo que depende de la tienda:
  - no avisa de versiones nuevas, porque snapd la actualiza;
  - la página de asociaciones de archivos se desactiva: snapd exporta el `.desktop` como `edita_edita.desktop`, con sus tipos de archivo.

  Los plugins que se compilan en el equipo (las recetas) funcionan, porque un snap classic ve el compilador del sistema.

## Qué se hizo

- **`snap/snapcraft.yaml`**:
  - base core24, classic, para amd64 y arm64;
  - extrae el AppImage de su arquitectura de `dist/` y le quita lo que solo usa el AppImage (`AppRun`, el icono y el `.desktop` de la raíz);
  - la versión y el grado salen del nombre del AppImage: una versión de prueba (`-rc.8`) es `devel` y no puede ir al canal estable;
  - el resumen y la descripción salen de los metadatos de AppStream (`parse-info`), y `common-id` los enlaza con `io.github.alktrip.Edita`.
- **`core/Sandbox`**:
  - `isSnap()`: `$SNAP_NAME` es `edita` y existe `$SNAP` (lanzado desde la terminal de otro snap, no cuenta);
  - `isStorePackage()`: Flatpak o Snap;
  - `updateCheckEnabled()`: lo permite la compilación y no es de una tienda.

  Reemplazan a `kUpdateCheck` y a `isFlatpak()` donde lo que importa es si lo actualiza una tienda.
- **CI** (`linux.yml`, trabajo `snap`):
  - en x86_64 y arm64, construye el snap con los AppImage de la misma ejecución (`snapcraft pack --destructive-mode` en Ubuntu 24.04);
  - lo instala con `snap install --dangerous --classic`;
  - comprueba que arranca y que snapd exportó su `.desktop`;
  - lo guarda como artefacto;
  - con una etiqueta `v*` y el secreto `SNAPCRAFT_STORE_CREDENTIALS`, lo sube: una versión de prueba al canal `beta` y una estable al `stable`. Sin el secreto, ese paso no se ejecuta.

## Para publicarlo

1. Pedir el confinamiento classic en el foro de Snapcraft, en la categoría [classic-confinement](https://forum.snapcraft.io/c/store-requests/classic-confinement/26), con la justificación de este documento. Una cuenta nueva del foro admite solo dos enlaces por mensaje.
2. Generar la credencial de la tienda (`snapcraft export-login --snaps=edita --acls=package_access,package_push,package_update,package_release credenciales.txt`) y guardarla como secreto `SNAPCRAFT_STORE_CREDENTIALS` del repositorio.
3. Con la siguiente etiqueta, la CI lo sube; tras la primera subida, hacerlo público en el panel de la tienda.

## Pruebas

- `tst_sandbox`: la detección del snap (también que otro snap no cuenta), que no avise de versiones y que la página de asociaciones se desactive.
- La CI construye, instala y arranca el snap en x86_64 y arm64.

## La primera subida

La primera revisión (`1.0.0-rc.8`, al canal edge, 2026-12-01) la rechazó la revisión automática de la tienda por dos motivos:

- **`confinement 'classic' not allowed`**: lo esperado. Un snap classic no se publica hasta que la tienda aprueba la solicitud del foro.
- **`external symlinks`**: `usr/lib/python3.10/sitecustomize.py` era un enlace a `/etc/python3.10/sitecustomize.py`. La biblioteca estándar de Python que el AppImage copia de Ubuntu 22.04 lo trae; en Debian y Ubuntu carga su informador de errores, y fuera de Ubuntu no existe. Ahora `build-appimage.sh` no lo copia (tampoco quedaba bien en el `.deb` ni en el `.rpm`, donde era un enlace roto fuera de Ubuntu). El `snapcraft.yaml` borra cualquier enlace que salga del snap, y la CI falla si queda alguno.


## Classic rechazado (2026-12-03)

La [solicitud de classic](https://forum.snapcraft.io/t/54723), con la evidencia de la fase 112, la rechazó un revisor de la tienda. El confinamiento classic está reservado para aplicaciones maduras y conocidas, publicadas por proyectos o entidades con trayectoria. La única vía para un publicador individual («Well-known project») es para proyectos con años de historia, comunidades grandes y muchos mantenedores. La tienda dice que prepara otras formas de verificar a publicadores individuales, pero todavía no existen.

Desde la fase 113, el snap no se publica ni corre en la CI de cada push: `.github/workflows/snap.yml` lo construye y lo prueba a mano. El nombre `edita` sigue registrado en la tienda.

### Reactivar

Cuando haya una vía de verificación para publicadores individuales, o el proyecto cumpla la de «Well-known project»:

1. Lanzar `snap.yml` y `snap-strict.yml` a mano para comprobar que el snap sigue bien.
2. Pedir el classic otra vez en [classic-confinement](https://forum.snapcraft.io/c/store-requests/classic-confinement/26) con su formulario. La imagen de la fase 112 sirve de evidencia.
3. Con la aprobación, volver a poner el paso «Subir a la Snap Store» (está en el historial de `linux.yml` hasta la fase 112) y el secreto `SNAPCRAFT_STORE_CREDENTIALS`.
