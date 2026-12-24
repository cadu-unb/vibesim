# Changelog

Mudanças deste fork em relação ao [projeto original](https://github.com/vyneves/vibesim), a partir do commit `69d59ec`.

Comandos de commit prontos, para colar no terminal do Ubuntu (o commit é feito à mão). Mantido pela skill `escriba`.

## Pendentes

Em ordem de execução: o que deve ser commitado primeiro está no topo.

### Implementa o bloco 03 (zoom clicável e menus)
Menus `Project`, `Window` e `Help` no estilo do Logisim e cliques por nome nos scripts; fases 02 e 03 do bloco 03 e fase 05 do bloco 01 aprovadas, fechando o bloco 03. Cole:

```bash
git add CHANGELOG.md README.md src/app/app.cppm src/platform/platform.cppm src/ui/ui.cppm tests/ui _plan/Retorno/Bloco_01/Fase_05.md _plan/Verificacao/Bloco_01/Fase_05.md _plan/Retorno/Bloco_03 _plan/Verificacao/Bloco_03
git commit -F - <<'EOF'
feat: implementa o bloco 03 (zoom clicável e menus)

- menus Project, Window e Help na ordem do Logisim, com View depois deles
- Project move, define como principal e remove circuitos; Window minimiza, maximiza e fecha; Help abre o About
- os 15 itens do Logisim sem função equivalente aparecem desativados
- scripts de captura clicam por nome (uiclick @nome) em vez de pixel
- retornos e verificações das fases em _plan
EOF
git push origin ux-visual-improvements
```

## A fazer

Cada bloco vira uma entrada em "Pendentes" quando for concluído. Detalhes em [_plan/Implementacao/indice.md](_plan/Implementacao/indice.md).

- **Bloco 01 · Ícones gráficos na paleta**: falta só a fase 04 (ícone de pasta e hierarquia, folha de ícones em escala maior, teste de ordem dos ícones).
- **Bloco 02 · Barra de ferramentas e botões de circuito**: faltam os botões `+` `↑` `↓` `✕`, a barra com ícones e os atalhos de pinos, NOT, AND e OR.
- **Bloco 04 · Componentes que faltam**: paridade ímpar e par, Bit Finder, gerador aleatório; segunda leva (transistor, porta de transmissão, joystick, teclado, TTY) bloqueada até replanejar.
- **Bloco 05 · Aparência do subcircuito**: reservado, sem fases. Vai mexer no formato `.vsim`.

## Commitados

Mais recente no topo: data, hash e assunto do commit.

- 2026-12-23 · `39e77f0` · +
- 2026-12-10 · `c63c9b4` · +
- 2026-12-10 · `631d998` · plan: revisa o plano e registra a fase 03 do bloco 01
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
