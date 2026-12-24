# Changelog

Mudanças deste fork em relação ao [projeto original](https://github.com/vyneves/vibesim), a partir do commit `69d59ec`.

Comandos de commit prontos, para colar no terminal do Ubuntu (o commit é feito à mão). Mantido pela skill `escriba`.

## Pendentes

Em ordem de execução: o que deve ser commitado primeiro está no topo.

### Implementa a primeira leva do bloco 04 (quatro componentes novos)
Odd Parity, Even Parity, Bit Finder e Random Generator; fases 01 (com ressalvas), 02 e 03 aprovadas. A fase 04 (segunda leva) segue bloqueada até replanejar. Também conserta o `HEAD`, que não compila desde o commit `af2c5d9`. Cole:

```bash
git add CHANGELOG.md README.md src/model/types.cppm src/model/registry.cppm src/sim/engine.cpp src/sim/netlist.cpp src/render/scene.cppm src/ui/icons.cppm src/ui/ui.cppm tests/test_engine.cpp _plan/Implementacao/Bloco_04/Fase_01.md _plan/Retorno/Bloco_04 _plan/Verificacao/Bloco_04
git commit -F - <<'EOF'
feat: adiciona Odd Parity, Even Parity, Bit Finder e Random Generator

- portas de paridade na categoria Gates, com 2 a 32 entradas e barramento
- Bit Finder em Arithmetic: acha o primeiro ou o último bit 1 ou 0
- Random Generator em Memory: sequência de 48 bits com semente, enable e reset
- ícone de paleta e testes de motor para cada tipo novo
- completa o que o commit anterior levou pela metade em ui.cppm e README
- retornos e verificações das fases em _plan
EOF
git push origin ux-visual-improvements
```

## A fazer

Cada bloco vira uma entrada em "Pendentes" quando for concluído. Detalhes em [_plan/Implementacao/indice.md](_plan/Implementacao/indice.md).

- **Bloco 01 · Ícones gráficos na paleta**: falta só a fase 04 (ícone de pasta e hierarquia, folha de ícones em escala maior, teste de ordem dos ícones).
- **Bloco 02 · Barra de ferramentas e botões de circuito**: faltam os botões `+` `↑` `↓` `✕`, a barra com ícones e os atalhos de pinos, NOT, AND e OR.
- **Bloco 04 · Componentes que faltam**: falta a segunda leva (transistor, porta de transmissão, joystick, teclado, TTY), bloqueada até replanejar.
- **Bloco 05 · Aparência do subcircuito**: reservado, sem fases. Vai mexer no formato `.vsim`.

## Commitados

Mais recente no topo: data, hash e assunto do commit.

- 2026-12-23 · `af2c5d9` · feat: implementa o bloco 03 (zoom clicável e menus) (2º commit; levou também parte da fase 01 do bloco 04 em `ui.cppm` e `README.md`)
- 2026-12-23 · `9eb8e89` · feat: implementa o bloco 03 (zoom clicável e menus) (1º commit)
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
