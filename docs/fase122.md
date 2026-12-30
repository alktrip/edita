# Fase 122 — libexpat junto al Python incluido

Fecha: 2026-12-11

## El problema

La CI de la rama de la fase 121 falló en las pruebas de aceptación de Debian 12 y Fedora 41. Volvió a fallar al relanzarla: Edita arrancaba, pero el guion de las pruebas no llegaba a empezar.

Al reproducirlo en un contenedor de Debian 12:

- Edita no tenía ningún hilo de Python, y `PythonScript.so` no estaba en memoria.
- Al cargarlo a mano: `libpython3.10.so.1.0: undefined symbol: XML_SetHashSalt16Bytes`.
- El `libpython3.10` del paquete del 7 de diciembre (fase 120) solo pedía `XML_SetHashSalt`. El del 11 de diciembre pide también `XML_SetHashSalt16Bytes`.

Ubuntu 22.04, donde la CI compila los paquetes, publicó entre esas fechas una actualización de seguridad de Python 3.10 que usa una función nueva de libexpat. El paquete lleva ese `libpython`, pero no `libexpat`. linuxdeploy no la copia porque está en la lista de exclusión de AppImage (bibliotecas que se dan por presentes en todo sistema), y el `libexpat` de Debian 12 y Fedora 41 es anterior a esa función. Python Script no se cargaba en esas distribuciones: ni la consola ni los scripts, tampoco en el AppImage.

No tiene que ver con el código de la fase 121. Afecta a cualquier paquete compilado desde ese día, también la 1.0. La puerta de la fase 116 (sin aceptación no se publica) habría impedido publicarlo.

## La corrección

En dos pasos:

1. `packaging/appimage/build-appimage.sh` copia el `libexpat.so.1` del sistema de compilación (el que usa ese `libpython`) a `usr/lib`, junto a `libpython`, que tiene `RUNPATH $ORIGIN`. Si no encuentra la biblioteca, el script se detiene. Con eso pasó Fedora 41, pero Debian 12 seguía fallando. Allí el `fontconfig` del sistema carga su `libexpat` (2.5.0, sin la función) al arrancar Edita. Cuando luego se carga Python Script, el enlazador reutiliza la biblioteca ya cargada con ese nombre (`libexpat.so.1`) en lugar de la del paquete.
2. El ejecutable pide `libexpat.so.1` directamente (`patchelf --add-needed`). Así la nuestra se carga primero, desde `usr/lib`, y `fontconfig` usa también esa. libexpat es compatible hacia atrás. `patchelf` se añadió a la CI (trabajo `appimage`) y al sistema base de `build-portable.sh`.

El `.deb` y el `.rpm` salen del mismo AppDir.

## Verificación

- El paquete del primer paso, en un contenedor de Debian 12 con `patchelf --add-needed` aplicado a mano: 16 de 16 escenarios de aceptación.
- Las pruebas de aceptación en las siete distribuciones de la CI.

## Después (fase 128)

El 29 de diciembre de 2026 el AppImage dejó de abrir en Arch Linux: su `fontconfig` 2.19 pide `XML_GetCurrentLineNumber64`, de libexpat 2.9, y al cargarse antes la nuestra (la de Ubuntu 22.04) no la encontraba. El paquete lleva ahora libexpat 2.11.0, compilada de su código con el SHA-256 fijo. Si una distribución llega a pedir una función más nueva, hay que subir `EXPAT_VERSION`: lo avisa la prueba de aceptación en Arch.
