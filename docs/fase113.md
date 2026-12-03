# Fase 113 — El snap, fuera de la CI de cada push

Fecha: 2026-12-03

## Por qué

La Snap Store rechazó el confinamiento classic de Edita: lo reserva a proyectos maduros y conocidos, y todavía no hay forma de verificar a un publicador individual (detalles en [fase109.md](fase109.md#classic-rechazado-2026-12-03)). Sin classic, el snap no se puede publicar. En modo estricto Edita pierde la terminal, git, los compiladores y los servidores de lenguaje ([fase112.md](fase112.md)), así que publicarlo estricto tampoco sirve.

El trabajo `snap` corría en cada push y dependía de la Snap Store, que falló durante horas el 2026-12-01 y tiró la CI aunque el código estaba bien. Además, con la etiqueta de la 1.0 intentaría subir a la tienda y fallaría. «CI verde» es uno de los criterios de salida de la 1.0.

## Qué se hizo

- El trabajo `snap` sale de `linux.yml`: la CI de cada push y la de las etiquetas ya no dependen de la Snap Store.
- **`.github/workflows/snap.yml`**: el mismo trabajo, pero solo se lanza a mano. Construye el snap de x86_64 y arm64 con el AppImage y el .deb del release continuo, lo instala, lo arranca y revisa que no tenga enlaces externos. No sube nada.
- `snap-strict.yml` (fase 112) también se lanza solo a mano.
- `snap/snapcraft.yaml` y `packaging/snap-strict/` se conservan, para reactivar el snap en minutos el día que se pueda publicar (pasos en [fase109.md](fase109.md#reactivar)).
