# Changelog

Changes in this fork relative to [vyneves/vibesim](https://github.com/vyneves/vibesim).
Format based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

---

## 2026-12-10 · Plano da interface no estilo Logisim escrito
**Estado:** pendente

```
git add CHANGELOG.md _plan/
git commit -m "plan: planeja interface no estilo Logisim em 4 blocos

- adiciona inventario Logisim x VibeSim e prints de referencia em _plan/print e _plan/print2
- bloco 1: icones graficos na paleta, com apoio de captura e teste de cobertura
- bloco 2: toolbar com icones, atalhos de componente e botoes de circuito
- bloco 3: zoom clicavel e menus Project, Window e Help
- bloco 4: componentes que faltam, em duas levas
- registra as decisoes do usuario em _plan/_duvidas"
git push
```

---

## [Unreleased] - 2026-12-07

Based on upstream commit `69d59ec`.

### Fixed
- Build with GCC 15.2: avoid `internal compiler error: in nonnull_arg_p` by including `<cstdio>`,
  `<cstdlib>` and `<cstring>` in the global module fragment of `vs.render`, `vs.app` and `vs.ui`.
- Interactive window opening larger than the screen on small displays (for example 1366x768):
  the initial size is now limited to 90% of the smallest connected display. `--screenshot` runs
  keep the requested size.

### Added
- `docs/WSL.md`: why this fork exists, how to build and run on WSL2 + WSLg, and known issues.
- `docs/PRE-REQUISITOS.md` and `docs/COMPILAR.md`: prerequisites with install steps (WSL2 / Ubuntu)
  and how to build, in PT-BR. `docs/README.md` is the index.
- Docs: `zenity` is listed as a prerequisite. SDL3 file dialogs need `zenity` or `xdg-desktop-portal`,
  and WSL2 ships neither, so Save As, Open and Export PNG show no window (and no error) without it.
  Not fixed in code: the dialog callback still ignores errors silently.
- `CHANGELOG.md`.
