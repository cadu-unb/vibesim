# Bloco 03 · Fase 02: Menus `Project`, `Window` e `Help` (itens com função)

Status: pendente

## Pedido

A barra de menu (`menu_bar`, `src/ui/ui.cppm`) tem `File`, `Edit`, `Simulate`, `View`. O Logisim tem `Arquivo`, `Editar`, `Projeto`, `Simular`, `Janela`, `Ajuda`. Criar os três menus que faltam, **na ordem do Logisim**: `File`, `Edit`, `Project`, `Simulate`, `Window`, `Help`, e depois deles o `View`, que continua existindo sem mudança.

Esta fase cria só os itens que já têm função no VibeSim, na ordem e com os separadores das prints do Logisim (`_plan/print2/`):

### `Project`

| Item (inglês) | Na print | Ação | Desativado quando |
|---|---|---|---|
| `Add Circuit...` | Acrescentar circuito... | cria `circuitN` como o botão de adicionar do painel `Circuits` e abre o diálogo `Rename circuit` já existente para o novo circuito | nunca |
| separador | | | |
| `Move Circuit Up` | Mover circuito para cima | `ed.move_circuit(ed.view, -1)` | circuito exibido é o primeiro |
| `Move Circuit Down` | Mover circuito para baixo | `ed.move_circuit(ed.view, +1)` | circuito exibido é o último |
| `Set As Main Circuit` | Tornar como circuito principal | mesma ação do botão `Set as main` | circuito exibido já é o principal |
| `Remove Circuit` | Remover circuito | `ed.delete_circuit(ed.view)` | só existe um circuito |

### `Window`

| Item | Na print | Ação |
|---|---|---|
| `Minimize` (`Ctrl+M`) | Minimizar | minimiza a janela |
| `Maximize` | Maximizar | maximiza a janela |
| `Close` (`Ctrl+W`) | Close | mesmo pedido de saída do `File > Quit` (`Request::Quit`), que já pergunta sobre alterações não salvas |
| separador | | |
| nome do projeto aberto, com marca de selecionado | `• Sem título` | nenhuma (há uma janela só); mostra o nome do arquivo aberto ou `Untitled` |

### `Help`

| Item | Na print | Ação |
|---|---|---|
| `About...` | Sobre... | abre um diálogo modal `About VibeSim` com: o nome `VibeSim`, a frase `A Logisim-style digital logic simulator`, o endereço `https://github.com/cadu-unb/vibesim` e um botão `OK` |

Guardar em `tests/ui/` os scripts de clique do checklist (`uiclick PX PY`, pixels de janela, `wait 2` entre cliques; válidos para `--gallery --scale 1 --size 1500x900`): `menu_project.script` (abre `Project`), `menu_project_down.script` (abre `Project` e clica em `Move Circuit Down`), `menu_window.script` (abre `Window`), `menu_help_about.script` (abre `Help` e clica em `About...`).

## Premissas

- **Cliques por nome, não por pixel.** O comando de script `uiclick @nome` já existe (Bloco 01 · Fase 05) e os títulos `menu.File`, `menu.Edit`, `menu.Simulate`, `menu.View` já estão registrados. Esta fase registra `menu.Project`, `menu.Window`, `menu.Help` e cada item novo como `menu.<Menu>.<Item>` (ex.: `menu.Project.Move Circuit Down`, `menu.Help.About...`). Onde este arquivo fala em `uiclick PX PY`, usar `uiclick @nome`; os scripts de `tests/ui/` não levam coordenadas.
- **Decisão do usuário (2026-12-10):** espelhar os menus do Logisim item a item, pelas prints de `_plan/print2/`.
- **Decisão do usuário (2026-12-10):** interface em inglês; por isso `Project`, `Window`, `Help` e itens em inglês.
- **Ainda sem decisão do usuário:** o que fazer com os itens das prints que não têm função no VibeSim (`Carregar biblioteca`, `Analisar circuito`, `Opções`, `Análise Combinacional`, `Preferências`, `Tutorial`, entre outros). Esta fase **não** os cria, nem desativados; isso é da Fase 03.
- O menu `View` fica depois de `Help`. Motivo: o Logisim não tem `View`; os itens dele (tema, grade, zoom, painéis) não têm outro lugar e nada deve sumir.
- Minimizar e maximizar precisam de duas funções novas em `src/platform/platform.cppm` (`SDL_MinimizeWindow`, `SDL_MaximizeWindow` sobre a janela existente), pedidas pela interface por meio de `Request` novos tratados em `src/app/app.cppm`, como os outros pedidos (`Request::Quit`, `Request::Open`). Motivo: `vs.ui` não importa `vs.platform`.
- Os atalhos `Ctrl+M` e `Ctrl+W` não estão em uso em `shortcuts()` (`ui.cppm`); são registrados lá.
- `Editor::move_circuit` já existe (Bloco 02 · Fase 01). O projeto `--gallery` tem dois circuitos, `gallery` (principal, exibido) e `half adder`.
- Minimizar e maximizar não aparecem numa captura com janela oculta; são conferidos lendo o código.

