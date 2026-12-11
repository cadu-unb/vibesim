# Bloco 04 · Fase 03: Componente `Random Generator`

Status: pendente

## Pedido

O Logisim tem o "Gerador de valor aleatório"; o VibeSim não. Criar o tipo `Random Generator`, na categoria `Memory`, no fim do grupo (depois de `ROM`).

Portas:

| Porta | Direção | Largura | Significado |
|---|---|---|---|
| `Q` | Out | `w` (propriedade de largura, 1 a 64) | número pseudoaleatório atual |
| clock | In | 1 | avança para o próximo número no disparo configurado |
| enable | In | 1 | `0` impede o avanço; flutuante ou `1` permite |
| reset | In | 1 | assíncrono: enquanto `1`, o gerador volta ao estado inicial da semente |

Propriedades: largura (`PF_WIDTH`), disparo (`PF_MODE`, mesmos modos `kTrigModes` dos flip-flops, rótulo `Trigger`), semente (`PF_VALUE`, mostrada no painel `Properties` como `Seed (hex)`), rótulo (`PF_LABEL`).

Sequência (determinística para semente diferente de zero):

- Estado interno de 48 bits. Estado inicial: `(semente XOR 0x5DEECE66D) AND (2^48 − 1)`.
- A cada avanço: `estado = (estado × 0x5DEECE66D + 0xB) AND (2^48 − 1)`; saída `Q = (estado >> 12)` cortado na largura `w`.
- Antes do primeiro avanço e logo depois de um reset, `Q` mostra `(estado inicial >> 12)` cortado na largura.
- Semente `0`: o estado inicial é sorteado a cada reinício da simulação (relógio do sistema), como no Logisim. Semente diferente de `0`: a mesma sequência sempre.
- O botão `Reset` da simulação (`SimCommand::Reset`) devolve o gerador ao estado inicial, como faz com os outros componentes com estado.

No canvas: caixa retangular com o texto `RNG`, com a marca de clock que os flip-flops já usam. Ícone de paleta: **caixa com cinco pontos dispostos como a face 5 de um dado**.

Pontos a tocar: `CompType` (`src/model/types.cppm`), `kTypes` na mesma posição do enum com `.icon = "RNG"`, valores padrão e `layout_of()` (`src/model/registry.cppm`), tamanho do estado em `src/sim/netlist.cpp` (onde `Register` e `Counter` declaram o deles) e avaliação em `src/sim/engine.cpp`, forma no canvas (`src/render/scene.cppm`), rótulo `Seed (hex)` no painel de propriedades (`src/ui/ui.cppm`, perto de `"Max value (hex)"`), ícone no módulo de ícones, testes em `tests/test_engine.cpp`, lista de componentes do `README.md`.

## Premissas

- **Decisão do usuário (2026-12-10):** os componentes que faltam entram depois dos blocos 1 a 3, os quatro baratos primeiro.
- **Decisão do usuário (2026-12-10):** interface em inglês; ícones vetoriais próprios; nada copiado do Logisim (GPL).
- A fórmula acima é o gerador congruente linear de 48 bits de uso comum (o mesmo de `java.util.Random`); é só aritmética, não código copiado. Motivo: dá sequência conhecida e testável.
- A semente reaproveita `Props.value`, que já é gravado no `.vsim` (`value=`). O formato não muda.
- A barra de status da galeria passa de `106 components` para `108 components`.
- A ordem das portas de `layout_of()` é contrato com o motor.

## Depende de

- Bloco 04 · Fase 02.

## Escopo

- Pode mexer: `src/model/types.cppm`, `src/model/registry.cppm`, `src/sim/engine.cpp`, `src/sim/netlist.cpp`, `src/sim/sim.cppm` (se o estado pedir), `src/render/scene.cppm`, `src/ui/`, `tests/test_engine.cpp`, `README.md` (lista de componentes).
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

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`, incluindo `test_icons`. `make debug CXX=g++-15; echo $?` também imprime `0` (build sem otimização). `make asan` não é exigido: nesta máquina ele para com erro interno do GCC 15 ao compilar `bits/std.cc`, antes de qualquer arquivo do projeto.
- [ ] 2. `tests/test_engine.cpp` confere a sequência: com semente `1` e largura 32, os três primeiros valores de `Q` depois de três bordas de clock são iguais aos calculados no próprio teste pela fórmula do pedido (estado inicial `(1 XOR 0x5DEECE66D)`, três passos, `>> 12`, corte em 32 bits); e dois geradores com a mesma semente dão a mesma sequência.
- [ ] 3. O mesmo teste confere: com `enable = 0`, uma borda de clock não muda `Q`; com `reset = 1`, `Q` volta ao valor inicial; depois de `SimCommand::Reset` (ou a chamada equivalente usada nos outros testes), `Q` volta ao valor inicial.
- [ ] 4. `./vibesim --gallery --scale 1 --screenshot /tmp/b4f3_gallery.png --frames 8 --size 1500x900 --hidden`: o canvas mostra um componente rotulado `Random Generator`, em caixa com `RNG`; a barra de status diz `108 components`.
- [ ] 5. `./vibesim --icon-sheet --scale 1 --screenshot /tmp/b4f3_sheet.png --frames 8 --size 1500x900 --hidden`: há a célula `Random Generator` com caixa e cinco pontos em face de dado; nenhuma célula com `MISSING`.
- [ ] 6. `git diff --stat -- src/io src/editor src/app` não imprime nada novo nesta fase e `git status --short` não lista arquivo de imagem novo.
