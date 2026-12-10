# Bloco 01 · Fase 02: Módulo de ícones, folha de ícones e ícones de Wiring e Gates

Status: pendente

## Pedido

A paleta `Components` mostra, para cada tipo, um texto abreviado (`IN`, `&`, `>=1`) numa caixinha. Trocar por **ícone gráfico desenhado em código**. Esta fase cria a base e os primeiros 21 ícones:

1. **Módulo de ícones sem ImGui** (sugestão: `vs.icons`, em `src/ui/icons.cppm`). Cada ícone é uma lista de primitivas (linha, polilinha, retângulo, círculo, arco, texto curto) numa grade de 16×16, cada primitiva com um papel de cor (`traço`, `verde`, `vermelho`, `âmbar`, `preenchimento`). Função de consulta por `CompType` que devolve a lista (vazia = sem ícone).
2. **Desenho**: uma função em `src/ui/ui.cppm` que recebe `ImDrawList*`, a lista de primitivas, posição, tamanho em pixels e desenha o ícone, resolvendo o papel de cor pelo tema atual.
3. **Ícones das categorias `Wiring` (11) e `Gates` (10)**, conforme a tabela abaixo.
4. **Paleta**: `palette_window` (`src/ui/ui.cppm`) desenha o ícone quando o tipo tem um; senão, mantém o texto abreviado de hoje (os outros 29 tipos, até a Fase 03). Os tamanhos fixos em pixels desse trecho (`34`, `42`, `17`) passam a ser multiplicados por `ws.ui_scale`.
5. **Folha de ícones**: opção `--icon-sheet` em `src/app/app.cppm`. Abre uma janela que cobre a área de trabalho com uma célula por `CompType`, na ordem de `kTypes`, 10 por linha: o ícone a 48 px × escala, o mesmo ícone no tamanho da paleta e o `TypeInfo.name` embaixo. Tipo sem ícone mostra a palavra `MISSING` em vermelho no lugar do desenho.
6. **Teste sem janela** `tests/test_icons.cpp`, ligado ao `make test`: percorre todos os `CompType` de `0` a `Count`; para os de categoria `Wiring` ou `Gates` (lida de `kTypes[t].category`, sem lista escrita à mão), falha se a lista de primitivas estiver vazia, se alguma coordenada sair de `[0, 16]` ou se dois tipos tiverem listas idênticas.

### Tabela de formas (o que cada ícone mostra)

Traço = cor de texto do tema. Desenhos próprios; servem de critério de aceite.

| Tipo (`TypeInfo.name`) | Forma |
|---|---|
| Input Pin | quadrado de contorno com ponto verde cheio no centro |
| Output Pin | círculo de contorno com ponto verde cheio no centro |
| Constant | dígito `1` verde |
| Clock | caixa de contorno com onda quadrada dentro |
| Splitter | haste vertical com três ramos horizontais para a direita (pente) |
| Tunnel | etiqueta de cinco lados com a ponta para a esquerda |
| Probe | pílula (retângulo de cantos redondos) com um traço curto saindo à esquerda |
| Pull Resistor | zigue-zague com pelo menos três dentes |
| Power | haste vertical com triângulo apontando para cima no topo |
| Ground | haste vertical com três traços horizontais, cada um menor que o de cima |
| Bit Extender | trapézio que alarga para a direita |
| AND | lado esquerdo reto, lado direito em semicírculo (forma de D) |
| OR | costas curvas para dentro e ponta à direita |
| NOT | triângulo apontando à direita com bolha (círculo pequeno) na ponta |
| XOR | forma do OR com um arco a mais, solto, à esquerda |
| NAND | forma do AND com bolha na saída |
| NOR | forma do OR com bolha na saída |
| XNOR | forma do XOR com bolha na saída |
| Buffer | triângulo apontando à direita, sem bolha |
| Controlled Buffer | triângulo sem bolha com um traço vertical de controle entrando por baixo |
| Controlled Inverter | triângulo com bolha e traço vertical de controle entrando por baixo |

## Premissas

