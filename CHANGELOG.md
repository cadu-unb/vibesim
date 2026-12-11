# Changelog

Mudanças deste fork em relação ao [projeto original](https://github.com/vyneves/vibesim), a partir do commit `69d59ec`.

Comandos de commit prontos, para colar no terminal do Ubuntu (o commit é feito à mão). Mantido pela skill `escriba`.

## Pendentes

Em ordem de execução: o que deve ser commitado primeiro está no topo.

### Implementa as primeiras fases dos blocos 01, 02 e 03
Código de quatro fases aprovadas (B01·F01, B01·F02 com ressalvas, B02·F01, B03·F01); nenhum bloco fechado ainda. Cole:

```bash
git add CHANGELOG.md Makefile README.md src/app/app.cppm src/editor/editor.cppm src/ui/ui.cppm src/ui/icons.cppm tests/test_editor.cpp tests/test_icons.cpp tests/ui _plan/Retorno/Bloco_01/Fase_02.md _plan/Verificacao/Bloco_01/Fase_02.md
git commit -F - <<'EOF'
feat: implementa primeiras fases dos blocos 01, 02 e 03

- apoio de captura: opção --scale e comando de script uiclick
- módulo de ícones vs.icons com os 21 ícones de Wiring e Gates na paleta
- folha de ícones (--icon-sheet) e teste test_icons dentro do make test
- Editor::move_circuit para reordenar circuitos, com teste
- controle de zoom clicável no canvas e scripts de clique em tests/ui
- retorno e verificação da fase 02 do bloco 01 em _plan
EOF
git push origin ux-visual-improvements
```

## A fazer

Cada bloco vira uma entrada em "Pendentes" quando for concluído. Detalhes em [_plan/Implementacao/indice.md](_plan/Implementacao/indice.md).

- **Bloco 01 · Ícones gráficos na paleta**: apoio de captura (`--scale`, `uiclick`), módulo de ícones para os 50 tipos de componente, ícone de pasta e hierarquia.
- **Bloco 02 · Barra de ferramentas e botões de circuito**: mover circuitos, botões `+` `↑` `↓` `✕`, barra com ícones e atalhos de pinos, NOT, AND e OR.
- **Bloco 03 · Zoom clicável e menus**: controle de zoom e menus Project, Window e Help.
- **Bloco 04 · Componentes que faltam**: paridade ímpar e par, Bit Finder, gerador aleatório; segunda leva (transistor, porta de transmissão, joystick, teclado, TTY) bloqueada até replanejar.
- **Bloco 05 · Aparência do subcircuito**: reservado, sem fases. Vai mexer no formato `.vsim`.

## Commitados

Mais recente no topo: data, hash e assunto do commit.

- 2026-12-10 · `0024297` · plan: planeja interface no estilo Logisim em 4 blocos (6º commit: verificação do bloco 02 fase 01)
- 2026-12-10 · `534081a` · plan: planeja interface no estilo Logisim em 4 blocos (5º commit: ajusta fases dos blocos 02 e 03 e as dúvidas)
- 2026-12-10 · `934bc88` · plan: planeja interface no estilo Logisim em 4 blocos (4º commit: retorno e verificação do bloco 03 fase 01)
- 2026-12-10 · `d47b5ff` · plan: planeja interface no estilo Logisim em 4 blocos (3º commit: retorno do bloco 02 fase 01)
- 2026-12-10 · `1dcbfe0` · plan: planeja interface no estilo Logisim em 4 blocos (2º commit: retorno e verificação do bloco 01 fase 01)
- 2026-12-10 · `5ab0dc9` · plan: planeja interface no estilo Logisim em 4 blocos (1º commit: o plano, o inventário e as decisões)
- 2026-12-10 · `7fe8a0a` · Add two test circuits saved from the Save As dialog
- 2026-12-10 · `56ac806` · docs: add PT-BR docs/ folder with prerequisites and build guide (inclui o aviso de que o `zenity` é necessário para Save As e Open no WSL2)
- 2026-12-07 · `b339936` · README: add fork note pointing to WSL.md and CHANGELOG.md
- 2026-12-07 · `5784a24` · docs: add WSL.md and CHANGELOG.md
- 2026-12-07 · `46f7bdc` · Clamp initial window size to the smallest connected display
- 2026-12-07 · `fbb76b6` · Fix GCC 15.2 ICE (nonnull_arg_p) with libc calls reached only via import std
