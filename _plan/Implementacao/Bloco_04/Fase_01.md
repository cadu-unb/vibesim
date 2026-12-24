# Bloco 04 · Fase 01: Componentes `Odd Parity` e `Even Parity`

Status: pendente

## Pedido

O Logisim tem as portas "Paridade ímpar" e "Paridade par"; o VibeSim não. Criar os dois tipos de componente, na categoria `Gates`:

| Nome (`TypeInfo.name`) | Saída |
|---|---|
| `Odd Parity` | `1` quando o número de entradas em `1` é ímpar; senão `0` |
| `Even Parity` | `1` quando o número de entradas em `1` é par (zero conta como par); senão `0` |

Comportamento igual ao das outras portas de várias entradas (`AND`, `OR`, `XOR`):

- 2 a 32 entradas, largura de barramento configurável (a conta é feita bit a bit), negação por entrada, rótulo e orientação: mesmas propriedades de `kGateFlags` em `src/model/registry.cppm`.
- Entrada flutuante ou em erro: mesmo tratamento que a porta `XOR` dá hoje em `src/sim/engine.cpp`.
- Mesmo layout de portas e mesmo tamanho de corpo de uma porta `AND` com o mesmo número de entradas.
- No canvas: corpo em caixa retangular com o texto `2k+1` (ímpar) ou `2k` (par) dentro.

Pontos a tocar (todo tipo novo passa por eles):

1. `CompType` em `src/model/types.cppm`: dois valores novos no fim do grupo `Gates`.
2. `kTypes` em `src/model/registry.cppm`: duas linhas na **mesma posição** do enum (há um `static_assert` de tamanho), com `.icon = "2k+1"` e `.icon = "2k"`; valores padrão e `layout_of()` para os dois tipos.
3. `src/sim/engine.cpp`: avaliação. A ordem das portas de `layout_of()` é contrato com o motor.
4. `src/render/scene.cppm`: forma do corpo no canvas.
5. Módulo de ícones (`src/ui/`): ícone de paleta de cada tipo, caixa com `2k+1` e caixa com `2k`. O teste `tests/test_icons.cpp` já falha para qualquer `CompType` sem ícone.
6. `tests/test_engine.cpp`: testes novos, registrados na lista de testes do `main`.
7. `README.md`: lista de componentes (`Gates`).

## Premissas

- **Decisão do usuário (2026-12-10):** os componentes que faltam entram depois dos blocos 1 a 3, os quatro baratos primeiro (as duas paridades, `Bit Finder`, `Random Generator`).
- **Decisão do usuário (2026-12-10):** interface em inglês; ícones vetoriais próprios desenhados com `ImDrawList`; nada copiado do Logisim (GPL).
- O formato `.vsim` não muda: cada componente é gravado pelo nome (`c <tipo> <x> <y> ...`), então tipo novo é só um nome novo. Arquivos antigos continuam abrindo.
- A galeria (`--gallery`) percorre todos os `CompType`; os tipos novos aparecem nela sem mudança em `src/app/app.cppm`. Hoje a barra de status da galeria diz `100 components` (50 tipos, cada um com um rótulo de texto); com dois tipos a mais passa a `104 components`.
- Este bloco **pode** mexer em `src/sim/`, ao contrário dos blocos 1 a 3.
- Idioma do código e dos comentários: inglês.

## Depende de

- Bloco 01 · Fases 02 e 03 (módulo de ícones com os 50 tipos e `tests/test_icons.cpp`), já aprovadas. É a única dependência técnica.
- **Decisão do usuário (2026-12-23):** o Bloco 04 roda agora, antes das fases que faltam dos blocos 01 (Fase 04) e 02 (Fases 02 a 04). Isso substitui a ordem anterior ("só depois dos blocos 01 a 03"). Consequência: a paleta ainda não tem ícone de pasta e a barra de ferramentas ainda é de texto; nenhum critério desta fase depende disso.

## Escopo

- Pode mexer: `src/model/types.cppm`, `src/model/registry.cppm`, `src/sim/engine.cpp`, `src/sim/netlist.cpp` (se preciso), `src/render/scene.cppm`, `src/ui/` (ícones e, se preciso, desenho sobre o componente em `ui.cppm`), `tests/test_engine.cpp`, `README.md` (lista de componentes).
- Não mexer: `src/io/` (o formato não muda), `src/editor/`, `src/app/`, `docs/`, `CHANGELOG.md`. Nenhum arquivo de imagem novo. Sem `git add`, commit, push ou stash.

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

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`, incluindo `test_icons` (os dois tipos novos têm ícone).
- [ ] 2. `tests/test_engine.cpp` tem teste que confere a tabela-verdade completa de `Odd Parity` e de `Even Parity` com 3 entradas de 1 bit (8 combinações cada): ímpar dá `1` para 1 ou 3 entradas em `1`; par dá `1` para 0 ou 2. E um caso com barramento de 4 bits e 2 entradas: `Odd Parity` de `0b1100` e `0b1010` dá `0b0110`.
- [ ] 3. Ida e volta pelo arquivo: há um teste (em `tests/test_engine.cpp` ou `tests/test_editor.cpp`) que grava com o serializador `vs.io` um projeto contendo os dois tipos e lê de volta com os mesmos tipos e propriedades. E `./vibesim examples/adder4.vsim --scale 1 --screenshot /tmp/b4f1_old.png --frames 8 --size 1500x900 --hidden` ainda abre o exemplo antigo, mostrando o somador no canvas.
- [ ] 4. `./vibesim --gallery --scale 1 --screenshot /tmp/b4f1_gallery.png --frames 8 --size 1500x900 --hidden`: o canvas mostra dois componentes novos rotulados `Odd Parity` e `Even Parity`, em caixa com `2k+1` e `2k`; a barra de status diz `104 components`; a paleta mostra os dois itens no fim de `Gates`, cada um com ícone (não texto solto nem `MISSING`).
- [ ] 5. `./vibesim --icon-sheet --scale 1 --screenshot /tmp/b4f1_sheet.png --frames 8 --size 1500x900 --hidden`: há células `Odd Parity` (caixa com `2k+1`) e `Even Parity` (caixa com `2k`); nenhuma célula com `MISSING`.
- [ ] 6. `git diff --stat -- src/io src/editor src/app` não imprime nada novo nesta fase e `git status --short` não lista arquivo de imagem novo.
