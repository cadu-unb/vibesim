# Changelog

Mudanças deste fork em relação ao [projeto original](https://github.com/vyneves/vibesim), a partir do commit `69d59ec`.

Comandos de commit prontos, para colar no terminal do Ubuntu (o commit é feito à mão). Mantido pela skill `escriba`.

## Pendentes

Em ordem de execução: o que deve ser commitado primeiro está no topo.

### Revisa o plano e registra a fase 03 do bloco 01
Retorno e verificação da fase 03 do bloco 01 (aprovada) e a revisão geral do plano: uma fase nova, sete fases ajustadas e quatro decisões abertas. Só arquivos de `_plan`. Cole:

```bash
git add CHANGELOG.md _plan/Implementacao _plan/Retorno/Bloco_01/Fase_03.md _plan/Verificacao/Bloco_01/Fase_03.md _plan/_duvidas/02_revisao_do_plano.md
git commit -F - <<'EOF'
plan: revisa o plano e registra a fase 03 do bloco 01

- retorno e verificação da fase 03 do bloco 01 (29 ícones restantes)
- fase nova no bloco 01: cliques por nome nos scripts (uiclick @nome)
- fase 04 do bloco 01 ganha folha de ícones em escala maior e teste de ordem
- fases dos blocos 02 e 03 passam a usar cliques por nome
- critério do Random Generator troca make asan por make debug
- índice com ordem de execução e arquivo de dúvidas da revisão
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

- 2026-12-10 · `6a6425f` · feat: implementa primeiras fases dos blocos 01, 02 e 03 (2º commit: 29 ícones restantes, fase 03 do bloco 01)
- 2026-12-10 · `3c935cc` · feat: implementa primeiras fases dos blocos 01, 02 e 03 (1º commit: código das fases B01·F01, B01·F02, B02·F01 e B03·F01)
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
