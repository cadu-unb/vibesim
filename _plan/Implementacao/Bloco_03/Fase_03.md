# Bloco 03 · Fase 03: Itens de menu sem função equivalente (desativados)

Status: pendente

## Pedido

A Fase 02 deste bloco criou os menus `Project`, `Window` e `Help` (`menu_bar`, `src/ui/ui.cppm`) só com os itens que já têm função no VibeSim. As prints do Logisim (`_plan/print2/`) mostram mais 15 itens que o VibeSim não sabe fazer. Acrescentá-los **desativados (cinza)**, com nome em inglês, na posição e com os separadores das prints. Clicar neles não faz nada.

Os menus ficam assim (itens novos marcados **novo**; os outros já existem e não mudam de comportamento):

### `Project` (15 itens, 4 separadores)

| # | Item | Na print | Situação |
|---|---|---|---|
| 1 | `Add Circuit...` | Acrescentar circuito... | já existe |
| 2 | `Load Library` (com seta de submenu, sem abrir) | Carregar biblioteca | **novo**, cinza |
| 3 | `Unload Libraries...` | Descarregar bibliotecas... | **novo**, cinza |
| | separador | | |
| 4 | `Move Circuit Up` | Mover circuito para cima | já existe |
| 5 | `Move Circuit Down` | Mover circuito para baixo | já existe |
| 6 | `Set As Main Circuit` | Tornar como circuito principal | já existe |
| 7 | `Remove Circuit` | Remover circuito | já existe |
| 8 | `Revert to Default Appearance` | Restaurar forma padrão | **novo**, cinza |
| | separador | | |
| 9 | `View Toolbox` | Ver ferramentas | **novo**, cinza |
| 10 | `View Simulation Tree` | Ver simulações | **novo**, cinza |
| 11 | `Edit Circuit Layout` | Editar layout do circuito | **novo**, cinza |
| 12 | `Edit Circuit Appearance` | Editar forma do circuito | **novo**, cinza |
| | separador | | |
| 13 | `Analyze Circuit` | Analisar circuito | **novo**, cinza |
| 14 | `Get Circuit Statistics` | Obter estatísticas do circuito | **novo**, cinza |
| | separador | | |
| 15 | `Options...` | Opções... | **novo**, cinza |

### `Window` (6 itens, 2 separadores)

| # | Item | Na print | Situação |
|---|---|---|---|
| 1 | `Minimize` | Minimizar | já existe |
| 2 | `Maximize` | Maximizar | já existe |
| 3 | `Close` | Close | já existe |
| | separador | | |
| 4 | `Combinational Analysis` | Análise Combinacional | **novo**, cinza |
| 5 | `Preferences` | Preferências | **novo**, cinza |
| | separador | | |
| 6 | nome do projeto aberto, marcado | `• Sem título` | já existe |

### `Help` (4 itens, 1 separador)

| # | Item | Na print | Situação |
|---|---|---|---|
| 1 | `Tutorial` | Tutorial | **novo**, cinza |
| 2 | `User's Guide` | Guia do Usuário | **novo**, cinza |
| 3 | `Library Reference` | Biblioteca de Referência | **novo**, cinza |
| | separador | | |
| 4 | `About...` | Sobre... | já existe |

Os scripts de clique `tests/ui/menu_project.script` e `tests/ui/menu_window.script` já existem (Fase 02) e abrem os menus `Project` e `Window`. Criar `tests/ui/menu_help.script`, que só abre o menu `Help` (`uiclick PX PY` sobre o nome `Help`, depois `wait 2`; válido para `--gallery --scale 1 --size 1500x900`). Se a posição de algum item mudar e um script antigo que clica **dentro** de um menu deixar de acertar o alvo (`menu_project_down.script`, `menu_help_about.script`), corrigir a coordenada dele.

## Premissas

- **Cliques por nome, não por pixel.** O comando de script `uiclick @nome` já existe (Bloco 01 · Fase 05) e os menus desta fase já têm nome (`menu.Project`, `menu.Window`, `menu.Help`, `menu.<Menu>.<Item>`). `tests/ui/menu_help.script` é `uiclick @menu.Help` e `wait 2`. Como os scripts são por nome, inserir itens não desloca nenhum alvo: os scripts da Fase 02 não precisam de correção.
- **Decisão do usuário (2026-12-10):** espelhar os menus do Logisim item a item, pelas prints de `_plan/print2/`.
- **Decisão do usuário (2026-12-10):** os itens das prints sem função no VibeSim aparecem **cinza (desativados), na posição certa**; cada um é ligado quando a função existir. Nenhuma função nova é implementada nesta fase.
- **Decisão do usuário (2026-12-10):** interface em inglês; os nomes acima são a tradução dos itens das prints.
- O menu `View` do VibeSim continua depois de `Help`, sem mudança.
- Item desativado no ImGui: `ImGui::MenuItem(nome, nullptr, false, false)`; o submenu desativado: `ImGui::BeginMenu(nome, false)`. Motivo: é o padrão que o código já usa para itens condicionais.
- Os três itens de aparência (8, 11, 12 de `Project`) ganham função num bloco futuro de aparência do subcircuito, já decidido pelo usuário como "entra depois".

## Depende de

- Bloco 03 · Fase 02.

## Escopo

- Pode mexer: `src/ui/ui.cppm` (só `menu_bar`), `tests/ui/`.
- Não mexer: `src/sim/`, `src/io/`, `src/model/`, `src/editor/`, `src/render/`, `src/app/`, `src/platform/`, formato `.vsim`, `docs/`, `CHANGELOG.md`. Sem `git add`, commit, push ou stash.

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
- [ ] 2. BASE com `--script tests/ui/menu_project.script --screenshot /tmp/b3f3_project.png`: o menu `Project` mostra os 15 itens e os 4 separadores da tabela desta fase, na mesma ordem. Estão em cinza os 10 itens marcados **novo**, mais `Move Circuit Up` e `Set As Main Circuit` (o circuito exibido é o primeiro e é o principal). Estão ativos `Add Circuit...`, `Move Circuit Down` e `Remove Circuit`. A ordem bate com a print `_plan/print2/Captura de tela 2026-12-10 204114.png`.
- [ ] 3. BASE com `--script tests/ui/menu_window.script --screenshot /tmp/b3f3_window.png`: o menu `Window` mostra os 6 itens e os 2 separadores da tabela, com `Combinational Analysis` e `Preferences` em cinza e os outros ativos. BASE com `--script tests/ui/menu_help.script --screenshot /tmp/b3f3_help.png`: o menu `Help` mostra `Tutorial`, `User's Guide`, `Library Reference` em cinza, separador, e `About...` ativo.
- [ ] 4. Os itens que já funcionavam continuam funcionando: BASE com `--script tests/ui/menu_project_down.script --screenshot /tmp/b3f3_down.png` deixa `half adder` na primeira linha do painel `Circuits`; BASE com `--script tests/ui/menu_help_about.script --screenshot /tmp/b3f3_about.png` mostra o diálogo `About VibeSim`.
- [ ] 5. BASE com `--light --script tests/ui/menu_project.script --screenshot /tmp/b3f3_light.png`: no tema claro, os itens desativados são visivelmente mais apagados que os ativos, e todos os 15 nomes são legíveis.
- [ ] 6. `git diff --stat -- src/sim src/io src/model` não imprime nada, e nesta fase a única função alterada em `src/ui/ui.cppm` é `menu_bar` (o verificador confere comparando com o Retorno da Fase 02 deste bloco e lendo o diff).
