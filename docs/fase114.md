# Fase 114 — Para quien viene de Notepad++

Fecha: 2026-12-07

## Por qué

Edita quiere ser la alternativa a Notepad++ para quien llega a Linux desde Windows. Hasta ahora nadie de fuera lo había probado: no se había presentado en ningún sitio, y la Snap Store y Flathub no son una opción por ahora ([fase 113](fase113.md)). Antes de anunciarlo, el README y la página tenían que responder rápido lo que esa persona quiere saber: si funciona igual, cómo trae su configuración y cómo se ve en uso. Es documentación: entra en la congelación de funciones de la 1.0.

## Qué se hizo

- **«Coming from Notepad++?» / «¿Vienes de Notepad++?»**, una sección nueva en los dos README:
  - los mismos atajos y menús;
  - una tabla para traer la configuración desde `%APPDATA%\Notepad++`: `shortcuts.xml` con los atajos y las macros, los temas, los lenguajes definidos por el usuario y el autocompletado, con el nombre exacto de cada menú;
  - qué pasa con los plugins de Notepad++;
  - lo que falta (paneles de proyecto, texto de derecha a izquierda).
- **La página web**:
  - la respuesta «¿Puedo traer mi configuración?» explica los mismos pasos;
  - una pregunta nueva lleva a Discussions;
  - se quitó el «Flatpak pronto» que quedaba.
- **GitHub Discussions** activado, para preguntas e ideas que no son errores.
- **Una animación** (`docs/images/en/edita-demo.gif`, 17 s, 240 KB) al inicio del README y de la página:
  - escribir Python con su color;
  - Ctrl+D;
  - la Lista de funciones y el Mapa del documento;
  - el tema Monokai;
  - la terminal.

  La graba `tools/demo/record.sh`: Edita en Xvfb, con una configuración nueva, manejado por `tools/demo/demo.py` desde Python Script, como las pruebas de aceptación, y convertido a GIF con ffmpeg. La terminal usa un bash sin configuración y con un prompt neutro, para no mostrar el usuario ni el nombre del equipo. Edita arranca con el aspecto por omisión, sin el modo oscuro del escritorio.
- **El criterio de la 1.0** ([ROADMAP](../ROADMAP.md)):
  - «dos personas ajenas recorren PROBAR.md» pasa a ser «las pruebas de aceptación, que recorren PROBAR.md dentro de los paquetes instalados, pasan en las siete distribuciones de la CI»;
  - el ROADMAP explica el cambio: nadie de fuera lo había probado porque Edita no se había anunciado;
  - los informes de pruebas siguen siendo bienvenidos después de la 1.0.

Para grabar la animación otra vez:

```sh
tools/demo/record.sh docs/images/en/edita-demo.gif ./Edita-<versión>-x86_64.AppImage
```
