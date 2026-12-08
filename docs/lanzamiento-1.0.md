# Lanzamiento de la 1.0 — lista del 14 de diciembre de 2026

La rama `release/1.0.0` ya tiene la versión sin sufijo, las notas (`packaging/release-notes/v1.0.0.md`) y su `<release>` en el metainfo, con la fecha 2026-12-14 y las correcciones desde la rc 8. Un merge de prueba de `main` el 7 de diciembre no dio conflictos.

## 1. ¿Se cumple el criterio? (ROADMAP)

- [ ] **14 días sin errores graves en la rc 8** (publicada el 2026-11-28). Que no haya issues abiertos de un cierre, pérdida de datos o un paquete que no instala:
      `gh issue list --state open --label bug`
      Revisar también Discussions y los issues de `fuzzing` (fase 118).
- [ ] **Pruebas de aceptación en las siete distribuciones**: el trabajo `aceptacion` del último push a `main`.
- [ ] **CI en verde**: `gh run list --branch main --limit 3`.

Si algo falla, no se publica la 1.0: se corrige en `main`, se publica una rc 9 y se cuentan otros 14 días.

## 2. Preparar la rama

```bash
git switch release/1.0.0
git merge origin/main               # solo correcciones desde la rc 8
```

- [ ] Si entró algo después del 7 de diciembre, añadirlo a «Qué cambia desde la rc 8» de las notas (las dos lenguas) y al `<release version="1.0.0">` del metainfo.
- [ ] Si la fecha no es el 14, cambiarla en el metainfo.
- [ ] Compilar y probar con GCC, clang y `build-portable/ci12.sh`.
- [ ] `git push origin release/1.0.0` y esperar la CI en verde.

## 3. Publicar

```bash
git tag -a v1.0.0 -m "Edita 1.0.0"
git push origin v1.0.0
```

La CI publica el release `v1.0.0` con las notas de `packaging/release-notes/v1.0.0.md`:
AppImage, `.deb` y `.rpm` para x86_64 y arm64.

- [ ] Comprobar los seis paquetes en la página del release.
- [ ] `releases/latest` apunta a la 1.0. Una rc instalada avisa de la versión nueva.
- [ ] La página (GitHub Pages) se regenera y descarga la 1.0.
- [ ] Merge de `release/1.0.0` a `main`, para que `main` siga desde la 1.0. El sufijo de la versión en desarrollo hacia la 1.1 se decide entonces.

## 4. Después (lo hace el autor)

- [ ] **AUR**: `packaging/aur/README.md`, «Publicar una versión», con tu propia clave SSH.
- [ ] **AM / Portable Linux Apps**: el pull request de `packaging/am/README.md`. Antes, releer las reglas de contribución de AM por si piden algo sobre el uso de IA.
- [ ] **Anuncios**: los escribe el autor. Revisar las reglas de cada comunidad y decir que Edita se desarrolla con ayuda de IA.
- [ ] Atender los issues y Discussions de los primeros días.

Flathub y la Snap Store quedan fuera de la 1.0 (fases 113 y 114).
