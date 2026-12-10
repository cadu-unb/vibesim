# Bloco 04 · Fase 02: Componente `Bit Finder`

Status: pendente

## Pedido

O Logisim tem o "Indexador de bits" (Bit Finder); o VibeSim não. Criar o tipo `Bit Finder`, na categoria `Arithmetic`, no fim do grupo (depois de `Bit Counter`).

Portas:

| Porta | Direção | Largura | Significado |
|---|---|---|---|
| entrada | In | `w` (propriedade de largura, 1 a 64) | valor a examinar |
| `index` | Out | `clog2(w)`, mínimo 1 | posição do bit encontrado (bit 0 = menos significativo) |
| `present` | Out | 1 | `1` se o bit procurado existe na entrada; senão `0` |

Propriedade de modo (`PF_MODE`, rótulo `Type`), quatro valores, nesta ordem:

| Modo | Procura |
|---|---|
| `Lowest-order one` (padrão) | o `1` de menor posição |
| `Highest-order one` | o `1` de maior posição |
| `Lowest-order zero` | o `0` de menor posição |
| `Highest-order zero` | o `0` de maior posição |

Regras:

- Bit procurado não existe (ex.: entrada `0` procurando `1`): `present = 0`, `index = 0`.
- Qualquer bit da entrada flutuante ou em erro: as duas saídas ficam em erro, como o `Bit Counter` faz hoje em `src/sim/engine.cpp`.
- No canvas: caixa retangular com `?` dentro, do tamanho do `Bit Counter`, com rótulo e orientação configuráveis.

Pontos a tocar: `CompType` (`src/model/types.cppm`), `kTypes` na mesma posição do enum com `.icon = "?"`, valores padrão e `layout_of()` (`src/model/registry.cppm`), avaliação (`src/sim/engine.cpp`), forma no canvas (`src/render/scene.cppm`), ícone de paleta no módulo de ícones (`src/ui/`): **caixa com `?`**, testes em `tests/test_engine.cpp`, lista de componentes do `README.md`.

## Premissas

- **Decisão do usuário (2026-12-10):** os componentes que faltam entram depois dos blocos 1 a 3, os quatro baratos primeiro.
- **Decisão do usuário (2026-12-10):** interface em inglês; ícones vetoriais próprios; nada copiado do Logisim (GPL).
- O componente `Probe` já usa o texto `?` em `TypeInfo.icon`; não há conflito, porque o ícone gráfico de `Probe` é uma pílula e o de `Bit Finder` é uma caixa com `?`. O teste de ícones exige listas de primitivas diferentes entre tipos.
- O formato `.vsim` não muda: tipo novo é só um nome novo.
- A barra de status da galeria passa de `104 components` (depois da Fase 01 deste bloco) para `106 components`.
- A ordem das portas de `layout_of()` é contrato com o motor.

## Depende de

- Bloco 04 · Fase 01.

## Escopo

- Pode mexer: `src/model/types.cppm`, `src/model/registry.cppm`, `src/sim/engine.cpp`, `src/sim/netlist.cpp` (se preciso), `src/render/scene.cppm`, `src/ui/`, `tests/test_engine.cpp`, `README.md` (lista de componentes).
- Não mexer: `src/io/`, `src/editor/`, `src/app/`, `docs/`, `CHANGELOG.md`. Nenhum arquivo de imagem novo. Sem `git add`, commit, push ou stash.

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

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`, incluindo `test_icons`.
- [ ] 2. `tests/test_engine.cpp` confere, com largura 8 e entrada `0b00101000`: `Lowest-order one` → `index = 3`, `present = 1`; `Highest-order one` → `index = 5`, `present = 1`; `Lowest-order zero` → `index = 0`, `present = 1`; `Highest-order zero` → `index = 7`, `present = 1`.
- [ ] 3. O mesmo teste confere os casos sem bit: entrada `0x00` em `Lowest-order one` → `present = 0`, `index = 0`; entrada `0xFF` em `Lowest-order zero` → `present = 0`, `index = 0`. E confere que a saída `index` tem 3 bits para largura 8.
- [ ] 4. `./vibesim --gallery --scale 1 --screenshot /tmp/b4f2_gallery.png --frames 8 --size 1500x900 --hidden`: o canvas mostra um componente rotulado `Bit Finder`, em caixa com `?`; a barra de status diz `106 components`.
- [ ] 5. `./vibesim --icon-sheet --scale 1 --screenshot /tmp/b4f2_sheet.png --frames 8 --size 1500x900 --hidden`: há a célula `Bit Finder` com caixa e `?`, diferente da célula `Probe` (pílula); nenhuma célula com `MISSING`.
- [ ] 6. `git diff --stat -- src/io src/editor src/app` não imprime nada novo nesta fase e `git status --short` não lista arquivo de imagem novo.
