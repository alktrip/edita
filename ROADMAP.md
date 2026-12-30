# Edita roadmap

This is the planned work, not a promise of dates. Priorities change with what testers report. Finished work is in the [release notes](https://github.com/alktrip/edita/releases) and, phase by phase, in [docs/historial.md](docs/historial.md).

## Now: 1.0

- **Release candidates.** The [latest release](https://github.com/alktrip/edita/releases/latest) is a release candidate for 1.0.
- **Feature freeze** since 28 November 2026: until 1.0, only bug fixes, documentation and packaging. New features wait for 1.1.
- **When 1.0 is ready.** 1.0.0 is released when all of these are true:
  1. no serious bug has been reported for 14 days on the latest release candidate (a crash, data loss, a file saved wrong, or a feature from the [testing guide](PROBAR.md) that does not work);
  2. the [acceptance tests](tests/acceptance), which go through the [testing guide](PROBAR.md) inside the installed packages, pass on the seven distributions of CI (Ubuntu 22.04 and 24.04, Debian 12 and 13, Fedora, openSUSE and Arch);
  3. CI is green on x86_64 and arm64, with the sanitizers, and the packages install on Fedora and Debian.

  Until 7 December 2026, item 2 asked for two people outside the project to go through the testing guide. Nobody had yet, because Edita had not been announced, so it was replaced by the acceptance tests; reports from people who try Edita are still the most useful feedback after 1.0.
- **Distribution.** 1.0 ships as AppImage, `.deb` and `.rpm` on GitHub Releases. The Flatpak manifest ([packaging/flatpak](packaging/flatpak)) builds Edita locally, but Edita is not submitted to Flathub for now: Flathub does not accept AI-assisted manifests or submissions, and asks for a longer development history.
- **Brought forward from 1.1** (in rc.4): panels remember their position and size, F1 opens the manual section of the current dialog or panel, a TODO panel, a filter for Folder as Workspace, a history tab in the Git panel, and tools for CSV, JSON and YAML.
- **Plugins on arm64.** Done: the catalog builds every plugin for arm64 too, and Edita on arm64 installs them prebuilt (from rc.4 on).
- **Memory checks in CI.** Done: every test also runs with AddressSanitizer and UndefinedBehaviorSanitizer, and packages are not published if they fail.

## Next: 1.1

**macOS.** Edita is an application for Mac and Linux. It already builds and passes its tests on a Mac ([phase 128](docs/fase128.md)), with a `.dmg` in the [development build](https://github.com/alktrip/edita/releases/tag/continuous) and the plugin catalog; what is left before the first stable version is Mac shortcuts and menus, and signing.

Planned features, none of them in Notepad++ yet:

- More interface languages, from the Notepad++ translation files
- Run a macro on all the files of a folder
- A fuzzy (typo-tolerant) mode in the Find dialog
- Multi-line tab bar
- Accessibility review (screen readers, keyboard only, contrast)

## Notepad++ parity

Almost every Notepad++ command is in Edita. What is still missing is listed in [docs/paridad-npp.md](docs/paridad-npp.md):

- Project panels (Notepad++ `.workspace` files)
- Right-to-left text direction

## Later

- **AUR package**, when AUR registration reopens (the `PKGBUILD` is ready in [packaging/aur](packaging/aur)).
- **AM and Portable Linux Apps.** The AM install scripts are ready ([packaging/am](packaging/am)) and will be submitted with 1.0.
- **Snap package.** The name `edita` is registered in the Snap Store and the package is ready ([snap/snapcraft.yaml](snap/snapcraft.yaml)), but the store declined classic confinement in December 2026: it is reserved for long-established projects. It will be requested again when the store offers vetting for individual publishers.
- More Notepad++ plugins in the [catalog](https://github.com/alktrip/edita-plugins).

Ideas and requests are welcome in [Issues](https://github.com/alktrip/edita/issues/new/choose).
