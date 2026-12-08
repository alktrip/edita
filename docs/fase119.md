# Fase 119 — La rama de la 1.0, lista para el 14 de diciembre

Fecha: 2026-12-07

## Por qué

La decisión sobre la 1.0 es el 14 de diciembre. Las notas de la rama `release/1.0.0` todavía contaban lo que cambió desde la rc 7, que ya trajo la rc 8, y no tenían las correcciones posteriores. Además, no había una lista escrita de los pasos de ese día.

## Qué se hizo

- En `release/1.0.0` (commit `539e3a8`):
  - `packaging/release-notes/v1.0.0.md`: «Qué cambia desde la rc 8», en español y en inglés, con las correcciones desde la rc 8 (paréntesis por colores con el tema, autocompletado de rutas no ASCII y de funciones, Structured Text, desbordamiento en snippets, enlace roto de `sitecustomize.py`, pruebas de aceptación) y el enlace a las notas de la rc 8;
  - `resources/edita.metainfo.xml.in`: la fecha prevista (2026-12-14) y la misma descripción, abreviada. `appstreamcli validate --strict` pasa.
- Un merge de prueba de `main` en la rama: sin conflictos, y la versión se queda en 1.0.0 sin sufijo. Se deshizo, porque el merge de verdad se hace el día 14.
- `docs/lanzamiento-1.0.md`: la lista del día 14, con estos pasos:
  - comprobar el criterio;
  - preparar la rama;
  - etiquetar y verificar el release;
  - lo que después hace el autor (AUR, AM, anuncios).
