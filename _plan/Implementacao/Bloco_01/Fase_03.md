# Bloco 01 · Fase 03: Ícones dos 29 tipos restantes e cobertura total

Status: pendente

## Pedido

A Fase 02 deste bloco criou o módulo de ícones (primitivas em grade 16×16, sem ImGui), a função de desenho com `ImDrawList` em `src/ui/ui.cppm`, a folha `--icon-sheet`, o teste `tests/test_icons.cpp` e os ícones de `Wiring` e `Gates`. Faltam 29 tipos, que ainda mostram texto abreviado na paleta e `MISSING` na folha.

1. Criar os 29 ícones da tabela abaixo, no mesmo módulo e no mesmo formato.
2. Remover da paleta (`palette_window`) o caminho de texto abreviado: todo item passa a mostrar ícone.
3. Apertar o teste: `tests/test_icons.cpp` passa a exigir ícone para **todo** `CompType` de `0` a `Count`, sem filtro de categoria. Manter as checagens de coordenada dentro de `[0, 16]` e de listas não idênticas entre tipos.
4. Se a tabela de ícones for um array indexado por `CompType`, acrescentar `static_assert` de que o tamanho é `CompType::Count`.

### Tabela de formas

Traço = cor de texto do tema. "Caixa" = retângulo de contorno. Desenhos próprios; servem de critério de aceite.

| Tipo (`TypeInfo.name`) | Forma |
|---|---|
| Multiplexer | trapézio que estreita para a direita, com dois traços de entrada à esquerda e um de saída à direita |
| Demultiplexer | trapézio que alarga para a direita, com um traço de entrada à esquerda e dois de saída à direita |
| Decoder | trapézio que alarga para a direita, com três traços de saída à direita e nenhum à esquerda |
| Priority Encoder | caixa com o texto `Pri` |
| Bit Selector | trapézio que estreita para a direita, com um traço vertical de seleção entrando por baixo |
| Adder | caixa com `+` |
| Subtractor | caixa com `−` |
| Multiplier | caixa com `×` |
| Divider | caixa com `÷` |
| Negator | caixa com `−x` |
| Comparator | caixa com `<` e `>` |
| Shifter | caixa com seta para a direita |
| Bit Counter | caixa com `#` |
| D Flip-Flop | caixa com a letra `D` |
| T Flip-Flop | caixa com a letra `T` |
| JK Flip-Flop | caixa com `JK` |
| SR Flip-Flop | caixa com `SR` |
| Register | caixa com dois retângulos pequenos lado a lado dentro |
| Counter | caixa com `+1` |
| Shift Register | caixa com três pontas de seta `>>>` |
| RAM | caixa com `RAM` |
| ROM | caixa com `ROM` |
| Button | quadrado de cantos redondos com um quadrado menor dentro |
| LED | círculo vermelho cheio |
| 7-Segment Display | caixa com um `8` feito de sete traços vermelhos |
| Hex Digit Display | caixa com a letra `F` vermelha |
| LED Matrix | grade de 3×3 pontos verdes |
| Subcircuit | caixa com dois traços curtos saindo à esquerda e dois à direita (pinos) |
| Text | letra `A` grande |

## Premissas

- **Decisão do usuário (2026-12-10):** os ícones são vetoriais e próprios, descritos como dados (primitivas) e desenhados com `ImDrawList`. Não usar o SDF do canvas para ícones.
- **Decisão do usuário (2026-12-10):** a interface continua em inglês.
- **Nada copiado do Logisim** (é GPL): nenhum arquivo de imagem entra no repositório.
- O ícone de `Subcircuit` também é usado nos itens da seção `Subcircuits` da paleta (cada circuito do projeto). Motivo: hoje esses itens não têm ícone nenhum.
- O campo `TypeInfo.icon` (texto) continua existindo: o canvas o usa dentro das caixas.
- Idioma do código e dos comentários: inglês.

## Depende de

- Bloco 01 · Fase 02.

## Escopo

- Pode mexer: `src/ui/` (módulo de ícones e `ui.cppm`), `tests/test_icons.cpp`.
- Não mexer: `src/sim/`, `src/io/`, `src/model/`, `src/render/`, `src/editor/`, `src/app/`, formato `.vsim`, `docs/`, `CHANGELOG.md`. Nenhum arquivo de imagem novo. Sem `git add`, commit, push ou stash.

## Como rodar (terminal Ubuntu/WSL, raiz do repositório)

```bash
cd ~/github/vibesim
make -j$(nproc) CXX=g++-15
make test CXX=g++-15
export GALLIUM_DRIVER=d3d12
```

Capturas vão para `/tmp` (do WSL), nunca para dentro do repositório. Pelo Windows, o mesmo arquivo é `\\wsl.localhost\Ubuntu\tmp\<nome>.png`. O verificador abre cada PNG com a ferramenta de leitura de imagem. Captura que não gera arquivo ou sai vazia = REPROVADO.

## Checklist de verificação (critérios de aceite)

> Base para seguir em frente: a próxima fase só começa depois que todos estes itens forem confirmados em `Verificacao`. O planejador só escreve a lista; quem confere é o verificador.

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0` e nenhuma linha traz `FAIL`.
- [ ] 2. Critério automático de cobertura total: em `tests/test_icons.cpp` o laço vai de `0` a `CompType::Count` sem filtro de categoria nem lista manual. Prova prática: o verificador esvazia temporariamente o ícone de um tipo (ex.: `ROM`), roda `make test CXX=g++-15` e vê falha com código de saída diferente de `0`; depois desfaz e confirma `git diff` igual ao de antes.
- [ ] 3. `./vibesim --icon-sheet --scale 1 --screenshot /tmp/b1f3_sheet.png --frames 8 --size 1500x900 --hidden` gera PNG 1500x900 com 50 células nomeadas, **nenhuma** com `MISSING`. As 29 células de `Multiplexer` até `Text` batem com a tabela de formas desta fase, linha por linha. `LED`, `7-Segment Display` e `Hex Digit Display` têm vermelho; `LED Matrix` tem verde.
- [ ] 4. `./vibesim --gallery --scale 1 --screenshot /tmp/b1f3_dark.png --frames 8 --size 1500x2300 --hidden` e o mesmo com `--light` em `/tmp/b1f3_light.png` geram PNG 1500x2300. Nas duas, **todo** item visível da paleta, de `Input Pin` a `Text`, e os itens de `Subcircuits`, tem uma forma à esquerda do nome; nenhum mostra texto abreviado como `MUX`, `CMP`, `REG` ou `BTN` numa caixinha cinza. Nenhum ícone some no fundo em nenhum dos dois temas.
- [ ] 5. `./vibesim --icon-sheet --scale 2 --screenshot /tmp/b1f3_sheet_s2.png --frames 8 --size 1500x900 --hidden`: os ícones aparecem maiores que em `/tmp/b1f3_sheet.png`, com traço proporcional, sem texto vazando para fora das caixas (ex.: `RAM`, `ROM`, `Pri` ficam dentro da caixa).
- [ ] 6. `git status --short` não lista nenhum arquivo de imagem novo e `git diff --stat -- src/sim src/io src/model src/app` não imprime nada além do que a Fase 02 já tinha deixado em `src/app`. Não contam, porque já estavam assim antes do ciclo: `.gitignore`, `third_party/imgui/backends/vulkan/generate_spv.sh`, `vibesim.jpg`, `_plan/`.