- **Decisão do usuário (2026-12-10):** os ícones são vetoriais e próprios, descritos como dados (primitivas) e desenhados com `ImDrawList`. Não usar o SDF do canvas para ícones.
- **Decisão do usuário (2026-12-10):** a interface continua em inglês. Textos novos (nomes na folha, `--help`) em inglês.
- **Nada copiado do Logisim** (é GPL): nenhum arquivo de imagem entra no repositório; os ícones são só código.
- Ícone como dado, em módulo que não importa ImGui. Motivo: os testes do projeto (`make test`) ligam só módulos sem janela; assim a cobertura de ícones é testável.
- Módulo novo exige uma linha `MOD_vs.icons := ...` no `Makefile`, a entrada dele em `GUI_MODS`, `vs.icons` na lista de dependências de `vs.ui`, e regras para compilar e rodar `tests/test_icons.cpp` dentro do alvo `test`. Motivo: o `Makefile` declara a ordem dos módulos à mão.
- O campo `TypeInfo.icon` (texto) **continua existindo**: o canvas o usa dentro das caixas (`draw_component_overlay`).
- Módulo novo que use libc só via `import std` pode disparar o erro interno `nonnull_arg_p` do GCC 15.2. Conserto conhecido: incluir `<cstdio>`, `<cstdlib>`, `<cstring>` no fragmento global do módulo.
- Idioma do código e dos comentários: inglês.

## Depende de

- Bloco 01 · Fase 01 (`--scale`).

## Escopo

- Pode mexer: `src/ui/` (arquivo novo de ícones e `ui.cppm`), `src/app/app.cppm` (só `--icon-sheet` e texto de `--help`), `Makefile`, `tests/test_icons.cpp` (novo), `README.md` (acrescentar `--icon-sheet` na linha de opções).
- Não mexer: `src/sim/`, `src/io/`, `src/model/` (inclusive `registry.cppm`), `src/render/`, `src/editor/`, formato `.vsim`, `docs/`, `CHANGELOG.md`. Nenhum arquivo de imagem novo. Sem `git add`, commit, push ou stash.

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

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0`, roda também o teste de ícones (o binário `build/release/test_icons` existe e a saída do `make test` mostra a execução dele) e nenhuma linha traz `FAIL`.
- [ ] 2. Critério automático de cobertura: em `tests/test_icons.cpp` o laço vai de `0` a `CompType::Count` e escolhe os tipos pela categoria em `kTypes` (sem lista manual de tipos). Prova prática: o verificador esvazia temporariamente o ícone de um tipo de `Gates` (ex.: `XNOR`), roda `make test CXX=g++-15` e vê falha com código de saída diferente de `0`; depois desfaz a mudança e confirma `git diff` igual ao de antes.
- [ ] 3. `./vibesim --icon-sheet --scale 1 --screenshot /tmp/b1f2_sheet.png --frames 8 --size 1500x900 --hidden` gera PNG 1500x900 com 50 células nomeadas. As 21 células de `Input Pin` até `Controlled Inverter` mostram um desenho que bate com a tabela de formas desta fase, linha por linha; as outras 29 mostram `MISSING`.
- [ ] 4. `./vibesim --gallery --scale 1 --screenshot /tmp/b1f2_dark.png --frames 8 --size 1500x900 --hidden` e o mesmo com `--light` em `/tmp/b1f2_light.png`: nas duas, os 11 itens de `Wiring` e os itens de `Gates` visíveis mostram uma forma à esquerda do nome, não texto (ex.: `AND` mostra a forma em D e não `&`; `Input Pin` mostra o quadrado com ponto verde e não `IN`). No tema claro o traço é escuro sobre fundo claro; no escuro, claro sobre fundo escuro; nenhum ícone some no fundo.
- [ ] 5. `./vibesim --gallery --scale 2 --screenshot /tmp/b1f2_s2.png --frames 8 --size 1500x900 --hidden`: os ícones da paleta aparecem maiores que em `/tmp/b1f2_dark.png`, na mesma proporção do texto, e nenhum ícone encosta ou cobre o nome ao lado.
- [ ] 6. `git status --short` não lista nenhum arquivo de imagem novo (`.png`, `.svg`, `.ico`, `.bmp`, `.jpg`) e `git diff --stat -- src/sim src/io src/model` não imprime nada. Não contam, porque já estavam assim antes do ciclo: `.gitignore`, `third_party/imgui/backends/vulkan/generate_spv.sh`, `vibesim.jpg`, `_plan/`.