## Depende de

- Bloco 02 · Fase 01 (`move_circuit`).
- Bloco 01 · Fase 01 (`--scale` e `uiclick`).

## Escopo

- Pode mexer: `src/ui/ui.cppm`, `src/app/app.cppm` (tratar os pedidos novos), `src/platform/platform.cppm` (minimizar e maximizar), `tests/ui/`.
- Não mexer: `src/sim/`, `src/io/`, `src/model/`, `src/editor/`, `src/render/`, formato `.vsim`, `docs/`, `CHANGELOG.md`. Sem `git add`, commit, push ou stash.

## Como rodar (terminal Ubuntu/WSL, raiz do repositório)

```bash
cd ~/github/vibesim
make -j$(nproc) CXX=g++-15
make test CXX=g++-15
export GALLIUM_DRIVER=d3d12
```

Capturas vão para `/tmp` (do WSL), nunca para dentro do repositório. Pelo Windows, o mesmo arquivo é `\\wsl.localhost\Ubuntu\tmp\<nome>.png`. O verificador abre cada PNG com a ferramenta de leitura de imagem. Captura que não gera arquivo ou sai vazia = REPROVADO.

Comando-base das capturas desta fase (chamado de BASE abaixo):

```bash
./vibesim --gallery --scale 1 --frames 40 --size 1500x900 --hidden
```

## Checklist de verificação (critérios de aceite)

> Base para seguir em frente: a próxima fase só começa depois que todos estes itens forem confirmados em `Verificacao`. O planejador só escreve a lista; quem confere é o verificador.

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`.
- [ ] 2. BASE com `--screenshot /tmp/b3f2_bar.png`: a barra de menu mostra, nesta ordem, `File`, `Edit`, `Project`, `Simulate`, `Window`, `Help`, `View`. O mesmo com `--light` em `/tmp/b3f2_light.png` e com `--scale 2` em `/tmp/b3f2_s2.png`: os sete nomes aparecem inteiros e legíveis.
- [ ] 3. BASE com `--script tests/ui/menu_project.script --screenshot /tmp/b3f2_project.png`: o menu `Project` aberto mostra, nesta ordem, `Add Circuit...`, separador, `Move Circuit Up` (cinza), `Move Circuit Down` (ativo), `Set As Main Circuit` (cinza), `Remove Circuit` (ativo).
- [ ] 4. BASE com `--script tests/ui/menu_project_down.script --screenshot /tmp/b3f2_down.png`: no painel `Circuits`, `half adder` passa para a primeira linha e `gallery` para a segunda, com a marca `▶` ainda em `gallery`.
- [ ] 5. BASE com `--script tests/ui/menu_window.script --screenshot /tmp/b3f2_window.png`: o menu `Window` mostra `Minimize` com `Ctrl+M`, `Maximize`, `Close` com `Ctrl+W`, separador e uma linha marcada com o nome do projeto. E, lendo o código: `src/platform/platform.cppm` tem uma função que chama `SDL_MinimizeWindow` e outra que chama `SDL_MaximizeWindow`, e os itens `Minimize` e `Maximize` chegam a elas por `Request` tratados em `src/app/app.cppm`.
- [ ] 6. BASE com `--script tests/ui/menu_help_about.script --screenshot /tmp/b3f2_about.png`: aparece um diálogo com o título `About VibeSim`, o texto `VibeSim`, o endereço `https://github.com/cadu-unb/vibesim` e o botão `OK`. `git diff --stat -- src/sim src/io src/model` não imprime nada.
