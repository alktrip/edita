# Fase 116 — Las pruebas de aceptación frenan la publicación

Fecha: 2026-12-07

## Por qué

Desde la fase 114, el criterio de la 1.0 (ROADMAP) pide que las pruebas de aceptación pasen en las siete distribuciones de la CI. Hasta ahora, el trabajo `aceptacion` corría pero no frenaba la publicación: un escenario que fallaba solo se veía en la página de la ejecución. Si forman parte del criterio, un paquete que no las pasa no debe publicarse.

## Qué se hizo

- En `linux.yml`, el trabajo `publicar` espera también a `aceptacion`. Si un escenario falla en cualquiera de las siete distribuciones, la CI no publica el release continuo ni los paquetes de una etiqueta.
- El comentario del trabajo `aceptacion` lo explica.

Desde la fase 111, las pruebas de aceptación pasaron en todas las ejecuciones de la CI, salvo cuando fallaron los servidores de paquetes de las distribuciones. En ese caso basta con relanzar los trabajos fallidos.
