# Bloco 01 · Fase 04: Ícone de pasta e hierarquia na paleta

Status: pendente

## Pedido

Na paleta `Components` (`palette_window`, `src/ui/ui.cppm`), cada categoria (`Wiring`, `Gates`, `Plexers`, `Arithmetic`, `Memory`, `I/O`, `Misc`, `Subcircuits`) é um cabeçalho com seta de árvore. Aproximar da árvore do Logisim:

1. Cada cabeçalho de categoria ganha um **ícone de pasta âmbar** (desenho próprio: retângulo com aba no canto superior esquerdo), entre a seta de abrir/fechar e o nome.
2. Os itens ficam **recuados** em relação ao cabeçalho: o ícone do item começa à direita do ícone de pasta.
3. Uma **linha-guia** vertical fina liga o cabeçalho aos itens dele, com um traço horizontal curto até cada item.
4. O ícone de pasta entra no módulo de ícones já existente (criado na Fase 02 deste bloco: primitivas em grade 16×16, sem ImGui, desenhadas por uma função com `ImDrawList` em `ui.cppm`), como ícone de interface, separado dos ícones por `CompType`. `tests/test_icons.cpp` passa a falhar também se esse ícone estiver vazio.
5. A folha `--icon-sheet` mostra o ícone de pasta numa célula extra, com o nome `Folder`, depois das 50 de componentes.

6. **Folha de ícones em escala maior:** hoje as células da folha têm tamanho fixo e, com `--scale 2`, os nomes se sobrepõem e o ícone pequeno de uma célula encosta no ícone grande da vizinha. O tamanho da célula e o número de colunas passam a acompanhar `ws.ui_scale`; se as células não couberem na janela, a folha ganha rolagem vertical.
7. **Ordem da tabela de ícones conferida por teste:** a tabela de ícones por `CompType` é um array na ordem do enum, e só o tamanho é travado por `static_assert`. Cada entrada passa a carregar o nome do tipo a que pertence, e `tests/test_icons.cpp` falha se, para algum índice, esse nome for diferente de `kTypes[i].name`.

Abrir e fechar categoria, busca e clique para colocar componente continuam como hoje.

## Premissas

- **Decisão do usuário (2026-12-10):** os ícones são vetoriais e próprios, descritos como dados (primitivas) e desenhados com `ImDrawList`. Não usar o SDF do canvas para ícones.
- **Decisão do usuário (2026-12-10):** a interface continua em inglês (o nome `Folder` na folha de ícones, por exemplo).
- **Nada copiado do Logisim** (é GPL): nenhum arquivo de imagem entra no repositório.
- A paleta **não** vira árvore de projeto (projeto → circuitos → pastas) como no Logisim: o painel `Circuits` continua separado. Motivo: o pedido cobre só ícone de pasta e hierarquia; juntar painéis muda o layout e não foi pedido.
- Recuos e espessuras em pixels são multiplicados por `ws.ui_scale`. Motivo: o app roda em telas com escala diferente de 1.
- Cor âmbar da pasta: um tom para o tema escuro e outro para o claro, ambos com contraste visível contra o fundo do painel.
- Idioma do código e dos comentários: inglês.

## Depende de

- Bloco 01 · Fase 03.

## Escopo

- Pode mexer: `src/ui/` (módulo de ícones e `ui.cppm`), `src/app/app.cppm` (só a célula extra da folha de ícones), `tests/test_icons.cpp`.
- Não mexer: `src/sim/`, `src/io/`, `src/model/`, `src/render/`, `src/editor/`, formato `.vsim`, `docs/`, `CHANGELOG.md`. Nenhum arquivo de imagem novo. Sem `git add`, commit, push ou stash.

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

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0` e nenhuma linha traz `FAIL`. Em `tests/test_icons.cpp` há uma checagem que falha se o ícone de pasta estiver vazio e outra que compara, índice a índice, o nome guardado em cada entrada da tabela de ícones com `kTypes[i].name`.
- [ ] 2. `./vibesim --gallery --scale 1 --screenshot /tmp/b1f4_dark.png --frames 8 --size 1500x2300 --hidden` gera PNG 1500x2300 em que os 8 cabeçalhos (`Wiring`, `Gates`, `Plexers`, `Arithmetic`, `Memory`, `I/O`, `Misc`, `Subcircuits`) têm, cada um, um ícone de pasta âmbar à esquerda do nome.
- [ ] 3. Na mesma captura, em cada categoria: o ícone de cada item começa à direita do ícone de pasta do cabeçalho, e há uma linha vertical fina descendo do cabeçalho com um traço horizontal até cada item.
- [ ] 4. O mesmo comando com `--light` em `/tmp/b1f4_light.png`: pastas âmbar e linhas-guia visíveis contra o fundo claro; nomes legíveis.
- [ ] 5. `./vibesim --gallery --scale 2 --screenshot /tmp/b1f4_s2.png --frames 8 --size 1500x2300 --hidden`: pasta, recuo e linhas-guia crescem junto com o texto; a pasta não cobre o nome da categoria e o ícone do item não cobre o nome do item.
- [ ] 6. `./vibesim --icon-sheet --scale 1 --screenshot /tmp/b1f4_sheet.png --frames 8 --size 1500x900 --hidden` mostra 51 células: as 50 de componentes e uma `Folder` com a pasta âmbar. O mesmo comando com `--scale 2` em `/tmp/b1f4_sheet_s2.png`: nenhum nome se sobrepõe a outro e nenhum ícone encosta no ícone da célula vizinha (a folha pode mostrar só parte das células, se tiver rolagem). `git status --short` não lista arquivo de imagem novo e `git diff --stat -- src/sim src/io src/model` não imprime nada.
