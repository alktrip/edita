# Fase 118 — Fuzzing nocturno

Fecha: 2026-12-07

## Por qué

En cada push, `tst_robustness` (fase 117) prueba 300 variantes por lector, siempre con la misma semilla. Así es rápido y repetible, pero siempre ve los mismos archivos dañados. La búsqueda de la fase 117 encontró su error con 3000 variantes y sanitizers. Conviene que esa búsqueda siga sola, con más variantes y archivos distintos cada día.

## Qué se hizo

- `.github/workflows/fuzzing.yml`: todos los días (07:17 UTC), o a mano con las iteraciones y la semilla que se quieran. Compila `tst_robustness` con AddressSanitizer y UndefinedBehaviorSanitizer y lo corre con 20 000 variantes por lector y la fecha como semilla (`20261208`, `20261209`…).
- Si un lector falla:
  - se sube el artefacto `fuzz-failures` con el archivo dañado y el registro;
  - se abre un issue con la etiqueta `fuzzing`, con la semilla y la orden para repetirlo; si ya hay uno abierto, se comenta en él.
  Si falla la compilación o la instalación de paquetes, no se abre issue.
- `tst_robustness`, con `EDITA_FUZZ_OUTPUT=<carpeta>`:
  - escribe en esa carpeta la variante que se está probando (`<lector>.current`) antes de leerla, así que si un sanitizer detiene el proceso, ese archivo es el culpable;
  - deja `<lector>.failed` cuando falla una comprobación.
  Si todo pasa, la carpeta queda vacía. Ahora `fuzzText` también guarda la variante que falló, como ya hacía `fuzzFile`.

## Verificación

- `tst_robustness` con `EDITA_FUZZ_OUTPUT`: 15/15 y la carpeta queda vacía.
- El flujo se lanzó a mano en GitHub (ver el historial de Actions).
